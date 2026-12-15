"""tools/language/shift_jis.py: the committed table is current and reads as the game's text."""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import shift_jis  # noqa: E402


class ShiftJisTest(unittest.TestCase):
    def test_committed_table_is_current(self):
        with open(shift_jis.TABLE, encoding="ascii") as f:
            self.assertEqual(f.read(), shift_jis.render())

    def test_characters(self):
        self.assertEqual(shift_jis.unicode_of(0x82A0), ord("あ"))
        self.assertEqual(shift_jis.unicode_of(0x8341), ord("ア"))
        self.assertEqual(shift_jis.unicode_of(0x889F), ord("亜"))  # the first level 1 kanji
        self.assertEqual(shift_jis.unicode_of(0x9872), ord("腕"))  # the last
        self.assertEqual(shift_jis.unicode_of(0x8173), ord("《"))  # a name's brackets
        self.assertEqual(shift_jis.unicode_of(0x8160), 0xFF5E)  # code page 932's tilde
        self.assertEqual(shift_jis.unicode_of(0x817F), 0)  # no character

    def test_characters_cover_kana_and_level_1_kanji(self):
        held = set(shift_jis.characters())
        for code in (0x829F, 0x82F1, 0x8340, 0x8396, 0x889F, 0x9872):
            self.assertIn(shift_jis.unicode_of(code), held)


if __name__ == "__main__":
    unittest.main()
