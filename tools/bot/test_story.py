"""Tests of what story.py learns from lost tries, on traces made up here."""

import argparse
import contextlib
import importlib.util
import io
import json
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
spec = importlib.util.spec_from_file_location("story", HERE / "story.py")
story = importlib.util.module_from_spec(spec)
spec.loader.exec_module(story)

START = ["fight 17 0 0 start 1", "enemy 4 138 9000 A", "member 0 0 4000 V", "member 1 1 4000 A"]
TELL = ["turn 4 12 55 0 Engage"]
STORM = ["turn 4 12 54 0 Waltz", "hp 0 1000", "heavy 138 2 75 12 54", "hp 1 1500", "heavy 138 2 62 12 54", "turn 0 6 0 0 -",
         "hp 0 4000", "hp 1 4000"]
BLOW = ["turn 4 12 51 0 Explode", "hp 0 3000"]


class Tells(unittest.TestCase):
    def learned(self, *turns, end="fight lost 3"):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder) / "label" / "30-0"
            out.mkdir(parents=True)
            lines = [line for part in (START, *turns) for line in part] + [end]
            (out / "events.txt").write_text("".join(f"{100 + i} {line}\n" for i, line in enumerate(lines)))
            return story.tells(Path(folder))

    def test_a_move_always_followed_by_the_storm(self):
        self.assertEqual(self.learned(TELL, STORM, BLOW, TELL, STORM), ["tell 17 55 75"])

    def test_once_is_not_enough(self):
        self.assertEqual(self.learned(TELL, STORM), [])

    def test_a_promise_not_kept(self):
        self.assertEqual(self.learned(TELL, STORM, TELL, STORM, TELL, BLOW), [])

    def test_a_hit_that_ends_the_battle_or_finds_one_member_says_nothing(self):
        last = ["turn 4 12 54 0 Waltz", "down 0", "down 1"]
        alone = ["down 1", *TELL, "turn 4 12 54 0 Waltz", "hp 0 1000", "heavy 138 6 75 12 54"]
        self.assertEqual(self.learned(TELL, STORM, TELL, STORM, TELL, last), ["tell 17 55 75"])
        self.assertEqual(self.learned(TELL, STORM, TELL, STORM, alone), ["tell 17 55 75"])

    def test_a_blow_on_one_of_two_breaks_it(self):
        self.assertEqual(self.learned(TELL, STORM, TELL, STORM, TELL, ["turn 4 12 550 0 -", "down 0"]), [])

    def test_a_storm_that_also_comes_alone(self):
        self.assertEqual(self.learned(TELL, STORM, TELL, STORM, BLOW, STORM), [])

    def test_a_battle_won_teaches_nothing(self):
        self.assertEqual(self.learned(TELL, STORM, TELL, STORM, end="fight won 3"), [])


class Broadsides(unittest.TestCase):
    FIGHT = ("1 shipfight 547 a", "1 ship 0 0 36000 36000 Delphinus", "1 ship 1 47 240000 240000 Zelos", "2 shipturn 1 50 99",
             "3 shiphp 0 22000", "4 shipround 0", "5 shiphp 0 36000", "6 shiphp 1 101000", "7 shipround 1", "8 shipturn 2 50 99",
             "9 shiphp 0 25000", "9 shiphp 0 15500", "10 shipround 0", "11 shiphp 1 60000", "12 shipround 1", "13 shiphp 0 0")

    def lines(self, *fight):
        with tempfile.TemporaryDirectory() as folder:
            (Path(folder) / "a/44-0").mkdir(parents=True)
            (Path(folder) / "a/44-0/events.txt").write_text("\n".join(fight) + "\n")
            return story.broadsides(Path(folder))

    def test_the_largest_hit_and_when_it_came(self):
        self.assertEqual(self.lines(*self.FIGHT, "14 shipfight lost 2"), ["broadside 547 57 43"])

    def test_a_battle_won_teaches_nothing(self):
        self.assertEqual(self.lines(*self.FIGHT, "14 shipfight won 2"), [])

    def test_small_hits_teach_nothing(self):
        self.assertEqual(self.lines(*self.FIGHT[:8], "9 shiphp 0 22000", "10 shipround 0", "11 shiphp 0 8000",
                                    "12 shipfight lost 2"), [])


class Tries(unittest.TestCase):
    def test_a_later_try_ends_its_first_plain_walk_later(self):
        goals = ["map 2 a", "walk 1 2 20", "walk 3.5 -4    # 900", "walk 5 6"]
        self.assertEqual(story.nudged(goals, 0), goals)
        self.assertEqual(story.nudged(goals, 1), ["map 2 a", "walk 1 2 20", "walk 3.5 -4 6", "walk 5 6"])
        self.assertEqual(story.nudged(goals, 9)[2], "walk 3.5 -4 2")
        self.assertEqual(story.nudged(["stop"], 1), ["stop"])

    def test_a_pack_learns_from_its_own_lost_tries_too(self):
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(story, "OUT", Path(folder)), \
                mock.patch.object(story, "lessons", lambda _: ["storm 3 129 70", "storm 9 1 80", "calls 9"]), \
                mock.patch.object(story, "tells", lambda _: ["tell 9 55 75"]), \
                mock.patch.object(story, "broadsides", lambda _: []):
            self.assertEqual(len(story.learnt()), 4)
            (Path(folder) / "lessons.txt").write_text("calls 23\nstorm 3 129 62\n")
            self.assertEqual(story.learnt(), ["calls 23", "storm 3 129 62", "storm 9 1 80", "calls 9"])


class Pack(unittest.TestCase):
    def test_a_pack_brings_the_recordings_its_routes_play(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "routes").mkdir()
            (root / "rec.txt").write_text("5000 0 0 0 0 0 0 0 0 0\n")
            (root / "routes/7.route").write_text(f"pad {root / 'rec.txt'}\nclip 10 20\nstop\n")
            (root / "7.gci").write_bytes(b"save")
            (root / "starts.json").write_text(json.dumps({"7": "7.gci"}))
            (root / "frames.json").write_text(json.dumps({"7": 5000}))
            options = argparse.Namespace(out=str(root / "p.zip"), sessions=["7"], end=None, without=[])
            with mock.patch.object(story, "OUT", root), mock.patch.object(story, "PLAY", root), \
                    contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(story.cmd_pack(options), 0)
            with zipfile.ZipFile(options.out) as pack:
                here = "build/bot/story"
                self.assertEqual(pack.read(f"{here}/routes/7.route").decode(), f"pad {here}/pads/7-rec.txt\nclip 10 20\nstop\n")
                self.assertEqual(pack.read(f"{here}/pads/7-rec.txt"), (root / "rec.txt").read_bytes())
                self.assertEqual(json.loads(pack.read(f"{here}/starts.json")), {"7": "starts/7.gci"})


if __name__ == "__main__":
    unittest.main()
