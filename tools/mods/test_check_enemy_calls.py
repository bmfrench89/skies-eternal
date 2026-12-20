"""Tests for check_enemy_calls.py, on a made-up API and made-up scripts."""
import os
import sys
import unittest
from fractions import Fraction

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_enemy_calls as c  # noqa: E402

API = {
    "tests": [
        {"lua": "chance(11)"}, {"lua": "chance(21)"},
        {"lua": "self.hp_at_most(1/2)"}, {"lua": "self.hp_at_most(1/4)"},
        {"lua": "self.is_last_enemy()"},
    ],
    "pickers": [{"lua": "target.random_party_without_status(0x4000)"}, {"lua": "target.random_party()"}],
}


class CheckEnemyCalls(unittest.TestCase):
    def setUp(self):
        self.allowed = c.allowed_values(API)

    def test_numbers(self):
        self.assertEqual(c.number("26"), 26)
        self.assertEqual(c.number("1 / 2"), Fraction(1, 2))
        self.assertEqual(c.number("0x4000"), 0x4000)
        self.assertIsNone(c.number("status.sleep"))
        self.assertIsNone(c.number(""))

    def test_only_fixed_argument_calls_are_kept(self):
        self.assertEqual(set(self.allowed), {"chance", "self.hp_at_most", "target.random_party_without_status"})

    def test_a_refused_value_is_found_with_its_line(self):
        text = "if chance(21) then\n  if chance(26) then return end\nend\n"
        problems = c.check_text(text, self.allowed)
        self.assertEqual(problems, [(2, "chance(26)", "11, 21")])

    def test_allowed_values_and_names_pass(self):
        text = ("if self.hp_at_most(1/2) and chance(11) then end\n"
                "return attack(target.random_party_without_status(16384))\n"
                "return attack(target.random_party_without_status(status.sleep))\n")
        self.assertEqual(c.check_text(text, self.allowed), [])

    def test_a_fraction_not_taken(self):
        self.assertEqual(c.check_text("if self.hp_at_most(1/3) then end", self.allowed),
                         [(1, "self.hp_at_most(1/3)", "1/4, 1/2")])

    def test_comments_are_left_out(self):
        text = ("-- chance(26) was too often\n"
                "x = 1 -- not chance(5)\n"
                "--[[ chance(7)\n chance(8) ]] y = chance(9)\n"
                "s = 'a -- chance(21)'\n")
        self.assertEqual(c.check_text(text, self.allowed), [(4, "chance(9)", "11, 21")])

    def test_the_bundled_mods_pass(self):
        self.assertEqual(c.main([]), 0)


if __name__ == "__main__":
    unittest.main()
