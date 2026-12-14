#!/usr/bin/env python3
"""The European disc's language layer, read from the player's own discs (decision 0046).

The European disc (GEAP8P) is the US game with a language layer added: four string tables
(english.sot, french.sot, german.sot, spanish.sot) in place of strings the US executable
holds, field scripts that carry all four languages, FontData.EU, and per-language copies of
the files with text drawn into them. This reads that layer and compares it with the US disc.
Everything it reads and writes comes from the player's discs and stays under build/;
nothing it writes may be committed.

  tables   <file.sot>
      The file's tables: name, string count and bytes, in file order.
  dump     --eu <extracted dir> [-o build/language]
      Every language's tables as UTF-8 JSON (<language>.json: {table: [strings]}).
  map      --us <extracted dir> --eu <extracted dir> [-o build/language/sot_map.json]
      Where each english.sot table lives in the US executable: each string is looked up
      among the US main.dol's strings (byte for byte, then with the US Shift-JIS
      punctuation read as the European single bytes), and the strings found are attributed
      to the decomp's symbols (config/GEAE8P/symbols.txt, named through config/names.json),
      as are the pointer tables that point at them. The summary prints one line per table.
  classify --us <extracted dir> --eu <extracted dir> [-o build/language/classify.json]
      The files the European disc changes, sorted into what changed: model files by their
      texture archive (which textures), their records, or the rest; other files by whether
      the changed bytes are text. Also the European files the US disc does not have, with
      the US file each one translates by the f/g/s suffix rule. --only field,bchara limits
      it to those folders (the default: the field and battle-character files).

An extracted dir holds the disc's files as the disc lays them out, with main.dol in sys/
(Dolphin's "Extract Entire Disc") or beside the folders.

.sot (little-endian, unlike the rest of the disc): u32 table count, u32 file size, 8 zero
bytes, then 48-byte entries {char name[32]; u32 offset; u32 -1; u16 string count; u16 -1; u32 bytes},
each table's strings NUL-terminated one after another from its offset.
"""

from __future__ import annotations

import argparse
import bisect
import json
import os
import re
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "models"))
sys.path.insert(0, str(ROOT / "tools" / "port"))

LANGUAGES = ("english", "french", "german", "spanish")
SOT_HEADER = 16
SOT_ENTRY = 48

# The US text's Shift-JIS punctuation, as the European text writes the same character
# (Windows-1252). Found in the US executable's strings and the scripts (dialogue_log.cpp's
# table names them); used only to match strings, never to convert the game's text.
SHIFT_JIS_AS_1252 = {
    0x8140: b" ", 0x8141: b",", 0x8142: b".", 0x8146: b":", 0x8147: b";", 0x8148: b"?",
    0x8149: b"!", 0x815B: b"\x96", 0x815C: b"\x97", 0x815D: b"-", 0x815E: b"/",
    0x8160: b"~", 0x8163: b"\x85", 0x8165: b"\x91", 0x8166: b"\x92", 0x8167: b"\x93",
    0x8168: b"\x94", 0x8169: b"(", 0x816A: b")", 0x816D: b"[", 0x816E: b"]",
    0x8173: b"\xab", 0x8174: b"\xbb", 0x817B: b"+", 0x817C: b"-", 0x8181: b"=",
    0x8183: b"<", 0x8184: b">", 0x818F: b"\\", 0x8190: b"$", 0x8193: b"%", 0x8195: b"&",
    0x8196: b"*", 0x8197: b"@",
}


class Malformed(Exception):
    pass


@dataclass
class Table:
    name: str
    offset: int
    strings: list[bytes]
    size: int


def read_sot(data: bytes) -> list[Table]:
    """The tables of a .sot file, in file order."""
    if len(data) < SOT_HEADER:
        raise Malformed("shorter than its header")
    count, size = struct.unpack_from("<II", data, 0)
    if size != len(data):
        raise Malformed(f"says it is {size} bytes, is {len(data)}")
    if SOT_HEADER + count * SOT_ENTRY > len(data):
        raise Malformed(f"{count} tables do not fit")
    tables = []
    for i in range(count):
        at = SOT_HEADER + i * SOT_ENTRY
        raw_name = data[at:at + 32]
        offset, minus1, strings, minus1b, nbytes = struct.unpack_from("<IIHHI", data, at + 32)
        name = raw_name.split(b"\0", 1)[0].decode("latin-1")
        if minus1 != 0xFFFFFFFF or minus1b != 0xFFFF:
            raise Malformed(f"table {i} ({name}): its -1 words are {minus1:#x} and {minus1b:#x}")
        if offset + nbytes > len(data):
            raise Malformed(f"table {name}: {nbytes} bytes at {offset:#x} run past the end")
        body = data[offset:offset + nbytes]
        parts = body.split(b"\0")
        if len(parts) < strings + 1 or any(parts[strings:]):
            raise Malformed(f"table {name}: {strings} strings, the bytes hold {len(parts) - 1}")
        tables.append(Table(name, offset, parts[:strings], nbytes))
    return tables


def text(raw: bytes) -> str:
    """European text as Unicode: Windows-1252, its five unassigned bytes as Latin-1."""
    out = []
    for b in raw:
        try:
            out.append(bytes([b]).decode("cp1252"))
        except UnicodeDecodeError:
            out.append(chr(b))
    return "".join(out)


# --- discs ------------------------------------------------------------------------------------


def find_file(root: Path, relative: str) -> Path | None:
    """`relative` under `root`, or under `root`/files (Dolphin's Extract Entire Disc puts the
    disc's files there, beside sys/), matching each part's case as the disc's file system
    does."""
    found = _find_file(root, relative)
    if found is None and relative.strip("/").split("/")[0].lower() not in ("sys", "files"):
        files = _find_file(root, "files")
        if files is not None and files.is_dir():
            found = _find_file(files, relative)
    return found


def _find_file(root: Path, relative: str) -> Path | None:
    here = root
    for part in relative.strip("/").split("/"):
        if not here.is_dir():
            return None
        match = next((p for p in here.iterdir() if p.name.lower() == part.lower()), None)
        if match is None:
            return None
        here = match
    return here


def main_dol(root: Path) -> bytes:
    for candidate in ("sys/main.dol", "main.dol", "&&systemdata/Start.dol"):
        path = _find_file(root, candidate)
        if path is not None and path.is_file():
            return path.read_bytes()
    raise SystemExit(f"{root}: no main.dol (looked in sys/ and beside the folders)")


def dol_sections(dol: bytes) -> list[tuple[int, int, int, bool]]:
    """(file offset, address, size, is text) of each non-empty DOL section."""
    offsets = struct.unpack_from(">18I", dol, 0)
    addresses = struct.unpack_from(">18I", dol, 0x48)
    sizes = struct.unpack_from(">18I", dol, 0x90)
    return [(o, a, s, k < 7) for k, (o, a, s) in enumerate(zip(offsets, addresses, sizes)) if s]


def dol_strings(dol: bytes, minimum: int = 1) -> dict[bytes, list[int]]:
    """Every NUL-terminated run of non-control bytes in the data sections, by its bytes:
    the addresses it starts at. A string's tail is not listed on its own."""
    found: dict[bytes, list[int]] = {}
    for offset, address, size, is_text in dol_sections(dol):
        if is_text:
            continue
        body = dol[offset:offset + size]
        for m in re.finditer(rb"[\x09\x0a\x20-\xff]+(?=\x00)", body):
            if len(m.group()) >= minimum and (m.start() == 0 or body[m.start() - 1] == 0):
                found.setdefault(m.group(), []).append(address + m.start())
    return found


def dol_pointers(dol: bytes, targets: set[int]) -> dict[int, list[int]]:
    """For each target address, the addresses of the aligned data words that hold it."""
    found: dict[int, list[int]] = {}
    for offset, address, size, is_text in dol_sections(dol):
        if is_text:
            continue
        for k in range(0, size - 3, 4):
            (word,) = struct.unpack_from(">I", dol, offset + k)
            if word in targets:
                found.setdefault(word, []).append(address + k)
    return found


def as_1252(raw: bytes) -> bytes:
    """US text with its Shift-JIS punctuation as the European bytes; other double-byte
    codes stay as they are."""
    out = bytearray()
    k = 0
    while k < len(raw):
        b = raw[k]
        if 0x81 <= b <= 0x98 and k + 1 < len(raw):
            code = b << 8 | raw[k + 1]
            out += SHIFT_JIS_AS_1252.get(code, raw[k:k + 2])
            k += 2
        else:
            out.append(b)
            k += 1
    return bytes(out)


class Symbols:
    """The decomp's symbols (config/GEAE8P/symbols.txt), named through config/names.json."""

    LINE = re.compile(r"^(\S+) = \.(\w+):0x([0-9A-Fa-f]+); //.*?(?:size:0x([0-9A-Fa-f]+))?(?:\s|$)")

    def __init__(self, path: Path | None = None, names: Path | None = None):
        if path is None:
            path = ROOT / "extern/skiesrebuilt-direct/config/GEAE8P/symbols.txt"
            try:
                import names as names_module
                path = names_module.decomp_symbols_txt()
            except Exception:  # an old checkout without decomp_names: the submodule as it is
                pass
        data_names = {}
        table = names or ROOT / "config/names.json"
        if table.exists():
            data_names = {int(k, 16): v["name"] for k, v in json.loads(table.read_text())["data"].items()}
        rows = []
        for line in path.read_text().splitlines():
            m = self.LINE.match(line)
            if m:
                address = int(m.group(3), 16)
                size = int(m.group(4), 16) if m.group(4) else 0
                rows.append((address, size, data_names.get(address, m.group(1))))
        rows.sort()
        self.rows = rows
        self.starts = [r[0] for r in rows]

    def at(self, address: int) -> tuple[str, int] | None:
        """(symbol, offset in it) for an address inside a symbol of known size."""
        k = bisect.bisect_right(self.starts, address) - 1
        if k < 0:
            return None
        start, size, name = self.rows[k]
        if size and address >= start + size:
            return None
        return name, address - start


# --- map --------------------------------------------------------------------------------------


@dataclass
class TableMap:
    table: str
    count: int
    exact: int = 0
    punctuation: int = 0
    empty: int = 0
    unmatched: int = 0
    string_symbols: dict[str, int] = field(default_factory=dict)
    pointer_symbols: dict[str, int] = field(default_factory=dict)
    entries: list[dict] = field(default_factory=list)


def map_tables(english: list[Table], dol: bytes, symbols: Symbols) -> list[TableMap]:
    strings = dol_strings(dol)
    punctuated: dict[bytes, list[int]] = {}
    for raw, addresses in strings.items():
        converted = as_1252(raw)
        if converted != raw:
            punctuated.setdefault(converted, []).extend(addresses)
    maps = []
    found_addresses: set[int] = set()
    for table in english:
        tm = TableMap(table.name, len(table.strings))
        for index, raw in enumerate(table.strings):
            entry = {"index": index}
            if not raw:
                tm.empty += 1
                entry["match"] = "empty"
            elif raw in strings:
                tm.exact += 1
                entry["match"] = "exact"
                entry["addresses"] = strings[raw]
            elif raw in punctuated:
                tm.punctuation += 1
                entry["match"] = "punctuation"
                entry["addresses"] = punctuated[raw]
            else:
                tm.unmatched += 1
                entry["match"] = "none"
            for address in entry.get("addresses", []):
                found_addresses.add(address)
                where = symbols.at(address)
                name = where[0] if where else f"{address:08X}"
                tm.string_symbols[name] = tm.string_symbols.get(name, 0) + 1
            tm.entries.append(entry)
        maps.append(tm)
    pointers = dol_pointers(dol, found_addresses)
    for tm in maps:
        for entry in tm.entries:
            for address in entry.get("addresses", []):
                for holder in pointers.get(address, []):
                    where = symbols.at(holder)
                    name = where[0] if where else f"{holder:08X}"
                    entry.setdefault("pointers", []).append(
                        {"symbol": name, "offset": where[1] if where else 0, "address": f"{holder:08X}"})
                    tm.pointer_symbols[name] = tm.pointer_symbols.get(name, 0) + 1
            if "addresses" in entry:
                entry["addresses"] = [f"{a:08X}" for a in entry["addresses"]]
    return maps


def top(counts: dict[str, int], n: int = 3) -> str:
    items = sorted(counts.items(), key=lambda kv: (-kv[1], kv[0]))
    shown = ", ".join(f"{name} ({count})" for name, count in items[:n])
    return shown + (f", +{len(items) - n} more" if len(items) > n else "")


# --- classify ---------------------------------------------------------------------------------


def unpack(data: bytes) -> bytes:
    import ninja
    return ninja.aklz(data)


def differing_ranges(a: bytes, b: bytes, gap: int = 16) -> list[tuple[int, int]]:
    """[start, end) ranges where a and b differ, over their common length, merged across
    gaps of fewer than `gap` equal bytes; a length difference is one range at the end."""
    ranges: list[list[int]] = []
    n = min(len(a), len(b))
    k = 0
    while k < n:
        if a[k] != b[k]:
            if ranges and k - ranges[-1][1] < gap:
                ranges[-1][1] = k + 1
            else:
                ranges.append([k, k + 1])
        k += 1
    if len(a) != len(b):
        ranges.append([n, max(len(a), len(b))])
    return [(s, e) for s, e in ranges]


TEXT_RUN = re.compile(rb"[\x20-\x7e\x80-\xff]{4,}")


def text_runs(data: bytes, start: int, end: int) -> list[str]:
    """The text-like runs (4+ printable bytes with a letter) that overlap [start, end)."""
    lo = max(0, start - 64)
    out = []
    for m in TEXT_RUN.finditer(data, lo, min(len(data), end + 64)):
        if m.end() > start and m.start() < end and re.search(rb"[A-Za-z\xc0-\xff]{3}", m.group()):
            out.append(text(m.group()))
    return out


def classify_model(us: bytes, eu: bytes) -> dict | None:
    import ninja
    try:
        a = ninja.ModelFile(us)
        b = ninja.ModelFile(eu)
    except Exception:
        return None
    if not a.textures and not b.textures and not a.records:
        return None
    ta = {t.name.lower(): t for t in a.textures}
    tb = {t.name.lower(): t for t in b.textures}
    changed = sorted(n for n in ta.keys() & tb.keys() if ta[n].image != tb[n].image)
    resized = sorted(n for n in changed if (ta[n].width, ta[n].height) != (tb[n].width, tb[n].height))
    added = sorted(tb.keys() - ta.keys())
    removed = sorted(ta.keys() - tb.keys())
    names_a = [r.name for r in a.records]
    names_b = [r.name for r in b.records]
    moved = sorted({r.name for r, s in zip(a.records, b.records)
                    if (r.position, r.rotation, r.scale) != (s.position, s.rotation, s.scale)})
    texture_start = lambda data: struct.unpack_from(">I", data, 0x10)[0] if len(data) >= 0x14 else len(data)
    head_a, head_b = us[:texture_start(us) or len(us)], eu[:texture_start(eu) or len(eu)]
    rest = "same" if head_a == head_b else ("same size" if len(head_a) == len(head_b) else
                                            f"{len(head_b) - len(head_a):+d} bytes")
    kinds = []
    if changed or added or removed:
        kinds.append("textures")
    if names_a != names_b or moved:
        kinds.append("records")
    if rest != "same" and not (names_a != names_b or moved):
        kinds.append("model data")
    return {
        "kind": "+".join(kinds) or "texture archive layout",
        "textures_changed": changed, "textures_resized": resized,
        "textures_added": added, "textures_removed": removed,
        "records": {"us": len(names_a), "eu": len(names_b),
                    "added": sorted(set(names_b) - set(names_a)),
                    "removed": sorted(set(names_a) - set(names_b)), "moved": moved},
        "before_textures": rest,
    }


def classify_bytes(us: bytes, eu: bytes) -> dict:
    ranges = differing_ranges(us, eu)
    runs_us, runs_eu = [], []
    for s, e in ranges[:64]:
        runs_us += text_runs(us, s, e)
        runs_eu += text_runs(eu, s, e)
    changed_text = [r for r in runs_eu if r not in runs_us]
    span = sum(e - s for s, e in ranges)
    kind = "text" if changed_text and span <= 64 * max(1, len(changed_text)) else "data"
    return {"kind": kind, "ranges": len(ranges), "bytes": span,
            "first": f"{ranges[0][0]:#x}" if ranges else None,
            "text_us": runs_us[:12], "text_eu": changed_text[:12]}


SUFFIX = re.compile(r"^(?P<stem>.+?)(?P<lang>[fgs])(?P<ext>\.[^.]+)$", re.I)


def list_files(root: Path, folders: list[str]) -> dict[str, Path]:
    out = {}
    for folder in folders:
        base = find_file(root, folder)
        if base is not None and base.parent.name.lower() == "files" and base.parent.parent == root:
            root_of_files = base.parent
        else:
            root_of_files = root
        if base is None:
            continue
        for dirpath, _, files in os.walk(base):
            for name in files:
                path = Path(dirpath) / name
                out[str(path.relative_to(root_of_files)).replace(os.sep, "/").lower()] = path
    return out


def classify(us_root: Path, eu_root: Path, folders: list[str]) -> dict:
    us = list_files(us_root, folders)
    eu = list_files(eu_root, folders)
    report: dict = {"changed": {}, "eu_only": {}, "us_only": sorted(us.keys() - eu.keys())}
    for rel in sorted(us.keys() & eu.keys()):
        a, b = us[rel].read_bytes(), eu[rel].read_bytes()
        if a == b:
            continue
        ua, ub = unpack(a), unpack(b)
        if ua == ub:
            report["changed"][rel] = {"kind": "packing only", "us": len(a), "eu": len(b)}
            continue
        entry = None
        if rel.endswith((".mld",)):
            entry = classify_model(ua, ub)
        if entry is None:
            entry = classify_bytes(ua, ub)
        entry.update({"us": len(ua), "eu": len(ub)})
        report["changed"][rel] = entry
    for rel in sorted(eu.keys() - us.keys()):
        m = SUFFIX.match(rel)
        base = f"{m.group('stem')}{m.group('ext')}" if m else None
        report["eu_only"][rel] = {"translates": base if base in us else None,
                                  "language": {"f": "french", "g": "german", "s": "spanish"}[
                                      m.group("lang").lower()] if m and base in us else None}
    return report


def summarise(report: dict) -> str:
    kinds: dict[str, list[str]] = {}
    for rel, entry in report["changed"].items():
        kinds.setdefault(entry["kind"], []).append(rel)
    lines = [f"{len(report['changed'])} files differ, {len(report['eu_only'])} only on the European disc, "
             f"{len(report['us_only'])} only on the US disc"]
    for kind, files in sorted(kinds.items(), key=lambda kv: -len(kv[1])):
        shown = ", ".join(Path(f).name for f in files[:6])
        lines.append(f"  {kind}: {len(files)} ({shown}{', ...' if len(files) > 6 else ''})")
    translated = [r for r, e in report["eu_only"].items() if e["translates"]]
    lines.append(f"  European-only files that translate a US file by suffix: {len(translated)} "
                 f"of {len(report['eu_only'])}")
    return "\n".join(lines)


# --- commands ---------------------------------------------------------------------------------


def sot_path(root: Path, language: str) -> Path:
    path = find_file(root, f"{language}.sot")
    if path is None:
        raise SystemExit(f"{root}: no {language}.sot (is it the European disc, GEAP8P?)")
    return path


def command_tables(args) -> int:
    tables = read_sot(Path(args.file).read_bytes())
    for t in tables:
        print(f"{t.name:32} {len(t.strings):5} strings {t.size:7} bytes")
    print(f"{len(tables)} tables, {sum(len(t.strings) for t in tables)} strings")
    return 0


def command_dump(args) -> int:
    out = Path(args.output)
    out.mkdir(parents=True, exist_ok=True)
    for language in LANGUAGES:
        tables = read_sot(sot_path(Path(args.eu), language).read_bytes())
        doc = {t.name: [text(s) for s in t.strings] for t in tables}
        (out / f"{language}.json").write_text(json.dumps(doc, ensure_ascii=False, indent=1) + "\n")
        print(f"{language}: {len(tables)} tables, {sum(len(t.strings) for t in tables)} strings")
    return 0


def command_map(args) -> int:
    english = read_sot(sot_path(Path(args.eu), "english").read_bytes())
    maps = map_tables(english, main_dol(Path(args.us)), Symbols())
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps([tm.__dict__ for tm in maps], indent=1) + "\n")
    totals = [0, 0, 0, 0, 0]
    for tm in maps:
        totals = [x + y for x, y in zip(totals, (tm.count, tm.exact, tm.punctuation, tm.unmatched, tm.empty))]
        print(f"{tm.table:24} {tm.count:4}: {tm.exact:4} exact {tm.punctuation:3} punct {tm.unmatched:4} none"
              f" | in {top(tm.string_symbols) or '-'} | pointed to from {top(tm.pointer_symbols) or '-'}")
    print(f"{len(maps)} tables, {totals[0]} strings: {totals[1]} found byte for byte, {totals[2]} with the "
          f"punctuation read across, {totals[3]} not found, {totals[4]} empty; written to {out}")
    return 0


def command_classify(args) -> int:
    report = classify(Path(args.us), Path(args.eu), args.only.split(","))
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, ensure_ascii=False, indent=1) + "\n")
    print(summarise(report))
    print(f"written to {out}")
    return 0


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("tables")
    p.add_argument("file")
    p.set_defaults(run=command_tables)
    p = sub.add_parser("dump")
    p.add_argument("--eu", required=True)
    p.add_argument("-o", "--output", default=str(ROOT / "build/language"))
    p.set_defaults(run=command_dump)
    p = sub.add_parser("map")
    p.add_argument("--us", required=True)
    p.add_argument("--eu", required=True)
    p.add_argument("-o", "--output", default=str(ROOT / "build/language/sot_map.json"))
    p.set_defaults(run=command_map)
    p = sub.add_parser("classify")
    p.add_argument("--us", required=True)
    p.add_argument("--eu", required=True)
    p.add_argument("--only", default="field,bchara")
    p.add_argument("-o", "--output", default=str(ROOT / "build/language/classify.json"))
    p.set_defaults(run=command_classify)
    args = parser.parse_args(argv)
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
