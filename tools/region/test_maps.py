"""The committed region maps keep what fixes made true, without the discs: each case here
was a bug a run found (the development notes, "To find what a region's release changes
by language"). Regenerating a map with a tool that loses one fails here before a run
would show it."""

from __future__ import annotations

import bisect
import json
import re
import unittest
from pathlib import Path

import dolmap
import langmap

REPO = Path(__file__).resolve().parents[2]
REGIONS = REPO / "config/regions"

# Data the port reads that the European map leaves empty, so it reads as zeros from the
# European disc alone. Each is a gap to close, or is harmless for the reason given; take a
# row out when the map (or the code) fills it.
KNOWN_GAPS = {
    "font_glyph_ranges": "the Shift-JIS font's tables: never read, the European font is drawn byte by byte (text.c)",
    "font_special_glyphs": "as font_glyph_ranges",
    "disc_error_messages": "the lines' places only, which disc_error.c gives; the text is placed (below)",
}

# Strings a source reads at an offset from an earlier label: the string's label, and that one.
READ_FROM = {"lbl_802D9E5C": "lbl_802D98B8"}  # storage_screen.c's messages + 0x5D4 and on


def covered(runs, address: int, size: int) -> bool:
    """Every byte of [address, address + size) is written by one of the map's runs."""
    return all(any(int(us, 16) <= a < int(us, 16) + n for us, _, n, *_ in runs) for a in range(address, address + size))


class EuropeanMapTest(unittest.TestCase):
    def setUp(self):
        self.map = json.loads((REGIONS / "GEAP8P.json").read_text(encoding="utf-8"))

    def test_the_party_panel_number_formats_are_placed(self):
        # lbl_8034AD10 "%2d" and lbl_8034AD1C "%4d" (node_party_panel.c): left empty, the
        # field menu from the European disc alone drew no level, HP or MP (2026-12-15).
        self.assertTrue(covered(self.map["runs"], 0x8034AD10, 4))
        self.assertTrue(covered(self.map["runs"], 0x8034AD1C, 4))

    def test_the_disc_error_lines_are_placed(self):
        # disc_error_messages: five messages of three lines, 0x44 bytes each, the text at +4.
        for line in range(15):
            self.assertTrue(covered(self.map["runs"], 0x802F60E8 + 0x44 * line + 4, 2), line)

    def test_every_label_the_port_reads_is_filled(self):
        """The general form of the case above: an initialised label the sources name must be
        written by a run, a string or a pointer of the map, unless KNOWN_GAPS has it. The
        blank party panel numbers and the field menu's crash (an empty sprite path) were
        both a label nothing filled."""
        names = {int(a, 16): row["name"]
                 for a, row in json.loads((REPO / "config/names.json").read_text(encoding="utf-8"))["data"].items()}
        words = set()
        for source in [*(REPO / "src").rglob("*.c"), *(REPO / "src").rglob("*.h")]:
            code = re.sub(r"/\*.*?\*/|//[^\n]*", "", source.read_text(encoding="utf-8", errors="replace"), flags=re.S)
            words.update(re.findall(r"\b[A-Za-z_]\w*", code))
        filled = {int(row[0], 16) for row in self.map["strings"] + self.map["pointers"]}
        for us, _, n, *_ in self.map["runs"]:
            filled.update(range(int(us, 16), int(us, 16) + n))
        gaps = set()
        for s in dolmap.load_symbols(dolmap.DEFAULT_DECOMP):
            if s.section not in dolmap.INITIALIZED or s.address in filled:
                continue
            # A label is named by its address or, once understood, by config/names.json.
            for name in {s.name, names.get(s.address, s.name)} & words:
                gaps.add(name)
        self.assertEqual(gaps, set(KNOWN_GAPS))


def unread(strings: list[tuple[int, str]]) -> list[tuple[str, str]]:
    """Of the (address, label) strings a map moved and only code reaches, those no source asks
    for, by their address (a literal or a table of addresses) or by their label through
    skies_language_string. Such a string shows its English text."""
    names = {row["name"]: int(a, 16)
             for a, row in json.loads((REPO / "config/names.json").read_text(encoding="utf-8"))["data"].items()}
    asked, readers = langmap.source_addresses(), []
    for source in (REPO / "src/game").rglob("*.c"):
        code = source.read_text(encoding="utf-8", errors="replace")
        if "skies_language_string(" in code:
            readers.append(code)
    missing = []
    for address, label in strings:
        labels = {label, READ_FROM.get(label, label)}
        spellings = [READ_FROM.get(label, label), *(n for n, a in names.items() if f"lbl_{a:08X}" in labels)]
        if address not in asked and not any(re.search(rf"\b{n}\b", code) for code in readers for n in spellings):
            missing.append((hex(address), label))
    return missing


class JapaneseTextMapTest(unittest.TestCase):
    def setUp(self):
        self.map = json.loads((REGIONS / "GEAJ8P-text.json").read_text(encoding="utf-8"))

    def test_the_memory_card_file_name_stays_us(self):
        # lbl_802B4978 "SA_LEGENDS": the Japanese EA_LEGEND over it made Continue find
        # none of the player's saves (2026-12-15).
        self.assertFalse(covered(self.map["runs"], 0x802B4978, 1))
        self.assertIn("0x802B4978", [e[0] for e in self.map["excluded"]])

    def test_strings_read_at_an_offset_start_where_the_us_ones_do(self):
        # ship_menu_strings holds three messages the code reads at +0, +0x48 and +0x84. Copied as
        # one run, the Japanese second began mid-sentence (2026-12-14).
        starts = {int(us, 16) for us, *_ in self.map["runs"]}
        self.assertLessEqual({0x802B34B0, 0x802B34F8, 0x802B3534}, starts)

    def test_every_string_that_moves_is_read_where_it_went(self):
        symbols = sorted(dolmap.load_symbols(dolmap.DEFAULT_DECOMP), key=lambda s: s.address)
        starts = [s.address for s in symbols]
        pointed = {target for _, target in self.map["pointers"]}
        self.assertEqual(unread([(int(us, 16), symbols[bisect.bisect_right(starts, int(us, 16)) - 1].name)
                                 for us, target in self.map["code"] if target not in pointed]), [])

    def test_the_battle_banners_are_japanese(self):
        # "Attack" and its seven neighbours stayed English until 2026-12-14: the Japanese compiler
        # put five of them in .sdata2, so the alignment found no counterpart for the US object.
        moved = {int(us, 16) for us, _ in self.map["code"]}
        self.assertLessEqual({0x802B0C10, 0x802B0C1C, 0x802B0C2C, 0x80348A78, 0x802B0C3C, 0x802B0C4C, 0x802B0C5C,
                              0x802B0C6C}, moved)


class EuropeanStringsMapTest(unittest.TestCase):
    """config/regions/GEAP8P-strings.json: the French, German and Spanish menus (decision 0049)."""

    def setUp(self):
        self.map = json.loads((REGIONS / "GEAP8P-strings.json").read_text(encoding="utf-8"))
        self.rooms = {int(a, 16): room for a, room, _ in self.map["strings"]}

    def test_it_holds_no_text(self):
        # Addresses, table names and indices: never the disc's own words.
        tables = {t for t, *_ in self.map["texts"]}
        for table in tables:
            self.assertRegex(table, r"^\w*$")
        for address, reason in self.map["excluded"]:
            self.assertRegex(address, r"^0x8[0-9A-F]{7}$")

    def test_every_row_names_a_text_and_no_two_strings_overlap(self):
        texts = range(len(self.map["texts"]))
        self.assertTrue(all(n in texts for *_, n in self.map["strings"] + self.map["pointers"]))
        end = 0
        for address, room in sorted(self.rooms.items()):
            self.assertGreaterEqual(address, end, hex(address))
            end = address + room
        self.assertFalse([a for a, _ in self.map["pointers"] if int(a, 16) in self.rooms])

    def test_it_has_room_for_every_string_the_region_map_writes(self):
        # region_dol.c cuts a changed disc's string to the room this map gives it.
        region = json.loads((REGIONS / "GEAP8P.json").read_text(encoding="utf-8"))
        self.assertFalse([row[0] for row in region["strings"] if int(row[0], 16) not in self.rooms])
        self.assertEqual(region["header_sha1"], self.map["header_sha1"])

    def test_every_text_has_its_conversions_and_longest(self):
        # `langmap.py mods` works them out again (needs the discs).
        self.assertEqual(len(self.map["longest"]), len(self.map["texts"]))
        numbers = [n for n, _ in self.map["formats"]]
        self.assertEqual(numbers, sorted(set(numbers)))
        for n, conversions in self.map["formats"]:
            self.assertLess(n, len(self.map["texts"]))
            self.assertRegex(conversions, r"^(%[a-z])+$")  # the arguments, never the words

    def test_all_three_languages_were_checked(self):
        self.assertEqual([row[0] for row in self.map["results"]], ["fr", "es", "de"])

    def test_every_literal_the_code_asks_for_is_translated(self):
        # skies_language_text_at(address, "text"): langmap.py check compares the text with the disc.
        found = langmap.source_texts()
        self.assertGreater(len(found), 15)
        for name, address, text in found:
            self.assertIn(address, self.rooms, (name, text))
            self.assertLess(len(text), self.rooms[address], (name, text))

    def test_every_string_that_moves_is_read_where_it_went(self):
        self.assertEqual(unread([(int(a, 16), label) for a, label in self.map["code"]]), [])


class ShortStringTest(unittest.TestCase):
    """dolmap.Aligner.place_short_string, which uses none of the aligner's own state."""

    def place(self, us: bytes, blobs, low=None, high=None):
        items = [dolmap.Symbol("before", ".sdata2", 0x8000, "object", 4),
                 dolmap.Symbol("it", ".sdata2", 0x8004, "object", len(us)),
                 dolmap.Symbol("after", ".sdata2", 0x8008, "object", 4)]
        items[0].other, items[2].other = low, high
        placed = dolmap.Aligner.place_short_string(None, items[1], us, items, 1, blobs)
        return items[1].other if placed else None

    def test_takes_the_copy_between_its_neighbours(self):
        blobs = [(0x9000, b"%2d\0" + b"\0" * 12 + b"%2d\0")]
        self.assertEqual(self.place(b"%2d\0", blobs, low=0x900C, high=0x9100), 0x9010)
        self.assertEqual(self.place(b"%2d\0", blobs), 0x9000)

    def test_takes_only_a_whole_string_at_the_same_alignment(self):
        self.assertIsNone(self.place(b"%2d\0", [(0x9000, b"x%2d\0\0\0\0")]))  # the tail of "x%2d"
        self.assertIsNone(self.place(b"%2d\0", [(0x9001, b"%2d\0")]))         # another alignment

    def test_leaves_what_is_not_a_short_string(self):
        self.assertIsNone(self.place(b"\x01\x02\x03\0", [(0x9000, b"\x01\x02\x03\0")]))
        self.assertIsNone(self.place(b"abcd", [(0x9000, b"abcd")]))  # no NUL: not one string


if __name__ == "__main__":
    unittest.main()
