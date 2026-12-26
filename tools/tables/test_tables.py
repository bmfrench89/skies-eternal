"""The schema check's coverage rule (tables.py check_coverage): a table whose count stops
short of its symbol or file leaves records a mod cannot reach, and the check must say so;
and a table's extra records (room for a mod's new ones), which the rule leaves out.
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


class Extra(unittest.TestCase):
    """Extra records (skies: mods, docs/new-moves.md part 2): room after the disc's records
    for a mod's new ones, which the disc does not have."""

    def refused(self, change) -> str:
        data = schema()
        change(data)
        with self.assertRaises(tables.SchemaError) as caught:
            tables.load(data, {})
        return str(caught.exception)

    def test_extras_are_not_counted_on_the_disc(self):
        data = schema()
        table(data, "weapons")["extra"] = 5  # past its symbol: not on the disc, so not covered
        tables.check_coverage(data["tables"], SYMBOLS)
        tables.load(data, {})

    def test_the_s_moves_have_two(self):
        data = schema()
        self.assertEqual(table(data, "super_moves")["extra"], 2)
        self.assertEqual(table(data, "super_move_learning")["extra"], 2)
        self.assertEqual(table(data, "super_move_learning")["extra_empty"], "ff00")

    def test_the_enemies_moves_have_forty_eight(self):
        """Their first starts in the bytes that are left of the table's symbol, so the header needs the tail."""
        moves = table(schema(), "moves")
        self.assertEqual((moves["count"], moves["extra"], moves["tail"]), (309, 48, 4))

    def test_bad_extras_are_refused(self):
        self.assertIn("super_moves: extra is a positive number",
                      self.refused(lambda d: table(d, "super_moves").update(extra=0)))
        self.assertIn("super_moves: extra is a positive number",
                      self.refused(lambda d: table(d, "super_moves").update(extra=True)))
        self.assertIn("enemy: extra is a positive number", self.refused(lambda d: table(d, "enemy").update(extra=2)))
        self.assertIn("super_move_learning: extra_empty is not 2 bytes",
                      self.refused(lambda d: table(d, "super_move_learning").update(extra_empty="ff")))
        self.assertIn("weapons: extra_empty, but no extra records",
                      self.refused(lambda d: table(d, "weapons").update(extra_empty="00" * 32)))

    def test_the_header_and_the_reference_carry_them(self):
        data = tables.load(schema(), {})
        header = tables.header(data)
        self.assertIn("static const unsigned char skies_table_super_move_learning_extra_empty[] = {0xFF, 0x00};", header)
        self.assertRegex(header, r'\{"super_moves", .*, 2, 0, NULL\},')
        self.assertRegex(header, r'\{"super_move_learning", .*, 2, 0, skies_table_super_move_learning_extra_empty\},')
        self.assertRegex(header, r'\{"moves", .*, 48, 4, NULL\},')
        self.assertRegex(header, r'\{"weapons", .*, 0, 0, NULL\},')
        reference = tables.reference(data)
        self.assertIn("## Extra records", reference)
        self.assertIn("`super_moves` 26 and 27, `moves` 309 to 356, `super_move_learning` 26 and 27.", reference)
        self.assertIn("Then 2 [extra records](#extra-records), 26 and 27, that the disc does not have: each is the "
                      "bytes `ff00` until a mod gives it.", reference)


if __name__ == "__main__":
    unittest.main()
