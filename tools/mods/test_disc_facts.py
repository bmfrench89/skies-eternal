"""Tests of the pagoda's disc_facts.py on a made-up disc (no disc data): that each part finds and
prints what is there, and that what is missing or broken is told and does not stop the rest."""

import contextlib
import io
import json
import os
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools" / f) for f in ("mods/twin_dragon_pagoda", "models", "effects")]
import disc_facts  # noqa: E402
import effects  # noqa: E402
import ninja  # noqa: E402
import room  # noqa: E402
import stage  # noqa: E402
import test_effects  # noqa: E402
import test_room  # noqa: E402

PEARL = ROOT / "assets" / "mods" / "twin_dragon_pagoda" / "files" / "beff" / "d240630000.mlk"
FIRST = 0x802C5000              # where the made-up program's one section begins


def scene(*commands):
    """A command table of (command, {field: value})."""
    rows = {r["lua"]: r for r in effects.load_schema()[0].values()}
    return test_effects.table([(rows[name], values) for name, values in commands])


def records(*rows):
    body = b"".join(struct.pack(">4hI2h2f", *row) for row in rows)
    return struct.pack(">hhIII", 0, 1, 0, len(rows), 0) + body


def program():
    """A program whose S-move 4 is Aika's, and whose tables hold numbers to look for."""
    data = bytearray(0x3C000)

    def put(address, layout, *values):
        struct.pack_into(">" + layout, data, address - FIRST, *values)

    at = 0x802C52B0 + 4 * 48
    put(at, "16s", b"Made Up\x83")
    put(at + 0x12, "h", 21)
    for offset, value in ((0x16, 4), (0x17, 1), (0x18, 1), (0x19, 17), (0x1F, 3), (0x20, 40)):
        put(at + offset, "b", value)
    put(at + 0x1C, "h", 555)
    put(0x802DAFA8 + 4 * 8, "I", 0x8000DDFC)
    put(0x803008C0, "I", 2)
    head = bytearray(0x100)
    struct.pack_into(">I", head, 0x1C, 0x100)
    struct.pack_into(">I", head, 0x48 + 0x1C, FIRST)
    struct.pack_into(">I", head, 0x90 + 0x1C, len(data))
    return bytes(head) + bytes(data)


class Facts(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.disc = Path(folder.name) / "files"
        self.disc.mkdir()

    def write(self, name, data):
        path = self.disc / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)

    def run_it(self, *more):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            code = disc_facts.main([str(self.disc), *more])
        return code, out.getvalue()

    def fill(self):
        yard = test_room.Maker()
        yard.add("floor", test_room.quad(-125, -125, 125, 125))
        for n in (0, 62, 76):
            sml, sst, _ = stage.build(yard.data(), n)
            self.write(f"battle/s{n:03d}.sml", sml)
            self.write(f"battle/S{n:03d}.SST", sst)
        hall = test_room.Maker()
        hall.add("hall", test_room.quad(-20, -20, 20, 20))
        hall.add("walk", test_room.quad(-20, -20, 20, 20))
        for name in disc_facts.ROOMS:
            self.write(f"field/{name}.mld", room.build(hall.data(), name)[0])
        # Models with motions, of the mod's own.
        moving = next(m for _, m in ninja.archive_members(PEARL.read_bytes()) if ninja.ModelFile(m).records[0].motions
                      and ninja.ModelFile(m).records[0].models)
        for name in ("ma001", "mb100", "mg000", "mg003", "mg009", "mg019", "mg022", "mg065", "mg095", "mg119"):
            self.write(f"BCHARA/{name}.mld", moving)
            self.write(f"BCHARA/{name}.std", records((0, 1, 0, 0, 0, 0, 7, 1.0, 1.0),
                                                     (1, 1, 0, 0, 0, 0, 0, 1.0, 1.0)))
        self.write("BCHARA/ma001.std", records((0x18, 1, 8, 0, 0x88000000, 40, 0, 2.5, 1.0),
                                               (0x18, 1, 8, 77, 0x88000000, 60, 0, 2.5, 1.0),
                                               (0x18, 1, 8, 0, 0x88000000, 5, 0, 2.5, 1.0),
                                               (0x18, 1, 8, 77, 0x88080000, 41, 0, 2.5, 1.0),
                                               (0x15, 1, 8, 3, 0x88000000, -1, 2, 2.5, 1.0)))
        self.write("BCHARA/ma0010.std", scene(("stage_fade", {"kind": 0x18, "sub": 40, "flags": 0x4000})))
        self.write("BCHARA/common.std", scene(("stage_fade", {"kind": 0x18, "sub": 7})))
        self.write("BCHARA/damage.std", scene(("stage_fade", {"kind": 0x18, "sub": 62}),
                                              ("stage_fade", {"kind": 0x18, "sub": 163})))

    def test_a_whole_disc(self):
        self.fill()
        dol = self.disc.parent / "main.dol"
        dol.write_bytes(program())
        code, text = self.run_it("--dol", str(dol))
        self.assertEqual(code, 0, text)
        for line in ("3 stages: 0, 62, 76", "stage 200: free",
                     "  4 (40) Made Up\\x83: 1, 1, 4, 17, 555, 3, 40, 21  <- Aika",
                     "common.std: scenes for moves none; 63: no, 163: no",
                     "damage.std: scenes for moves 62, 163; 63: no, 163: yes",
                     "scene kind 0x18 sub 40: 1 commands", "  0 0 0 0 0 0 0 0 8000ddfc 0 0 0 0 0",
                     "  2 0 0 0 0 0 0 0 0 0", "the Dragon Pearl asks for motion 64 (none of hers)"):
            self.assertIn(line, text.splitlines())
        self.assertIn("flags 0x4000", text)
        self.assertRegex(text, r"action 0x18 value 40: motion 0 \(\d+ frames\)")
        self.assertRegex(text, r"action 0x18 value 60: motion 77 \(none of hers\)")
        self.assertIn("action 0x15 value -1: motion 3", text)
        self.assertIn("action 0x18 value 41: a motion from a file of the move's own, flags 0x88080000", text)
        self.assertNotIn("value 5:", text)              # a spell's, and there are 36 of those
        self.assertEqual(text.count("light_list {"), 2)     # stages 62 and 76
        self.assertEqual(text.count(", a floor,"), len(disc_facts.ROOMS))
        self.assertEqual(text.count("out from its middle"), 9)
        self.assertRegex(text, r"  76: \d+, 1, 4, 1, 2, 0, 0\n")

    def test_whose_program_it_is(self):
        dol = self.disc.parent / "main.dol"
        dol.write_bytes(program())
        config = ROOT / "config"
        usa, europe = (json.loads((config / name).read_text(encoding="utf-8"))["dol_sha1"]
                       for name in ("retail_data.json", "regions/GEAP8P.json"))
        # The disc has no files here, and the creatures' part tells that for each and counts as read.
        for made, careful, read in ((None, 2, 3), (usa, 0, 3), (europe, 0, 1)):
            sha1 = mock.Mock(return_value=mock.Mock(hexdigest=lambda made=made: made))
            with mock.patch.object(disc_facts.hashlib, "sha1", sha1) if made else contextlib.nullcontext():
                text = self.run_it("--dol", str(dol))[1]
            self.assertEqual(text.count("CAREFUL: main.dol is not the USA release's program"), careful, text)
            self.assertIn(f"{read} of 8 parts read", text)
            self.assertEqual(text.count("this is the European release's program"), 2 if made == europe else 0)

    def test_a_disc_that_has_the_stage(self):
        self.fill()
        self.write("battle/s200.sst", b"")
        self.assertIn("stage 200: THE DISC HAS ONE\nstage 200: only sst\n", self.run_it()[1])

    def test_what_is_missing_or_broken_does_not_stop_the_rest(self):
        self.fill()
        self.write("field/a028f.mld", b"\0" * 7)
        (self.disc / "BCHARA" / "damage.std").unlink()
        (self.disc / "BCHARA" / "mg022.mld").unlink()
        self.write("BCHARA/mb100.mld", struct.pack(">6I", 0, 0, 0, 0, 0, 0x4E4D4C44))
        self.write("BCHARA/mg000.mld", b"AKLZ~?Qd=")
        self.write("BCHARA/mg003.mld", b"")
        self.write("BCHARA/mg009.std", b"")
        code, text = self.run_it()              # and no program
        self.assertEqual(code, 1)
        self.assertIn("4 of 8 parts read", text)
        for part in ("main.dol: no such file; give the program with --dol",
                     "bchara/damage.std: the disc has no such file",
                     "enemy 150: mg022.mld: FileNotFoundError: bchara/mg022.mld: the disc has no such file",
                     "enemy 100: no model in mb100.mld", "enemy 128: mg000.mld: ", "enemy 131: mg003.mld: ",
                     "enemy 147 (mg019.mld): x "):
            self.assertIn(part, text)
        self.assertRegex(text, r"enemy 137 \(mg009.mld\): x .*, its model's own size, for its records are not read: ")

    def test_how_large_a_creature_is_drawn(self):
        """1 + a tenth of the height of its first record of action 1, up to the one of type 3."""
        self.fill()

        def reach(*rows):
            self.write("BCHARA/mg022.std", records(*rows))
            line = next(line for line in self.run_it()[1].splitlines() if line.startswith("enemy 150 "))
            return float(line.split(" to ")[1].split(",")[0]), line

        stand = [(1, 1, 0, 0, 0, 0, height, 1.0, 1.0) for height in (10, 20, 0)]
        plain, line = reach(stand[2], stand[0])
        self.assertNotIn("times", line)
        for rows, times in (((stand[0], stand[1]), 2.0), (((0x18, 1, 0, 0, 0, 0, 5, 1.0, 1.0), stand[1]), 3.0),
                            (((0, 3, 0, 0, 0, 0, 0, 1.0, 1.0), stand[1]), 1.0)):
            far, line = reach(*rows)
            self.assertAlmostEqual(far, times * plain, delta=0.11)
            self.assertEqual(f"{times:g} times its model" in line, times != 1.0)

    def test_from_inside_the_files_folder(self):
        (self.disc.parent / "sys").mkdir()
        (self.disc.parent / "sys" / "main.dol").write_bytes(program())
        self.addCleanup(os.chdir, os.getcwd())
        os.chdir(self.disc)
        self.assertTrue(disc_facts.Disc(".").dol.exists())

    def test_an_empty_folder(self):
        code, text = self.run_it()
        self.assertEqual((code, text.count("not read: ")), (1, 7), text)

    def test_the_model_of_an_enemy(self):
        for enemy, name in ((0, "mb000"), (127, "mb127"), (128, "mg000"), (157, "mg029"), (158, "mg030"),
                            (162, "mg030"), (163, "mg035"), (242, "mg110"), (243, "mg115"), (246, "mg115"),
                            (247, "mg119"), (248, "mg119"), (249, "mg121"), (254, "mg125"), (255, "mg127")):
            self.assertEqual(disc_facts.model_name(enemy), name + ".mld", enemy)


if __name__ == "__main__":
    unittest.main()
