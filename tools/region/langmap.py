#!/usr/bin/env python3
"""French, German and Spanish menu and battle text over the US executable's (decision 0049).

The European disc keeps its executable's text in four string tables, english.sot to
spanish.sot: the same tables, with the same strings at the same places, in each language.
This tool works out which table string each US string is, by its English text, and writes a
map (config/regions/GEAP8P-strings.json: addresses, table names and indices, no text) that
the loader (src/formats/region_text.c) applies to the US data before the game reads it,
with the chosen language's table:

    langmap.py generate --us <US main.dol> --eu <extracted EU disc> [--out ...] [--report ...]
    langmap.py check --us <US main.dol> --eu <extracted EU disc> [--out ...]
    langmap.py mods --us <US main.dol> --eu <extracted EU disc> [--out ...]

The map holds:

- `texts` [table, index, flags]: a string of the tables; flag 1 turns the table's
  backslash-n into the newline the menus read, flag 2 drops the spaces that end a name. Or ["", French, Spanish, German, 0]: a string
  the European executable holds itself, one address a language.
- `strings` [US address, room, text]: the US string at that address becomes `text`. It goes in
  place when it fits `room` bytes with its NUL (the rest is zeroed), or else into the extension
  block, where the port's code finds it through skies_language_string at each read site.
- `pointers` [US address, text]: a US pointer word that now points at `text`, wherever it
  went. Two words that share one pooled US string can so take different translations.
- `formats` and `longest`, for text no one checked (decision 0058): the printf conversions of
  each text whose English has any, and for each text the longest it is in French, German and
  Spanish, in bytes, which the code that copies it is known to hold. `mods` works these two out
  again without touching the rest.
- `excluded` [US address, reason]: English text left as it is, and why.
- `result_sha1`: for each language, the SHA-1 of the US data sections and the extension block
  as the loader builds them, over the US disc's executable and over the one rebuilt from the
  European disc alone (decision 0047). The loader refuses anything else and plays the menus in
  English.

How a string is matched: by its text (`normal`); a pointer table's words that line up with a
string table's indices settle which of several equal strings it is, and which string a
reworded one is (`table_lines`); the record tables line up by record. What is left is in
CHOSEN, each with its reason, or is reported.
"""
from __future__ import annotations

import argparse
import bisect
import collections
import difflib
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dolmap  # noqa: E402
import textmap  # noqa: E402

REPO_ROOT = dolmap.REPO_ROOT
# printf conversions; "50% chance" is not one (textmap's takes its space for a flag).
FORMAT_RE = re.compile(rb"%[-+#0]*[0-9]*(?:\.[0-9]+)?[hl]*[diouxXfsc]")
LANGUAGES = ("french", "spanish", "german")  # by script byte 87: 1, 2, 3
CODES = {"french": "fr", "spanish": "es", "german": "de"}
EXTENSION_BASE = textmap.EXTENSION_BASE
CODE_FILES = {CODES[language]: f"{language}.sot" for language in LANGUAGES}
SECTIONS = (".rodata", ".data", ".sdata", ".sdata2")

# The record tables: (config/names.json name, string table, stride, bytes of the name field).
RECORDS = [
    ("enemy_moves", "EnspatkDataTable", 0x24, 0x14),
    ("weapon_records", "WeaponDataTable", 0x20, 0x11),
    ("armor_records", "ArmorDataTable", 0x28, 0x11),
    ("accessory_records", "AccessDataTable", 0x28, 0x11),
    ("item_records", "IppanItemDataTable", 0x24, 0x11),
    ("key_item_records", "ClearItemDataTable", 0x16, 0x11),
    ("magic_records", "MagicDataTable", 0x30, 0x11),
    ("vyse_titles", "OtokogiDataTable", 0x22, 0x18),
    ("ship_cannon_records", "ShipWeaponParamP", 0x24, 0x11),
    ("ship_accessory_records", "ShipAccessParamP", 0x28, 0x11),
    ("ship_item_records", "ShipItemParamP", 0x24, 0x11),
    ("crew_records", "ShipCrewParamP", 0x24, 0x11),
    ("ship_templates", "EnShipInitParamP", 0x78, 0x14),
    ("ship_presets", "PlShipInitParamP", 0x64, 0x14),
    ("quest_log_entries", "ln_chara", 0x28, 0x20),
]

# Strings the rules below cannot settle: US address -> (table, index), read where the US code
# draws each.
CHOSEN: dict[int, tuple[str, int]] = {
    # The battle's command names (lbl_802B0C10), reworded or padded another way there.
    0x802B0C2C: ("sotBtlPCAction", 2),
    0x802B0C3C: ("sotBtlPCAction", 5),
    0x802B0C5C: ("sotBtlPCAction", 8),
    0x80348A78: ("sotBtlPCAction", 4),
    # The options' On and Off, and the sound of the Dreamcast's memory unit.
    0x802B4540: ("OptionData", 9),
    0x802B454C: ("OptionData", 10),
    0x802B4588: ("OptionData", 12),
    0x802B4594: ("OptionData", 15),
    0x802B48CC: ("VMRESULT_TITLE", 5),     # node_sequence_panel.c, the memory unit's results
    0x802E8F69: ("RIDE_ONOFF", 1),         # node_label.c, the crew list
    # The field menu's item and equipment lists (node_status_panel.c, node_command_list.c).
    0x802EBB20: ("NO_EQUIP", 1),
    0x802EBB34: ("NO_EQUIP", 1),
    0x802EBB48: ("NO_EQUIP", 2),
    0x802EE634: ("cardmsgtbl", 0),         # the shop's blank item row (item_data_row)
    0x803467E8: ("WmemTbl", 0),            # save_menu_display.c's title
    # The save file list's rows (save_display_draw_slot_row_text), which the tables word another way.
    # The European program holds the US wording at the same indices (its pointers at 0x80349ED0).
    0x802EBE40: ("WmemTbl", 6),
    0x802EBE4C: ("WmemTbl", 7),
    0x802EBE64: ("WmemTbl", 8),
    0x802EBE94: ("WmemTbl", 10),
    # Reworded: the poster of the false Vyse (after the eight names in the European program, too),
    # and what the guild has heard of one discovery, between the answers 209 and 211.
    0x802B8F70: ("wanted_name", 8),
    0x802C1B0C: ("guildMsgTbl", 210),
}

# Pointer words to one pooled US string whose table strings differ: the shop records 31 and 32,
# both "Bazra's Weapons" here, are his weapons and his items.
CHOSEN_POINTERS: dict[int, tuple[str, int]] = {
    0x802ECD3C: ("shopDataBaseTbl", 31),
    0x802ECDA4: ("shopDataBaseTbl", 32),
}


def normal(b: bytes) -> bytes:
    """A string as the tables would write it: Windows-1252 for the Shift-JIS punctuation,
    newlines as a backslash and an n, and no padding round a centred name."""
    for a, c in ((b"\x81\x63", b"\x85"), (b"\n", b"\\n"), (b"\x81\x40", b" "), (b"\x81\x75", b'"'),
                 (b"\x81\x76", b'"'), (b"\x81\x7e", b"x"), (b"\x81\x66", b"'"), (b"\x81\x68", b'"'),
                 (b"\x81\x67", b'"'), (b"\x81\x49", b"!"), (b"\x81\x48", b"?"),
                 (b"\x81\x73", b"\xab"), (b"\x81\x74", b"\xbb")):
        b = b.replace(a, c)
    return b


def likeness(a: bytes, b: bytes) -> float:
    return difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()


def table_lines(words: list[tuple[int, list[tuple[str, int]]]]) -> list[tuple[str, int, int, int]]:
    """The straight lines (table, step, offset, support) through a pointer table: its word k
    holds the string table's string i where i * step == k + offset. `words` is (k, the strings
    the word's text may be); a line needs three words of different strings."""
    votes = collections.defaultdict(set)
    for k, found in words:
        for table, i in found:
            for step in range(1, 17):
                votes[table, step, i * step - k].add(i)
    lines = [(t, s, o, len(hits)) for (t, s, o), hits in votes.items() if len(hits) >= 3]
    return sorted(lines, key=lambda line: (-line[3], line[1]))


def read_disc(root: Path):
    """The European disc's executable and string tables, {language: {table: strings}}."""
    eu = dolmap.Dol((root / "sys/main.dol").read_bytes())
    eu.english_sha1 = hashlib.sha1((root / "files/english.sot").read_bytes()).hexdigest()
    tables = {language: dict(dolmap.read_sot((root / f"files/{language}.sot").read_bytes()))
              for language in ("english", *LANGUAGES)}
    return eu, tables


def us_sections(us: dolmap.Dol) -> dict[int, bytearray]:
    return {s.address: bytearray(us.data[s.offset:s.offset + s.size]) for s in us.initialized()}


def pieces_text(eu: dolmap.Dol, pieces) -> bytes:
    return b"".join(eu.bytes_at(a, n) for a, n in pieces)


def text_bytes(the_map: dict, n: int, language: str, eu: dolmap.Dol, tables) -> bytes:
    table, index, flags = the_map["texts"][n]
    if table == "":
        which = LANGUAGES.index(language)
        return pieces_text(eu, [(a, size) for text, lang, a, size in the_map["pieces"] if text == n and lang == which])
    text = tables[language][table][index]
    text = text.replace(b"\\n", b"\n") if flags & 1 else text
    return text.rstrip(b" ") if flags & 2 else text


def apply(the_map: dict, sections: dict[int, bytearray], eu: dolmap.Dol, tables, language: str):
    """What the loader does (region_text.c): the patched sections, the extension block, and
    the strings that moved into it {US address: extension address}."""
    sections = {a: bytearray(b) for a, b in sections.items()}
    block, place, moved = bytearray(), {}, {}
    starts = sorted(sections)

    def put(address: int, data: bytes) -> None:
        base = starts[bisect.bisect_right(starts, address) - 1]
        assert address - base + len(data) <= len(sections[base]), hex(address)
        sections[base][address - base:address - base + len(data)] = data

    def extend(n: int, text: bytes) -> int:
        at = EXTENSION_BASE + len(block)
        block.extend(text + b"\0")
        block.extend(bytes(-len(block) & 3))
        place[n] = at
        return at

    for address, room, n in the_map["strings"]:
        text = text_bytes(the_map, n, language, eu, tables)
        if len(text) < room:
            put(address, text + bytes(room - len(text)))
            place.setdefault(n, address)
        else:
            moved[address] = place[n] if place.get(n, 0) >= EXTENSION_BASE else extend(n, text)
    for address, n in the_map["pointers"]:
        if n not in place:
            extend(n, text_bytes(the_map, n, language, eu, tables))
        put(address, struct.pack(">I", place[n]))
    return sections, block, moved


def result_sha1(sections: dict[int, bytearray], block: bytearray) -> str:
    sha = hashlib.sha1()
    for address in sorted(sections):
        sha.update(sections[address])
    sha.update(block)
    return sha.hexdigest()


def longest(the_map: dict, eu: dolmap.Dol, tables) -> list[int]:
    """For each text, its longest translation in bytes."""
    return [max(len(text_bytes(the_map, n, language, eu, tables)) for language in LANGUAGES)
            for n in range(len(the_map["texts"]))]


def formats(the_map: dict, us: dolmap.Dol) -> list[list]:
    """[text, "%s%d"] for each text whose English has printf conversions, in order."""
    rooms = {address: room for address, room, _ in the_map["strings"]}
    places = [(address, n) for address, _, n in the_map["strings"]] + [(us.word(a), n) for a, n in the_map["pointers"]]
    found: dict[int, str] = {}
    for address, n in places:
        text = (us.bytes_at(address, rooms.get(address, 256)) or b"").split(b"\0", 1)[0]
        conversions = "".join(m.group().decode() for m in FORMAT_RE.finditer(text))
        if conversions and found.setdefault(n, conversions) != conversions:
            raise SystemExit(f"text {n} has {conversions} at 0x{address:08X} and {found[n]} elsewhere")
    return [[n, found[n]] for n in sorted(found)]


def results(the_map: dict, us: dolmap.Dol, eu: dolmap.Dol, tables) -> list[list[str]]:
    """[language code, over the US executable, over the one rebuilt from the European disc]."""
    region = dolmap.parse_map((REPO_ROOT / "config/regions/GEAP8P.json").read_text(encoding="utf-8"))
    rebuilt = dolmap.synthesize(region, eu, list(tables["english"].items()))
    return [[CODES[language]] + [result_sha1(*apply(the_map, base, eu, tables, language)[:2])
                                 for base in (us_sections(us), rebuilt)] for language in LANGUAGES]


def source_texts(sources: Path = REPO_ROOT / "src") -> list[tuple[str, int, bytes]]:
    """The strings the port's code holds as literals and asks for by their US address,
    skies_language_text_at(0x802ACC84, "I never give up!"): (file name, address, text)."""
    call = re.compile(r'skies_language_text_at\(\s*(0x[0-9A-Fa-f]{8}),((?:\s|"(?:[^"\\]|\\.)*"|/\*.*?\*/)+)\)', re.S)
    out = []
    for source in sorted(sources.rglob("*.c")):
        for address, literals in call.findall(source.read_text(encoding="utf-8", errors="replace")):
            text = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', re.sub(r"/\*.*?\*/", "", literals, flags=re.S)))
            out.append((source.name, int(address, 16), text.encode("latin-1").decode("unicode_escape").encode("latin-1")))
    return out


def source_addresses(sources: Path = REPO_ROOT / "src") -> set[int]:
    """Every US address the port's code asks skies_language_text_at for: the literals' and those
    of the tables of them (location_text_addresses)."""
    out = {address for _, address, _ in source_texts(sources)}
    table = re.compile(r"static const u32 \w+_text_addresses\[\d+\] = \{([^}]*)\}")
    for source in sorted(sources.rglob("*.c")):
        for words in table.findall(source.read_text(encoding="utf-8", errors="replace")):
            out.update(int(w, 16) for w in re.findall(r"0x[0-9A-Fa-f]{8}", words))
    return out


def swapped_bytes(layout: dict) -> set[int]:
    """The US addresses the loader reads as anything but bytes (config/retail_data.json)."""
    out = set()

    def add(address: int, kind: str, count: int, stride: int) -> None:
        width = {"b": 0, "h": 2, "d": 8}.get(kind, 4)
        for n in range(count if width else 0):
            out.update(range(address + n * stride, address + n * stride + width))

    start = int(layout["image"]["start"], 16)
    for offset, kind, count, stride in layout["image"]["swaps"]:
        add(start + offset, kind, count, stride)
    for symbol in layout["symbols"].values():
        for retail, _host, kind, count, stride, _host_stride in symbol["ops"]:
            add(int(symbol["address"], 16) + retail, kind, count, stride)
    return out


class Matcher:
    def __init__(self, us: dolmap.Dol, eu: dolmap.Dol, tables, symbols):
        self.us, self.eu, self.tables = us, eu, tables
        self.english = tables["english"]
        self.index = collections.defaultdict(list)
        for table, strings in self.english.items():
            for i, text in enumerate(strings):
                if text:
                    self.index[text].append((table, i))
        self.names = {int(k, 16): v["name"] for k, v in
                      json.loads((REPO_ROOT / "config/names.json").read_text(encoding="utf-8"))["data"].items()}
        self.symbols = sorted((s for s in symbols if s.section in SECTIONS and s.size), key=lambda s: s.address)
        self.starts = [s.address for s in self.symbols]
        path = REPO_ROOT / "config/retail_data.json"
        self.layouts = textmap.Layouts(path)
        self.swapped = swapped_bytes(json.loads(path.read_text(encoding="utf-8")))
        self.by_name = {self.name(s): s for s in self.symbols}

    def name(self, s) -> str:
        return self.names.get(s.address, s.name)

    def holder(self, address: int):
        return self.symbols[bisect.bisect_right(self.starts, address) - 1]

    def room(self, s) -> int:
        """The bytes an object may use: its own and the padding to the next, unless the host
        keeps a copy of its own size."""
        if s.address in self.layouts.own:
            return s.size
        i = bisect.bisect_right(self.starts, s.address)
        section = next(x for x in self.us.initialized() if x.address <= s.address < x.address + x.size)
        end = min(self.starts[i] if i < len(self.starts) else section.address + section.size,
                  section.address + section.size)
        gap = self.us.bytes_at(s.address + s.size, end - s.address - s.size) or b""
        return s.size if any(gap) else end - s.address

    def strings(self):
        """(US address, room, text, symbol) of every string in the US text objects."""
        def pointer(w: int) -> bool:
            return dolmap.PROGRAM_LOW <= w < dolmap.PROGRAM_HIGH and self.us.in_program(w)

        for s in self.symbols:
            data = self.us.bytes_at(s.address, s.size)
            if data is None:
                continue
            # A table of pointers can have its strings after it, in the same object.
            data = dolmap.without_pointers(data, s.address, pointer)
            if not textmap.is_text(data):
                continue
            room = self.room(s)
            found = textmap.starts_of(data + bytes(room - s.size) + b"\0")
            for n, (start, end) in enumerate(found):
                if start >= s.size:
                    break
                if any(s.address + k in self.swapped for k in range(start, end)):
                    continue
                limit = found[n + 1][0] if n + 1 < len(found) and found[n + 1][0] < s.size else room
                yield s.address + start, limit - start, data[start:end], s

    def same(self, found) -> bool:
        """Whether the strings of these table places are the same in every language."""
        return len({tuple(self.tables[language][t][i] for language in LANGUAGES) for t, i in found}) == 1

    def near(self, text: bytes) -> tuple[str, int] | None:
        """The table string a long text was reworded from."""
        if len(text) < 24 or b" " not in text:
            return None
        text = normal(text)
        size = range(int(len(text) * 0.85), int(len(text) * 1.15) + 1)
        best = max(((likeness(text, t), t, places) for t, places in self.index.items()
                    if len(t) in size and difflib.SequenceMatcher(None, text, t).real_quick_ratio() > 0.8),
                   default=(0, b"", []))
        return best[2][0] if best[0] >= 0.85 and self.same(best[2]) else None

    def pointer_texts(self, strings: dict[int, bytes]):
        """{US address of a pointer word: (table, index)} for the words that point at a string."""
        out, unsettled = {}, []
        tables = collections.defaultdict(list)
        for section in self.us.initialized():
            data = self.us.data[section.offset:section.offset + section.size]
            for k in range(0, len(data) - 3, 4):
                w = struct.unpack_from(">I", data, k)[0]
                if w in strings:
                    tables[self.holder(section.address + k).address].append((section.address + k, w))
        for base, words in sorted(tables.items()):
            width, per = RECORD_COLUMNS.get(self.names.get(base, ""), (1, 1))
            slots = []
            for at, w in words:
                k = (at - base) // 4
                # A record with `per` text columns of `width` words reads its table `per` at a time.
                slots.append((k if per == 1 else k // width * per + k % width, at, w))
            lines = table_lines([(k, self.index.get(normal(strings[w]), [])) for k, _, w in slots])
            for k, at, w in slots:
                text = normal(strings[w])
                found = self.index.get(text, [])
                line = [(t, (k + o) // s) for t, s, o, _ in lines
                        if (k + o) % s == 0 and 0 <= (k + o) // s < len(self.english[t])]
                settled = [x for x in line if x in found]
                if at in CHOSEN_POINTERS or w in CHOSEN:
                    out[at] = CHOSEN_POINTERS.get(at) or CHOSEN[w]
                elif settled:
                    out[at] = settled[0]
                elif found and self.same(found):
                    out[at] = found[0]
                elif found:
                    unsettled.append((at, w, found))
                else:
                    near = [(likeness(text.strip(), self.english[t][i].strip()), -n, (t, i))
                            for n, (t, i) in enumerate(line)]
                    if near and max(near)[0] >= 0.55:
                        out[at] = max(near)[2]
        return out, unsettled


# Pointer tables whose records hold several texts: name -> (words a record, its first words).
RECORD_COLUMNS = {"discovery_entries": (10, 3)}

# String tables whose text is a field script message: its backslash-n is the script's own.
SCRIPT_TABLES = {"sotScptMessage", "HakkenMes", "HamachouTalkData"}

# The strings the European executable holds itself: US address -> (room or None for the
# object's, French, Spanish, German), each a list of (European address, length or None for
# the whole string). Read in the European code that picks them by language.
BOUNTY = 0x8034BA24            # "Bounty" in the shop's Wanted List
STORAGE = 0x802D9E5C           # storage_screen.c's pool of messages
DISC_ERROR_TABLE = 0x802F4E20  # five pointers a language: English, German, French, Spanish


def executable_texts(us: dolmap.Dol, eu: dolmap.Dol, matcher: Matcher):
    """(US address, room, [French, Spanish, German pieces]) of the text the European
    executable holds itself."""
    def whole(address):
        return [(address, eu.bytes_at(address, 0x200).index(b"\0"))]

    def lettered(address, percent):
        # "... in Slot A ...": the US code prints the slot's letter, so the A becomes its %c.
        text = eu.bytes_at(address, whole(address)[0][1])
        at = re.search(rb"(?:Slot|Ranura|Steckplatz) (A)\b", text).start(1)
        return [(address, at), (percent, 2), (address + at + 1, len(text) - at - 1)]

    percent = next(s.address + k for s in eu.initialized()
                   for k in [eu.data[s.offset:s.offset + s.size].find(b"%c")] if k >= 0)
    rows = [
        (BOUNTY, None, [whole(0x8034F388), whole(0x802B9F84), whole(0x802B9F78)]),
        (STORAGE + 0x30, 0x50, [lettered(a, percent) for a in (0x802D6CF8, 0x802D6EC0, 0x802D6B4C)]),
        (STORAGE + 0x80, 0x54, [whole(a) for a in (0x802D6DDC, 0x802D6FA0, 0x802D6C04)]),
        (STORAGE + 0xD4, 0x30, [whole(a) for a in (0x802D6E4C, 0x802D7014, 0x802D6C80)]),
        (STORAGE + 0x104, 0x3C, [whole(a) for a in (0x802D6E84, 0x802D7050, 0x802D6CB8)]),
    ]
    # The disc-error screen: one string a message there, three lines of 0x40 bytes here.
    table = next(s for s in matcher.symbols if s.name == dolmap.DISC_ERROR_MESSAGES)
    line_size = dolmap.DISC_ERROR_LINE
    for message in range(5):
        lines = []
        for order in (2, 3, 1):  # French, Spanish, German
            address, size = whole(eu.word(DISC_ERROR_TABLE + 4 * (5 * order + message)))[0]
            parts, at = [], address
            for line in eu.bytes_at(address, size).split(b"\n"):
                parts.append([(at, len(line))])
                at += len(line) + 1
            assert len(parts) <= 3 and all(p[0][1] < line_size - 4 for p in parts)
            lines.append(parts + [[]] * (3 - len(parts)))
        for n in range(3):
            rows.append((table.address + (3 * message + n) * line_size + 4, line_size - 4, [x[n] for x in lines]))
    return rows


def generate(us, eu, tables, symbols, log):
    matcher = Matcher(us, eu, tables, symbols)
    texts, numbers, pieces = [], {}, []
    strings, pointers, excluded, report = {}, [], [], []

    def table_text(table: str, i: int, us_text: bytes, flags: int = 0) -> int:
        key = (table, i, flags or (0 if table in SCRIPT_TABLES or b"\\" in us_text else 1))
        if key not in numbers:
            numbers[key] = len(texts)
            texts.append(list(key))
        return numbers[key]

    def fits(us_text: bytes, found: tuple[str, int]) -> bool:
        want = FORMAT_RE.findall(us_text)
        return all(FORMAT_RE.findall(tables[language][found[0]][found[1]]) == want for language in LANGUAGES)

    # The record tables' names, record by record.
    records = []
    for name, table, stride, field in RECORDS:
        s = matcher.by_name[name]
        records.append((s.address, s.address + s.size))
        count = min(s.size // stride, len(tables["english"][table]))
        for r in range(count):
            at = s.address + r * stride
            have = us.bytes_at(at, field).split(b"\0")[0]
            if not have or not tables["english"][table][r] or not all(tables[x][table][r] for x in LANGUAGES):
                continue
            strings[at] = (field, table_text(table, r, have, 2))

    found_strings = {a: (room, text, s) for a, room, text, s in matcher.strings()
                     if not any(low <= a < high for low, high in records)}
    by_pointer, unsettled = matcher.pointer_texts({a: text for a, (_, text, _) in found_strings.items()})
    pointed = collections.defaultdict(list)
    for at, found in by_pointer.items():
        pointed[us.word(at)].append(found)

    for address, room, languages in executable_texts(us, eu, matcher):
        n = len(texts)
        texts.append(["", 0, 0])
        for which, parts in enumerate(languages):
            pieces += [[n, which, a, size] for a, size in parts]
        strings[address] = (room or found_strings[address][0], n)

    # The European map (decision 0047) already pairs the strings its executable reads from the
    # tables, found by its code.
    region = dolmap.parse_map((REPO_ROOT / "config/regions/GEAP8P.json").read_text(encoding="utf-8"))
    region_strings = {row[0]: (row[1], row[2]) for row in region["strings"]}

    for address, (room, text, s) in sorted(found_strings.items()):
        if address in strings:
            continue
        found = matcher.index.get(normal(text), [])
        if address in CHOSEN:
            chosen = CHOSEN[address]
        elif pointed[address]:
            chosen = collections.Counter(pointed[address]).most_common(1)[0][0]
        elif found and matcher.same(found):
            chosen = found[0]
        elif address in region_strings:
            chosen = region_strings[address]
        elif not found and matcher.near(text):
            chosen = matcher.near(text)
        else:
            if found:
                report.append(f"0x{address:08X} {matcher.name(s)}: {text!r} could be {found}")
            elif re.search(rb"[A-Za-z]{3}", text):
                report.append(f"0x{address:08X} {matcher.name(s)}: {text!r} has no string")
            continue
        if not chosen[0].endswith("MessageDataTable") and not fits(text, chosen):
            excluded.append([address, "printf conversions differ"])
            continue
        strings[address] = (room, table_text(*chosen, text))
    for at, found in sorted(by_pointer.items()):
        text = found_strings[us.word(at)][1]
        if found[0].endswith("MessageDataTable") or fits(text, found):
            pointers.append([at, table_text(*found, text)])
    # Any other word that points at a string follows it: a reworded one that no line of its
    # table settled (two pages of the ship's log), which would stay English where it moves.
    settled = {at for at, _ in pointers}
    for section in us.initialized():
        for at in range(section.address, section.address + section.size - 3, 4):
            if at not in settled and us.word(at) in strings and us.word(at) in found_strings:
                pointers.append([at, strings[us.word(at)][1]])
    pointers.sort()

    # What is left with Shift-JIS punctuation: the European executable's own bytes for it, which
    # the single-byte font draws (full-width digits, the multiplication sign and the question
    # marks of what is not found yet).
    runs = sorted(region["runs"])
    for address, (room, text, s) in sorted(found_strings.items()):
        if address in strings or text.isascii() or not (s.section == ".sdata2" or text.replace(b"\x81\x48", b"") == b""):
            continue
        i = bisect.bisect_right([r[0] for r in runs], address) - 1
        low, other, size = runs[i]
        theirs = eu.bytes_at(other + address - low, room).split(b"\0")[0] if address < low + size else b""
        if theirs and theirs != text and theirs.isascii() and theirs.decode("ascii").isprintable():
            n = len(texts)
            texts.append(["", 0, 0])
            pieces += [[n, which, other + address - low, len(theirs)] for which in range(3)]
            strings[address] = (room, n)
    for at, w, found in unsettled:
        report.append(f"0x{at:08X} points at {found_strings[w][1]!r}: could be {found}")

    the_map = {
        "kind": "strings", "id": "GEAP8P", "dol_sha1": eu.sha1, "header_sha1": eu.header_sha1,
        "us_dol_sha1": us.sha1, "english_sha1": eu.english_sha1,
        "texts": texts, "pieces": sorted(pieces, key=lambda p: (p[0], p[1])),
        "strings": [[a, room, n] for a, (room, n) in sorted(strings.items())],
        "pointers": pointers, "excluded": excluded,
    }
    # The strings that move in some language and that no pointer word reaches: the code reads
    # them by their label, through skies_language_string (test_maps.py checks each).
    moved = set()
    for language in LANGUAGES:
        moved |= set(apply(the_map, us_sections(us), eu, tables, language)[2])
    words = {us.word(at) for at, _ in pointers}
    the_map["code"] = [[a, matcher.name(matcher.holder(a))] for a in sorted(moved - words)]
    the_map["formats"] = formats(the_map, us)
    the_map["longest"] = longest(the_map, eu, tables)
    the_map["results"] = results(the_map, us, eu, tables)
    return the_map, report


def emit_c(maps: list[dict]) -> str:
    """The maps as C tables for src/formats/region_text.c (region_dol.h)."""
    def rows(name: str, kind: str, width: int, lines: list[str]) -> list[str]:
        return [f"static const {kind} {name}[][{width}] = {{", *(lines or ["    {0},"]), "};"]

    out, entries = [], []
    for n, m in enumerate(maps):
        p = f"strings{n}"
        tables = sorted({table for table, _, _ in m["texts"] if table})
        number = {table: i for i, table in enumerate(tables)}
        out += [f"static const char *const {p}_tables[] = {{", *(f"    {json.dumps(t)}," for t in tables), "};"]
        out += rows(f"{p}_texts", "uint16_t", 3,
                    [f"    {{{number[t] if t else 'SKIES_TEXT_IN_EXECUTABLE'}, {i}, {nl}}}," for t, i, nl in m["texts"]])
        out += rows(f"{p}_pieces", "uint32_t", 4, [f"    {{{t}, {l}, 0x{a:08X}u, {size}}}," for t, l, a, size in m["pieces"]])
        out += rows(f"{p}_strings", "uint32_t", 3, [f"    {{0x{a:08X}u, {room}, {t}}}," for a, room, t in m["strings"]])
        out += rows(f"{p}_pointers", "uint32_t", 2, [f"    {{0x{a:08X}u, {t}}}," for a, t in m["pointers"]])
        out += [f"static const SkiesStringsFormat {p}_formats[] = {{",
                *([f"    {{{n}, {json.dumps(conversions)}}}," for n, conversions in m["formats"]] or ["    {0},"]), "};",
                f"static const uint16_t {p}_longest[] = {{", *(f"    {n}," for n in m["longest"]), "};"]
        out += [f"static const SkiesStringsResult {p}_results[] = {{",
                *(f"    {{{json.dumps(code)}, {json.dumps(CODE_FILES[code])}, {json.dumps(a)}, {json.dumps(b)}}},"
                  for code, a, b in m["results"]), "};", ""]
        entries.append(
            f"    {{{json.dumps(m['id'])}, {json.dumps(m['dol_sha1'])}, {json.dumps(m['header_sha1'])}, "
            f"{json.dumps(m['us_dol_sha1'])}, "
            f"0x{EXTENSION_BASE:08X}u,\n     {p}_results, {len(m['results'])}u, {p}_tables, {p}_texts, "
            f"{len(m['texts'])}u, {p}_pieces, {len(m['pieces'])}u,\n     {p}_strings, {len(m['strings'])}u, "
            f"{p}_pointers, {len(m['pointers'])}u, {p}_formats, {len(m['formats'])}u, {p}_longest,\n     {json.dumps(m['english_sha1'])}}},")
    out += ["const SkiesStringsMap skies_strings_maps[] = {", *(entries or ["    {0},"]), "};",
            f"const uint32_t skies_strings_map_count = {len(maps)}u;"]
    return "\n".join(out) + "\n"


def load(args):
    us = dolmap.Dol(Path(args.us).read_bytes())
    return us, *read_disc(Path(args.eu).expanduser())


def cmd_generate(args) -> int:
    us, eu, tables = load(args)
    log = (lambda m: print(m, file=sys.stderr))
    the_map, report = generate(us, eu, tables, dolmap.load_symbols(Path(args.decomp)), log)
    the_map = {"_comment": "Generated by tools/region/langmap.py from the GEAE8P and GEAP8P discs: addresses, table "
                           "names and indices only. Decision 0049.", **the_map}
    Path(args.out).write_text(dolmap.dump_map(the_map), encoding="utf-8")
    Path(args.report).parent.mkdir(parents=True, exist_ok=True)
    Path(args.report).write_text("# GEAP8P strings left English\n\n" + "\n".join(f"- {r}" for r in report) + "\n",
                                 encoding="utf-8")
    log(f"{len(the_map['texts'])} texts, {len(the_map['strings'])} strings, {len(the_map['pointers'])} pointers, "
        f"{len(the_map['code'])} read through skies_language_string, {len(the_map['excluded'])} excluded; "
        f"{len(report)} in {args.report}")
    return 0


def cmd_check(args) -> int:
    us, eu, tables = load(args)
    the_map = dolmap.parse_map(Path(args.out).read_text(encoding="utf-8"))
    if eu.sha1 != the_map["dol_sha1"] or us.sha1 != the_map["us_dol_sha1"]:
        print("the DOLs are not the ones the map was made from", file=sys.stderr)
        return 1
    got = results(the_map, us, eu, tables)
    print("\n".join(" ".join(row) for row in got))
    # The literals stand for strings of the US executable: the same text, at the address given.
    wrong = [f"{name}: 0x{address:08X} holds {us.bytes_at(address, len(text) + 1)!r}, not {text!r}"
             for name, address, text in source_texts() if us.bytes_at(address, len(text) + 1) != text + b"\0"]
    print("\n".join(wrong), end="\n" if wrong else "")
    if eu.english_sha1 != the_map["english_sha1"]:
        wrong.append(f"english.sot has SHA-1 {eu.english_sha1}, not {the_map['english_sha1']}")
        print(wrong[-1])
    return 0 if got == the_map["results"] and not wrong else 1


def cmd_mods(args) -> int:
    us, eu, tables = load(args)
    the_map = dolmap.parse_map(Path(args.out).read_text(encoding="utf-8"))
    if eu.sha1 != the_map["dol_sha1"] or us.sha1 != the_map["us_dol_sha1"]:
        print("the DOLs are not the ones the map was made from", file=sys.stderr)
        return 1
    the_map.update(header_sha1=eu.header_sha1, english_sha1=eu.english_sha1, formats=formats(the_map, us),
                   longest=longest(the_map, eu, tables))
    Path(args.out).write_text(dolmap.dump_map(the_map), encoding="utf-8")
    print(f"{len(the_map['formats'])} texts with conversions; the longest text is {max(the_map['longest'])} bytes")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("generate", "check", "mods"):
        p = sub.add_parser(name)
        p.add_argument("--us", required=True, help="the US disc's main.dol (GEAE8P)")
        p.add_argument("--eu", required=True, help="the extracted European disc (GEAP8P): sys/ and files/")
        p.add_argument("--decomp", default=str(dolmap.DEFAULT_DECOMP))
        p.add_argument("--out", default=str(REPO_ROOT / "config/regions/GEAP8P-strings.json"))
        p.add_argument("--report", default=str(REPO_ROOT / "build/regions/GEAP8P-strings.md"))
    args = parser.parse_args()
    return {"generate": cmd_generate, "check": cmd_check, "mods": cmd_mods}[args.command](args)


if __name__ == "__main__":
    sys.exit(main())
