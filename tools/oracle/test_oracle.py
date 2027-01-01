"""Tests for oracle.py's reading of a recording; no Dolphin, no disc."""
import unittest

import oracle

A = oracle.A_BUTTON


def entry(frame, buttons, stick=0):
    return [frame, buttons, stick] + [0] * 7


class DialoguePresses(unittest.TestCase):
    def test_a_turn_is_one_tick_of_a(self):
        seen = oracle.dialogue_presses([entry(0, 0)], [100])
        self.assertEqual(seen, [entry(0, 0), entry(100, A), entry(102, 0)])

    def test_the_rest_of_the_pad_stays(self):
        seen = oracle.dialogue_presses([entry(0, 0), entry(90, 0x200, 40), entry(101, 0x200, 50)], [100])
        self.assertEqual(seen, [entry(0, 0), entry(90, 0x200, 40), entry(100, A | 0x200, 40),
                                entry(101, A | 0x200, 50), entry(102, 0x200, 50)])

    def test_a_held_button_is_let_go_first(self):
        seen = oracle.dialogue_presses([entry(0, 0), entry(50, A), entry(200, 0)], [100])
        self.assertEqual(seen, [entry(0, 0), entry(50, A), entry(98, 0), entry(100, A), entry(200, 0)])

    def test_before_the_first_line(self):
        self.assertEqual(oracle.dialogue_presses([], [10]), [entry(10, A), entry(12, 0)])


if __name__ == "__main__":
    unittest.main()
