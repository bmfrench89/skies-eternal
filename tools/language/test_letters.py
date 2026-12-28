"""The language mods' letters (tools/language/letters.py): the committed file reads, and the
characters the port looks up without an accent are the ones Unicode says (letter_forms.h)."""

import os
import subprocess
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))


class Letters(unittest.TestCase):
    def test_check(self):
        run = subprocess.run([sys.executable, os.path.join(HERE, "letters.py"), "check"], capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)


if __name__ == "__main__":
    unittest.main()
