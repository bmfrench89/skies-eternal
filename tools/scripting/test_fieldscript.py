"""Tests for fieldscript.py on scripts built here (no disc data)."""

import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import fieldscript as fs  # noqa: E402

LAYOUTS = {0x0: ("script_cmd_if", "XJ"), 0x3: ("script_cmd_switch", "XN(WJ)"),
           0x9: ("script_cmd_skip_to_marker", "#9"), 0xA: ("script_cmd_goto", "J"),
           0xB: ("script_cmd_call", "J"), 0xC: ("script_cmd_return", ""),
           0x11: ("script_cmd_flag_set", "X"), 0x16: ("script_cmd_16_stub", "!"),
           0x81: ("script_cmd_register_payload", "#B"), 0x90: ("script_cmd_print_mes", "RX"),
           0x91: ("script_cmd_message_payload", "XRX"), 0x92: ("script_cmd_post_object_tag03", "XX"),
           0x93: ("script_cmd_create_objects_tag1e", "#A"), 0x94: ("script_cmd_load_pair_table", "N(XXX)")}


def table() -> fs.Table:
    opcodes = []
    for n in range(fs.OPCODE_COUNT):
        handler, layout = LAYOUTS.get(n, (f"fn_{n:08X}", None))
        opcodes.append(fs.Opcode(n, handler, layout, 0, 0))
    return fs.Table(opcodes, 255.0)


def num(value: float) -> list[int]:
    """A float constant as the compiler writes it: token 0x04000000, then the f32."""
    return [0x04000000, struct.unpack(">I", struct.pack(">f", value))[0]]


def expr(*parts) -> list[int]:
    words = []
    for part in parts:
        words += part if isinstance(part, list) else [part]
    return words + [fs.END_TOKEN]


class Builder:
    """Assembles a script body word by word, with labels resolved at the end."""

    def __init__(self):
        self.words: list[object] = []
        self.labels: dict[str, int] = {}
        self.entries: list[tuple[str, str, int]] = []

    def here(self) -> int:
        return len(self.words) * 4

    def label(self, name: str, entry: bool = True, flags: int = 0):
        self.labels[name] = self.here()
        if entry:
            self.entries.append((name, name, flags))

    def emit(self, *words):
        for w in words:
            self.words.extend(w if isinstance(w, list) else [w])

    def jump(self, name: str):
        self.words.append(("rel", name))

    def text(self, data: bytes):
        data += b"\0"
        data += b"\0" * (-len(data) % 4)
        for i in range(0, len(data), 4):
            self.words.append(("raw", data[i:i + 4]))

    def build(self) -> bytes:
        body = bytearray()
        for i, w in enumerate(self.words):
            if isinstance(w, tuple) and w[0] == "rel":
                body += struct.pack(">I", (self.labels[w[1]] - i * 4) & 0xFFFFFFFF)
            elif isinstance(w, tuple):
                body += w[1]
            else:
                body += struct.pack(">I", w & 0xFFFFFFFF)
        head = struct.pack(">4HI", 2002, 6, 14, 1, len(self.entries))
        for name, target, flags in self.entries:
            head += struct.pack(">I", self.labels[target] | flags) + name.encode().ljust(16, b"\0")
        return head + bytes(body)


def frame(b: Builder, value: float = 1.0):
    b.emit(9, num(value), fs.END_TOKEN)


class ExpressionTests(unittest.TestCase):
    def render(self, *parts):
        return fs.render_expression(expr(*parts)[:-1], table())

    def test_infix_and_precedence(self):
        # flag[0x10E] == 1 && flag[0x112] == 0
        text, odd = self.render(0x2000010E, num(1), 4, 0x20000112, num(0), 4, 8)
        self.assertEqual(text, "flag[0x10E] == 1 && flag[0x112] == 0")
        self.assertEqual(odd, [])
        text, _ = self.render(num(2), num(3), num(4), 14, 11)  # 2 * (3 + 4)
        self.assertEqual(text, "2 * (3 + 4)")

    def test_assignment_keeps_both_values(self):
        text, odd = self.render(0x50000037, 0x5000000E, 10)
        self.assertEqual(text, "var[55] = var[14]")
        self.assertEqual(odd, [])

    def test_immediates_and_names(self):
        text, _ = self.render(0x08000500 | 0x33)  # 5 + 0x33/255
        self.assertEqual(text, fs.number(5 + 0x33 / 255.0))
        self.assertEqual(self.render(0x50000000)[0], "gold")
        self.assertEqual(self.render(0x40000003)[0], "table[3]")
        self.assertEqual(self.render(0x10000004)[0], "byte[4]")
        self.assertEqual(fs.render_expression([0x7F7FFFFF], table())[0], "none")

    def test_leftovers_are_reported(self):
        text, odd = self.render(0x5000000A, num(1043))
        self.assertIn("also left: 1043", text)
        self.assertEqual(len(odd), 1)


class DecodeTests(unittest.TestCase):
    def scene(self) -> bytes:
        b = Builder()
        b.label("init")
        frame(b)
        b.emit(0, expr(0x20000509, num(0), 4)); b.jump("skip")        # if not (...) -> skip
        b.emit(0x11, expr(num(0x509)))                                # flag_set
        b.label("skip", entry=False)
        b.emit(0xB); b.jump("M03026")                                 # call (falls through)
        b.emit(0xC)
        b.label("M03026")
        frame(b)
        b.emit(0x92, expr(num(3026)), expr(num(2)))                   # Gordo's face
        b.emit(0x90); b.jump("Ms001"); b.emit(0x7F7FFFFF)             # print_mes Ms001, none
        b.emit(0x90); b.jump("Ms002"); b.emit(expr(num(1)))           # print_mes Ms002, 1
        b.emit(0x91, expr(num(2))); b.jump("Ms003"); b.emit(0x7F7FFFFF)  # a choice
        b.emit(0x3, expr(0x50000009), 2, 1); b.jump("done")           # switch (var[9]) { 1 ...; default ... }
        b.emit(0xFFFFFFFF); b.jump("done")
        b.label("done", entry=False)
        b.emit(swap := fs.swap32(0xA)); b.jump("end")                 # goto, opcode word little-endian
        b.label("end", entry=False)
        b.emit(0xD, 0xC)                                              # a chained return
        b.label("Ms001")
        frame(b)
        b.text(b"\\h(\x81\x73Gordo\x81\x74)Hmm.\\e")
        b.label("Ms002")
        frame(b)
        b.text(b"\\h(\x81\x73Vyse\x81\x74)Hi.\\e")
        b.label("Ms003")
        frame(b)
        b.text(b"\\h(\x81\x73What will you do?\x81\x74)[Stay.]\\n[Go.]\\c")
        b.label("MA001")                                              # shown by name from outside
        frame(b)
        b.text(b"\\h(\x81\x73De\x7fLoco\x81\x74)Ha!\\e")
        self.assertEqual(swap, 0x0A000000)
        return b.build()

    def test_decodes_every_flow(self):
        script = fs.Script("t.sct", self.scene(), table())
        self.assertEqual(script.problems, [])
        self.assertEqual(script.build_date, (2002, 6, 14, 1))
        printer = fs.Printer(script)
        text = printer.dump()
        self.assertIn("if not (flag[0x509] == 0) -> L", text)
        self.assertIn("flag_set flag[0x509]", text)
        self.assertIn("call -> M03026", text)
        self.assertIn('print_mes Ms001 "\\h(《Gordo》)Hmm.\\e", none', text)
        self.assertIn("switch (answer) { 1 -> L", text)
        self.assertIn("default -> L", text)
        self.assertIn("goto -> L", text)
        self.assertIn("opcode word stored little-endian", text)
        self.assertIn("+return", text)
        self.assertIn('message 1 "\\h(《De Loco》)Ha!\\e"', text)
        self.assertNotIn("words no flow reaches", text)
        swapped = [i for i in script.instructions.values() if i.swapped]
        self.assertEqual(len(swapped), 1)

    def test_check_finds_nothing_in_a_clean_script(self):
        script = fs.Script("t.sct", self.scene(), table())
        result = fs.check_script(script, b"abcdehprsux")
        self.assertEqual(result["severe"], [])
        self.assertEqual(result["messages"], 4)
        self.assertEqual(result["unshown"], 1)  # MA001

    def test_speakers(self):
        script = fs.Script("t.sct", self.scene(), table())
        lines = fs.lines_of(script)
        by_label = {line["label"]: line for line in lines}
        self.assertEqual(by_label["Ms001"]["speaker"], "Gordo")
        self.assertEqual(by_label["Ms001"]["entry"], "M03026")
        self.assertEqual(by_label["Ms001"]["faces"], [3026])
        self.assertEqual(by_label["Ms002"]["faces"], [])
        self.assertTrue(by_label["Ms003"]["choice"])
        self.assertEqual(by_label["MA001"]["speaker"], "De Loco")
        objects = fs.scene_objects(lines)
        self.assertEqual([(o["object"], o["speaker"], o["how"]) for o in objects], [(3026, "Gordo", "talk")])

    def test_problems_the_game_trips_over(self):
        b = Builder()
        b.label("init")
        b.emit(0xA, 0x7FFF0000)          # goto far outside the file
        b.label("loop")
        b.emit(0x16)                      # a stub: the cursor never moves on
        script = fs.Script("bad.sct", b.build(), table())
        result = fs.check_script(script, b"abcdehprsux")
        self.assertTrue(any("jump outside the script body" in s for s in result["severe"]))
        self.assertTrue(any("never moves the cursor" in s for s in result["severe"]))

    def test_goto_swaps_a_little_endian_offset(self):
        b = Builder()
        b.label("init")
        b.emit(0xA, fs.swap32(8))        # +8, stored little-endian: the game swaps it
        b.emit(0xC)
        b.emit(0xC)
        script = fs.Script("le.sct", b.build(), table())
        self.assertEqual(script.problems, [])
        self.assertIn(script.body + 12, script.instructions)  # the offset word's address + 8
        self.assertNotIn(script.body + 8, script.instructions)

    def test_payloads_counts_and_broadcasts(self):
        b = Builder()
        b.label("init")
        b.emit(0x81, expr(num(70)), 0x1C, 0x92, expr(num(33901)), expr(num(1)))  # register_payload
        b.emit(0x93, expr(num(0)), 2, expr(num(1014)), expr(num(1015)))          # #A with two
        b.emit(0x94, 1, expr(num(1)), expr(num(2)), expr(num(3)))                 # N(XXX)
        b.emit(0xC)
        script = fs.Script("p.sct", b.build(), table())
        self.assertEqual(script.problems, [])
        text = fs.Printer(script).dump()
        self.assertIn("register_payload 70, { post_object_tag03 33901, 1 }", text)
        self.assertIn("create_objects_tag1e 0, 1014, 1015", text)
        self.assertIn("load_pair_table {1, 2, 3}", text)
        self.assertEqual(fs.lines_of(script), [])


class MessageTests(unittest.TestCase):
    def test_speaker_and_codes(self):
        self.assertEqual(fs.speaker_of(b"\\h(\x81\x73Aika\x81\x74)Hi"), "Aika")
        self.assertEqual(fs.speaker_of(b"\\h(\x81\x40)You received it."), "")
        self.assertIsNone(fs.speaker_of(b"no name"))
        # 0x83 0x5C is one Shift-JIS character, not a backslash code.
        self.assertEqual(fs.message_codes(b"\x83\x5Cx\\n\\wc(3)\\e"), [b"n", b"wc", b"e"])


class AklzTests(unittest.TestCase):
    def test_literals_and_a_reference(self):
        # "abcabcabc": three literals, then a reference to the window's 0xFEE for 6 bytes.
        stream = bytes([0b0111]) + b"abc" + bytes([0xEE, 0xF3])
        data = b"AKLZ" + struct.pack(">III", 0x7E3F5164, 1, 9) + stream
        self.assertEqual(fs.aklz(data), b"abcabcabc")
        self.assertEqual(fs.aklz(b"plain"), b"plain")


class TableTests(unittest.TestCase):
    def test_layouts_come_from_the_port_decoder(self):
        layouts = fs.handler_layouts(fs.DECODER.read_text())
        self.assertGreater(len(layouts), 250)
        self.assertEqual(layouts["script_cmd_if"], "XJ")
        self.assertEqual(layouts["script_cmd_print_mes"], "RX")
        named = set(fs.handler_addresses().values()) | {h for h, _, _ in fs.PORT_OPCODES.values()}
        unnamed = [h for h in layouts if h not in named and not h.startswith("fn_")]
        self.assertEqual(unnamed, [], "a handler in script_data.c has no row in config/names.json")
        for handler in (fs.FACE, fs.CHOICE):
            self.assertIn(handler, layouts)


if __name__ == "__main__":
    unittest.main()
