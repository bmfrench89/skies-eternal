"""patch.py on made-up files: nothing from a disc."""

import random
import struct
import unittest
import zlib

import patch


class PatchTest(unittest.TestCase):
    def setUp(self):
        r = random.Random(7)
        self.source = bytes(r.randrange(256) for _ in range(5000))
        new = bytes(r.randrange(256) for _ in range(700))
        # an edit as models.py import makes one: words changed in place, a block inserted
        # before the end, a stretch moved
        edited = bytearray(self.source)
        edited[40:44] = b"\x00\x00\x13\x88"
        edited[2000:2000] = new
        edited += self.source[100:400]
        self.result = bytes(edited)

    def test_round_trip(self):
        p = patch.make(self.source, self.result)
        self.assertEqual(patch.apply(self.source, p), self.result)
        _, steps = patch.steps(p)
        added = sum(len(s[1]) for s in steps if s[0] == patch.ADD)
        self.assertLess(added, 700 + 64)  # the new bytes and little more
        self.assertLess(len(p), 700 + 200)

    def test_header(self):
        p = patch.make(self.source, self.result)
        self.assertEqual(p[:4], b"SKPT")
        self.assertEqual(struct.unpack_from("<IIIII", p, 4),
                         (1, len(self.source), zlib.crc32(self.source), len(self.result), zlib.crc32(self.result)))
        self.assertEqual(p[-1], 0)

    def test_other_bytes_refused(self):
        p = patch.make(self.source, self.result)
        other = bytearray(self.source)
        other[10] ^= 1
        with self.assertRaises(ValueError):
            patch.apply(bytes(other), p)

    def test_identical_and_empty(self):
        self.assertEqual(patch.apply(self.source, patch.make(self.source, self.source)), self.source)
        self.assertEqual(patch.apply(self.source, patch.make(self.source, b"")), b"")
        self.assertEqual(patch.apply(b"", patch.make(b"", b"abc")), b"abc")


if __name__ == "__main__":
    unittest.main()
