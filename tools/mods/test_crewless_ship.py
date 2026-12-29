"""Checks what tools/mods/crewless_ship/gen_towns.py writes for The Crewless Ship (docs/crewless-ship.md): that the files
in the mod are what it makes, that everything a town's script asks for is there, and that the six keep out of each other's
way. No disc: the disc's own scripts, which these are added to, are not read."""

import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "crewless_ship"))
sys.path.insert(0, os.path.join(HERE, "..", "models"))
import patch  # noqa: E402
import gen_corner  # noqa: E402
import gen_finale  # noqa: E402
import gen_towns  # noqa: E402

BOX, LINES = 48, 3      # letters of a line, and lines below the speaker's name, that the message box has room for


class Towns(unittest.TestCase):
    def test_the_files_are_what_the_table_makes(self):
        for path, content in gen_towns.made().items():
            with self.subTest(path=path):
                content = content if isinstance(content, bytes) else content.encode("utf-8")
                self.assertEqual((gen_towns.MOD / path).read_bytes(), content, "run gen_towns.py")

    def test_what_a_script_asks_for_is_there(self):
        for who, one in gen_towns.hides():
            with self.subTest(who=who, script=one["script"]):
                self.assertTrue((gen_towns.MOD / "files" / "field" / f'{one["file"]}.mld').exists(), "run build_crew.py")
                script, texts = gen_towns.script(who, one), gen_towns.texts(who, one)
                said = set(re.findall(r"text\.(\w+)", script))
                self.assertEqual(said, set(re.findall(r"^  (\w+) = ", texts, re.M)))
                self.assertEqual(set(re.findall(r"files\.(\w+)", script)), {f'{one["file"]}_mld'})
                prizes = (gen_towns.MOD / "tables" / "prizes.lua").read_text(encoding="utf-8")
                self.assertIn(f'"{one["prize"][1]}"', prizes)
                self.assertIn(f'[{one["prize"][0]}]', prizes)
                rows = (gen_towns.MOD / "enemies.lua").read_text(encoding="utf-8")
                self.assertIn(f'[{256 + one["order"]}] = ', rows)

    def test_what_the_end_asks_for_is_there(self):
        """The ship battle and the deck (gen_finale.py), and the lamplighter (gen_corner.py)."""
        made, names = gen_towns.made(), gen_towns.names()
        for script, texts in ((f"events/add/{gen_finale.BATTLE}.lua", f"text/add/{gen_finale.BATTLE}.lua"),
                              (f"events/{gen_finale.DECK}.lua", f"text/{gen_finale.DECK}.lua"),
                              (f"events/add/{gen_corner.SCRIPT}.lua", f"text/add/{gen_corner.SCRIPT}.lua")):
            with self.subTest(script=script):
                said = set(re.findall(r"text\.(\w+)", made[script]))
                self.assertEqual(said, set(re.findall(r"^  (\w+) = ", made[texts], re.M)))
                for name in re.findall(r"files\.(\w+)", made[script]):
                    self.assertIn(f"  {name} = ", names)
        for file in (f"field/{gen_finale.FILE}.mld", "field/a363a.mld", "field/a584a.mld.patch", "field/a584a.mld.from",
                     f"battle/s{gen_finale.STAGE}.sml", f"battle/s{gen_finale.STAGE}.sst"):
            self.assertTrue((gen_towns.MOD / "files" / file).exists(), file)
        rows = (gen_towns.MOD / "enemies.lua").read_text(encoding="utf-8")
        self.assertIn(f"[{gen_finale.ROW}] = ", rows)
        prizes = (gen_towns.MOD / "tables" / "prizes.lua").read_text(encoding="utf-8")
        self.assertIn(f"[{gen_finale.PRIZE[0]}]", prizes)
        self.assertIn(f'"{gen_finale.PRIZE[1]}"', prizes)

    def test_the_ship_s_rules(self):
        """Five turns of four rounds, and the script goes by the fingerprint of the file beside it."""
        data = gen_finale.rules_file()
        self.assertEqual(len(data), (5 * 4 * 10 + 2) * 2)
        self.assertIn(f"0x{gen_finale.fingerprint():016X}", gen_finale.rules())

    def test_the_ghost_ship_is_her_own(self):
        """Her file says which of the enemy ships she is, in one byte of it; left as it is, the disc's Blackbeard comes."""
        _, steps = patch.steps((gen_towns.MOD / "files" / "field" / "a584a.mld.patch").read_bytes())
        at, byte, kept = 0, 0x62EB, False
        for step in steps:
            long = step[2] if step[0] == patch.COPY else len(step[1])
            kept = kept or (step[0] == patch.COPY and step[1] == at and at <= byte < at + long)
            at += long
        self.assertFalse(kept)
        self.assertIn("[15]", (gen_towns.MOD / "tables" / "ship.lua").read_text(encoding="utf-8"))

    def test_the_lines_fit_the_box(self):
        said = {who: one["greets"] + one["loses"] for who, one in gen_towns.CREW.items()}
        said["battle"] = [text for _, _, text in gen_finale.BATTLE_TEXTS]
        said["deck"] = [text for _, _, text in gen_finale.DECK_TEXTS]
        said["corner"] = (gen_corner.MEETS + gen_corner.ALL + gen_finale.COMES + gen_finale.WENT_HOME
                          + [gen_corner.YES, gen_corner.NO, gen_corner.EMPTY, gen_corner.GONE, gen_finale.COMES_NO]
                          + [text for one in gen_corner.CREW.values() for text in one])
        for who, texts in said.items():
            for text in texts:
                with self.subTest(who=who, text=text):
                    lines = text.split("\n")
                    self.assertLessEqual(len(lines), LINES)
                    self.assertLessEqual(max(map(len, lines)), BOX)

    def test_the_names_fit_the_records(self):
        """A name that is too long for its record keeps the whole game from starting."""
        prizes = (gen_towns.MOD / "tables" / "prizes.lua").read_text(encoding="utf-8")
        for name in re.findall(r'^      name = "([^"]*)"', prizes, re.M):
            with self.subTest(name=name):
                self.assertLessEqual(len(name), 17)

    def test_none_takes_what_another_has(self):
        for key in ("order", "file", "lantern", "prize"):
            has = [one[key] for one in gen_towns.CREW.values()]
            self.assertEqual(len(has), len(set(has)), key)
        self.assertLessEqual(max(one["order"] for one in gen_towns.CREW.values()), 5)

    def test_the_town_goes_on_after_the_fight(self):
        """The game loads the town again after a battle and keeps the flags of the visit, so `init` clears them, and the
        script takes the black away: the disc's own never does here."""
        for who, one in gen_towns.hides():
            with self.subTest(who=who, script=one["script"]):
                script = gen_towns.script(who, one)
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
