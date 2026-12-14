#!/usr/bin/env python3
"""Turn a disc mod (whole replacement files for an extracted disc) into a Lua patch mod.

Older Skies of Arcadia Legends mods ship whole game files: the battle files' enemy
records, the field maps' enemy tables and the executable, edited with ALX and laid over
an extracted disc. The port changes the same things with Lua patches that name what they
change by file and number and carry only the new values (docs/modding/enemy-scripts.md,
docs/game-tables.md). This tool compares the mod's files with your own disc's and writes
those patches: docs/modding/disc-mods.md has the walk-through.

    disc_mod.py --retail <extracted disc> --mod <mod's files> --names <scripts>/retail
                --out <new mod folder> [--title "..."]
                [--region-dol <mod's original executable> <mod's executable>]

--retail is your disc's files (the folder with battle/, field/ and sys/main.dol), --mod
the mod's (the same layout; the executable may be &&systemdata/Start.dol). --names is a
scripts folder's retail/ (the port writes it on its first run), for the names of items,
moves, spells and enemy ships. When the mod was made for another region's disc, give
--region-dol that region's unmodified executable and the mod's: the executable's tables
are then compared there, and the changes written for yours (records matched by number;
the region's text names may be stored elsewhere, so only the fields after a record's
name are compared).

What it writes, into --out:

    enemies.lua         patch.enemy: stats, drops, and ai or own_ai
    formations.lua      patch.formations: the field maps' random battles
    story_battles.lua   patch.event_battles: epevent's rows
    tables/<table>.lua  the executable's tables

A changed program becomes Lua through build/units-only/enemy_ai_lua (the port's own
converter, each program proven against its Lua on every path). Whatever the patches
cannot say (a file the port does not read as a table, a difference between two blocks of
one world-map file) is listed in --out/UNCONVERTED.txt and on standard output.

Nothing from the disc is written: only the mod's new values and the names extraction
made. Reads with AKLZ decoding (tools/scripting/fieldscript.py).
"""

from __future__ import annotations

import argparse
import json
import os
import re
import struct
import subprocess
import sys
from collections import defaultdict
from dataclasses import dataclass

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "tools", "scripting"))
from fieldscript import aklz  # noqa: E402

RECORD = 0x20C
STATS = 0x8A
PROGRAM_BYTES = RECORD - STATS
EVENT_ENTRIES = 0xC8
EVENT_OFFSET = 0x640
EVENT_ROWS = 256
ENCOUNTER_ENTRIES = 0x54
FORMATION_OFFSET = 0x2A0

IN_CONFIG, IN_EVENTS, IN_FIELD = "config", "events", "field"

# The enemy record's arrays, named for a comment beside each change. Only the enemy layout:
# other tables' arrays of the same names hold other things (enemy_ships' six stats).
ENEMY_ARRAY_NAMES = {
    "stats": ["power", "will", "vigor", "agile", "quick"],
    "derived": ["attack", "defense", "magic defense", "hit", "dodge", "derived 6"],
    "elements": ["green", "red", "purple", "blue", "yellow", "silver"],
}


# --------------------------------------------------------------------------- #
# Files


def find_file(root: str, relative: str) -> str | None:
    """A file under root by its disc path, whatever the case of its names."""
    path = root
    for part in relative.split("/"):
        try:
            entries = {name.lower(): name for name in os.listdir(path)}
        except OSError:
            return None
        if part.lower() not in entries:
            return None
        path = os.path.join(path, entries[part.lower()])
    return path


def read(path: str) -> bytes:
    with open(path, "rb") as handle:
        return aklz(handle.read())


def all_files(root: str) -> dict[str, str]:
    """Every file under root by its disc path, lower case ("field/r001.tec")."""
    found = {}
    # Followed links: an extracted disc may link its folders to another copy.
    for folder, _, names in os.walk(root, followlinks=True):
        for name in names:
            relative = os.path.relpath(os.path.join(folder, name), root).replace(os.sep, "/")
            found[relative.lower()] = os.path.join(folder, name)
    return found


def disc_files(root: str) -> dict[str, str]:
    """Every enemy file under root: disc path ("battle/ecinit001.dat") -> file."""
    found = {}
    for folder in ("battle", "field"):
        base = find_file(root, folder)
        if base is None:
            continue
        for name in sorted(os.listdir(base)):
            lower = name.lower()
            if folder == "battle" and (re.fullmatch(r"e[cb]init\d+\.dat", lower) or lower == "epevent.evp"):
                found[f"battle/{lower}"] = os.path.join(base, name)
            elif folder == "field" and (lower.endswith(".enp") or lower.endswith(".ect")):
                found[f"field/{lower}"] = os.path.join(base, name)
    return found


def be16(data: bytes, at: int) -> int:
    return struct.unpack_from(">H", data, at)[0]


def be32(data: bytes, at: int) -> int:
    return struct.unpack_from(">I", data, at)[0]


def is_archive(data: bytes) -> bool:
    return len(data) >= 8 and be16(data, 0) == 0 and be16(data, 2) == 0xFFFF and be16(data, 6) == 0xFFFF


def blocks(data: bytes) -> list[tuple[str | None, bytes]]:
    """A file's blocks: itself, or each member of the world map's archive."""
    if not is_archive(data):
        return [(None, data)]
    out = []
    for i in range(be16(data, 4)):
        entry = 8 + 0x20 * i
        if entry + 0x20 > len(data):
            break
        name = data[entry:entry + 0x14].split(b"\0")[0].decode("ascii", "replace")
        offset, size = be32(data, entry + 0x14), be32(data, entry + 0x18)
        if offset + size <= len(data):
            out.append((name, data[offset:offset + size]))
    return out


def table_records(block: bytes, entries: int) -> list[tuple[int, int]]:
    """(id, offset) of each record an {id, offset} table names, once each."""
    seen, out = set(), []
    if len(block) < entries * 8:
        return out
    for i in range(entries):
        rid = struct.unpack_from(">i", block, i * 8)[0]
        offset = be32(block, i * 8 + 4)
        if rid == -1 or offset < entries * 8 or offset + RECORD > len(block) or offset in seen:
            continue
        seen.add(offset)
        out.append((rid, offset))
    return out


@dataclass
class Record:
    file: str          # the Lua file's path, "battle/ecinit001"
    block: str | None  # the archive member
    id: int
    where: str
    data: bytes


def records_of(path: str, data: bytes) -> list[Record]:
    name = path.split("/")[-1]
    stem = path.rsplit(".", 1)[0]
    if name.endswith(".dat"):
        number = int(re.search(r"\d+", name).group())
        rid = 0x80 + number if name.startswith("ebinit") else number
        return [Record(stem, None, rid, IN_CONFIG, data[:RECORD])] if len(data) >= RECORD else []
    if name.endswith(".evp"):
        return [Record(stem, None, rid, IN_EVENTS, data[o:o + RECORD]) for rid, o in table_records(data, EVENT_ENTRIES)]
    if name.endswith(".enp"):
        out = []
        for member, block in blocks(data):
            out += [Record(stem, member, rid, IN_FIELD, block[o:o + RECORD])
                    for rid, o in table_records(block, ENCOUNTER_ENTRIES)]
        return out
    return []


def formations_of(path: str, data: bytes) -> list[tuple[str | None, list[bytes]]]:
    """Each .enp block's formation rows (10 bytes each, up to its first record)."""
    out = []
    for member, block in blocks(data):
        offsets = [o for _, o in table_records(block, ENCOUNTER_ENTRIES)]
        if not offsets or min(offsets) < FORMATION_OFFSET + 10:
            continue
        first = min(offsets)
        out.append((member, [block[o:o + 10] for o in range(FORMATION_OFFSET, first - 9, 10)]))
    return out


def event_rows_of(data: bytes) -> list[bytes]:
    return [data[EVENT_OFFSET + 37 * i:EVENT_OFFSET + 37 * (i + 1)] for i in range(EVENT_ROWS)]


# --------------------------------------------------------------------------- #
# Layouts (config/game_tables.json) and Lua values


SCHEMA = json.load(open(os.path.join(ROOT, "config", "game_tables.json")))
# A table that names a shared layout ("layout": "magic") takes its fields from it.
LAYOUTS = {t["name"]: dict(t, fields=SCHEMA["layouts"][t["layout"]]) if "layout" in t and "fields" not in t else t
           for t in SCHEMA["tables"]}
FILE_TABLES = [t["name"] for t in SCHEMA["tables"] if t.get("source") in ("dol", "file")]
STRUCTS = SCHEMA["structs"]
ENUMS = {name: {v: k for k, v in e["values"].items()} for name, e in SCHEMA["enums"].items()}
SIZES = {"u8": 1, "s8": 1, "u16": 2, "s16": 2, "s32": 4, "u32": 4, "f32": 4, "ptr": 4}


def scalar(data: bytes, at: int, kind: str):
    form = {"u8": ">B", "s8": ">b", "u16": ">H", "s16": ">h", "s32": ">i", "u32": ">I", "f32": ">f",
            "ptr": ">I"}[kind]
    return struct.unpack_from(form, data, at)[0]


class Names:
    """The generated constants (names/<set>.lua), number -> name."""

    def __init__(self, folder: str):
        self.sets: dict[str, dict[int, str]] = {}
        self.folder = folder

    def get(self, set_name: str, number: int) -> str:
        if set_name not in self.sets:
            table: dict[int, str] = {}
            path = os.path.join(self.folder, "names", f"{set_name}.lua")
            if os.path.exists(path):
                for name, value in re.findall(r"^\s*([a-z_][a-z0-9_]*)\s*=\s*(-?\d+)", open(path).read(), re.M):
                    table.setdefault(int(value), name)
            self.sets[set_name] = table
        name = self.sets[set_name].get(number)
        return f"{set_name}.{name}" if name else str(number)


def lua_value(value, spec: dict, names: Names) -> str:
    if spec.get("ref"):
        return names.get(spec["ref"], value)
    if spec.get("enum") and value in ENUMS.get(spec["enum"], {}):
        return f"{spec['enum']}.{ENUMS[spec['enum']][value]}"
    if isinstance(value, float):
        return repr(value)
    return str(value)


def lua_text(text: bytes) -> str:
    """A text as the port's tables write it: up to its trailing zeros, with \\xNN for bytes
    that are not plain ASCII."""
    text = text.rstrip(b"\0")
    out = []
    for c in text:
        if c in (0x22, 0x5C):
            out.append("\\" + chr(c))
        elif 0x20 <= c < 0x7F:
            out.append(chr(c))
        else:
            out.append(f"\\x{c:02X}")
    return '"' + "".join(out) + '"'


def c_text(data: bytes, at: int) -> bytes:
    end = data.index(b"\0", at)
    return data[at:end]


def description_ranges(layout: dict, dol: bytes) -> list[tuple[int, int]]:
    """Where a table's description texts are in the executable (file offsets), each with
    its NUL."""
    out = []
    for d in layout.get("texts", []):
        at = dol_offset(dol, int(d["address"], 16) + 4 * d["first"], 4 * layout["count"])
        for i in range(layout["count"]):
            text = dol_offset(dol, be32(dol, at + 4 * i), 1)
            out.append((text, text + len(c_text(dol, text)) + 1))
    return out


def read_field(data: bytes, base: int, spec: dict):
    """A field's value: a scalar, a list, or (structs) dicts."""
    count = spec.get("count")
    if spec["type"] == "struct":
        struct_spec = STRUCTS[spec["struct"]]
        one = lambda at: {f["name"]: scalar(data, at + f["offset"], f["type"]) for f in struct_spec["fields"]}
        if count is None:
            return one(base + spec["offset"])
        return [one(base + spec["offset"] + i * struct_spec["size"]) for i in range(count)]
    if spec["type"] == "text":
        return data[base + spec["offset"]:base + spec["offset"] + spec["size"]]
    if count is None:
        return scalar(data, base + spec["offset"], spec["type"])
    return [scalar(data, base + spec["offset"] + i * SIZES[spec["type"]], spec["type"]) for i in range(count)]


def field_changes(layout: dict, old: bytes, new: bytes, names: Names, skip=("name",),
                  labels: dict | None = None) -> list[str]:
    """Lua `field = value` entries for the fields that differ; lists by position, or whole
    when the layout writes them whole (trim)."""
    out = []
    for spec in layout["fields"]:
        if spec.get("pad") or spec["name"] in skip:
            continue
        a, b = read_field(old, 0, spec), read_field(new, 0, spec)
        if a == b:
            continue
        name = spec["name"]
        if spec["type"] == "struct":
            fields = STRUCTS[spec["struct"]]["fields"]
            def entry(row, before=None):
                if STRUCTS[spec["struct"]].get("positional"):
                    # Written as a list, { a, b }, every value given (a level's pair).
                    return "{ " + ", ".join(lua_value(row[f["name"]], f, names) for f in fields) + " }"
                parts = [f"{f['name']} = {lua_value(row[f['name']], f, names)}" for f in fields
                         if before is None or row[f["name"]] != before[f["name"]]]
                return "{ " + ", ".join(parts) + " }"
            if spec.get("count") is None:
                out.append(f"{name} = {entry(b, a)}")
            elif spec.get("trim"):
                rows = [entry(row) for row in b]
                while rows and _empty_struct(b[len(rows) - 1], spec):
                    rows.pop()
                out.append(f"{name} = {{ {', '.join(rows)} }}")
            else:
                parts = [f"[{i + 1}] = {entry(b[i], a[i])}" for i in range(len(b)) if a[i] != b[i]]
                out.append(f"{name} = {{ {', '.join(parts)} }}")
        elif spec.get("count") is not None:
            if spec.get("trim") is not None:
                values = list(b)
                while values and values[-1] == spec["trim"]:
                    values.pop()
                out.append(f"{name} = {{ {', '.join(lua_value(v, spec, names) for v in values)} }}")
            else:
                named = (labels or {}).get(name)
                parts = [f"[{i + 1}] = {lua_value(b[i], spec, names)}" for i in range(len(b)) if a[i] != b[i]]
                note = ""
                if named and len(named) == len(b):
                    note = "  -- " + ", ".join(named[i] for i in range(len(b)) if a[i] != b[i])
                out.append(f"{name} = {{ {', '.join(parts)} }},{note}")
                continue
        elif spec["type"] == "text":
            out.append(f"{name} = {lua_text(b)}")
        else:
            out.append(f"{name} = {lua_value(b, spec, names)}")
        out[-1] += ","
    return out


def _empty_struct(row: dict, spec: dict) -> bool:
    """A trailing row a trimmed list leaves out: every field -1 (0xFFFF) or the struct's empty."""
    return all(v == -1 for v in row.values())


# --------------------------------------------------------------------------- #
# Programs through the port's converter


def programs_to_lua(tool: str, names_folder: str, programs: dict[str, bytes], ship: bool = False) -> dict[str, str]:
    """label -> Lua function text (or, ship, a rule file's turns table), each proven by
    enemy_ai_lua; raises on a refusal."""
    if not programs:
        return {}
    lines = "".join(f"{'ship ' if ship else ''}{label} {data.hex()}\n" for label, data in programs.items())
    run = subprocess.run([tool, names_folder], input=lines, capture_output=True, text=True)
    out, label, body, problems = {}, None, [], []
    for line in run.stdout.splitlines():
        if line.startswith("@@ end"):
            if label is not None:
                out[label] = "\n".join(body)
            label, body = None, []
        elif line.startswith("@@ "):
            parts = line.split(" ", 3)
            if parts[2] == "ok":
                label = parts[1]
            else:
                problems.append(f"{parts[1]}: {parts[2]} {parts[3] if len(parts) > 3 else ''}")
        elif label is not None:
            body.append(line)
    if problems or run.returncode not in (0, 1):
        raise SystemExit("enemy_ai_lua could not convert every program:\n  " + "\n  ".join(problems) + run.stderr)
    return out


# --------------------------------------------------------------------------- #
# The executable's tables


# The game's numbers the port's mod rules name (docs/modding/rules.md), where the US
# executable holds them: a float constant, or the immediates of a function's instructions
# that hold the console's value. A rule is written when the mod changes every such
# instruction it changes to one value. `whole`: the port's rule also stands for the rest of
# the function's changes (the shop's test written >=, as the rule is), so they are not
# reported as code.
RULE_SITES = [
    # (rule, kind, address, size, console value, whole)
    ("encounter_scale", "float", 0x80349008, 4, 0.5, False),       # encounter_scheduler_step's 0.5
    ("blue_rogues_power", "imm", 0x8006AE20, 0x1B0, 10, False),    # battle_action_resolve_power
    ("blue_rogues_power", "imm", 0x8006AFD0, 0x3F4, 10, False),    # battle_action_damage
    ("prophecy_power", "imm", 0x8006AFD0, 0x3F4, 100, False),      # battle_action_damage
    ("shop_hold_limit", "imm", 0x801AB580, 0x168, 99, True),       # shop_build_buy_list
    ("shop_hold_limit", "imm", 0x801AB82C, 0x160, 99, True),       # shop_buy_count_step
]


def short_float(value: float) -> str:
    """The shortest decimal that reads back as the same 32-bit float."""
    bits = struct.pack(">f", value)
    for digits in range(1, 10):
        text = f"{value:.{digits}g}"
        if struct.pack(">f", float(text)) == bits:
            return text
    return repr(value)


def rules_of(retail: bytes, mod: bytes, report: list[str]) -> tuple[dict, list[tuple[int, int]]]:
    """The rules a mod's executable sets, and the file ranges they account for."""
    found: dict[str, set] = {}
    covered = []
    for rule, kind, address, size, console, whole in RULE_SITES:
        at = dol_offset(retail, address, size)
        if kind == "float":
            if retail[at:at + 4] != mod[at:at + 4]:
                found.setdefault(rule, set()).add(short_float(struct.unpack(">f", mod[at:at + 4])[0]))
                covered.append((at, at + 4))
            continue
        hit = False
        for word in range(at, at + size, 4):
            a, b = be32(retail, word), be32(mod, word)
            if a != b and a >> 16 == b >> 16 and struct.unpack(">h", retail[word + 2:word + 4])[0] == console:
                found.setdefault(rule, set()).add(str(struct.unpack(">h", mod[word + 2:word + 4])[0]))
                covered.append((word, word + 4))
                hit = True
        if hit and whole:
            covered.append((at, at + size))
    rules = {}
    for rule, values in found.items():
        if len(values) == 1:
            rules[rule] = values.pop()
        else:
            report.append(f"rule {rule}: the mod sets it to {', '.join(sorted(values))} in different places; "
                          "not converted")
    return rules, covered


def dol_offset(dol: bytes, address: int, size: int) -> int:
    for i in range(18):
        offset, start, length = be32(dol, i * 4), be32(dol, 0x48 + i * 4), be32(dol, 0x90 + i * 4)
        if start <= address and address + size <= start + length:
            return offset + address - start
    raise SystemExit(f"0x{address:08X} is not in the executable")


def address_of(dol: bytes, offset: int) -> int:
    """The address a file offset of the executable loads at (0 when no section holds it)."""
    for i in range(18):
        start, address, length = be32(dol, i * 4), be32(dol, 0x48 + i * 4), be32(dol, 0x90 + i * 4)
        if start <= offset < start + length:
            return address + offset - start
    return 0


def sections_of(dol: bytes) -> list[tuple[int, int]]:
    """The file ranges the executable's sections load from, in file order."""
    found = []
    for i in range(18):
        start, length = be32(dol, i * 4), be32(dol, 0x90 + i * 4)
        if start and length:
            found.append((start, min(start + length, len(dol))))
    return sorted(found)


def find_tails(dol: bytes, records: list[bytes], skip: int) -> tuple[int, int]:
    """Where a table's records sit in another region's executable, compared after their
    first `skip` bytes (the name, which that region may store elsewhere): the offset of
    the first record's remaining fields, and the stride between records there."""
    tail, second = records[0][skip:], records[1][skip:]
    at = dol.find(tail)
    while at != -1:
        for stride in range(len(tail), len(records[0]) + 64):
            if dol[at + stride:at + stride + len(second)] == second:
                return at, stride
        at = dol.find(tail, at + 1)
    raise SystemExit("the table was not found in the region's executable (its first records differ from yours)")


def table_changes(name: str, retail_dol: bytes, region_old: bytes | None, mod_dol: bytes, names: Names,
                  report: list[str]) -> list[str]:
    """A table's changed records, as table-file entries. retail_dol and mod_dol are the
    table's source: the executables, or (a "file" table) the disc file holding it."""
    layout = LAYOUTS[name]
    size, count = layout["record_size"], layout["count"]
    if layout.get("source") == "file":
        base = int(layout["address"], 16)
        if len(mod_dol) != len(retail_dol):
            report.append(f"{name}: the mod's {layout['file']} is {len(mod_dol)} bytes, yours {len(retail_dol)}; "
                          "not converted")
            return []
    else:
        base = dol_offset(retail_dol, int(layout["address"], 16), size * count)
    retail = [retail_dol[base + i * size:base + (i + 1) * size] for i in range(count)]
    first = layout["fields"][0]
    skip = first["size"] if first["type"] == "text" and first["name"] == "name" else 0
    if region_old is not None:
        at, stride = find_tails(region_old, retail, skip)
        tail = lambda dol, i: dol[at + i * stride:at + i * stride + size - skip]
        old = [retail[i][:skip] + tail(region_old, i) for i in range(count)]
        new = [retail[i][:skip] + tail(mod_dol, i) for i in range(count)]
        for i in range(count):
            if old[i] != retail[i]:
                report.append(f"{name} {i}: the mod's region has other values than your disc here; "
                              "only the fields the mod changes are written")
    else:
        old = retail
        new = [mod_dol[base + i * size:base + (i + 1) * size] for i in range(count)]
    # A pointer (a shop's title) is an address in the mod's executable, which the port's
    # does not share: a changed one is reported, not written.
    pointers = [f for f in layout["fields"] if f["type"] == "ptr"]
    # The descriptions: texts the table's list points at, rewritten in place by a mod for the
    # console (the port writes them back in place, docs/modding/tables.md).
    descriptions = defaultdict(list)
    for d in layout.get("texts", []) if layout.get("source") != "file" else []:
        if region_old is not None:
            report.append(f"{name}: its {d['field']} texts are compared on your region's disc only; not converted")
            continue
        at = dol_offset(retail_dol, int(d["address"], 16) + 4 * d["first"], 4 * count)
        for i in range(count):
            pointer = be32(retail_dol, at + 4 * i)
            if be32(mod_dol, at + 4 * i) != pointer:
                report.append(f"{name} {i}: its {d['field']} points elsewhere in the mod's executable; not converted")
                continue
            text = dol_offset(retail_dol, pointer, 1)
            if c_text(mod_dol, text) != c_text(retail_dol, text):
                descriptions[i].append(f"{d['field']} = {lua_text(c_text(mod_dol, text))},")
    entries = []
    for i in range(count):
        for f in pointers:
            if read_field(old[i], 0, f) != read_field(new[i], 0, f):
                report.append(f"{name} {i}: its {f['name']} points elsewhere in the mod's executable; not converted")
        # Another region's names are its own language: only a mod for your region renames.
        skip = (("name",) if region_old is not None else ()) + tuple(f["name"] for f in pointers)
        changes = field_changes(layout, old[i], new[i], names, skip=skip)
        changes += descriptions.get(i, [])
        if changes:
            # Keyed as the port's tables are: the key's constant for id first_id + i.
            key = names.get(layout["key"], layout.get("first_id", 0) + i) if layout.get("key") else str(i)
            entries.append(f"    [{key}] = {{\n" + "".join(f"      {c}\n" for c in changes) + "    },")
    return entries


# --------------------------------------------------------------------------- #


def fnv64(data: bytes) -> int:
    """FNV-1a 64, as the port fingerprints a ship battle's rule file (ship_rules.c)."""
    value = 0xCBF29CE484222325
    for byte in data:
        value = ((value ^ byte) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return value


def lua_file_constant(path: str) -> str:
    folder, name = path.split("/", 1)
    return f"files.{folder}.{name}"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--retail", required=True)
    parser.add_argument("--mod", required=True)
    parser.add_argument("--names", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--title", default="this mod")
    parser.add_argument("--region-dol", nargs=2, metavar=("ORIGINAL", "MODDED"))
    parser.add_argument("--tables", default="enemy_ships",
                        help="the tables to compare (config/game_tables.json's executable and first.lmt "
                             "tables), by name, comma-separated, or all")
    parser.add_argument("--tool", default=os.path.join(ROOT, "build", "units-only", "enemy_ai_lua"))
    args = parser.parse_args()

    names = Names(args.names)
    unconverted: list[str] = []
    notes: list[str] = []  # converted, with what the tool assumed
    header = (f"-- {args.title}, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own\n"
              "-- files: only the values the mod changes, named by file and number.\n\n")

    retail_files = disc_files(args.retail)
    mod_files = disc_files(args.mod)

    # Every retail record, for which records share a program (ai or own_ai).
    retail_records: dict[tuple, Record] = {}
    by_program: dict[bytes, list[tuple]] = defaultdict(list)
    for path, file in retail_files.items():
        for r in records_of(path, read(file)):
            key = (r.file, r.block, r.id)
            retail_records[key] = r
            by_program[r.data[STATS:]].append(key)

    # A record with the bytes of an earlier one in its file, under another id, is not
    # listed by --extract-scripts (extract_record keeps a file's first copy), so
    # patch.enemy cannot name it; the first copy's patch reaches it (the scope check below
    # reports a mod that parts them).
    first_in_file: dict[tuple, int] = {}
    copies: set[tuple] = set()
    for key, r in retail_records.items():
        first = first_in_file.setdefault((r.file, r.data), r.id)
        if first != r.id:
            copies.add(key)

    # Every other file the mod changes or adds, which this tool does not convert (models,
    # sound, the ship battles' rules), grouped by folder and kind; the executable and
    # first.lmt are compared below, table by table.
    table_names = FILE_TABLES if args.tables == "all" else [t for t in args.tables.split(",") if t]
    table_files = {LAYOUTS[t]["file"].lower() for t in table_names if LAYOUTS[t].get("source") == "file"}
    every_retail, every_mod = all_files(args.retail), all_files(args.mod)
    skipped: dict[str, list[int]] = defaultdict(lambda: [0, 0])
    # The ship battles' rule files the disc also has become ships/<route>.lua below.
    ship_files = {path: file for path, file in every_mod.items()
                  if re.fullmatch(r"field/r\d+[a-z]?\.tec", path) and path in every_retail
                  and read(file) != read(every_retail[path])}
    for path, file in every_mod.items():
        if path in mod_files or path in table_files or path in ship_files or path.endswith(("main.dol", "start.dol")):
            continue
        if path not in every_retail:
            group = skipped[f"{path.rsplit('/', 1)[0] if '/' in path else '.'}/*.{path.rsplit('.', 1)[-1]}"]
            group[1] += 1
        elif os.path.getsize(file) != os.path.getsize(every_retail[path]) or read(file) != read(every_retail[path]):
            group = skipped[f"{path.rsplit('/', 1)[0] if '/' in path else '.'}/*.{path.rsplit('.', 1)[-1]}"]
            group[0] += 1
    for group, (changed, new) in sorted(skipped.items()):
        counts = ", ".join(t for t in (f"{changed} changed" if changed else "", f"{new} new" if new else "") if t)
        unconverted.append(f"{group}: {counts}; this tool does not convert these")

    stats: dict[tuple, list[str]] = {}
    new_program: dict[tuple, bytes] = {}
    formations: dict[tuple[str, int], dict[int, str]] = {}  # (file, block or 0 for all) -> rows
    block_number: dict[tuple[str, str | None], int] = {}
    event_rows: dict[int, str] = {}
    for path, file in mod_files.items():
        if path not in retail_files:
            unconverted.append(f"{path}: not on your disc (a new file); not converted")
            continue
        old_data, new_data = read(retail_files[path]), read(file)
        if old_data == new_data:
            continue
        if path.endswith(".ect"):
            unconverted.append(f"{path}: encounter rates differ; this tool does not write them yet")
            continue
        if path.endswith(".dat") and len(new_data) < min(len(old_data), RECORD):
            # A record file cut short (Hard Mode 1.0's ebinit008 is 523 bytes): the game reads
            # whatever follows the file in memory there; the port keeps the disc's bytes.
            notes.append(f"{path}: the mod's file is {len(new_data)} bytes, short of a whole record "
                         f"({RECORD}); the disc's last {min(len(old_data), RECORD) - len(new_data)} byte(s) "
                         "are kept")
            new_data = new_data + old_data[len(new_data):RECORD]
        old_records = {(r.file, r.block, r.id): r for r in records_of(path, old_data)}
        for r in records_of(path, new_data):
            key = (r.file, r.block, r.id)
            if key not in old_records:
                unconverted.append(f"{r.file} enemy {r.id}{' in ' + r.block if r.block else ''}: not on your disc")
                continue
            old = old_records[key].data
            changes = field_changes(LAYOUTS["enemy"], old[:STATS], r.data[:STATS], names, labels=ENEMY_ARRAY_NAMES)
            if changes:
                stats[key] = changes
            if old[STATS:] != r.data[STATS:]:
                new_program[key] = r.data[STATS:]
        if path.endswith(".enp"):
            # Each encounter block's changed rows, by the block's number in the file (from 1,
            # counting the blocks with formations, as the port's scripts list them): the
            # world map's file has several, and a mod may change them differently.
            stem = path.rsplit(".", 1)[0]
            old_blocks = formations_of(path, old_data)
            new_blocks = dict(formations_of(path, new_data))
            per_block: list[dict[int, str]] = []
            for k, (member, before) in enumerate(old_blocks, 1):
                block_number[(stem, member)] = k
                rows = new_blocks.get(member, before)
                per_block.append({n: "{ " + " ".join(field_changes(LAYOUTS["formation"], before[n], rows[n], names))
                                  + " }" for n in range(min(len(before), len(rows))) if before[n] != rows[n]})
            if per_block and all(changes == per_block[0] for changes in per_block):
                formations[(stem, 0)] = per_block[0]
            else:
                for k, changes in enumerate(per_block, 1):
                    if changes:
                        formations[(stem, k)] = changes
        if path.endswith(".evp"):
            old_rows, new_rows = event_rows_of(old_data), event_rows_of(new_data)
            for n in range(EVENT_ROWS):
                if old_rows[n] != new_rows[n]:
                    event_rows[n] = "{ " + " ".join(field_changes(LAYOUTS["event_battle"], old_rows[n], new_rows[n],
                                                                  names)) + " }"

    # Programs: one ai for a program every record of which changes alike, else own_ai.
    labels: dict[bytes, str] = {}
    for key, program in new_program.items():
        labels.setdefault(program, f"p{len(labels)}")
    for key in list(new_program):
        old_program = retail_records[key].data[STATS:]
        labels.setdefault(old_program, f"p{len(labels)}")
    lua = programs_to_lua(args.tool, args.names, {label: data for data, label in labels.items()})
    ai: dict[tuple, tuple[str, str]] = {}
    shared_done: set[bytes] = set()
    for key, program in sorted(new_program.items(), key=lambda kv: kv[0][:1] + (kv[0][1] or "", kv[0][2])):
        old_program = retail_records[key].data[STATS:]
        if lua[labels[program]] == lua[labels[old_program]]:
            continue  # only bytes the walk never reaches
        sharers = by_program[old_program]
        alike = all(new_program.get(k) is not None and lua[labels[new_program[k]]] == lua[labels[program]]
                    for k in sharers)
        if alike:
            if old_program not in shared_done and key not in copies:
                shared_done.add(old_program)
                ai[key] = ("ai", lua[labels[program]])
        else:
            ai[key] = ("own_ai", lua[labels[program]])

    # Records the disc holds byte for byte alike in one kind of file reach each other's
    # stats and own_ai (skies_enemy_record_scope). Where the mod parts the field maps'
    # or battle files' copies, each copy's patch is for its own map or file (`here`); the
    # story battles' file holds its copies together, and they are reported.
    def own(k):
        return ai[k][1] if k in ai and ai[k][0] == "own_ai" else ""

    here: set[tuple] = set()
    scope: dict[tuple, list[tuple]] = defaultdict(list)
    for key, r in retail_records.items():
        scope[(r.data, r.where)].append(key)
    for (data, where), members in scope.items():
        if len(members) < 2 or len({(tuple(stats.get(k, [])), own(k)) for k in members}) < 2:
            continue
        if where in (IN_FIELD, IN_CONFIG):
            here.update(members)
        else:
            unconverted.append("records the disc holds alike in one kind of file, which the mod changes "
                               "differently (the port patches them as one): " +
                               ", ".join(f"{f}#{i}{'/' + b if b else ''}" for f, b, i in members))

    # Patches by file and id. A world-map file's blocks hold the same ids: one patch when
    # every block's copy changes alike, else one for each block that changes.
    by_id: dict[tuple, list[tuple]] = defaultdict(list)
    for key in retail_records:
        by_id[(key[0], key[2])].append(key)
    enemies: dict[tuple, tuple[list[str], tuple[str, str] | None]] = {}  # (file, id, option) -> entry
    for key in sorted(set(stats) | set(ai), key=lambda k: (k[0], k[2], k[1] or "")):
        if key in copies:
            continue
        file, block, rid = key
        entry = (stats.get(key, []), ai.get(key))
        siblings = [k for k in by_id[(file, rid)] if k not in copies]
        alike = all((stats.get(k, []), ai.get(k)) == entry for k in siblings)
        if key not in here and alike:
            enemies[(file, rid, "")] = entry
            continue
        # This copy alone: a shared program's ai still reaches every copy, so it goes in a
        # patch of its own; the stats and own_ai go to this map or block.
        if entry[1] and entry[1][0] == "ai":
            enemies[(file, rid, "")] = ([], entry[1])
            entry = (entry[0], None)
        if not entry[0] and not entry[1]:
            continue
        if block is None:
            option = "{ here = true }"
        elif (file, block) in block_number:
            option = f"{{ block = {block_number[(file, block)]} }}"
        else:
            unconverted.append(f"{file} enemy {rid} in {block}: its block has no formations, so a patch cannot "
                               "name it alone; not converted")
            continue
        enemies[(file, rid, option)] = entry

    os.makedirs(args.out, exist_ok=True)
    with open(os.path.join(args.out, "enemies.lua"), "w") as out:
        out.write(header)
        for (file, rid, option), (changes, program) in enemies.items():
            out.write(f"patch.enemy({lua_file_constant(file)}, {rid}, {{\n")
            if changes:
                out.write("  stats = {\n" + "".join(f"    {c}\n" for c in changes) + "  },\n")
            if program:
                out.write(f"  {program[0]} = {program[1]},\n")
            out.write(f"}}, {option})\n\n" if option else "})\n\n")
    if formations:
        with open(os.path.join(args.out, "formations.lua"), "w") as out:
            out.write(header)
            for (stem, k), rows in sorted(formations.items()):
                if not rows:
                    continue
                body = "".join(f"  [{n}] = {text},\n" for n, text in sorted(rows.items()))
                option = f", {{ block = {k} }}" if k else ""
                out.write(f"patch.formations({lua_file_constant(stem)}, {{\n{body}}}{option})\n\n")
    if event_rows:
        with open(os.path.join(args.out, "story_battles.lua"), "w") as out:
            out.write(header)
            body = "".join(f"  [{n}] = {text},\n" for n, text in sorted(event_rows.items()))
            out.write(f"patch.event_battles(files.battle.epevent, {{\n{body}}})\n")

    # The executable's tables.
    retail_dol_path = find_file(args.retail, "sys/main.dol")
    mod_dol_path = (args.region_dol[1] if args.region_dol else
                    find_file(args.mod, "sys/main.dol") or find_file(args.mod, "&&systemdata/Start.dol"))
    if retail_dol_path and mod_dol_path:
        retail_dol = open(retail_dol_path, "rb").read()
        mod_dol = open(mod_dol_path, "rb").read()
        region_old = open(args.region_dol[0], "rb").read() if args.region_dol else None
        tables = {}
        covered: list[tuple[int, int]] = []
        for name in table_names:
            layout = LAYOUTS[name]
            if layout.get("source") == "file":
                retail_file, mod_file = every_retail.get(layout["file"].lower()), every_mod.get(layout["file"].lower())
                if retail_file is None or mod_file is None or read(retail_file) == read(mod_file):
                    continue
                if region_old is not None:
                    unconverted.append(f"{name}: {layout['file']} is compared on your region's disc only; "
                                       "not converted")
                    continue
                entries = table_changes(name, read(retail_file), None, read(mod_file), names, unconverted)
            else:
                entries = table_changes(name, retail_dol, region_old, mod_dol, names, unconverted)
                at = dol_offset(retail_dol, int(layout["address"], 16), layout["record_size"] * layout["count"])
                covered.append((at, at + layout["record_size"] * layout["count"]))
                for start, end in description_ranges(layout, retail_dol) if region_old is None else []:
                    covered.append((start, max(end, start + len(c_text(mod_dol, start)) + 1)))
            if entries:
                tables[name] = entries
        # The same sections at the same places (a tool may pad the file's end, as Encore's
        # does): compare what the sections load, whatever the file's length.
        same_layout = len(mod_dol) >= 0x100 and mod_dol[:0x100] == retail_dol[:0x100]
        if region_old is None and same_layout:
            rules, ranges = rules_of(retail_dol, mod_dol, unconverted)
            covered += ranges
            if rules:
                with open(os.path.join(args.out, "rules.lua"), "w") as out:
                    out.write(header + "rules {\n" + "".join(f"  {k} = {v},\n" for k, v in sorted(rules.items()))
                              + "}\n")
            # What the tables compared do not cover: code, constants, text.
            outside = [i for start, end in sections_of(retail_dol) for i in range(start, min(end, len(mod_dol)))
                       if retail_dol[i] != mod_dol[i] and not any(a <= i < b for a, b in covered)]
            if outside:
                runs, start = [], outside[0]
                for prev, i in zip(outside, outside[1:] + [None]):
                    if i is None or i > prev + 16:
                        runs.append((start, prev))
                        start = i
                where = ", ".join(f"0x{address_of(retail_dol, a):08X}-0x{address_of(retail_dol, b):08X}"
                                  for a, b in runs[:12])
                unconverted.append(f"the executable: {len(outside)} bytes outside the tables compared differ, in "
                                   f"{len(runs)} places ({where}{', ...' if len(runs) > 12 else ''}): code, "
                                   "constants or text this tool does not convert")
        elif region_old is None:
            unconverted.append("the executable: the mod's lays out its sections otherwise than yours; only the "
                               "tables were compared")
        if tables:
            os.makedirs(os.path.join(args.out, "tables"), exist_ok=True)
            for name, entries in tables.items():
                with open(os.path.join(args.out, "tables", f"{name}.lua"), "w") as out:
                    out.write(header + "return {\n" + f"  {name} = {{\n" + "\n".join(entries) + "\n  },\n}\n")

    # The ship battles' rules: the mod's rules, found by your disc's file's fingerprint
    # (ship-api.md), so the battle plays them where it would have played the disc's.
    if ship_files:
        turns = programs_to_lua(args.tool, args.names, {path.rsplit("/", 1)[1][:-4]: read(file)
                                                         for path, file in sorted(ship_files.items())}, ship=True)
        os.makedirs(os.path.join(args.out, "ships"), exist_ok=True)
        for path, file in sorted(ship_files.items()):
            route = path.rsplit("/", 1)[1][:-4]
            old, new = read(every_retail[path]), read(file)
            rows_old, rows_new = (len(old) - 4) // 80, (len(new) - 4) // 80
            if rows_old != rows_new:
                notes.append(f"{path}: the mod's rules have {rows_new} turns, your disc's {rows_old}")
            with open(os.path.join(args.out, "ships", f"{route}.lua"), "w") as out:
                out.write(header + "ship_ai {\n"
                          f"  source = {{ program = 0x{fnv64(old):016X} }},  -- your disc's {path}\n"
                          f"  turns = {turns[route]},\n}}\n")

    with open(os.path.join(args.out, "UNCONVERTED.txt"), "w") as out:
        out.write("".join(f"{line}\n" for line in unconverted) or "Everything converted.\n")
        if notes:
            out.write("\nConverted, with these assumptions:\n" + "".join(f"{line}\n" for line in notes))
    print(f"{len(enemies)} enemies ({sum(1 for v in enemies.values() if v[1] and v[1][0] == 'ai')} ai, "
          f"{sum(1 for v in enemies.values() if v[1] and v[1][0] == 'own_ai')} own_ai), "
          f"{sum(len(r) for r in formations.values())} formations, {len(event_rows)} story-battle rows")
    for line in unconverted + notes:
        print("  " + line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
