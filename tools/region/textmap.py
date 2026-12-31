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

# Strings the code reads directly that the alignment does not place, because the Japanese
# compiler put them in another section (a short one in .sdata2) or the US one added others
# beside them: US address -> Japanese address. Read in both executables' code
# (battle_log_message_step 0x800786C0, the battle results, the retry prompt, the map screen,
# the ship battle, the chests 0x8020C390).
PLACED = {
    0x802ACC64: 0x802AC724,  # the retry prompt
    0x802ACC84: 0x80347B10,  #   its yes
    0x80348090: 0x80347B18,  #   its no
    0x802B0C10: 0x802B06B8,  # the battle's banners: do nothing
    0x802B0C1C: 0x80348500,  #   attack
    0x802B0C2C: 0x802B06C4,  #   critical hit
    0x80348A78: 0x80348508,  #   focus
    0x802B0C3C: 0x80348510,  #   run
    0x802B0C4C: 0x80348518,  #   counter attack
    0x802B0C5C: 0x802B06D8,  #   magic failure
    0x802B0C6C: 0x80348520,  #   S-move failure
    0x802B1B44: 0x802B159C,  # the battle results: total experience
    0x803497D0: 0x802B15A8,  #   next level
    0x802B1F50: 0x802B19A8,  # the map screen's Maw of Tartas
    0x80349528: 0x802B1018,  # the ship's menu: map
    0x8034952C: 0x802B1030,  #   save
    0x802B3458: 0x802B2EA0,  # the ship battle: no rounds left
    0x802E8F60: 0x802E8A80,  # a crew member's stand-by
    0x802E8F69: 0x802E8A85,  #   and active
    0x8034B2AC: 0x802E8A85,  # the crew list's headings, which the Japanese list lacks: the same
    0x802B44C0: 0x802E8A80,  #   two words
    0x802E9640: 0x80346230,  # the moonberry screen: moonberries
    0x802E964C: 0x802E9158,  #   left
    0x802E9660: 0x802E9168,  #   and needed
    0x8034B42C: 0x8034AE64,  # the ship's status: its value
    0x8034BA24: 0x8034B434,  # the wanted list: a bounty
    0x8034AD20: 0x8034A790,  # the field menu's Mp, which the Japanese game calls Kp
    0x8034B954: 0x8034B364,  #   and the shop's
    0x802B7888: 0x802B7324,  # the shop: gear put on
    0x803467F8: 0x802EBA78,  # the save screen: slot A
    0x80346800: 0x802EBA84,  #   slot B
    0x802EBE40: 0x802EBA90,  #   a new file
    0x802EBE4C: 0x802EBAA0,  #   the file is corrupted
    0x802EBE64: 0x802EBABC,  #   not enough space
    0x802EBE7C: 0x802EBAD4,  #   a file that can't be used
    0x802EBE94: 0x802EBAF0,  #   no file
    0x8034C278: 0x8034BC90,  # a chest's count of an item
    0x8034C27C: 0x802D5FC8,  #   and of gold
    0x802D6388: 0x802D5FD4,  # a chest that held items
    0x802D63C0: 0x802D6000,  #   gold
    0x802D63F0: 0x802D6028,  # items received
    0x802D6410: 0x802D604C,  #   gold
    0x802D642C: 0x802D606C,  # no room for the items
    0x802D6468: 0x802D60A8,  #   the gold
    0x802D6630: 0x802D6274,  # a discovery
    0x802D9CF0: 0x802D9884,  # the title's card messages: go on without saving
    0x802D9E5C: 0x802D9AA0,  #   formatting failed
}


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


# Text that names something rather than saying it, kept US whatever the Japanese executable
# holds: the memory card file's name (the Japanese game saves as EA_LEGEND, so with it the
# port looked for other files and Continue found none of the player's saves, 2026-12-15).
KEEP_US = {
    "lbl_802B4978": "the memory card file's name (SA_LEGENDS), not text",
}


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

    def section_of(address):
        return next((s.section for s in data[max(bisect.bisect_right(us_starts, address) - 1, 0):][:1]), "")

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
    moved_strings = {}  # US string address -> its extension address
    counts = collections.Counter()
    for s in data:
        if s.section not in TEXT_SECTIONS or s.address in record_addresses or s.size == 0:
            continue
        u = us.bytes_at(s.address, s.size)
        if u is None or not is_text(u) or layouts.touches(s.address, s.size):
            continue
        name = sname(s)
        if s.name in KEEP_US or name in KEEP_US:
            excluded.append([s.address, name, KEEP_US.get(s.name, KEEP_US.get(name))])
            continue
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
        # Several strings, some that no pointer names: the code reads those at their offsets from
        # the object's label (the ship battle's messages, ship_menu_strings + 0x48), which the
        # reference scan does not see. Each Japanese string then goes where its US one starts.
        pointed = {off for off, _ in prefs}
        if jp_strings[:len(us_strings)] != us_strings and any(off and off not in pointed for off in us_offsets):
            ends = [off for off, _ in us_strings[1:]] + [room]
            for (off, _), (start, stop), end in zip(us_strings, jp_strings, ends):
                size = stop + 1 - start
                if u[off:off + size] == j[start:stop + 1]:
                    continue
                if size <= end - off:
                    runs.append([s.address + off, s.other + start, size, max(0, min(end, s.size) - off - size)])
                    continue
                extension.append([cursor, s.other + start, size])
                moved_strings[s.address + off] = cursor
                pointers += [[where, cursor] for at, where in prefs if at == off]
                if off not in pointed:
                    code.append([s.address + off, cursor])
                cursor += (size + 3) & ~3
            counts["string by string"] += 1
            continue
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
        for off, i in us_offsets.items():
            moved_strings[s.address + off] = cursor + jp_strings[i][0]
        for off, where in prefs:
            pointers.append([where, cursor + jp_strings[us_offsets[off]][0]])
        if crefs:
            code.append([s.address, cursor])
            counts["code"] += 1
        counts["extension"] += 1
        cursor += (need + 3) & ~3

    # What the alignment left: each pointer word's Japanese counterpart names the Japanese
    # string, when the table the word is in was placed; then PLACED, the strings code reads.
    def us_string(address):
        b = us.bytes_at(address, 1024) or us.bytes_at(address, 16) or b""
        return b[:b.find(b"\0")]

    def jp_string(address):
        b = jp.bytes_at(address, 1024) or jp.bytes_at(address, 16) or b""
        return b[:b.find(b"\0")]

    def extend(text_at, text):
        nonlocal cursor
        for at, where, length in extension:
            if where <= text_at and text_at + len(text) < where + length:
                return at + text_at - where
        at = cursor
        extension.append([at, text_at, len(text) + 1])
        cursor += (len(text) + 4) & ~3
        return at

    def counterpart(where):
        """The address the Japanese word standing for the US pointer word `where` holds."""
        table = data[bisect.bisect_right(us_starts, where) - 1]
        if not table.other or where >= table.address + table.size:
            return 0
        return struct.unpack(">I", jp.bytes_at(table.other + where - table.address, 4))[0]

    by_pointer = set()
    for address, name, reason in list(excluded):
        if not address or name in KEEP_US:
            continue
        s = data[bisect.bisect_right(us_starts, address) - 1]
        for off, where in refs_into(s.address, us_room(s), pointer_words, pkeys):
            target = counterpart(where)
            if not target or s.address + off in PLACED or us.bytes_at(s.address + off - 1, 1) != b"\0":
                continue
            text = jp_string(target) if jp.bytes_at(target, 16) else b""
            ours = us_string(s.address + off)
            if text == ours or not is_text(text) or FORMAT_RE.findall(text) != FORMAT_RE.findall(ours):
                continue
            pointers.append([where, extend(target, text)])
            by_pointer.add(address)
            counts["by pointer"] += 1
    # Short names the US compiler put in .sdata2, which the port asks for by address (Maramba).
    import langmap  # here, as langmap imports this module
    asked = langmap.source_addresses()
    in_place = {a for a, _, size, _ in runs for a in range(a, a + size)}
    for address in sorted(asked - set(PLACED) - set(moved_strings) - in_place):
        for where in pointer_words.get(address, []):
            text = jp_string(counterpart(where)) if counterpart(where) else b""
            if text != us_string(address) and is_text(text):
                moved_strings[address] = extend(counterpart(where), text)
                pointers.append([where, moved_strings[address]])
                counts["by pointer"] += 1
    # The rest of .sdata2's short words, which only pointers name: the shop's and the field menu's
    # labels (Buy, Total, Journal), the shorter spells and attacks, the options, Yes and No. What
    # the Japanese table has at the same place stands for each; one US word can be two there.
    for address in pkeys:
        if address in asked or address in PLACED or address in moved_strings or section_of(address) != ".sdata2":
            continue
        ours = us_string(address)
        for where in pointer_words[address] if len(ours) > 1 and is_text(ours) else []:
            text = jp_string(counterpart(where)) if counterpart(where) else b""
            if text != ours and len(text) > 1 and is_text(text) and FORMAT_RE.findall(text) == FORMAT_RE.findall(ours):
                pointers.append([where, extend(counterpart(where), text)])
                counts["short, by pointer"] += 1
    for address, target in PLACED.items():
        ours, text = us_string(address), jp_string(target)
        if address in moved_strings or not is_text(text) or FORMAT_RE.findall(text) != FORMAT_RE.findall(ours):
            raise SystemExit(f"PLACED 0x{address:08X}: not one string of the same kind in both")
        moved_strings[address] = extend(target, text)
        pointers += [[where, moved_strings[address]] for where in pointer_words.get(address, [])]
        counts["placed"] += 1
    excluded = [e for e in excluded if e[0] not in by_pointer and not any(
        e[0] <= a < e[0] + us_room(data[bisect.bisect_right(us_starts, e[0]) - 1]) for a in PLACED)]
    # The moved strings the port asks for by address.
    known = {a for a, _ in code}
    asked |= set(PLACED)
    code += [[a, moved_strings[a]] for a in sorted(asked - known) if a in moved_strings]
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
