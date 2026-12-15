"""dolmap.py on made-up DOLs: a "US" DOL, and an "other" one with code and data inserted,
its addresses moved and some strings taken out to a string table. The map must rebuild
the US data exactly, through the same recipe the C loader replays."""

from __future__ import annotations

import random
import struct
import unittest

import dolmap
from dolmap import Symbol

TEXT = 0x80005600
RODATA = 0x80200000
DATA = 0x80210000
BSS = 0x80220000
SDA2 = 0x80238000  # r2
SDA = 0x80230000   # r13


def dol_bytes(sections: list[tuple[int, int, bytes]], bss: tuple[int, int]) -> bytes:
    """sections: (index 0-17, address, bytes)."""
    header = bytearray(0x100)
    body = bytearray()
    for index, address, data in sections:
        struct.pack_into(">I", header, 4 * index, 0x100 + len(body))
        struct.pack_into(">I", header, 0x48 + 4 * index, address)
        struct.pack_into(">I", header, 0x90 + 4 * index, len(data))
        body += data
    struct.pack_into(">III", header, 0xD8, bss[0], bss[1], TEXT)
    return bytes(header + body)


class Game:
    """A made-up program: functions that call each other and load data through r13 and
    lis/addi pairs, and data with pointers to functions, data and bss."""

    def __init__(self, seed: int = 7):
        rng = random.Random(seed)
        self.functions = []  # (name, size)
        self.functions.append(("__init_registers", 0x20))
        for i in range(60):
            self.functions.append((f"fn_{i}", 4 * rng.randint(8, 40)))
        self.rodata = [(f"rodata_{i}", 4 * rng.randint(2, 12), rng.random() < 0.3) for i in range(40)]
        self.data = [(f"data_{i}", 4 * rng.randint(2, 12)) for i in range(40)]
        self.bss = [(f"bss_{i}", 4 * rng.randint(1, 8)) for i in range(20)]
        self.rng = rng
        self.bodies = {name: [rng.getrandbits(32) & 0x03FFFFFF | (rng.choice((3, 4, 5, 6, 7, 31)) << 26)
                              for _ in range(size // 4)] for name, size in self.functions}
        self.contents = {name: bytes(rng.choice(b"abcdefgh") for _ in range(size - 1)) + b"\0"
                         if is_string else bytes(rng.getrandbits(8) & 0x3F for _ in range(size))
                         for name, size, is_string in self.rodata}
        self.contents.update({name: bytes(rng.getrandbits(8) & 0x3F for _ in range(size)) for name, size in self.data})
        self.calls = {name: rng.choice(self.functions)[0] for name, _ in self.functions[1:]}
        self.loads = {name: rng.choice(self.data)[0] for name, _ in self.functions[1:]}
        self.pointers = {name: rng.choice([f for f, _ in self.functions] + [d for d, _ in self.data] +
                                          [b for b, _ in self.bss]) for name, _ in self.data[::3]}

    def layout(self, gaps: dict[str, int]) -> dict[str, int]:
        """Addresses, with `gaps[name]` bytes inserted before an object."""
        out = {}
        for base, items in ((TEXT, self.functions), (RODATA, [(n, s) for n, s, _ in self.rodata]),
                            (DATA, self.data), (BSS, self.bss)):
            address = base
            for name, size in items:
                address += gaps.get(name, 0)
                out[name] = address
                address += size
        return out

    def build(self, gaps: dict[str, int], moved_strings: set[str]) -> tuple[bytes, dict[str, int]]:
        at = self.layout(gaps)
        text = bytearray()
        for name, size in self.functions:
            while TEXT + len(text) < at[name]:
                text += struct.pack(">I", 0x60000000)  # nop filler
            words = list(self.bodies[name])
            if name == "__init_registers":
                words[:4] = [(15 << 26) | (2 << 21) | (SDA2 >> 16), (14 << 26) | (2 << 21) | (2 << 16),
                             (15 << 26) | (13 << 21) | (SDA >> 16), (14 << 26) | (13 << 21) | (13 << 16)]
            else:
                here = at[name]
                target = at[self.calls[name]]
                words[1] = (18 << 26) | ((target - (here + 4)) & 0x03FFFFFC) | 1
                d = at[self.loads[name]]
                words[2] = (15 << 26) | (4 << 21) | (((d + 0x8000) >> 16) & 0xFFFF)
                words[3] = (14 << 26) | (4 << 21) | (4 << 16) | (d & 0xFFFF)
            text += b"".join(struct.pack(">I", w) for w in words)

        def section(base, items):
            out = bytearray()
            for name, size in items:
                while base + len(out) < at[name]:
                    out += b"\0"
                content = bytearray(self.contents[name])
                if name in moved_strings:
                    content = bytearray(size)
                if name in self.pointers:
                    struct.pack_into(">I", content, 0, at[self.pointers[name]])
                out += content
            return bytes(out)

        rodata = section(RODATA, [(n, s) for n, s, _ in self.rodata])
        data = section(DATA, self.data)
        bss_size = at[self.bss[-1][0]] + self.bss[-1][1] - BSS
        return dol_bytes([(1, TEXT, bytes(text)), (7, RODATA, rodata), (8, DATA, data)], (BSS, bss_size)), at

    def symbols(self, at: dict[str, int]) -> list[Symbol]:
        out = [Symbol(n, ".text" if n != "__init_registers" else ".init", at[n], "function", s)
               for n, s in self.functions]
        out += [Symbol(n, ".rodata", at[n], "object", s) for n, s, _ in self.rodata]
        out += [Symbol(n, ".data", at[n], "object", s) for n, s in self.data]
        out += [Symbol(n, ".bss", at[n], "object", s) for n, s in self.bss]
        return sorted(out, key=lambda s: s.address)


def sot_bytes(tables: list[tuple[str, list[bytes]]]) -> bytes:
    header = bytearray(struct.pack("<IIII", len(tables), 0, 0, 0))
    blobs = bytearray()
    offset = 16 + 48 * len(tables)
    for name, strings in tables:
        blob = b"\0".join(strings) + b"\0"
        header += name.encode().ljust(32, b"\0") + struct.pack("<IIHHI", offset + len(blobs), 0xFFFFFFFF,
                                                               len(strings), 0xFFFF, len(blob))
        blobs += blob
    return bytes(header + blobs)


class DolMapTest(unittest.TestCase):
    def test_rebuilds_the_us_data(self):
        game = Game()
        us_bytes, us_at = game.build({}, set())
        moved = {n for n, _, is_string in game.rodata if is_string}
        gaps = {"fn_20": 0x40, "fn_41": 0x18, "rodata_10": 0x30, "data_5": 0x20, "data_30": 0x8, "bss_7": 0x10}
        other_bytes, _ = game.build(gaps, moved)
        sot = sot_bytes([("Strings", [game.contents[n][:-1] for n in sorted(moved)])])
        us, other = dolmap.Dol(us_bytes), dolmap.Dol(other_bytes)
        aligner = dolmap.Aligner(us, other, game.symbols(us_at), lambda m: None)
        aligner.run()
        table = dolmap.read_sot(sot)
        the_map = dolmap.build_map(aligner, us, other, table, "TEST")
        dolmap.refine(the_map, aligner, us, other, table)
        out = dolmap.synthesize(the_map, other, table)
        self.assertEqual(dolmap.differences(the_map, aligner, us, out), [])
        self.assertEqual(len(the_map["strings"]), len(moved))
        # The map survives its text form.
        self.assertEqual(dolmap.parse_map(dolmap.dump_map(the_map)), the_map)

    def test_translator_takes_the_last_segment_holding_an_address(self):
        t = dolmap.Translator([(0x100, 0x1000, 0x100), (0x180, 0x2000, 0x10)])
        self.assertEqual(t(0x110), 0x1010)
        self.assertEqual(t(0x184), 0x2004)
        self.assertEqual(t(0x190), 0x1090)
        self.assertIsNone(t(0x200))


class LeftoverTextTest(unittest.TestCase):
    """The helpers that fill text the European compiler pooled elsewhere."""

    def test_strings_of_an_object(self):
        self.assertEqual(dolmap.object_strings(b"ab\0\0cd\0"), [(0, b"ab"), (4, b"cd")])

    def test_pointer_words_are_not_text(self):
        # The save list's "New file" follows pointers in its object.
        blob = b"\x80\x20\x41\x42New file\0\0\0\0"
        out = dolmap.without_pointers(blob, 0x80001000, lambda w: w == 0x80204142)
        self.assertEqual(dolmap.object_strings(out), [(4, b"New file")])

    def test_spells_a_string_from_few_pieces(self):
        blobs = [(0x9000, b"/title/ts900000\0"), (0xA000, b"x.mld\0")]
        self.assertEqual(dolmap.spell(b"/title/ts900000.mld", blobs, 3), [(0, 0x9000, 15), (15, 0xA001, 4)])
        self.assertIsNone(dolmap.spell(b"/title/ts900000.mld", blobs, 1))
        self.assertIsNone(dolmap.spell(b"/title/Q", blobs, 3))

    def test_plain_text(self):
        self.assertTrue(dolmap.plain_text(b"Cannot Change\nEquipment"))
        self.assertFalse(dolmap.plain_text(b"\x01\x02\x03"))

    def test_newlines_as_the_string_table_writes_them(self):
        self.assertEqual(dolmap.escaped(b"a\nb"), b"a\\nb")
        self.assertIsNone(dolmap.escaped(b"ab"))


if __name__ == "__main__":
    unittest.main()
