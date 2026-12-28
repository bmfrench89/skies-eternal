"""Tests for machoweaken.py: a weak definition in a Mach-O object's symbol table."""

import struct
import unittest

import machoweaken


def macho(symbols):
    """An object that is only a symbol table: (name, type, flags) each."""
    strings, table = b"\0", b""
    for name, kind, flags in symbols:
        table += struct.pack("<IBBHQ", len(strings), kind, 1, flags, 0)
        strings += name.encode() + b"\0"
    header = struct.pack("<IIIIIIII", machoweaken.MH_MAGIC_64, 0x0100000C, 0, 1, 1, 24, 0, 0)
    command = struct.pack("<IIIIII", 2, 24, 56, len(symbols), 56 + len(table), len(strings))
    return bytearray(header + command + table + strings)


def flags(data, index):
    return struct.unpack_from("<H", data, 56 + 16 * index + 6)[0]


class MachoWeakenTest(unittest.TestCase):
    def test_only_the_named_definition_changes(self):
        data = macho([("_a", 0x0F, 0), ("_ab", 0x0F, 0x20), ("_b", 0x0F, 0)])
        machoweaken.weaken(data, "_ab")
        self.assertEqual([flags(data, i) for i in range(3)], [0, 0xA0, 0])

    def test_an_undefined_or_missing_symbol_is_an_error(self):
        with self.assertRaisesRegex(ValueError, "not defined"):
            machoweaken.weaken(macho([("_a", 0x01, 0)]), "_a")
        with self.assertRaisesRegex(ValueError, "not defined"):
            machoweaken.weaken(macho([("_a", 0x0F, 0)]), "_b")

    def test_a_private_symbol_is_an_error(self):
        for kind in (0x0E, 0x1F):
            with self.assertRaisesRegex(ValueError, "private"):
                machoweaken.weaken(macho([("_a", kind, 0)]), "_a")

    def test_another_format_is_an_error(self):
        with self.assertRaisesRegex(ValueError, "Mach-O"):
            machoweaken.weaken(bytearray(b"\x7fELF" + bytes(60)), "_a")


if __name__ == "__main__":
    unittest.main()
