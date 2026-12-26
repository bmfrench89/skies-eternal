#!/usr/bin/env python3
"""The game's data tables as Lua, generated from config/game_tables.json (decision 0025).

    tables.py generate   write src/features/tables/tables_generated.h and docs/modding/tables.md
    tables.py check      fail when either is stale or the schema is inconsistent

The schema names every byte of every record: each field's offset, type and meaning,
and the evidence for it. The check proves that the fields of each record (and of each
struct) cover it exactly once, that every enum, flag set, struct and constant table a
field names exists, and, when the decomp submodule is checked out, that each table
starts at its symbol and ends inside it (config/GEAE8P/symbols.txt).

It also proves that a mod can reach every record the game has: the tables at one symbol
cover the whole symbol, and the tables of one file the whole file, with no bytes left
between or after them. A count that stops short (as the event battles' 72 rows of 256
did, 2026-12-13) leaves the last records on the disc, where a mod's edit of them is
silently dropped. Bytes after the last record that are not part of any table are a
"tail" on that table, with the reason in its doc. Records a table has room for after the
disc's (`extra`, for a mod's new ones) are not on the disc, so the check leaves them out.
The codec (src/features/tables/tables.c) reads only the generated header, so the
extractor, the loader and the reference cannot disagree about a field.

No retail values are in the schema or in anything generated from it: only layouts.
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCHEMA = ROOT / "config" / "game_tables.json"
HEADER = ROOT / "src" / "features" / "tables" / "tables_generated.h"
REFERENCE = ROOT / "docs" / "modding" / "tables.md"
sys.path.insert(0, str(ROOT / "tools" / "port"))
from decomp_names import addressed  # noqa: E402  a renamed decomp is read in address names
SYMBOLS = addressed(ROOT / "extern" / "skiesrebuilt-direct") / "config" / "GEAE8P" / "symbols.txt"

SCALARS = {"u8": 1, "s8": 1, "u16": 2, "s16": 2, "u32": 4, "s32": 4, "f32": 4, "ptr": 4}
RANGES = {"u8": (0, 255), "s8": (-128, 127), "u16": (0, 65535), "s16": (-32768, 32767),
          "u32": (0, 2**32 - 1), "s32": (-2**31, 2**31 - 1), "ptr": (0, 2**32 - 1)}
KEYWORDS = {"and", "break", "do", "else", "elseif", "end", "false", "for", "function", "goto", "if",
            "in", "local", "nil", "not", "or", "repeat", "return", "then", "true", "until", "while"}
NAME = re.compile(r"^[a-z_][a-z0-9_]*$")


class SchemaError(Exception):
    pass


def identifier(name: str, where: str) -> None:
    if not NAME.match(name) or name in KEYWORDS:
        raise SchemaError(f"{where}: {name!r} is not a lower-case Lua name")


def field_width(field: dict, structs: dict, where: str) -> int:
    kind = field["type"]
    if kind == "text":
        if "size" not in field:
            raise SchemaError(f"{where}: a text field needs size")
        return field["size"]
    if kind == "struct":
        if field.get("struct") not in structs:
            raise SchemaError(f"{where}: no struct {field.get('struct')!r}")
        return structs[field["struct"]]["size"] * field.get("count", 1)
    if kind not in SCALARS:
        raise SchemaError(f"{where}: unknown type {kind!r}")
    return SCALARS[kind] * field.get("count", 1)


def check_fields(fields: list, size: int, structs: dict, enums: dict, flags: dict, constants: set,
                 where: str) -> None:
    covered = [None] * size
    names = set()
    for f in fields:
        here = f"{where}.{f.get('name')}"
        identifier(f["name"], here)
        if f["name"] in names:
            raise SchemaError(f"{here}: named twice")
        names.add(f["name"])
        width = field_width(f, structs, here)
        if f["offset"] < 0 or f["offset"] + width > size:
            raise SchemaError(f"{here}: bytes {f['offset']:#x} to {f['offset'] + width:#x} lie outside the {size:#x}-byte record")
        for b in range(f["offset"], f["offset"] + width):
            if covered[b] is not None:
                raise SchemaError(f"{here}: byte {b:#x} is also {covered[b]}'s")
            covered[b] = f["name"]
        if "enum" in f and f["enum"] not in enums:
            raise SchemaError(f"{here}: no enum {f['enum']!r}")
        if "flags" in f and f["flags"] not in flags:
            raise SchemaError(f"{here}: no flag set {f['flags']!r}")
        if "ref" in f and f["ref"] not in constants:
            raise SchemaError(f"{here}: no constant table {f['ref']!r} is generated")
        if sum(k in f for k in ("enum", "flags", "ref")) > 1:
            raise SchemaError(f"{here}: an enum, a flag set or a reference, not more than one")
        if ("enum" in f or "flags" in f or "ref" in f) and f["type"] not in RANGES:
            raise SchemaError(f"{here}: only integers take an enum, flags or a reference")
        if "trim" in f:
            if f.get("count", 1) < 1 or "count" not in f:
                raise SchemaError(f"{here}: only an array is trimmed")
            if f["type"] == "struct" and f["trim"] is not True:
                raise SchemaError(f"{here}: a struct array is trimmed by its struct's empty value (trim: true)")
            if f["type"] != "struct" and isinstance(f["trim"], bool):
                raise SchemaError(f"{here}: a number array is trimmed by a value (trim: -1)")
        if f.get("pad") and f["type"] not in ("u8", "u16"):
            raise SchemaError(f"{here}: padding is u8 or u16")
        if f.get("pad") and not f["name"].startswith("_pad_"):
            raise SchemaError(f"{here}: padding is named _pad_<offset>")
        if "fill" in f:
            if not f.get("pad") and f["type"] != "text":
                raise SchemaError(f"{here}: only padding and text take a fill byte")
            if not isinstance(f["fill"], int) or isinstance(f["fill"], bool) or not 0 < f["fill"] <= 255:
                raise SchemaError(f"{here}: a fill is a byte other than 0 (0 is the default)")
    missing = [b for b in range(size) if covered[b] is None]
    if missing:
        raise SchemaError(f"{where}: bytes {', '.join(hex(b) for b in missing[:8])} belong to no field")


def load_symbols() -> dict:
    symbols = {}
    if not SYMBOLS.exists():
        return symbols
    for line in SYMBOLS.read_text().splitlines():
        m = re.match(r"(\S+) = \.(\S+):0x([0-9A-Fa-f]+); // (.*)", line)
        if m:
            size = re.search(r"size:0x([0-9A-Fa-f]+)", m.group(4))
            symbols[m.group(1)] = (int(m.group(3), 16), int(size.group(1), 16) if size else None)
    return symbols


def check_coverage(tables: list, symbols: dict) -> None:
    """Every symbol a table sits in, and every file, is covered whole: from its start to
    its end, the tables there follow each other with no gap, except a declared tail."""
    groups = {}
    for t in tables:
        if t["source"] == "dol":
            symbol = t["symbol"].partition("+")[0]
            if symbol not in symbols:
                continue  # without the decomp checked out (load() requires each symbol when it is)
            start, size = symbols[symbol]
            if size is None:
                continue
            groups.setdefault(symbol, (start, start + size, []))[2].append(t)
        elif t["source"] == "file":
            groups.setdefault(t["file"], (0, t["file_size"], []))[2].append(t)
    for what, (start, end, group) in groups.items():
        spans = sorted((int(t["address"], 16), t) for t in group)
        at = start
        for address, t in spans:
            if address != at:
                raise SchemaError(f"{what}: bytes {at - start:#x} to {address - start:#x} are in no table "
                                  f"(before {t['name']}); a mod could not reach them")
            at = address + t["record_size"] * t["count"] + t.get("tail", 0)
        if at != end:
            last = spans[-1][1]
            raise SchemaError(f"{what}: {last['name']} stops {end - at:#x} bytes short of its end; give it the "
                              f"count that fills it (a mod's edit of the records left out is dropped), or "
                              f"declare those bytes a \"tail\" and say in its doc what they are")


def load(data: dict | None = None, symbols: dict | None = None) -> dict:
    if data is None:
        data = json.loads(SCHEMA.read_text())
    enums, flags, structs, layouts = data["enums"], data["flags"], data["structs"], data.get("layouts", {})
    names_made = {t["names"]["constants"] for t in data["tables"] if "names" in t}
    for set_name, entries in list(enums.items()) + list(flags.items()):
        identifier(set_name, f"constants {set_name}")
        if set_name in names_made:
            raise SchemaError(f"{set_name}: both an enum or flag set and a generated constant table")
        values = {}
        for name, value in entries["values"].items():
            identifier(name, f"{set_name}.{name}")
            if not isinstance(value, int):
                raise SchemaError(f"{set_name}.{name}: not an integer")
            if set_name in flags and (value <= 0 or value & (value - 1)):
                raise SchemaError(f"{set_name}.{name}: a flag is one bit")
            if value in values and set_name in flags:
                raise SchemaError(f"{set_name}.{name}: the same bit as {values[value]}")
            values.setdefault(value, name)
    constant_tables = set(enums) | set(flags) | names_made
    for name, s in structs.items():
        identifier(name, f"struct {name}")
        check_fields(s["fields"], s["size"], {}, enums, flags, constant_tables, f"struct {name}")
        if "empty" in s and len(bytes.fromhex(s["empty"])) != s["size"]:
            raise SchemaError(f"struct {name}: empty is not {s['size']} bytes")
        if "empty_index" in s and ("empty" not in s or
                                   s["empty_index"] not in [f["name"] for f in s["fields"]]):
            raise SchemaError(f"struct {name}: empty_index names none of its fields, or it has no empty value")
        if any(f["type"] in ("text", "struct") or "count" in f for f in s["fields"]):
            raise SchemaError(f"struct {name}: holds scalars only")
    if symbols is None:
        symbols = load_symbols()
    seen = set()
    for t in data["tables"]:
        where = t["name"]
        identifier(where, where)
        if where in seen:
            raise SchemaError(f"{where}: two tables of that name")
        seen.add(where)
        if "layout" in t:
            if t["layout"] not in layouts:
                raise SchemaError(f"{where}: no layout {t['layout']!r}")
            t["fields"] = layouts[t["layout"]]
        check_fields(t["fields"], t["record_size"], structs, enums, flags, constant_tables, where)
        for f in t["fields"]:
            if f["type"] == "struct" and f.get("trim") and "empty" not in structs[f["struct"]]:
                raise SchemaError(f"{where}.{f['name']}: struct {f['struct']} has no empty value to trim by")
        if t.get("key") and t["key"] not in constant_tables:
            raise SchemaError(f"{where}: no constant table {t['key']!r} for its keys")
        if "names" in t:
            field = next((f for f in t["fields"] if f["name"] == t["names"]["field"]), None)
            if field is None or field["type"] not in ("text", "ptr") or "count" in field:
                raise SchemaError(f"{where}: names come from a text or pointer field")
            if t["names"]["constants"] != t.get("key"):
                raise SchemaError(f"{where}: a table that names its records is keyed by those names")
        if "tail" in t and (t["source"] != "dol" or not isinstance(t["tail"], int) or t["tail"] <= 0):
            raise SchemaError(f"{where}: a tail is a positive number of bytes after an executable table")
        # Extra records (skies: mods): records the disc does not have, after its `count`,
        # for a mod's new ones. Not on the disc, so neither the coverage nor extraction
        # counts them; `extra_empty` is what one holds before a mod gives it (zeros if none).
        if "extra" in t and (t["source"] not in ("dol", "file") or not isinstance(t["extra"], int) or
                             isinstance(t["extra"], bool) or t["extra"] <= 0):
            raise SchemaError(f"{where}: extra is a positive number of records after an executable or file table's")
        if "extra_empty" in t:
            if "extra" not in t:
                raise SchemaError(f"{where}: extra_empty, but no extra records")
            if not isinstance(t["extra_empty"], str) or len(bytes.fromhex(t["extra_empty"])) != t["record_size"]:
                raise SchemaError(f"{where}: extra_empty is not {t['record_size']} bytes of hex")
        if t["source"] == "records":
            # A layout for records the port finds elsewhere (an enemy file's records): no
            # address, and extraction, verification and --tables leave it out.
            if "names" in t or "address" in t or "count" in t:
                raise SchemaError(f"{where}: a records layout has no address, count or names")
            continue
        address = int(t["address"], 16)
        extent = t["record_size"] * t["count"]
        if t["source"] == "file":
            if address + extent > t["file_size"]:
                raise SchemaError(f"{where}: ends past the {t['file_size']:#x}-byte file")
        elif t["source"] == "dol":
            symbol, _, offset = t["symbol"].partition("+")
            if symbols:
                if symbol not in symbols:
                    raise SchemaError(f"{where}: no symbol {symbol} in symbols.txt")
                start, size = symbols[symbol]
                if start + (int(offset, 16) if offset else 0) != address:
                    raise SchemaError(f"{where}: {t['symbol']} is not at {t['address']}")
                if size is not None and address + extent > start + size:
                    raise SchemaError(f"{where}: ends {address + extent - start - size:#x} bytes past {symbol}")
        else:
            raise SchemaError(f"{where}: source is dol, file or records")
        # Texts outside the records: a list of pointers to each record's text (its
        # description), from the list's entry `first`.
        if len(t.get("texts", [])) > 2:
            raise SchemaError(f"{where}: at most 2 texts (SKIES_TABLE_TEXTS_MAX)")
        for d in t.get("texts", []):
            if t["source"] != "dol" or set(d) != {"field", "address", "symbol", "first", "evidence"}:
                raise SchemaError(f"{where}: texts are an executable table's: field, address, symbol, first, evidence")
            identifier(d["field"], f"{where}.{d['field']}")
            if d["field"] in [f["name"] for f in t["fields"]]:
                raise SchemaError(f"{where}: text {d['field']} has a field's name")
            at = int(d["address"], 16) + 4 * d["first"]
            if symbols:
                if d["symbol"] not in symbols or symbols[d["symbol"]][0] != int(d["address"], 16):
                    raise SchemaError(f"{where}: {d['field']}: {d['symbol']} is not at {d['address']}")
                start, size = symbols[d["symbol"]]
                if size is not None and at + 4 * t["count"] > start + size:
                    raise SchemaError(f"{where}: its {d['field']} list runs past {d['symbol']}")
    by_file = {}
    for t in data["tables"]:
        if t["source"] == "file":
            by_file.setdefault(t["file"], []).append(t)
    for file, tables in by_file.items():
        spans = sorted((int(t["address"], 16), int(t["address"], 16) + t["record_size"] * t["count"], t["name"])
                       for t in tables)
        for (a0, a1, n0), (b0, b1, n1) in zip(spans, spans[1:]):
            if b0 < a1:
                raise SchemaError(f"{file}: {n0} and {n1} overlap")
        sizes = {t["file_size"] for t in tables}
        if len(sizes) != 1:
            raise SchemaError(f"{file}: its tables disagree about its size")
    data["files"] = sorted(by_file)
    check_coverage(data["tables"], symbols)
    # Layouts for records found elsewhere come after the fixed tables.
    data["tables"] = [t for t in data["tables"] if t["source"] != "records"] + \
        [t for t in data["tables"] if t["source"] == "records"]
    data["fixed_count"] = sum(t["source"] != "records" for t in data["tables"])
    data["generated_constants"] = sorted(names_made)
    return data


# --------------------------------------------------------------------------- #
# The header


def c_string(text) -> str:
    if text is None:
        return "NULL"
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def c_ident(text: str) -> str:
    return re.sub(r"[^A-Za-z0-9_]", "_", text)


TYPE_ENUM = {"u8": "SKIES_TABLE_U8", "s8": "SKIES_TABLE_S8", "u16": "SKIES_TABLE_U16", "s16": "SKIES_TABLE_S16",
             "u32": "SKIES_TABLE_U32", "s32": "SKIES_TABLE_S32", "f32": "SKIES_TABLE_F32",
             "ptr": "SKIES_TABLE_PTR", "text": "SKIES_TABLE_TEXT", "struct": "SKIES_TABLE_STRUCT"}


def field_rows(fields: list, structs: list) -> list:
    rows = []
    for f in fields:
        constants = f.get("enum") or f.get("flags") or f.get("ref")
        trim = f.get("trim")
        rows.append(
            "    {%s, 0x%X, %s, %d, %d, %d, %d, %s, %d, %d, %d, %d}," % (
                c_string(f["name"]), f["offset"], TYPE_ENUM[f["type"]],
                f["size"] if f["type"] == "text" else 0,
                f.get("count", 0),
                1 if trim is not None else 0,
                trim if isinstance(trim, int) and not isinstance(trim, bool) else 0,
                c_string(constants), 1 if "flags" in f else 0,
                structs.index(f["struct"]) if f["type"] == "struct" else -1,
                1 if f.get("pad") else 0, f.get("fill", 0)))
    return rows


def header(data) -> str:
    structs = list(data["structs"])
    out = [
        "/* Generated by tools/tables/tables.py from config/game_tables.json; do not edit. */",
        "/* The game's data tables: every field of every record (decision 0025, docs/modding/tables.md). */",
        "",
        "#ifndef SKIES_TABLES_GENERATED_H",
        "#define SKIES_TABLES_GENERATED_H",
        "",
        "#include \"tables_schema.h\"",
        "",
    ]
    for kind, sets in (("enum", data["enums"]), ("flags", data["flags"])):
        for name, s in sets.items():
            out.append(f"static const SkiesTableConstant skies_table_{kind}_{name}[] = {{")
            for value_name, value in s["values"].items():
                out.append(f"    {{{c_string(value_name)}, {value}}},")
            out.append("};")
    out += ["", "static const SkiesTableConstantSet skies_table_constant_sets[] = {"]
    for kind, sets in (("enum", data["enums"]), ("flags", data["flags"])):
        for name, s in sets.items():
            out.append(f"    {{{c_string(name)}, skies_table_{kind}_{name}, "
                       f"{len(s['values'])}, {1 if kind == 'flags' else 0}}},")
    out += ["};", f"#define SKIES_TABLE_CONSTANT_SET_COUNT {len(data['enums']) + len(data['flags'])}", ""]
    out.append("/* The constant tables made from the disc's own names, by --extract-tables. */")
    out.append("static const char *const skies_table_generated_constants[] = {" +
               ", ".join(c_string(n) for n in data["generated_constants"]) + ", NULL};")
    out.append("")
    for name, s in data["structs"].items():
        out.append(f"static const SkiesTableField skies_table_struct_{name}_fields[] = {{")
        out += field_rows(s["fields"], structs)
        out.append("};")
        if "empty" in s:
            empty = bytes.fromhex(s["empty"])
            out.append(f"static const unsigned char skies_table_struct_{name}_empty[] = {{" +
                       ", ".join(f"0x{b:02X}" for b in empty) + "};")
    out += ["", "static const SkiesTableStruct skies_table_structs[] = {"]
    for name, s in data["structs"].items():
        empty = f"skies_table_struct_{name}_empty" if "empty" in s else "NULL"
        index = [f["name"] for f in s["fields"]].index(s["empty_index"]) if "empty_index" in s else -1
        out.append(f"    {{{c_string(name)}, {s['size']}, {empty}, {1 if s.get('positional') else 0}, "
                   f"skies_table_struct_{name}_fields, {len(s['fields'])}, {index}}},")
    out += ["};", ""]
    done_layouts = set()
    for t in data["tables"]:
        fields_name = f"skies_table_{t.get('layout', t['name'])}_fields"
        if t.get("layout"):
            if t["layout"] in done_layouts:
                continue
            done_layouts.add(t["layout"])
        out.append(f"static const SkiesTableField {fields_name}[] = {{")
        out += field_rows(t["fields"], structs)
        out.append("};")
    for t in data["tables"]:
        if t.get("texts"):
            out.append(f"static const SkiesTableText skies_table_{t['name']}_texts[] = {{" + ", ".join(
                f"{{{c_string(d['field'])}, 0x{int(d['address'], 16) + 4 * d['first']:X}}}" for d in t["texts"]) + "};")
    for t in data["tables"]:
        if "extra_empty" in t:
            out.append(f"static const unsigned char skies_table_{t['name']}_extra_empty[] = {{" +
                       ", ".join(f"0x{b:02X}" for b in bytes.fromhex(t["extra_empty"])) + "};")
    out += ["", "static const SkiesTableDef skies_tables[] = {"]
    for t in data["tables"]:
        fields_name = f"skies_table_{t.get('layout', t['name'])}_fields"
        names = t.get("names", {})
        out.append(
            "    {%s, %s, %s, %s, 0x%X, %d, %d, %d, %s, %d, %s, %s, %s, %d, %s, %d, %d, %d, %s}," % (
                c_string(t["name"]), c_string(t["title"]),
                {"file": "SKIES_TABLE_FROM_FILE", "dol": "SKIES_TABLE_FROM_DOL",
                 "records": "SKIES_TABLE_FROM_RECORDS"}[t["source"]],
                c_string(t.get("file")), int(t.get("address", "0"), 16), t.get("file_size", 0),
                t["record_size"], t.get("count", 0), c_string(t.get("key")), t.get("first_id", 0),
                c_string(names.get("constants")), c_string(names.get("field")),
                fields_name, len(t["fields"]),
                f"skies_table_{t['name']}_texts" if t.get("texts") else "NULL", len(t.get("texts", [])),
                t.get("extra", 0), t.get("tail", 0),
                f"skies_table_{t['name']}_extra_empty" if "extra_empty" in t else "NULL"))
    out += ["};", f"#define SKIES_TABLE_COUNT {len(data['tables'])}",
            "/* The tables at a fixed place (the executable, a disc file); the rest are layouts of",
            " * records found elsewhere (skies_tables_layout). */",
            f"#define SKIES_TABLE_FIXED_COUNT {data['fixed_count']}", "", "#endif", ""]
    return "\n".join(out)


# --------------------------------------------------------------------------- #
# The reference


def type_text(f: dict, data: dict) -> str:
    kind = f["type"]
    if kind == "text":
        text = f"text, {f['size']} bytes"
        if f.get("fill"):
            text += f", NUL-terminated and 0x{f['fill']:02X}-filled"
    elif kind == "struct":
        text = f"{f['struct']}"
    elif kind == "ptr":
        text = "address"
    else:
        text = kind
    if "count" in f:
        text = f"{f['count']} × {text}"
        if "trim" in f:
            text += ", trailing empty ones left out" if f["type"] == "struct" else f", trailing {f['trim']} left out"
    if "enum" in f:
        text += f", `{f['enum']}.*`"
    if "flags" in f:
        text += f", `{f['flags']}.*` joined with `|`"
    if "ref" in f:
        text += f", `{f['ref']}.*`"
    return text


def field_table(fields: list, data: dict) -> list:
    rows = ["| Offset | Field | Type | Meaning | Evidence |", "| --- | --- | --- | --- | --- |"]
    for f in fields:
        if f.get("pad"):
            fill = f.get("fill", 0)
            meaning = ("padding: written out only when it is not zero" if fill == 0 else
                       f"padding: written out only when it is not all 0x{fill:02X}")
        else:
            meaning = f.get("doc", "")
        rows.append(f"| +0x{f['offset']:02X} | `{f['name']}` | {type_text(f, data)} | {meaning} | "
                    f"{f.get('evidence', '')} |")
    return rows


def first_extra(t: dict) -> int:
    """The key of a table's first extra record: the one after its last, by number."""
    return (t.get("first_id", 0) if t.get("key") else 0) + t["count"]


def extra_keys(t: dict) -> str:
    first, last = first_extra(t), first_extra(t) + t["extra"] - 1
    return str(first) if first == last else f"{first} and {last}" if last == first + 1 else f"{first} to {last}"


def reference(data) -> str:
    out = [
        "# Game data tables",
        "",
        "Generated by `tools/tables/tables.py` from `config/game_tables.json`; do not edit.",
        "How tables are extracted, edited and loaded is in [../game-tables.md](../game-tables.md).",
        "",
        "Each table below is a file under `tables/` in the folder `--extract-tables` writes. A file",
        "returns `{ <table> = { [<key>] = { <field> = <value>, ... }, ... } }`. A record or a field a",
        "file leaves out keeps the disc's value, so a mod can be as small as one field. A field",
        "named `value_XX` (its offset) or described as not worked out is one nobody has traced yet:",
        "its value round-trips exactly, but what it does is unknown.",
        "",
    ]
    extras = [t for t in data["tables"] if t.get("extra")]
    if extras:
        out += [
            "## Extra records",
            "",
            "A few tables have room for records the disc does not have, after its own, for a mod's new",
            "ones: " + ", ".join(f"`{t['name']}` {extra_keys(t)}" for t in extras) + ".",
            f"A mod writes one as any record, keyed by its number (`{extras[0]['name']} = {{ "
            f"[{first_extra(extras[0])}] = {{ ... }} }}`), with its",
            "description where the table has them. Until a mod gives it, an extra record holds its empty",
            "bytes (zeros, or those its table names below), which the game takes as nothing there.",
            "`--extract-tables` leaves extra records out and `--verify-tables` does not check them: the",
            "disc has none. A fork addition (bmfrench89/skies-eternal); [../new-moves.md](../new-moves.md),",
            "part 2.",
            "",
        ]
    out += [
        "## Constants",
        "",
        "Fields that hold a member, an element, a status or a set of flags take these names. A",
        "value with no name is written as a number. Unknown names are an error when the file loads.",
        "",
    ]
    for kind, sets in (("Enum", data["enums"]), ("Flags", data["flags"])):
        for name, s in sets.items():
            values = ", ".join(f"`{n}` {v}" for n, v in s["values"].items())
            out.append(f"- **`{name}`** ({kind.lower()}): {s['doc']} {values}.")
    out += [
        "",
        "These constant tables are made from your disc's own names when you extract (the record's",
        "name in lower case, punctuation dropped, spaces as underscores; a name two records share",
        "gets the record's number appended): " +
        ", ".join(f"`{n}`" for n in data["generated_constants"]) +
        ". They are written to `names/` beside the tables.",
        "",
        "## Structs",
        "",
    ]
    for name, s in data["structs"].items():
        out.append(f"### `{name}` ({s['size']} bytes)")
        out.append("")
        empty = f" An empty entry is the bytes `{s['empty']}`." if "empty" in s else ""
        if "empty_index" in s:
            empty += f" with `{s['empty_index']}` set to the entry's position (from 0)"
        positional = " Written as a list `{ first, second }`." if s.get("positional") else ""
        out.append(s["doc"] + empty + positional)
        out.append("")
        out += field_table(s["fields"], data)
        out.append("")
    out += ["## Tables", ""]
    for t in data["tables"]:
        out.append(f"- [`{t['name']}`](#{t['name'].replace('_', '-')}): {t['title']}")
    out.append("")
    for t in data["tables"]:
        out.append(f"### {t['name']}")
        out.append("")
        if t["source"] == "records":
            where = None
        elif t["source"] == "dol":
            where = f"the executable at 0x{int(t['address'], 16):08X} ({t['symbol']})"
        else:
            where = f"`{t['file']}` at +0x{int(t['address'], 16):X}"
        key = f"keyed by `{t['key']}.*`" if t.get("key") else "keyed by record number, from 0"
        out.append(f"**{t['title']}.** {t['doc']}")
        out.append("")
        if where is None:
            out.append(f"Records of {t['record_size']} bytes, found where {t.get('found', 'the port reads them')}; "
                       "not extracted as a table of its own.")
        else:
            extra = ""
            if t.get("extra"):
                empty = f"the bytes `{t['extra_empty']}`" if "extra_empty" in t else "zeros"
                texts = "; their texts go into the port's text extension block" if t.get("texts") else ""
                extra = (f" Then {t['extra']} [extra records](#extra-records), {extra_keys(t)}, that the disc does "
                         f"not have: each is {empty} until a mod gives it{texts}.")
            out.append(f"{t['count']} records of {t['record_size']} bytes in {where}, {key}.{extra}")
        out.append("")
        out += field_table(t["fields"], data)
        for d in t.get("texts", []):
            first = f", from its entry {d['first']}" if d["first"] else ""
            out += ["", f"Each record also has a `{d['field']}`: a text the game shows for it, a string. It "
                        f"lives outside the record, where the list at 0x{int(d['address'], 16):08X} "
                        f"({d['symbol']}{first}) points ({d['evidence']}). A mod's text replaces the disc's "
                        "in place when it fits there (the disc's text and the spare bytes after it) and no "
                        "record that keeps the disc's shares it; otherwise it goes into the port's text "
                        "extension block, so it can be any length."]
        out.append("")
    return "\n".join(out)


def outputs(data):
    return {HEADER: header(data), REFERENCE: reference(data)}


def main(argv) -> int:
    if len(argv) != 2 or argv[1] not in ("generate", "check"):
        print(__doc__)
        return 2
    try:
        data = load()
    except (SchemaError, KeyError, ValueError) as error:
        print(f"tables: config/game_tables.json: {error}")
        return 1
    stale = []
    for path, text in outputs(data).items():
        if argv[1] == "generate":
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        elif not path.exists() or path.read_text() != text:
            stale.append(path.relative_to(ROOT))
    if stale:
        print("tables: stale, run `python3 tools/tables/tables.py generate`: " + ", ".join(str(p) for p in stale))
        return 1
    fields = sum(len(t["fields"]) for t in data["tables"])
    symbols = "checked against symbols.txt" if SYMBOLS.exists() else "symbols.txt not checked out"
    print(f"tables: {len(data['tables'])} tables, {fields} fields, every byte named, every symbol and file covered whole; {symbols}" +
          (" (written)" if argv[1] == "generate" else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
