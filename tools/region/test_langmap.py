"""langmap.py on made-up strings: where a translated text goes (in place, or into the
extension block when it is too long), what its flags do, and how a pointer table's words
are matched. region_text.c applies the map by the same rules, and checks the result's SHA-1."""

from __future__ import annotations

import struct
import unittest

import langmap

BASE = 0x80300000
TABLES = {
    "french": {"T": [b"Oui", b"Une phrase bien plus longue", b"Un\\nDeux", b"Nom   "]},
    "german": {"T": [b"Ja", b"Kurz", b"Eins\\nZwei", b"Name"]},
}


def a_map(**rows):
    return {"texts": [["T", 0, 0], ["T", 1, 0], ["T", 2, 1], ["T", 3, 2]], "pieces": [], "strings": [], "pointers": [],
            **rows}


def apply(the_map, language="french", size=64):
    sections, block, moved = langmap.apply(the_map, {BASE: bytearray(b"\xee" * size)}, None, TABLES, language)
    return bytes(sections[BASE]), bytes(block), moved


class ApplyTest(unittest.TestCase):
    def test_a_text_that_fits_goes_in_place_and_the_rest_is_zeroed(self):
        data, block, moved = apply(a_map(strings=[[BASE, 8, 0]]))
        self.assertEqual(data[:9], b"Oui\0\0\0\0\0\xee")
        self.assertEqual((block, moved), (b"", {}))

    def test_a_text_with_no_room_for_its_end_moves(self):
        data, block, moved = apply(a_map(strings=[[BASE, 3, 0]]))
        self.assertEqual(data[:3], b"\xee\xee\xee")  # the English text stays where it was
        self.assertEqual(block, b"Oui\0")
        self.assertEqual(moved, {BASE: langmap.EXTENSION_BASE})

    def test_what_moves_depends_on_the_language(self):
        the_map = a_map(strings=[[BASE, 12, 1]])
        self.assertEqual(list(apply(the_map)[2]), [BASE])
        self.assertEqual(apply(the_map, "german")[2], {})

    def test_a_moved_text_is_stored_once_and_aligned(self):
        _, block, moved = apply(a_map(strings=[[BASE, 2, 0], [BASE + 4, 3, 0], [BASE + 8, 4, 1]]))
        self.assertEqual(moved[BASE], moved[BASE + 4])
        self.assertEqual(moved[BASE + 8], langmap.EXTENSION_BASE + 4)
        self.assertEqual(len(block) % 4, 0)

    def test_a_pointer_follows_its_text(self):
        data, block, _ = apply(a_map(strings=[[BASE, 8, 0], [BASE + 8, 4, 1]],
                                     pointers=[[BASE + 16, 0], [BASE + 20, 1], [BASE + 24, 3]]))
        in_place, moved, only_pointed_at = struct.unpack_from(">III", data, 16)
        self.assertEqual(in_place, BASE)
        self.assertEqual(moved, langmap.EXTENSION_BASE)
        self.assertEqual(block[only_pointed_at - langmap.EXTENSION_BASE:], b"Nom\0")

    def test_the_flags_write_newlines_and_drop_padding(self):
        self.assertEqual(langmap.text_bytes(a_map(), 2, "french", None, TABLES), b"Un\nDeux")
        self.assertEqual(langmap.text_bytes(a_map(), 3, "french", None, TABLES), b"Nom")


class MatchTest(unittest.TestCase):
    def test_shift_jis_punctuation_reads_as_the_tables_write_it(self):
        self.assertEqual(langmap.normal(b"Wait\x81\x63\nNow"), b"Wait\x85\\nNow")

    def test_a_table_line_needs_three_different_strings(self):
        words = [(0, [("T", 4)]), (1, [("T", 5), ("U", 1)]), (2, [("T", 6)])]
        self.assertEqual(langmap.table_lines(words)[0], ("T", 1, 4, 3))
        self.assertEqual(langmap.table_lines(words[:2]), [])


if __name__ == "__main__":
    unittest.main()
