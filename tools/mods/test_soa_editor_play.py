import tempfile
import unittest
from pathlib import Path

import soa_editor_play


class Command(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.port = self.root / "build" / "release" / "skies-eternal"
        self.port.parent.mkdir(parents=True)
        self.port.touch()
        self.disc = self.root / "disc.iso"
        self.disc.touch()

    def test_the_editors_settings_become_options(self):
        built = self.root / "mod" / "build"
        built.mkdir(parents=True)
        env = {"SKIES_DISC": str(self.disc), "SOAL_SCENE": "me002a", "SOAL_SCT_DIR": str(built),
               "SOAL_CARD": str(self.root / "play" / "card-a.raw"), "SKIES_ARGS": "--bloom --fps 60"}
        self.assertEqual(soa_editor_play.command(env, self.root), [
            str(self.port), "--disc", str(self.disc), "--no-scripts", "--files", str(built),
            "--start-scene", "me002a", "--card-dir", str(self.root / "play" / "skies-card"),
            "--bloom", "--fps", "60"])

    def test_a_project_with_nothing_built_has_no_files(self):
        env = {"SKIES_DISC": str(self.disc), "SOAL_SCENE": "me002a", "SOAL_SCT_DIR": str(self.root / "none")}
        self.assertNotIn("--files", soa_editor_play.command(env, self.root))

    def test_what_is_missing_is_named(self):
        with self.assertRaisesRegex(ValueError, "SKIES_DISC"):
            soa_editor_play.command({}, self.root)
        with self.assertRaisesRegex(ValueError, "SKIES_ETERNAL"):
            soa_editor_play.command({"SKIES_DISC": str(self.disc)}, self.root / "empty")


if __name__ == "__main__":
    unittest.main()
