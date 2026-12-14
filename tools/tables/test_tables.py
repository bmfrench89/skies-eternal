"""The schema check's coverage rule (tables.py check_coverage): a table whose count stops
short of its symbol or file leaves records a mod cannot reach, and the check must say so.
Run by tools/checks.sh:

    python3 -m unittest discover -s tools/tables -p "test_*.py"
"""

import copy
import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import tables  # noqa: E402


def schema() -> dict:
    return json.loads(tables.SCHEMA.read_text())


def table(data: dict, name: str) -> dict:
    return next(t for t in data["tables"] if t["name"] == name)


# The symbols the tables sit in, as symbols.txt gives them, so the test runs without the
# decomp submodule too (when it is checked out, tables.py check compares with the real file).
SYMBOLS = {
    "lbl_802C5790": (0x802C5790, 80 * 32),
    "lbl_802AD440": (0x802AD440, 0x3088),
}


class Coverage(unittest.TestCase):
    def test_the_schema_covers_every_symbol_and_file(self):
        tables.load(schema(), tables.load_symbols())

    def short(self, data: dict, name: str) -> str:
        table(data, name)["count"] -= 1
        with self.assertRaises(tables.SchemaError) as caught:
            tables.check_coverage(data["tables"], SYMBOLS)
        return str(caught.exception)

    def test_a_table_one_record_short_of_its_symbol(self):
        message = self.short(schema(), "weapons")
        self.assertIn("lbl_802C5790: weapons stops 0x20 bytes short", message)

    def test_the_second_table_in_a_shared_symbol(self):
        self.assertIn("lbl_802AD440: moves stops 0x24 bytes short", self.short(schema(), "moves"))

    def test_a_gap_between_tables_in_a_shared_symbol(self):
        message = self.short(schema(), "spell_actions")
        self.assertIn("lbl_802AD440: bytes 0x4ec to 0x510 are in no table (before moves)", message)

    def test_a_file_table_short_of_its_file(self):
        message = self.short(schema(), "super_move_learning")
        self.assertIn("battle/first.lmt: super_move_learning stops 0x2 bytes short", message)

    def test_an_undeclared_tail(self):
        data = schema()
        del table(data, "moves")["tail"]
        with self.assertRaises(tables.SchemaError) as caught:
            tables.check_coverage(data["tables"], SYMBOLS)
        self.assertIn("moves stops 0x4 bytes short", str(caught.exception))

    def test_a_tail_only_on_an_executable_table(self):
        data = schema()
        table(data, "experience")["tail"] = 2
        with self.assertRaises(tables.SchemaError) as caught:
            tables.load(data, {})
        self.assertIn("experience: a tail is", str(caught.exception))

    def test_the_whole_count_passes(self):
        tables.check_coverage(copy.deepcopy(schema())["tables"], SYMBOLS)


if __name__ == "__main__":
    unittest.main()
