"""Checks what tools/mods/crewless_ship/gen_towns.py writes for The Crewless Ship (docs/crewless-ship.md): that the files
in the mod are what it makes, that everything a town's script asks for is there, and that the six keep out of each other's
way. No disc: the disc's own scripts, which these are added to, are not read."""

import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "crewless_ship"))
import gen_towns  # noqa: E402

BOX = 48        # letters of a line that the message box has room for


class Towns(unittest.TestCase):
    def test_the_files_are_what_the_table_makes(self):
        for path, text in gen_towns.made().items():
            with self.subTest(path=path):
                self.assertEqual((gen_towns.MOD / path).read_text(encoding="utf-8"), text, "run gen_towns.py")

    def test_what_a_script_asks_for_is_there(self):
        for who, one in gen_towns.CREW.items():
            with self.subTest(who=who):
                self.assertTrue((gen_towns.MOD / "files" / "field" / f'{one["file"]}.mld').exists(), "run build_crew.py")
                script, texts = gen_towns.script(who), gen_towns.texts(who)
                said = set(re.findall(r"text\.(\w+)", script))
                self.assertEqual(said, set(re.findall(r"^  (\w+) = ", texts, re.M)))
                self.assertEqual(set(re.findall(r"files\.(\w+)", script)), {f'{one["file"]}_mld'})
                prizes = (gen_towns.MOD / "tables" / "prizes.lua").read_text(encoding="utf-8")
                self.assertIn(f'"{one["prize"][1]}"', prizes)
                self.assertIn(f'[{one["prize"][0]}]', prizes)
                rows = (gen_towns.MOD / "enemies.lua").read_text(encoding="utf-8")
                self.assertIn(f'[{256 + one["order"]}] = ', rows)

    def test_the_lines_fit_the_box(self):
        for who, one in gen_towns.CREW.items():
            for text in one["greets"] + one["loses"]:
                with self.subTest(who=who, text=text):
                    lines = text.split("\n")
                    self.assertLessEqual(len(lines), 2)
                    self.assertLessEqual(max(map(len, lines)), BOX)

    def test_none_takes_what_another_has(self):
        for key in ("order", "file", "lantern", "prize"):
            has = [one[key] for one in gen_towns.CREW.values()]
            self.assertEqual(len(has), len(set(has)), key)
        self.assertLessEqual(max(one["order"] for one in gen_towns.CREW.values()), 5)

    def test_the_town_goes_on_after_the_fight(self):
        """The game loads the town again after a battle and keeps the flags of the visit, so `init` clears them, and the
        script takes the black away: the disc's own never does here."""
        for who, one in gen_towns.CREW.items():
            with self.subTest(who=who):
                script = gen_towns.script(who)
                init = script.split("function around.init()")[1].split("\nend")[0]
                for flag in (0x7F0, *one["again"]):
                    self.assertIn(f"clear(flags.f0{flag:X})", init)
                loop = script.split("function around.loop()")[1].split("\nend")[0]
                self.assertLess(loop.index("loop_disc()\n  if"), loop.index("fn_8020170C(30)"))
                falls = script.split(f"function {who}_falls()")[1].split("\nend")[0]
                self.assertIn("clear(flags.f043F)", falls, "the player can walk again")
                self.assertEqual(falls.count("add_item("), 1)


if __name__ == "__main__":
    unittest.main()
