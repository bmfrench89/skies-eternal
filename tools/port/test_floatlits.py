"""Tests for floatlits.py's numbers and token alignment (no disc needed)."""

import random
import struct
import unittest

import floatlits as F


def f32_bits(value: float) -> int:
    return struct.unpack(">I", struct.pack(">f", value))[0]


def f64_bits(value: float) -> int:
    return struct.unpack(">Q", struct.pack(">d", value))[0]


class Numbers(unittest.TestCase):
    def test_shortest_literals(self):
        cases = {
            (f32_bits(-1.0), "float"): "-1.0f",
            (f32_bits(255.0), "float"): "255.0f",
            (f32_bits(0.1), "float"): "0.1f",
            (f32_bits(3.0517578125e-05), "float"): "3.0517578e-5f",
            (f32_bits(0.017453292519943295), "float"): "0.017453292f",
            (0x80000000, "float"): "-0.0f",
            (1, "float"): "1e-45f",
            (f64_bits(4503601774854144.0), "double"): "4503601774854144.0",
            (f64_bits(0.5), "double"): "0.5",
        }
        for (bits, kind), text in cases.items():
            self.assertEqual(F.shortest_literal(bits, kind), text)

    def test_no_literal_for_inf_or_nan(self):
        self.assertIsNone(F.shortest_literal(0x7F800000, "float"))
        self.assertIsNone(F.shortest_literal(0x7FC00000, "float"))

    def test_round_trip(self):
        rng = random.Random(1)
        for _ in range(3000):
            bits = rng.getrandbits(32)
            text = F.shortest_literal(bits, "float")
            if text is not None:
                self.assertEqual(F.literal_bits(text), ("float", bits))
        for _ in range(1000):
            bits = rng.getrandbits(64)
            text = F.shortest_literal(bits, "double")
            if text is not None:
                self.assertEqual(F.literal_bits(text), ("double", bits))

    def test_parse_rounds_once(self):
        # Nearest float to 1 + 2^-24 + 2^-60 is 1 + 2^-23: a detour through double
        # would round to 1 + 2^-24 first, a tie, and then to 1.0.
        text = repr(1 + 2.0 ** -24) + "000000000001f"
        self.assertEqual(F.literal_bits(text), ("float", f32_bits(1 + 2.0 ** -23)))
        self.assertEqual(F.literal_bits("1.0"), ("double", f64_bits(1.0)))
        with self.assertRaises(ValueError):
            F.literal_bits("1f")


class PaddedFloats(unittest.TestCase):
    def test_eight_byte_floats_are_floats(self):
        padded = F.padded_floats()
        self.assertIn("lbl_80348238", padded)
        constants = F.sdata2_constants()
        self.assertTrue(all(constants[label][1] == "float" for label in padded))


class Alignment(unittest.TestCase):
    def test_changed_runs(self):
        old = "extern const f32 lbl_80348000;\nf32 f(f32 x)\n{\n    return x - lbl_80348000;\n}\n"
        new = "f32 f(f32 x)\n{\n    return x - (-1.0f);\n}\n"
        self.assertEqual(F.changed_runs(old, new), [
            (["extern", "const", "f32", "lbl_80348000", ";"], []),
            (["lbl_80348000"], ["(", "-", "1.0f", ")"]),
        ])


if __name__ == "__main__":
    unittest.main()
