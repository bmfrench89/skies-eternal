"""tools/language on made-up data: a .sot, a main.dol and a symbol table of our own."""

import os
import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import language  # noqa: E402


def make_sot(tables):
    """tables: [(name, [bytes])] -> .sot bytes."""
    header = 16 + 48 * len(tables)
    bodies, entries, offset = b"", b"", header
    for name, strings in tables:
        body = b"".join(s + b"\0" for s in strings)
        entries += name.encode().ljust(32, b"\0") + struct.pack("<IIHHI", offset, 0xFFFFFFFF, len(strings),
                                                                 0xFFFF, len(body))
        bodies += body
        offset += len(body)
    return struct.pack("<II8x", len(tables), header + len(bodies)) + entries + bodies


def make_dol(data_address, data):
    """A DOL with one data section (section 7) at data_address."""
    offsets = [0] * 18
    addresses = [0] * 18
    sizes = [0] * 18
    offsets[7], addresses[7], sizes[7] = 0x100, data_address, len(data)
    head = struct.pack(">18I", *offsets) + struct.pack(">18I", *addresses) + struct.pack(">18I", *sizes)
    return head.ljust(0x100, b"\0") + data


class SotTest(unittest.TestCase):
    def test_reads_tables_in_order(self):
        data = make_sot([("WeaponDataTable", [b"Cutlass", b"", b"P\xe9e"]), ("guildMsgTbl", [b"Hi"])])
        tables = language.read_sot(data)
        self.assertEqual([t.name for t in tables], ["WeaponDataTable", "guildMsgTbl"])
        self.assertEqual(tables[0].strings, [b"Cutlass", b"", b"P\xe9e"])
        self.assertEqual(language.text(tables[0].strings[2]), "Pée")

    def test_rejects_wrong_size_and_counts(self):
        data = bytearray(make_sot([("T", [b"a", b"b"])]))
        with self.assertRaises(language.Malformed):
            language.read_sot(bytes(data) + b"\0")
        struct.pack_into("<H", data, 16 + 40, 3)  # three strings where two are
        with self.assertRaises(language.Malformed):
            language.read_sot(bytes(data))

    def test_text_keeps_unassigned_bytes(self):
        self.assertEqual(language.text(b"\xab\x81\xbb\x85"), "«\x81»…")


class MapTest(unittest.TestCase):
    def test_strings_symbols_and_pointers(self):
        base = 0x80300000
        # Two strings, one with Shift-JIS brackets, then a pointer table to both.
        data = b"Cutlass\0" + b"\x81\x73Vyse\x81\x74\0" + b"\0" * 3
        pointers = struct.pack(">II", base, base + 8)
        dol = make_dol(base, data + pointers)
        with tempfile.TemporaryDirectory() as tmp:
            symbols_txt = Path(tmp) / "symbols.txt"
            symbols_txt.write_text(
                f"lbl_80300000 = .data:0x{base:08X}; // type:object size:0x14\n"
                f"lbl_80300014 = .data:0x{base + 0x14:08X}; // type:object size:0x8\n")
            names = Path(tmp) / "names.json"
            names.write_text('{"names": {}, "data": {"80300014": {"name": "weapon_names", "what": "", '
                             '"evidence": ""}}}')
            symbols = language.Symbols(symbols_txt, names)
            english = [language.Table("WeaponDataTable", 0, [b"Cutlass", b"\xabVyse\xbb", b"Nope", b""], 0)]
            (tm,) = language.map_tables(english, dol, symbols)
        self.assertEqual((tm.exact, tm.punctuation, tm.unmatched, tm.empty), (1, 1, 1, 1))
        self.assertEqual(tm.string_symbols, {"lbl_80300000": 2})
        self.assertEqual(tm.pointer_symbols, {"weapon_names": 2})
        self.assertEqual(tm.entries[1]["pointers"][0]["offset"], 4)


class ClassifyTest(unittest.TestCase):
    def test_ranges_merge_across_small_gaps(self):
        a = bytes(64)
        b = bytearray(a)
        b[3] = 1
        b[10] = 1
        b[50] = 1
        self.assertEqual(language.differing_ranges(a, bytes(b)), [(3, 11), (50, 51)])
        self.assertEqual(language.differing_ranges(b"ab", b"abcd"), [(2, 4)])

    def test_text_change_and_suffix_rule(self):
        with tempfile.TemporaryDirectory() as tmp:
            us, eu = Path(tmp) / "us", Path(tmp) / "eu"
            (us / "field").mkdir(parents=True)
            (eu / "files" / "field").mkdir(parents=True)  # Dolphin's Extract Entire Disc
            (eu / "sys").mkdir()
            (us / "field" / "a001.bin").write_bytes(b"\0" * 32 + b"Open the door\0" + b"\0" * 32)
            (eu / "files" / "field" / "a001.bin").write_bytes(b"\0" * 32 + b"Ouvrir la porte\0" + b"\0" * 30)
            (us / "field" / "command.mld").write_bytes(b"x")
            (eu / "files" / "field" / "command.mld").write_bytes(b"x")
            (eu / "files" / "field" / "commandf.mld").write_bytes(b"y")
            report = language.classify(us, eu, ["field"])
        self.assertEqual(report["changed"]["field/a001.bin"]["kind"], "text")
        self.assertIn("Ouvrir la porte", report["changed"]["field/a001.bin"]["text_eu"])
        self.assertEqual(report["eu_only"]["field/commandf.mld"],
                         {"translates": "field/command.mld", "language": "french"})


if __name__ == "__main__":
    unittest.main()
