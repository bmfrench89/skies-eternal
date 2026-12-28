#!/usr/bin/env python3
"""Generate config/retail_data.json: how each retail data symbol maps onto the host.

The game's initialized data lives in the retail DOL, which the port reads from the
user's disc at startup (decision 0005). Copying the bytes is not enough: the DOL is
big-endian, and host types that hold pointers are larger than retail ones. This
tool works out, from every data symbol's declarations in the compiled units, whether
it keeps retail's layout (it then lives in the retail image, which the loader swaps
in place) or needs one of its own, and the layout program the loader
(src/formats/retail_data.c) runs:

- `b`: copy bytes; `h`, `w`, `d`: byte-swap 2, 4 or 8-byte scalars;
- `p`: a 32-bit retail pointer, which the loader turns into the host address of
  the symbol it points into (data or function).

Each op is `[retail offset, host offset, kind, count, retail stride, host stride]`.

Layouts come from, in order:
1. config/data_layouts.json, curated, for symbols whose declarations conflict or
   say too little (each entry cites its evidence);
2. the C types the game sources declare, read with libclang from the sources
   the build compiles (any configured preset; `cmake --preset units-only` is
   enough and needs no aurora dependencies);
3. the `data:` annotation in symbols.txt, for symbols declared only as plain bytes
   (char or u8 scalars and arrays). A structure made of bytes, such as GXColor, keeps
   its bytes: CodeWarrior copies a 4-byte structure with one lwz/stw, which is all
   the annotation sees.

Symbols go by their symbols.txt names here and in the output: a global the port has
named (config/names.json, decision 0035) is read from the sources and the curated
layouts through the table, so naming one leaves the output as it was.

Everything comes from decomp source and config, never from a disc. `check` fails
if the committed file is out of date. It needs libclang (`pip install libclang`).
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shlex
import sys
from multiprocessing import Pool
from pathlib import Path

import names
from decomp_names import addressed
from decomp import DEFAULT_DECOMP, REPO_ROOT, load_symbols

OUTPUT = REPO_ROOT / "config/retail_data.json"
CURATED = REPO_ROOT / "config/data_layouts.json"
DEFAULT_BUILD = REPO_ROOT / "build/units-only"

DATA_ANNOTATION_RE = re.compile(r"^(?P<name>\S+)\s*=.*\bdata:(?P<kind>byte|2byte|4byte|float|double|string)\b")
ANNOTATION_KINDS = {"byte": ("b", 1), "string": ("b", 1), "2byte": ("h", 2), "4byte": ("w", 4), "float": ("w", 4),
                    "double": ("d", 8)}
SCALAR_SIZES = {"b": 1, "h": 2, "w": 4, "d": 8, "p": 4}
INITIALIZED = (".data", ".rodata", ".sdata", ".sdata2", ".ctors", ".dtors")
MAX_OPS = 4096


class Unsupported(Exception):
    """A type the layout walker cannot map (bit-fields, host `long`)."""


def load_annotations(decomp: Path) -> dict[str, str]:
    found = {}
    for line in (decomp / "config/GEAE8P/symbols.txt").read_text(encoding="utf-8").splitlines():
        if match := DATA_ANNOTATION_RE.match(line):
            found[match["name"]] = match["kind"]
    return found


# ---------------------------------------------------------------------------
# Layout walking (libclang)

def _scalar(kind_name: str) -> tuple[str, int, int] | None:
    """(op kind, retail size, retail alignment) for a canonical scalar type kind."""
    if kind_name in ("CHAR_S", "SCHAR", "UCHAR", "CHAR_U", "BOOL"):
        return "b", 1, 1
    if kind_name in ("SHORT", "USHORT"):
        return "h", 2, 2
    if kind_name in ("INT", "UINT", "FLOAT", "ENUM", "CHAR32", "WCHAR"):
        return "w", 4, 4
    if kind_name in ("LONGLONG", "ULONGLONG", "DOUBLE", "LONGDOUBLE"):
        return "d", 8, 8
    return None


def _is_cursor(found, cursor) -> bool:
    return found is not None and found == cursor


def _declared_record(t):
    """The record declaration a field's type names (through arrays), or None."""
    t = t.get_canonical()
    while t.kind.name in ("CONSTANTARRAY", "INCOMPLETEARRAY"):
        t = t.element_type.get_canonical()
    return t.get_declaration() if t.kind.name == "RECORD" else None


class Walker:
    """Flattens a C type into ops, computing the retail (PowerPC EABI) layout alongside
    the host layout libclang reports."""

    def __init__(self, ci):
        self.ci = ci
        self.K = ci.TypeKind

    def retail_size_align(self, t) -> tuple[int, int]:
        t = t.get_canonical()
        k = t.kind
        if k in (self.K.POINTER, self.K.BLOCKPOINTER):
            return 4, 4
        if k == self.K.CONSTANTARRAY:
            size, align = self.retail_size_align(t.element_type)
            return size * t.element_count, align
        if k == self.K.RECORD:
            return self.record_layout(t)[1:]
        if k == self.K.ENUM:
            return 4, 4
        scalar = _scalar(k.name)
        if scalar is None:
            raise Unsupported(f"type kind {k.spelling} ({t.spelling})")
        return scalar[1], scalar[2]

    def record_layout(self, t):
        """([(field cursor, retail offset, host offset)], retail size, retail align)."""
        decl = t.get_declaration()
        is_union = decl.kind == self.ci.CursorKind.UNION_DECL
        fields = []
        offset = 0
        size = 0
        align = 1
        children = list(decl.get_children())
        for position, field in enumerate(children):
            if field.kind in (self.ci.CursorKind.UNION_DECL, self.ci.CursorKind.STRUCT_DECL):
                # An anonymous struct or union member (no declarator: its members are the
                # record's own) takes its place in the layout; libclang gives it no field.
                if not field.is_definition() or any(
                        other.kind == self.ci.CursorKind.FIELD_DECL
                        and _is_cursor(_declared_record(other.type), field) for other in children[position + 1:]):
                    continue
                inner, inner_size, inner_align = self.record_layout(field.type.get_canonical())
                if not inner:
                    continue
                first = inner[0]
                while first[0].kind != self.ci.CursorKind.FIELD_DECL:
                    first = self.record_layout(first[0].type.get_canonical())[0][0]
                host = t.get_offset(first[0].spelling)
                if host < 0:
                    raise Unsupported(f"anonymous member of {t.spelling}")
                host = host // 8 - inner[0][2] if inner[0][0].kind == self.ci.CursorKind.FIELD_DECL else host // 8
                align = max(align, inner_align)
                if is_union:
                    fields.append((field, 0, host))
                    size = max(size, inner_size)
                else:
                    offset = (offset + inner_align - 1) // inner_align * inner_align
                    fields.append((field, offset, host))
                    offset += inner_size
                    size = offset
                continue
            if field.kind != self.ci.CursorKind.FIELD_DECL:
                continue
            if field.is_bitfield():
                raise Unsupported(f"bit-field {field.spelling} in {t.spelling}")
            field_size, field_align = self.retail_size_align(field.type)
            align = max(align, field_align)
            if is_union:
                fields.append((field, 0, field.get_field_offsetof() // 8))
                size = max(size, field_size)
            else:
                offset = (offset + field_align - 1) // field_align * field_align
                fields.append((field, offset, field.get_field_offsetof() // 8))
                offset += field_size
                size = offset
        size = (size + align - 1) // align * align
        return fields, size, align

    def ops(self, t, retail: int, host: int, out: list) -> None:
        t = t.get_canonical()
        k = t.kind
        if k in (self.K.POINTER, self.K.BLOCKPOINTER):
            out.append([retail, host, "p", 1, 4, t.get_size()])
            return
        if k == self.K.CONSTANTARRAY:
            self.array(t.element_type, t.element_count, retail, host, out)
            return
        if k == self.K.RECORD:
            fields, _, _ = self.record_layout(t)
            decl = t.get_declaration()
            if decl.kind == self.ci.CursorKind.UNION_DECL:
                # Members overlap; the largest one (the first of equals) decides how
                # the bytes are read, so the whole union is covered.
                if fields:
                    field, field_retail, field_host = max(
                        fields, key=lambda f: (self.retail_size_align(f[0].type)[0], -fields.index(f)))
                    self.ops(field.type, retail + field_retail, host + field_host, out)
                return
            for field, field_retail, field_host in fields:
                self.ops(field.type, retail + field_retail, host + field_host, out)
            return
        if k == self.K.LONG or k == self.K.ULONG:
            raise Unsupported("host `long` (the long transform should have removed it)")
        scalar = _scalar(k.name)
        if scalar is None:
            raise Unsupported(f"type kind {k.spelling} ({t.spelling})")
        out.append([retail, host, scalar[0], 1, scalar[1], scalar[1]])

    def array(self, element, count: int, retail: int, host: int, out: list) -> None:
        if count <= 0:
            return
        retail_stride, _ = self.retail_size_align(element)
        host_stride = element.get_canonical().get_size()
        inner: list = []
        self.ops(element, 0, 0, inner)
        inner = merge(inner)
        if len(inner) == 1 and inner[0][3] == 1:
            op = inner[0]
            out.append([retail + op[0], host + op[1], op[2], count, retail_stride, host_stride])
            return
        if all(op[3] == 1 for op in inner):
            for op in inner:
                out.append([retail + op[0], host + op[1], op[2], count, retail_stride, host_stride])
            return
        if count * len(inner) > MAX_OPS:
            raise Unsupported("array too complex to flatten")
        for index in range(count):
            for op in inner:
                out.append([retail + index * retail_stride + op[0], host + index * host_stride + op[1], *op[2:]])


def _fuse(last: list, op: list) -> bool:
    """Extends `last` by `op` when `op` continues it as more elements of one strided run."""
    if last[2] != op[2]:
        return False
    if last[3] == 1:
        strides = (op[0] - last[0], op[1] - last[1])
        if strides[0] < SCALAR_SIZES[op[2]] or strides[1] <= 0:
            return False
        if op[3] > 1 and strides != (op[4], op[5]):
            return False
        last[4], last[5] = strides
    else:
        if op[0] != last[0] + last[3] * last[4] or op[1] != last[1] + last[3] * last[5]:
            return False
        if op[3] > 1 and (op[4], op[5]) != (last[4], last[5]):
            return False
    last[3] += op[3]
    return True


def merge(ops: list) -> list:
    """Joins runs of one kind that continue each other in both layouts.

    Kinds never overlap, so each kind is merged on its own: the fields of an array of
    structs flatten to one strided run per field."""
    merged: list = []
    for kind in sorted({op[2] for op in ops}):
        runs: list = []
        for op in sorted((op for op in ops if op[2] == kind), key=lambda op: op[0]):
            if not (runs and _fuse(runs[-1], op)):
                runs.append(list(op))
        merged += runs
    for op in merged:
        if op[3] == 1:  # a single element's strides mean nothing; keep the output canonical
            op[4], op[5] = (4, 8) if op[2] == "p" else (SCALAR_SIZES[op[2]],) * 2
    return sorted(merged, key=lambda op: (op[0], op[2]))


def clip(ops: list, size: int) -> list:
    """Drops what lies past the retail extent of the symbol."""
    clipped = []
    for op in ops:
        retail, host, kind, count, retail_stride, host_stride = op
        width = SCALAR_SIZES[kind]
        fits = 0
        while fits < count and retail + fits * retail_stride + width <= size:
            fits += 1
        if fits:
            clipped.append([retail, host, kind, fits, retail_stride, host_stride])
    return clipped


def covered(ops: list) -> set[int]:
    bytes_ = set()
    for retail, _, kind, count, stride, _ in ops:
        for index in range(count):
            start = retail + index * stride
            bytes_.update(range(start, start + SCALAR_SIZES[kind]))
    return bytes_


# ---------------------------------------------------------------------------
# Collecting declarations

def _compile_args(entry: dict) -> list[str]:
    arguments = entry.get("arguments") or shlex.split(entry["command"])
    out = []
    skip = False
    for argument in arguments[1:]:
        if skip:
            skip = False
            continue
        if argument in ("-o", "-c"):
            skip = argument == "-o"
            continue
        if argument == entry["file"] or argument.startswith("-W"):
            continue
        out.append(argument)
    return out + ["-w"]


_DATA: set[str] = set()


def _init_worker(data: set[str]) -> None:
    global _DATA
    _DATA = data


def _is_record(ci, t) -> bool:
    """True for a structure or union, or an array of them."""
    t = t.get_canonical()
    while t.kind in (ci.TypeKind.CONSTANTARRAY, ci.TypeKind.INCOMPLETEARRAY):
        t = t.element_type.get_canonical()
    return t.kind == ci.TypeKind.RECORD


def _declarations(entry: dict) -> dict:
    """Per data symbol in one unit: [type spelling, ops or error, host size, host align, retail size, pointers]."""
    import clang.cindex as ci

    walker = Walker(ci)
    index = ci.Index.create()
    tu = index.parse(entry["file"], args=_compile_args(entry))
    found = {}
    for cursor in tu.cursor.get_children():
        # A global the port has named (config/names.json) is its symbols.txt lbl_<address>.
        name = names.label(cursor.spelling)
        if cursor.kind != ci.CursorKind.VAR_DECL or name not in _DATA:
            continue
        t = cursor.type.get_canonical()
        # Anonymous types are spelled with their file; keep the build directory and the
        # checkout's own path out, so the output is the same on every machine.
        spelling = cursor.type.spelling.replace(f"at {REPO_ROOT}/", "at ")
        key = (name, t.spelling)
        if key in found:
            continue
        try:
            ops: list = []
            record = _is_record(ci, t)
            if t.kind == ci.TypeKind.INCOMPLETEARRAY:
                element = t.element_type
                retail_size, _ = walker.retail_size_align(element)
                host_size = element.get_canonical().get_size()
                host_align = element.get_canonical().get_align()
                found[key] = {"type": spelling, "element": True, "retail_size": retail_size, "host_size": host_size,
                              "host_align": host_align, "record": record, "error": None}
                walker.ops(element, 0, 0, ops)
                found[key]["ops"] = merge(ops)
                continue
            retail_size, _ = walker.retail_size_align(t)
            walker.ops(t, 0, 0, ops)
            found[key] = {"type": spelling, "element": False, "retail_size": retail_size,
                          "host_size": t.get_size(), "host_align": t.get_align(), "ops": merge(ops),
                          "record": record, "error": None}
        except Unsupported as error:
            found[key] = {"type": spelling, "error": str(error)}
    return {f"{name}\0{canonical}": value for (name, canonical), value in found.items()}


def collect(build: Path, data: set[str], jobs: int) -> dict[str, list[dict]]:
    commands = json.loads((build / "compile_commands.json").read_text(encoding="utf-8"))
    # A source the build generates (language_letters_bin.c) declares no retail data, and isn't there
    # until something is built: these checks run on a build that is only configured.
    commands = [entry for entry in commands if build.resolve() not in Path(entry["file"]).resolve().parents]
    # Nor does a unit test, whose build of a feature sees aurora's own headers.
    commands = [entry for entry in commands
                if "_tests.dir/" not in (entry.get("command") or " ".join(entry.get("arguments", ())))]
    # The generator orders compile_commands.json differently on each host, and the first
    # unit to declare a type names it, so walk the units in a fixed order.
    commands.sort(key=lambda entry: os.path.relpath(entry["file"], REPO_ROOT))
    with Pool(jobs, initializer=_init_worker, initargs=(data,)) as pool:
        results = pool.map(_declarations, commands, chunksize=16)
    by_symbol: dict[str, dict[str, dict]] = {}
    for result in results:
        for key, value in result.items():
            name, canonical = key.split("\0")
            by_symbol.setdefault(name, {}).setdefault(canonical, value)
    return {name: list(decls.values()) for name, decls in sorted(by_symbol.items())}


# ---------------------------------------------------------------------------
# Choosing a layout per symbol

def load_curated(path: Path = CURATED) -> dict[str, dict]:
    """config/data_layouts.json's layouts, keyed by symbols.txt name: `names.py apply`
    writes a named global's key as its name, which is its lbl_<address> here."""
    if not path.exists():
        return {}
    return {names.label(name): entry
            for name, entry in json.loads(path.read_text(encoding="utf-8")).get("symbols", {}).items()}


def identity(ops: list) -> bool:
    """True when a layout is retail's: no pointers and every offset unchanged."""
    return all(op[2] != "p" and op[0] == op[1] and op[4] == op[5] for op in ops)


def resolve(decl: dict, size: int) -> tuple[list, int, int, bool]:
    """(ops over the whole declaration, retail extent, host extent, identity) for `size` retail bytes."""
    if not decl["element"]:
        ops = decl["ops"]
        return ops, decl["retail_size"], decl["host_size"], (decl["host_size"] == decl["retail_size"]
                                                              and identity(ops))
    # An array of unknown bound covers as many whole elements as the symbol holds.
    count = size // decl["retail_size"] if decl["retail_size"] else 0
    ops = []
    for op in decl["ops"]:
        if op[3] == 1:
            ops.append([op[0], op[1], op[2], count, decl["retail_size"], decl["host_size"]])
        else:
            for index in range(count):
                ops.append([op[0] + index * decl["retail_size"], op[1] + index * decl["host_size"], *op[2:]])
    ops = merge([op for op in ops if op[3]])
    return (ops, count * decl["retail_size"], count * decl["host_size"],
            decl["host_size"] == decl["retail_size"] and identity(decl["ops"]))


def specificity(ops: list) -> tuple[int, int]:
    """Prefer layouts with pointers, then layouts that swap anything, then wider coverage."""
    pointers = any(op[2] == "p" for op in ops)
    swaps = any(op[2] != "b" for op in ops)
    return (2 if pointers else 1 if swaps else 0), len(covered(ops))


def fill_tail(ops: list, size: int, annotation: str | None, extent: int | None = None, shift: int = 0) -> list:
    """Covers the bytes the declared type leaves out, by annotation or as bytes. With an
    `extent` (a layout that is not retail's), only bytes past it are covered, moved by
    `shift` on the host; bytes inside it are the type's padding."""
    done = covered(ops)
    kind, width = ANNOTATION_KINDS.get(annotation, ("b", 1))
    tail = []
    offset = extent or 0
    extent = extent or 0
    while offset < size:
        if offset in done:
            offset += 1
            continue
        host = offset + shift if offset >= extent else offset
        if width > 1 and offset % width == 0 and offset + width <= size \
                and all(o not in done for o in range(offset, offset + width)):
            tail.append([offset, host, kind, 1, width, width])
            offset += width
        else:
            tail.append([offset, host, "b", 1, 1, 1])
            offset += 1
    return merge(ops + tail) if tail else ops


def host_extent(ops: list) -> int:
    return max((op[1] + (op[3] - 1) * op[5] + (8 if op[2] == "p" else SCALAR_SIZES[op[2]]) for op in ops),
               default=0)


def layout_for(symbol, decls: list[dict], annotation: str | None, curated: dict | None) -> dict:
    """The layout of one declared symbol: `identity` (it lives in the retail image) and
    its ops, plus the host size and alignment when it is laid out on its own."""
    size = symbol.size
    notes = []
    candidates = []
    align = 4
    for decl in decls:
        if decl.get("error"):
            notes.append(f"{decl['type']}: {decl['error']}")
            continue
        ops, extent, host_size, same = resolve(decl, size)
        align = max(align, decl["host_align"])
        candidates.append((specificity(clip(ops, size)), decl["type"], ops, extent, host_size, same,
                           decl.get("record", False)))

    if curated is not None:
        ops = [list(op) for op in curated["ops"]]
        host_size = max(size, curated.get("host_size", 0), host_extent(ops))
        return {"identity": host_size == size and identity(ops), "ops": ops, "host_size": host_size,
                "align": min(max(curated.get("align", align), 4), 16), "source": "curated", "notes": notes}
    if not candidates:
        ops = fill_tail([], size, annotation)
        return {"identity": True, "ops": ops, "unclipped": ops, "host_size": size, "align": align,
                "source": f"annotation {annotation}" if annotation else "bytes", "notes": notes}

    candidates.sort(key=lambda c: c[0], reverse=True)
    rank, best_type, unclipped, extent, decl_host_size, _, _ = candidates[0]
    source = f"type {best_type}"
    for other_rank, other_type, other_ops, _, _, _, _ in candidates[1:]:
        if other_rank[0] == rank[0] and rank[0] > 0 and clip(other_ops, size) != clip(unclipped, size):
            notes.append(f"conflicts with {other_type}")
    same = all(c[5] for c in candidates)
    if same:
        ops = clip(unclipped, size)
        if rank[0] == 0 and annotation not in (None, "byte", "string") and not any(c[6] for c in candidates):
            ops, unclipped = [], []
            source = f"annotation {annotation}"
        ops = fill_tail(ops, size, annotation)
        return {"identity": True, "ops": ops, "unclipped": unclipped, "host_size": size, "align": align,
                "source": source, "notes": notes}

    # Laid out on its own. Bytes past the declared type keep their place after it.
    ops = clip(unclipped, size)
    shift = decl_host_size - extent if extent < size else 0
    ops = fill_tail(ops, size, annotation, min(extent, size), shift)
    host_size = max(decl_host_size, size + shift, host_extent(ops))
    return {"identity": False, "ops": ops, "host_size": host_size, "align": align, "source": source,
            "notes": notes}


def section_ranges(symbols: dict) -> dict[str, tuple[int, int]]:
    ranges: dict[str, tuple[int, int]] = {}
    for symbol in symbols.values():
        if symbol.section == ".text" or symbol.section.startswith(".init"):
            continue
        low, high = ranges.get(symbol.section, (symbol.address, symbol.address + symbol.size))
        ranges[symbol.section] = (min(low, symbol.address), max(high, symbol.address + symbol.size))
    return ranges


def image_swaps(symbols: dict, layouts: dict, annotations: dict, start: int, end: int,
                initialized: list[tuple[int, int]]) -> list:
    """The swap program for the retail image: every scalar wider than a byte in
    initialized data, from the layout of the symbol that owns it. Bytes no symbol
    describes take the layout of a declaration that reaches past its own symbol
    (units that index from one label into the next)."""
    def in_initialized(address: int, width: int) -> bool:
        return any(low <= address and address + width <= high for low, high in initialized)

    ops: list = []
    owned: set[int] = set()
    overflow: list = []
    for name, symbol in sorted(symbols.items(), key=lambda item: item[1].address):
        if not (start <= symbol.address < end) or symbol.size == 0:
            continue
        layout = layouts.get(name)
        if layout is None and annotations.get(name) in (None, "byte", "string"):
            continue
        if symbol.address in owned:  # another name for a symbol already laid out
            continue
        owned.update(range(symbol.address, symbol.address + symbol.size))
        if layout is None:
            layout = {"identity": True, "ops": fill_tail([], symbol.size, annotations[name])}
        if not layout["identity"] or not in_initialized(symbol.address, 1):
            continue
        ops += [[symbol.address + op[0], *op[2:5]] for op in layout["ops"] if op[2] != "b"]
        overflow += [(symbol.address, symbol.size, op) for op in layout.get("unclipped", []) if op[2] != "b"]

    taken = set()
    for address, size, op in overflow:
        width = SCALAR_SIZES[op[2]]
        for index in range(op[3]):
            at = address + op[0] + index * op[4]
            if at + width <= address + size:
                continue
            span = range(at, at + width)
            if at + width > end or not in_initialized(at, width) or any(b in owned or b in taken for b in span):
                continue
            taken.update(span)
            ops.append([at, op[2], 1, width])

    program = merge([[at - start, at - start, kind, count, stride, stride] for at, kind, count, stride in ops])
    return [[op[0], op[2], op[3], op[4]] for op in program]


def generate(decomp: Path, build: Path, jobs: int) -> dict:
    symbols = load_symbols(decomp)
    data = {name: symbol for name, symbol in symbols.items() if symbol.kind != "function"
            and symbol.section != ".text" and not name.startswith("jumptable_")}
    annotations = load_annotations(decomp)
    curated = load_curated()
    declarations = collect(build, set(data), jobs)
    layouts = {name: layout_for(data[name], decls, annotations.get(name), curated.get(name))
               for name, decls in sorted(declarations.items())}
    for name in sorted(set(curated) - set(layouts)):
        layouts[name] = layout_for(data[name], [], annotations.get(name), curated[name])

    sections = section_ranges(data)
    start = min(low for low, _ in sections.values())
    end = max(high for _, high in sections.values())
    initialized = [sections[name] for name in INITIALIZED if name in sections]

    expanded = {}
    for name, layout in layouts.items():
        if layout["identity"]:
            continue
        symbol = data[name]
        entry = {"address": f"0x{symbol.address:08X}", "section": symbol.section, "size": symbol.size,
                 "host_size": layout["host_size"], "align": min(max(layout["align"], 4), 16),
                 "source": layout["source"], "ops": layout["ops"]}
        if layout["notes"]:
            entry["notes"] = layout["notes"]
        expanded[name] = entry
    notes = {name: layout["notes"] for name, layout in layouts.items() if layout["identity"] and layout["notes"]}
    hash_match = re.search(r"^hash:\s*([0-9a-f]{40})\s*$", (decomp / "config/GEAE8P/config.yml").read_text(
        encoding="utf-8"), re.MULTILINE)
    if hash_match is None:
        raise SystemExit("config/GEAE8P/config.yml has no DOL hash")
    return {
        "dol_sha1": hash_match[1],
        "image": {"start": f"0x{start:08X}", "end": f"0x{end:08X}",
                  "swaps": image_swaps(data, layouts, annotations, start, end, initialized)},
        "symbols": expanded,
        "notes": notes,
    }


def render(result: dict) -> str:
    def block(items: list[str]) -> list[str]:
        return [item + ("," if index + 1 < len(items) else "") for index, item in enumerate(items)]

    image = result["image"]
    lines = ['{',
             '  "_comment": "Generated by tools/port/datalayout.py from decomp source and config; do not edit. '
             'How the retail data loader lays the DOL\'s data out on the host (decision 0005). The image holds '
             'every data symbol whose layout is retail\'s; swaps are [image offset, kind, count, stride]. Symbols '
             'with pointers or other host layouts are defined on their own; their ops are [retail offset, host '
             'offset, kind, count, retail stride, host stride]. Kinds: b (bytes), h/w/d (swap 2/4/8), p (retail '
             'pointer). Curate layouts in config/data_layouts.json.",',
             f'  "dol_sha1": "{result["dol_sha1"]}",',
             f'  "image": {{"start": "{image["start"]}", "end": "{image["end"]}", "swaps": [']
    lines += ["    " + item for item in block([json.dumps(op) for op in image["swaps"]])]
    lines += ['  ]},', '  "symbols": {']
    lines += ["    " + item for item in block([f"{json.dumps(name)}: {json.dumps(entry, separators=(', ', ': '))}"
                                                for name, entry in result["symbols"].items()])]
    lines += ['  },', '  "notes": {']
    lines += ["    " + item for item in block([f"{json.dumps(name)}: {json.dumps(notes)}"
                                                for name, notes in result["notes"].items()])]
    lines += ["  }", "}", ""]
    return "\n".join(lines)


def summary(result: dict) -> str:
    symbols = result["symbols"]
    pointers = sum(1 for entry in symbols.values() if any(op[2] == "p" for op in entry["ops"]))
    notes = len(result["notes"]) + sum(1 for entry in symbols.values() if "notes" in entry)
    return (f"{len(result['image']['swaps'])} image swaps; {len(symbols)} symbols laid out on their own "
            f"({pointers} with pointers); {notes} with notes")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("command", choices=("generate", "check"))
    parser.add_argument("--decomp", type=Path, default=DEFAULT_DECOMP)
    parser.add_argument("--build", type=Path, default=DEFAULT_BUILD,
                        help="a configured build directory (its compile_commands.json)")
    parser.add_argument("--jobs", type=int, default=None)
    args = parser.parse_args()

    import os
    result = generate(addressed(args.decomp), args.build.resolve(), args.jobs or os.cpu_count() or 4)
    text = render(result)
    if args.command == "generate":
        OUTPUT.write_text(text, encoding="utf-8")
        print(f"datalayout: {summary(result)}")
        return 0
    if not OUTPUT.exists() or OUTPUT.read_text(encoding="utf-8") != text:
        print("config/retail_data.json is out of date; run `python3 tools/port/datalayout.py generate`",
              file=sys.stderr)
        return 1
    print(f"datalayout: up to date; {summary(result)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
