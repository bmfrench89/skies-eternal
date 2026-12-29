"""Tests of the test saves ngplus.py makes, on saves made up here."""

import importlib.util
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("ngplus", HERE / "ngplus.py")
ngplus = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ngplus)


def made_up(path, gold, items, put_by=0):
    image = bytearray(ngplus.SIZE)
    struct.pack_into(">4b", image, ngplus.PARTY, 0, -1, -1, -1)
    struct.pack_into(">i", image, ngplus.GOLD, gold)
    struct.pack_into(">i", image, ngplus.PUT_BY, put_by)
    for i in range(ngplus.CELLS):
        struct.pack_into(">hb", image, ngplus.PROGRESS + ngplus.ITEMS + 4 * i, *(items[i] if i < len(items) else (-1, 0)))
    total = 0
    for word in struct.unpack(f">{ngplus.CHECKSUM // 4}I", image[:ngplus.CHECKSUM]):
        total ^= word
    struct.pack_into(">I", image, ngplus.CHECKSUM, total)
    path.write_bytes(bytes(ngplus.IMAGE) + image)
    return path


class Purse(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.rich = made_up(self.folder / "rich.gci", 9999999, [(240, 90), (242, 60), (300, 1)])
        self.poor = made_up(self.folder / "poor.gci", 3442, [(240, 4), (241, 2)])
        self.out = self.folder / "out.gci"

    def run_it(self, *args):
        return subprocess.run([sys.executable, HERE / "ngplus.py", *map(str, args)], capture_output=True, text=True)

    def test_gold_and_items(self):
        before = self.rich.read_bytes()
        done = self.run_it("purse", self.rich, self.out, "--gold", 3442, "--items", self.poor, "--keep", 300)
        self.assertEqual(done.returncode, 0, done.stderr)
        save = ngplus.Save(self.out)
        self.assertEqual(save.items(), {240: 4, 241: 2, 300: 1})
        self.assertEqual(struct.unpack_from(">i", save.image, ngplus.GOLD)[0], 3442)
        self.assertEqual(self.rich.read_bytes(), before)
        self.assertIn("item 242: 60 to 0", done.stdout)

    def test_gold_alone_leaves_the_bag(self):
        self.assertEqual(self.run_it("purse", self.rich, self.out, "--gold", 0).returncode, 0)
        self.assertEqual(ngplus.Save(self.out).items(), {240: 90, 242: 60, 300: 1})

    def test_never_over_the_save_itself(self):
        self.assertNotEqual(self.run_it("purse", self.rich, self.rich, "--gold", 1).returncode, 0)

    def test_a_split_party_is_refused(self):
        split = made_up(self.folder / "split.gci", 100, [], put_by=5000)
        for args in (("tag", split, self.rich, self.out), ("purse", split, self.out, "--gold", 1)):
            done = self.run_it(*args)
            self.assertNotEqual(done.returncode, 0)
            self.assertIn("split", done.stderr)
            self.assertFalse(self.out.exists())


if __name__ == "__main__":
    unittest.main()
