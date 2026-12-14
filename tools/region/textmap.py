#!/usr/bin/env python3
"""The Japanese executable's text over the US one (decision 0048): a text map.

Japanese plays over the US disc (docs/language.md). The field scripts take their text from
the Japanese disc as they load (field_hook.c); the menus, battle messages and item names live
in the executable, where the Japanese DOL (GEAJ8P) keeps the same objects as the US one with
Japanese text in them. This tool pairs them, with dolmap.py's alignment, and writes a map
(config/regions/GEAJ8P-text.json, addresses only, no bytes) that the loader
(src/formats/region_text.c) applies to the US DOL's data before it loads it:

    textmap.py generate --us <US main.dol> --other <JP main.dol> [--out ...] [--report ...]
    textmap.py check --us <US main.dol> --other <JP main.dol> [--out ...]

The map holds:

- `runs` [US address, JP address, length, clear]: Japanese bytes copied over a US object in
  place, the `clear` bytes after them zeroed (the rest of a longer US string). A text object
  goes in place when its Japanese text fits the US object's room (its size and padding to the
  next symbol). The record tables' name fields and their kana sort keys go in place too.
- `extension` [address, JP address, length]: Japanese text too long for its US object, laid
  out from `extension_base` (outside every US section and MEM1's guest addresses) in a block
  the loader allocates and resolves guest addresses into.
- `pointers` [US address, value]: the US data's pointer words that now point into the
  extension block, or into a string in place at its Japanese offset.
- `code` [US address, extension address]: text the code addresses directly and which moved;
  the port's code reads it through skies_language_string, at each read site.
- `excluded` [US address, symbol, reason]: text left English, and why.

The loader computes the SHA-1 of the patched data sections followed by the extension block
and refuses the map (English plays) unless it is `result_sha1`.

A text object is one in .rodata, .data or .sdata whose bytes are all NUL-separated ASCII or
Shift-JIS strings, that no swap or host layout in config/retail_data.json reads as anything
but bytes, and whose Japanese counterpart differs. Its Japanese text is as many strings as
the US object holds; their printf conversions must be the US ones, or the US code would read
its arguments wrongly.
"""
from __future__ import annotations

import argparse
import bisect
import collections
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dolmap  # noqa: E402

REPO_ROOT = dolmap.REPO_ROOT
TEXT_SECTIONS = (".rodata", ".data", ".sdata")
EXTENSION_BASE = 0x80360000  # past the US image (ends 0x8034D4C4); MEM1's guest addresses start 0x90000000
# A printf conversion as the game's format strings use them. No space flag: "50% chance" in a
# description is not one.
FORMAT_RE = re.compile(rb"%[-+#0]*[0-9]*(?:\.[0-9]+)?[hl]*[diouxXfscp%]")

# The record tables (config/names.json data names): stride, name field size (None: the
# name runs to its NUL), and the kana sort keys, which are the only other bytes the
# Japanese tables change (decision 0048, the research thread's comparison).
RECORD_TABLES = [
    ("enemy_moves", 0x24, 0x14, ()),
    ("weapon_records", 0x20, 0x11, (0x14,)),
    ("armor_records", 0x28, 0x11, (0x14,)),
    ("accessory_records", 0x28, 0x11, (0x14,)),
    ("item_records", 0x24, 0x11, (0x17,)),
    ("key_item_records", 0x16, 0x11, (0x13,)),
    ("magic_records", 0x30, 0x11, ()),
    ("vyse_titles", 0x22, None, ()),
    ("ship_cannon_records", 0x24, None, (0x22,)),
    ("ship_accessory_records", 0x28, None, (0x26,)),
    ("ship_item_records", 0x24, None, (0x1A,)),
    ("crew_records", 0x24, 0x11, ()),  # +0x1D and +0x1F also differ in 4 records: game data, kept US
    ("character_records", 0x98, 0xB, ()),
    ("ship_templates", 0x78, None, ()),
    ("ship_presets", 0x64, None, ()),
]


def is_text(b: bytes) -> bool:
    """NUL-separated ASCII (printable, tab, newline) or Shift-JIS strings, trailing NULs allowed."""
    b = b.rstrip(b"\0")
    if not b:
        return False
    i = printable = 0
    while i < len(b):
        c = b[i]
        if c == 0:
            i += 1
        elif 0x20 <= c < 0x7F or c in (9, 10, 13):
            printable += 1
            i += 1
        elif (0x81 <= c <= 0x9F or 0xE0 <= c <= 0xFC) and i + 1 < len(b) and 0x40 <= b[i + 1] <= 0xFC \
                and b[i + 1] != 0x7F:
            printable += 2
            i += 2
        elif 0xA1 <= c <= 0xDF:
            printable += 1
            i += 1
        else:
            return False
    return printable >= 2


def starts_of(b: bytes, count: int | None = None) -> list[tuple[int, int]]:
    """(start, end) of each NUL-terminated string, the end at its NUL; the first `count`."""
    out = []
    i = 0
    while i < len(b) and (count is None or len(out) < count):
        if b[i] == 0:
            i += 1
            continue
        end = b.find(b"\0", i)
        if end < 0:
            break
        out.append((i, end))
        i = end + 1
    return out


class Layouts:
    """Which US bytes the loader reads as anything but bytes (config/retail_data.json)."""

    def __init__(self, path: Path):
        d = json.loads(path.read_text(encoding="utf-8"))
        start = int(d["image"]["start"], 16)
        self.ranges = []
        for offset, kind, count, stride in d["image"]["swaps"]:
            width = {"h": 2, "w": 4, "d": 8}.get(kind, 1)
            self.ranges.append((start + offset, start + offset + (count - 1) * stride + width))
        self.own = set()  # symbols laid out on their own: the host holds only their size
        for sym in d["symbols"].values():
            a = int(sym["address"], 16)
            self.own.add(a)
            for retail, _host, kind, count, rstride, _hstride in sym["ops"]:
                if kind != "b":
                    width = {"h": 2, "w": 4, "p": 4, "d": 8}.get(kind, 4)
                    self.ranges.append((a + retail, a + retail + (count - 1) * rstride + width))
        self.ranges.sort()
        self.starts = [r[0] for r in self.ranges]
        self.reach = []  # the furthest end of the ranges up to each one
        furthest = 0
        for _, high in self.ranges:
            furthest = max(furthest, high)
            self.reach.append(furthest)

    def touches(self, address: int, size: int) -> bool:
        """Whether a range starting before the object's end reaches into it (a strided swap
        counts as its whole span: text never sits between a table's elements)."""
        i = bisect.bisect_right(self.starts, address + size - 1)
        return i > 0 and self.reach[i - 1] > address


def generate(us: dolmap.Dol, jp: dolmap.Dol, symbols, log):
    aligner = dolmap.Aligner(us, jp, symbols, log)
    aligner.run()
    aligner.find_record_tables(None)
    m = dolmap.build_map(aligner, us, jp, None, "GEAJ8P")
    dolmap.refine(m, aligner, us, jp, None)
    data = sorted(aligner.data, key=lambda s: s.address)
    us_starts = [s.address for s in data]
    jp_sorted = sorted([s.other for s in data if s.other])
    layouts = Layouts(REPO_ROOT / "config/retail_data.json")
    names = json.loads((REPO_ROOT / "config/names.json").read_text(encoding="utf-8"))
    data_names = {int(k, 16): v["name"] for k, v in names["data"].items()}

    def sname(s):
        return data_names.get(s.address, s.name)

    def section_end(dol, address):
        for sec in dol.sections:
            if sec.size and sec.address <= address < sec.address + sec.size:
                return sec.address + sec.size
        return address

    def us_room(s):
        i = bisect.bisect_right(us_starts, s.address)
        nxt = us_starts[i] if i < len(us_starts) else s.address + s.size
        return max(min(nxt, section_end(us, s.address)) - s.address, s.size)

    def jp_room(s):
        i = bisect.bisect_right(jp_sorted, s.other)
        nxt = jp_sorted[i] if i < len(jp_sorted) else s.other + s.size
        return min(nxt, section_end(jp, s.other)) - s.other

    # References into US data: pointer words in initialized data, and code addresses.
    pointer_words = collections.defaultdict(list)
    for sec in us.initialized():
        d = us.data[sec.offset:sec.offset + sec.size]
        for k in range(0, len(d) - 3, 4):
            w = struct.unpack_from(">I", d, k)[0]
            if 0x802AC000 <= w < EXTENSION_BASE:
                pointer_words[w].append(sec.address + k)
    bases = dolmap.sda_bases(us, aligner.init_registers_us)
    code_refs = collections.defaultdict(list)
    for f in aligner.functions:
        b = us.bytes_at(f.address, f.size)
        if not b:
            continue
        _, refs = dolmap.masked_body(dolmap.words_of(b))
        for k, r in enumerate(refs):
            if r is None:
                continue
            if r[0] == "abs":
                code_refs[r[1]].append(f.address + 4 * k)
            elif r[0] == "sda" and r[1] in bases:
                code_refs[(bases[r[1]] + r[2]) & 0xFFFFFFFF].append(f.address + 4 * k)
    pkeys, ckeys = sorted(pointer_words), sorted(code_refs)

    def refs_into(address, size, table, keys):
        i = bisect.bisect_left(keys, address)
        out = []
        while i < len(keys) and keys[i] < address + size:
            out += [(keys[i] - address, where) for where in table[keys[i]]]
            i += 1
        return out

    runs, extension, pointers, code, excluded = [], [], [], [], []
    record_addresses = set()
    by_name = {sname(s): s for s in data}

    # The record tables.
    for table, stride, field, sort_keys in RECORD_TABLES:
        s = by_name.get(table)
        if s is None or not s.other:
            excluded.append([0, table, "record table not placed"])
            continue
        record_addresses.add(s.address)
        u, j = us.bytes_at(s.address, s.size), jp.bytes_at(s.other, s.size)
        unexpected = 0
        for r in range(s.size // stride):
            a, b = u[r * stride:(r + 1) * stride], j[r * stride:(r + 1) * stride]
            lu = a.find(b"\0") if b"\0" in a else stride
            lj = b.find(b"\0") if b"\0" in b else stride
            name = field if field else min(max(lu, lj) + 1, stride)
            if a[:name] != b[:name]:
                runs.append([s.address + r * stride, s.other + r * stride, name, 0])
            for k in sort_keys:
                if a[k] != b[k]:
                    runs.append([s.address + r * stride + k, s.other + r * stride + k, 1, 0])
            unexpected += sum(1 for k in range(name, stride) if k not in sort_keys and a[k] != b[k])
        if unexpected:
            log(f"{table}: {unexpected} bytes outside the names and sort keys differ; they stay US")

    # The text objects.
    cursor = EXTENSION_BASE
    counts = collections.Counter()
    for s in data:
        if s.section not in TEXT_SECTIONS or s.address in record_addresses or s.size == 0:
            continue
        u = us.bytes_at(s.address, s.size)
        if u is None or not is_text(u) or layouts.touches(s.address, s.size):
            continue
        name = sname(s)
        if not s.other:
            excluded.append([s.address, name, "not in the Japanese executable"])
            counts["unplaced"] += 1
            continue
        j = jp.bytes_at(s.other, max(jp_room(s), 1)) or b""
        # The US strings that start in the object; the last may end in its padding.
        us_strings = [st for st in starts_of(us.bytes_at(s.address, us_room(s)) or u) if st[0] < s.size]
        if not us_strings:
            continue
        jp_strings = starts_of(j, len(us_strings))
        if len(jp_strings) < len(us_strings):
            excluded.append([s.address, name, "the Japanese object holds fewer strings"])
            counts["fewer"] += 1
            continue
        need = jp_strings[-1][1] + 1
        if j[:need] == u[:need] and need <= s.size:
            continue  # the same text
        if not is_text(j[:need]):
            excluded.append([s.address, name, "the Japanese counterpart is not text"])
            counts["not-text"] += 1
            continue
        if any(FORMAT_RE.findall(u[a:b]) != FORMAT_RE.findall(j[c:e])
               for (a, b), (c, e) in zip(us_strings, jp_strings)):
            excluded.append([s.address, name, "printf conversions differ"])
            counts["format"] += 1
            continue
        us_offsets = {a: i for i, (a, _) in enumerate(us_strings)}
        prefs = refs_into(s.address, us_room(s), pointer_words, pkeys)
        crefs = refs_into(s.address, us_room(s), code_refs, ckeys)
        if any(off not in us_offsets for off, _ in prefs + crefs):
            excluded.append([s.address, name, "referenced inside a string"])
            counts["inside"] += 1
            continue
        room = us_room(s)
        if layouts.own.__contains__(s.address):
            room = s.size  # the host copies only the symbol's own bytes
        if need <= room and all(jp_strings[us_offsets[off]][0] == off for off, _ in crefs):
            runs.append([s.address, s.other, need, max(0, s.size - need)])
            for off, where in prefs:
                moved = jp_strings[us_offsets[off]][0]
                if moved != off:
                    pointers.append([where, s.address + moved])
            counts["in-place"] += 1
            continue
        if any(off != 0 for off, _ in crefs):
            excluded.append([s.address, name, "too long, and the code addresses a string inside it"])
            counts["code-inside"] += 1
            continue
        extension.append([cursor, s.other, need])
        for off, where in prefs:
            pointers.append([where, cursor + jp_strings[us_offsets[off]][0]])
        if crefs:
            code.append([s.address, cursor])
            counts["code"] += 1
        counts["extension"] += 1
        cursor += (need + 3) & ~3
    log("text objects: " + ", ".join(f"{k} {v}" for k, v in sorted(counts.items())) +
        f"; {len(pointers)} pointer words; extension 0x{cursor - EXTENSION_BASE:X} bytes")
    pointers.sort()
    return {
        "kind": "text",
        "id": "GEAJ8P",
        "dol_sha1": jp.sha1,
        "us_dol_sha1": us.sha1,
        "extension_base": EXTENSION_BASE,
        "extension_size": cursor - EXTENSION_BASE,
        "runs": sorted(runs),
        "extension": extension,
        "pointers": pointers,
        "code": sorted(code),
        "excluded": sorted(excluded, key=lambda e: (e[0], e[1])),
    }


def apply(the_map: dict, us: dolmap.Dol, jp: dolmap.Dol) -> tuple[bytearray, bytearray]:
    """The patched US DOL and the extension block, as the loader builds them."""
    out = bytearray(us.data)
    block = bytearray(the_map["extension_size"])

    def offset_of(address, size):
        for sec in us.sections:
            if sec.size and sec.address <= address and address + size <= sec.address + sec.size:
                return sec.offset + address - sec.address
        raise ValueError(f"0x{address:08X} is outside the US executable")

    for a, o, length, clear in the_map["runs"]:
        at = offset_of(a, length + clear)
        out[at:at + length] = jp.bytes_at(o, length)
        out[at + length:at + length + clear] = bytes(clear)
    for a, o, length in the_map["extension"]:
        at = a - the_map["extension_base"]
        block[at:at + length] = jp.bytes_at(o, length)
    for a, value in the_map["pointers"]:
        at = offset_of(a, 4)
        out[at:at + 4] = struct.pack(">I", value)
    return out, block


def result_sha1(us: dolmap.Dol, patched: bytearray, block: bytearray) -> str:
    sha = hashlib.sha1()
    for sec in us.initialized():
        sha.update(patched[sec.offset:sec.offset + sec.size])
    sha.update(block)
    return sha.hexdigest()


def cmd_generate(args) -> int:
    us = dolmap.Dol(Path(args.us).read_bytes())
    jp = dolmap.Dol(Path(args.other).read_bytes())
    log = (lambda msg: print(msg, file=sys.stderr))
    the_map = generate(us, jp, dolmap.load_symbols(Path(args.decomp)), log)
    patched, block = apply(the_map, us, jp)
    the_map["result_sha1"] = result_sha1(us, patched, block)
    the_map = {"_comment": "Generated by tools/region/textmap.py from the GEAJ8P and GEAE8P DOLs: addresses "
                           "only. Decision 0048.", **the_map}
    Path(args.out).write_text(dolmap.dump_map(the_map), encoding="utf-8")
    report = Path(args.report)
    report.parent.mkdir(parents=True, exist_ok=True)
    lines = [f"# {the_map['id']} text map", "",
             f"{len(the_map['runs'])} runs in place, {len(the_map['extension'])} strings in the extension block "
             f"(0x{the_map['extension_size']:X} bytes), {len(the_map['pointers'])} pointer words, "
             f"{len(the_map['code'])} strings the code reads through skies_language_string.", "",
             "## Left English", ""]
    reasons = collections.Counter(e[2] for e in the_map["excluded"])
    lines += [f"- {n} {r}" for r, n in reasons.most_common()] + [""]
    lines += [f"- 0x{a:08X} {name}: {why}" for a, name, why in the_map["excluded"]]
    report.write_text("\n".join(lines) + "\n", encoding="utf-8")
    log(f"wrote {args.out}; report {args.report}")
    return 0


def cmd_check(args) -> int:
    us = dolmap.Dol(Path(args.us).read_bytes())
    jp = dolmap.Dol(Path(args.other).read_bytes())
    the_map = dolmap.parse_map(Path(args.out).read_text(encoding="utf-8"))
    if jp.sha1 != the_map["dol_sha1"] or us.sha1 != the_map["us_dol_sha1"]:
        print("the DOLs are not the ones the map was made from", file=sys.stderr)
        return 1
    patched, block = apply(the_map, us, jp)
    got = result_sha1(us, patched, block)
    print(f"result SHA-1 {got} (map says {the_map['result_sha1']})")
    return 0 if got == the_map["result_sha1"] else 1


def emit_c(maps: list[dict]) -> str:
    """The text maps as C tables for src/formats/region_text.c (region_dol.h)."""
    out = []
    entries = []
    for n, m in enumerate(maps):
        p = f"text{n}"
        out.append(f"static const uint32_t {p}_runs[][4] = {{")
        out += [f"    {{0x{a:08X}u, 0x{b:08X}u, 0x{c:X}u, 0x{d:X}u}}," for a, b, c, d in m["runs"]] or ["    {0},"]
        out.append("};")
        out.append(f"static const uint32_t {p}_extension[][3] = {{")
        out += [f"    {{0x{a:08X}u, 0x{b:08X}u, 0x{c:X}u}}," for a, b, c in m["extension"]] or ["    {0},"]
        out.append("};")
        out.append(f"static const uint32_t {p}_pointers[][2] = {{")
        out += [f"    {{0x{a:08X}u, 0x{b:08X}u}}," for a, b in m["pointers"]] or ["    {0},"]
        out.append("};")
        out.append(f"static const uint32_t {p}_code[][2] = {{")
        out += [f"    {{0x{a:08X}u, 0x{b:08X}u}}," for a, b in m["code"]] or ["    {0},"]
        out.append("};")
        out.append("")
        entries.append(
            f"    {{{json.dumps(m['id'])}, {json.dumps(m['dol_sha1'])}, {json.dumps(m['us_dol_sha1'])}, "
            f"{json.dumps(m['result_sha1'])},\n"
            f"     0x{m['extension_base']:08X}u, 0x{m['extension_size']:X}u, {p}_runs, {len(m['runs'])}u, "
            f"{p}_extension, {len(m['extension'])}u,\n"
            f"     {p}_pointers, {len(m['pointers'])}u, {p}_code, {len(m['code'])}u}},")
    out.append("const SkiesTextMap skies_text_maps[] = {")
    out += entries or ["    {0},"]
    out.append("};")
    out.append(f"const uint32_t skies_text_map_count = {len(maps)}u;")
    return "\n".join(out) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("generate", "check"):
        p = sub.add_parser(name)
        p.add_argument("--us", required=True, help="the US disc's main.dol (GEAE8P)")
        p.add_argument("--other", required=True, help="the Japanese disc's main.dol (GEAJ8P)")
        p.add_argument("--decomp", default=str(dolmap.DEFAULT_DECOMP))
        p.add_argument("--out", default=str(REPO_ROOT / "config/regions/GEAJ8P-text.json"))
        p.add_argument("--report", default=str(REPO_ROOT / "build/regions/GEAJ8P-text.md"))
    args = parser.parse_args()
    return cmd_generate(args) if args.command == "generate" else cmd_check(args)


if __name__ == "__main__":
    sys.exit(main())
