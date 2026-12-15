"""The language's pictures with words (src/features/language/language.c, european_swaps and
japanese_swaps; docs/language.md "Pictures with words"), read from the source: each table
names files the way the European executable picks them, so a slip (a missing letter, a
path served twice) fails here rather than as an English picture in a run."""

from __future__ import annotations

import re
import unittest
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[2] / "src/features/language/language.c"
ENTRY = re.compile(r'\{"(/[^"]+)", "(/[^"]+)"\}')


def table(name: str) -> list[tuple[str, str]]:
    text = SOURCE.read_text(encoding="utf-8")
    body = re.search(rf"static const Swap {name}\[\] = \{{(.*?)\n\}};", text, re.S)
    if body is None:
        raise AssertionError(f"{name} not found in {SOURCE}")
    return ENTRY.findall(body[1])


class PicturesTest(unittest.TestCase):
    def test_european_files_carry_the_language(self):
        swaps = table("european_swaps")
        self.assertGreaterEqual(len(swaps), 14)
        for us, european in swaps:
            # One %c (the letter, f g s) or %d (script byte 87), and otherwise the US name;
            # the US code opens the English save_hrse.mll and shop_hrse.mll by their "e".
            self.assertEqual(european.count("%c") + european.count("%d"), 1, european)
            stem = european.replace("%c", "").replace("%d", "")
            self.assertEqual(stem.lower(), re.sub(r"_hrse\.mll$", "_hrs.mll", us.lower()), (us, european))

    def test_each_us_file_is_served_once(self):
        for name in ("european_swaps", "japanese_swaps", "european_english_swaps"):
            served = [us.lower() for us, _ in table(name)]
            self.assertEqual(len(served), len(set(served)), name)

    def test_japanese_files_keep_their_names(self):
        # The Japanese disc names them as the US one does; the shop comes from the text map.
        for us, japanese in table("japanese_swaps"):
            self.assertEqual(us, japanese)

    def test_the_european_executables_set(self):
        # Every file the European executable picks by language (docs/language.md).
        served = {us.lower() for us, _ in table("european_swaps")}
        for path in ("/title/ts900000.mld", "/title/warning.mld", "/battle/command.mld", "/battle/pcwindow.mld",
                     "/battle/stsicon.mld", "/field/stsicon.mld", "/field/hrsbin_sbp.mll", "/field/sprite00.mld",
                     "/field/save_hrs.mll", "/field/shop_hrse.mll", "/field/ts000110.gvr", "/ending/sr.mll",
                     "/ending/srok.mll"):
            self.assertIn(path, served)


if __name__ == "__main__":
    unittest.main()
