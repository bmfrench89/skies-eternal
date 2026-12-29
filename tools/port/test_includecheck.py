"""Tests for includecheck.py."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import includecheck  # noqa: E402


class Missing(unittest.TestCase):
    def test_a_header_only_another_branch_has(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "saves").mkdir()
            source, near, far = root / "saves/a.c", root / "saves/near.h", root / "sdk/far.h"
            near.write_text("")
            source.write_text('#include "near.h"\n#include "far.h"\n#include "sdk/far.h"\n#include <math.h>\n'
                              '#include "../savestate/kept_begin.h"\n#include "gone.h"\n')
            found = [name for _, name in includecheck.missing([source], [source, near, far])]
            self.assertEqual(found, ["../savestate/kept_begin.h", "gone.h"])


if __name__ == "__main__":
    unittest.main()
