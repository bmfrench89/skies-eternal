#!/usr/bin/env python3
"""Field scripts (.sct): read them as text, check them, and map who says what.

The field scripts hold every cutscene, NPC conversation and ship-battle turn setup of the
game (docs/field-scripts.md). This reads them from the player's own disc, read-only, the
way the game's interpreter steps through them, and writes what it finds under build/.
Nothing it writes may be committed: it is the disc's content.

    fieldscript.py dump  --disc <extracted dir or main.dol dir> [-o build/fieldscripts]
        One readable .txt per script (labels, instructions with their operands as
        expressions, messages as text), plus index.txt and opcodes.txt.
    fieldscript.py check --disc <dir> [--json report.json]
        The static check of every script: each entry's flow decodes, ends at a return,
        a jump or a message, every jump lands on an instruction, nothing overlaps, every
        string ends; it also lists the dead code and the opcodes no script uses. Exits 1
        when a script has a problem the game would trip over.
    fieldscript.py table --disc <dir> [-o build/fieldscripts/table.txt]
        The opcode table (each opcode's Lua name, layout, types) for field_disc_check, the
        C round trip of every script through Lua (docs/modding/field-scripts.md).
    fieldscript.py speakers --disc <dir> [-o build/fieldscripts/speakers.tsv]
        The dialogue-to-character map: every message line with its speaker (the name in
        the box), the scene object that speaks it and the face it shows, from the
        scripts alone; then the speakers with their objects and faces, voted.

--disc is the folder the disc was extracted to (it holds field/*.sct and sys/main.dol),
or a disc image's main.dol beside a field/ folder. The opcode table (which handler each
opcode runs) comes from the user's main.dol, as in the port (decision 0005); each
handler's operand layout comes from src/formats/script_data.c, the decoder the port runs
at load, and its name from config/names.json. So this and the port cannot disagree on
how a script is laid out.
"""

from __future__ import annotations

import argparse
import collections
import json
import re
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DECODER = ROOT / "src" / "formats" / "script_data.c"
NAMES = ROOT / "config" / "names.json"

HEADER_SIZE = 0xC
ENTRY_SIZE = 0x14
OPCODE_COUNT = 0x10A
# The port's own opcodes after the disc's (src/game/include/script_data.h): handler, flags, kind.
# No disc script uses them; they have no address in the player's main.dol.
PORT_OPCODES = {0x10A: ("script_cmd_party_learn", 1, 0), 0x10B: ("script_cmd_object_shown", 1, 0),
                0x10C: ("script_cmd_player_push", 1, 0)}
MARKER = 0xD
END_TOKEN = 0x1D
DISPATCH_TABLE = 0x802F7940  # lbl_802F7940: {s32 flags, u16 kind, u16 pad, handler} per opcode
IMMEDIATE_DIVISOR = 0x8034C174  # lbl_8034C174: the fraction byte of a 0x08 immediate is over this
SENTINELS = {0x7F7FFFFF: "none", 0x00800000: "ground", 0x7FFFFFFF: "none", 0x7FFFFFFE: "none2"}

OPCODE_IF, OPCODE_SWITCH, OPCODE_MESSAGE_FRAME = 0x0, 0x3, 0x9
OPCODE_GOTO, OPCODE_CALL, OPCODE_RETURN = 0xA, 0xB, 0xC

OPERATORS = {0: "<", 1: "<=", 2: ">", 3: ">=", 4: "==", 5: "!=", 6: "&", 16: "&", 7: "|", 17: "|",
             8: "&&", 9: "||", 10: "=", 11: "*", 18: "*", 12: "/", 19: "/", 13: "%", 20: "%",
             14: "+", 21: "+", 15: "-", 22: "-"}
PRECEDENCE = {"=": 1, "||": 2, "&&": 3, "|": 4, "&": 5, "==": 6, "!=": 6, "<": 7, "<=": 7, ">": 7,
              ">=": 7, "+": 8, "-": 8, "*": 9, "/": 9, "%": 9}
# Named variables (script_eval_expression's 0x50 tokens that read the party record).
# From the code (script_eval_expression, script_cmd_set_battle_setting), not traced in a run.
VARIABLE_NAMES = {0: "gold", 1: "title_points", 2: "hp_vyse", 3: "hp_aika", 4: "hp_fina", 5: "hp_drachma",
                  6: "hp_enrique", 7: "hp_gilder", 9: "answer"}


def swap32(value: int) -> int:
    return struct.unpack("<I", struct.pack(">I", value))[0]


def as_float(word: int) -> float:
    return struct.unpack(">f", struct.pack(">I", word))[0]


def aklz(data: bytes) -> bytes:
    """AKLZ, the disc's LZ compression (aklz_decode_slice, src/engine/resource/aklz.c):
    "AKLZ", magic 0x7E3F5164, version, big-endian unpacked size, then LZSS with flag
    bytes read LSB first (1 = literal), 12-bit offsets into a 4 KB window that starts
    zeroed with its write position at 0xFEE, lengths 3..18. Data without the "AKLZ" tag
    comes back as it is."""
    if data[:4] != b"AKLZ":
        return data
    size = struct.unpack(">I", data[12:16])[0]
    window = bytearray(4096)
    pos = 0xFEE
    out = bytearray()
    i = 16
    while len(out) < size and i < len(data):
        flags = data[i]
        i += 1
        for bit in range(8):
            if len(out) >= size or i >= len(data):
                break
            if flags >> bit & 1:
                byte = data[i]
                i += 1
                out.append(byte)
                window[pos] = byte
                pos = (pos + 1) & 0xFFF
            else:
                low, high = data[i], data[i + 1]
                i += 2
                offset = low | (high & 0xF0) << 4
                for k in range((high & 0xF) + 3):
                    byte = window[(offset + k) & 0xFFF]
                    out.append(byte)
                    window[pos] = byte
                    pos = (pos + 1) & 0xFFF
    return bytes(out)


def number(value: float) -> str:
    if value == int(value) and abs(value) < 1e9:
        return str(int(value))
    return f"{value:.6g}"


# ---------------------------------------------------------------------------
# The opcode table


def handler_layouts(source: str) -> dict[str, str]:
    """Handler name -> operand layout, from script_data.c's handler_layouts table."""
    table = source[source.index("handler_layouts[] = {"):]
    table = table[:table.index("};")]
    return dict(re.findall(r'\{(\w+), "([^"]*)"\}', table))


def handler_addresses() -> dict[int, str]:
    names = json.loads(NAMES.read_text())["names"]
    return {int(address, 16): name for address, name in names.items()}


def api_names() -> dict[str, str]:
    """Handler name -> the Lua name config/field_script_api.json gives it (field_api.py)."""
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import field_api
    return {row["handler"]: row for row in field_api.load()}


@dataclass
class Opcode:
    number: int
    handler: str
    layout: str | None
    flags: int
    kind: int
    api: dict | None = None  # the handler's row of config/field_script_api.json

    @property
    def mnemonic(self) -> str:
        """The command's Lua name (config/field_script_api.json)."""
        if self.api is not None:
            return self.api["lua"]
        name = self.handler
        for prefix in ("script_cmd_", "script_op_", "script_"):
            if name.startswith(prefix):
                return name[len(prefix):]
        return name


def read_dol(path: Path) -> bytes:
    """The main DOL from a GameCube disc image (.iso/.gcm) or a main.dol."""
    with open(path, "rb") as handle:
        head = handle.read(0x440)
        if len(head) >= 0x20 and struct.unpack(">I", head[0x1C:0x20])[0] == 0xC2339F3D:
            dol_offset = struct.unpack(">I", head[0x420:0x424])[0]
            handle.seek(dol_offset)
            header = handle.read(0x100)
            offsets = struct.unpack(">18I", header[0:72])
            sizes = struct.unpack(">18I", header[144:216])
            handle.seek(dol_offset)
            return handle.read(max(o + s for o, s in zip(offsets, sizes) if s))
    return path.read_bytes()


def dol_reader(dol: bytes):
    offsets = struct.unpack(">18I", dol[0:72])
    addresses = struct.unpack(">18I", dol[72:144])
    sizes = struct.unpack(">18I", dol[144:216])

    def read(address: int, size: int) -> bytes:
        for offset, base, length in zip(offsets, addresses, sizes):
            if base <= address and address + size <= base + length:
                return dol[offset + address - base:offset + address - base + size]
        raise SystemExit(f"0x{address:08X} is not in the DOL; is it the US release's main.dol?")
    return read


@dataclass
class Table:
    opcodes: list[Opcode]
    divisor: float = 256.0

    def layout(self, number: int) -> str | None:
        return self.opcodes[number].layout if 0 <= number < len(self.opcodes) else None


def load_table(dol_path: Path) -> Table:
    read = dol_reader(read_dol(dol_path))
    layouts = handler_layouts(DECODER.read_text())
    names = handler_addresses()
    api = api_names()
    raw = read(DISPATCH_TABLE, OPCODE_COUNT * 0xC)
    opcodes = []
    for number in range(OPCODE_COUNT):
        flags, kind, _pad, address = struct.unpack(">iHHI", raw[number * 0xC:number * 0xC + 0xC])
        name = names.get(address, f"fn_{address:08X}")
        opcodes.append(Opcode(number, name, layouts.get(name), flags, kind, api.get(name)))
    for number, (name, flags, kind) in sorted(PORT_OPCODES.items()):
        opcodes.append(Opcode(number, name, layouts.get(name), flags, kind, api.get(name)))
    divisor = struct.unpack(">f", read(IMMEDIATE_DIVISOR, 4))[0]
    return Table(opcodes, divisor)


# ---------------------------------------------------------------------------
# Decoding


@dataclass
class Expression:
    offset: int
    words: list[int]
    end: int  # the offset after it


@dataclass
class Operand:
    kind: str  # X W J S T R N C, or '#' for a payload
    offset: int
    value: object  # Expression for X, the word for W/N/C, the target offset for J/S/T/R
    raw: int = 0  # the word itself for J/S/T/R
    group: int = -1  # which repetition of a N( ) group, -1 outside one


@dataclass
class Instruction:
    offset: int
    opcode: int
    marker: bool
    end: int
    falls: bool
    operands: list[Operand] = field(default_factory=list)
    swapped: bool = False  # a little-endian opcode word the interpreter swaps in place
    text: int | None = None  # opcode 9 frames: where the message string starts
    payload: "Instruction | None" = None


@dataclass
class Problem:
    offset: int
    what: str
    value: int = 0
    severe: bool = True


@dataclass
class Entry:
    index: int
    name: str
    offset: int  # in the file
    flags: int


class Script:
    def __init__(self, name: str, data: bytes, table: Table):
        self.name = name
        self.data = data
        self.table = table
        self.problems: list[Problem] = []
        self.instructions: dict[int, Instruction] = {}
        self.words: set[int] = set()  # offsets of every word an instruction reads
        self.strings: dict[int, int] = {}  # string start -> end (after its NUL)
        self.jump_targets: dict[int, set[int]] = collections.defaultdict(set)
        self.frame_refs: dict[int, set[int]] = collections.defaultdict(set)  # message frame -> referrers
        self.stubs: list[tuple[int, int]] = []  # (offset, opcode) of handlers that never move on
        self.entries: list[Entry] = []
        self.build_date: tuple[int, ...] = ()
        if len(data) < HEADER_SIZE:
            raise ValueError(f"{name}: {len(data)} bytes, shorter than the header")
        self.build_date = struct.unpack(">4H", data[:8])
        count = self.word(8)
        if count > (len(data) - HEADER_SIZE) // ENTRY_SIZE:
            raise ValueError(f"{name}: an entry table of {count} entries is larger than the file")
        self.body = HEADER_SIZE + count * ENTRY_SIZE
        for i in range(count):
            at = HEADER_SIZE + i * ENTRY_SIZE
            raw = self.word(at)
            label = data[at + 4:at + 20].split(b"\0")[0].decode("latin-1")
            self.entries.append(Entry(i, label, (self.body + (raw & ~3)) & 0xFFFFFFFF, raw & 3))
        self.decode()

    # Words -------------------------------------------------------------

    def fits(self, offset: int) -> bool:
        return offset % 4 == 0 and 0 <= offset <= len(self.data) - 4

    def word(self, offset: int) -> int:
        return struct.unpack(">I", self.data[offset:offset + 4])[0]

    def take(self, offset: int) -> int:
        self.words.add(offset)
        return self.word(offset)

    def problem(self, offset: int, what: str, value: int = 0, severe: bool = True) -> None:
        self.problems.append(Problem(offset, what, value, severe))

    def string_at(self, offset: int) -> bytes:
        end = self.data.find(b"\0", offset)
        if end < 0:
            self.problem(offset, "string without its NUL")
            return self.data[offset:]
        self.strings[offset] = end + 1
        return self.data[offset:end]

    # Expressions and operands -------------------------------------------

    def expression(self, offset: int) -> Expression | None:
        start = offset
        if not self.fits(offset):
            self.problem(offset, "expression past the end of the file")
            return None
        if self.take(offset) in SENTINELS:
            return Expression(start, [self.word(offset)], offset + 4)
        words = []
        while True:
            if not self.fits(offset):
                self.problem(offset, "expression without its 0x1D token")
                return None
            token = self.take(offset)
            if token == END_TOKEN:
                return Expression(start, words, offset + 4)
            words.append(token)
            if 0x04000000 <= token < 0x08000000:
                offset += 4
                if not self.fits(offset):
                    self.problem(offset, "expression past the end of the file", token)
                    return None
                words.append(self.take(offset))
            offset += 4

    def relative(self, offset: int, masked: bool) -> tuple[int, int]:
        raw = self.take(offset)
        return raw, (offset + (raw & ~3 if masked else raw)) & 0xFFFFFFFF

    def operands(self, ins: Instruction, offset: int, layout: str, group: int = -1) -> tuple[int, str] | None:
        """Steps over `layout` up to its end or a ')'; returns the offset after and the
        layout left, or None on a problem."""
        count = 0
        i = 0
        while i < len(layout) and layout[i] != ")":
            kind = layout[i]
            if kind == "X":
                expr = self.expression(offset)
                if expr is None:
                    return None
                ins.operands.append(Operand("X", offset, expr, group=group))
                offset = expr.end
            elif kind in "WJSTRNC":
                if not self.fits(offset):
                    self.problem(offset, "operand past the end of the file", ins.opcode)
                    return None
                if kind == "J":
                    raw = self.take(offset)
                    value = raw
                    if ins.opcode == OPCODE_GOTO and 0x10000 < raw < 0xFFFF0000:
                        value = swap32(raw)  # script_cmd_goto's in-place swap
                    target = (offset + (value & ~3)) & 0xFFFFFFFF
                    ins.operands.append(Operand("J", offset, target, raw, group))
                    if target < self.body or not self.fits(target):
                        self.problem(offset, "jump outside the script body", raw)
                    else:
                        self.pending.append(target)
                        self.jump_targets[target].add(ins.offset)
                elif kind in "ST":
                    raw, target = self.relative(offset, False)
                    ins.operands.append(Operand(kind, offset, target, raw, group))
                    if target >= len(self.data):
                        self.problem(offset, "string offset outside the file", raw)
                    else:
                        self.string_at(target)
                elif kind == "R":
                    raw, target = self.relative(offset, True)
                    ins.operands.append(Operand("R", offset, target, raw, group))
                    if not self.fits(target) or self.word(target) != OPCODE_MESSAGE_FRAME:
                        self.problem(offset, "message offset that is not an opcode-9 frame", raw)
                    else:
                        self.pending.append(target)
                        self.frame_refs[target].add(ins.offset)
                else:
                    count = self.take(offset)
                    ins.operands.append(Operand(kind, offset, count, group=group))
                offset += 4
                if kind == "N":
                    i += 1  # to the '('
                    rest = self.repeat(ins, offset, layout[i + 1:], count)
                    if rest is None:
                        return None
                    offset, layout_rest = rest
                    i = len(layout) - len(layout_rest)
            elif kind == "P":
                rest = self.repeat(ins, offset, layout[i + 2:], count)
                if rest is None:
                    return None
                offset, layout_rest = rest
                i = len(layout) - len(layout_rest)
            i += 1
        return offset, layout[i:]

    def repeat(self, ins: Instruction, offset: int, group: str, count: int) -> tuple[int, str] | None:
        if count > (len(self.data) - offset) // 4:
            self.problem(offset - 4, "count larger than the file", count)
            return None
        rest = group[group.index(")"):]
        for n in range(count):
            result = self.operands(ins, offset, group, n)
            if result is None:
                return None
            offset = result[0]
        return offset, rest

    # Instructions --------------------------------------------------------

    def is_opcode_word(self, offset: int) -> bool:
        if not self.fits(offset):
            return False
        value = self.word(offset)
        if value == MARKER:
            return True
        if value > 0x10000:
            value = swap32(value)
        return value < OPCODE_COUNT

    def instruction(self, offset: int) -> Instruction | None:
        start = offset
        opcode = self.take(offset)
        marker = opcode == MARKER
        if marker:
            offset += 4
            if not self.fits(offset):
                self.problem(start, "marker at the end of the file", opcode)
                return None
            opcode = self.take(offset)
        swapped = opcode > 0x10000
        if swapped:
            opcode = swap32(opcode)
        if opcode >= OPCODE_COUNT:
            self.problem(offset, "not an opcode", opcode)
            return None
        layout = self.table.layout(opcode)
        if layout is None:
            self.problem(offset, "opcode whose handler has no known layout", opcode)
            return None
        ins = Instruction(start, opcode, marker, offset + 4, False, swapped=swapped)
        operands_start = offset + 4
        if layout.startswith("!"):
            self.stubs.append((start, opcode))
            return ins  # the handler never moves the cursor on
        if layout.startswith("@"):
            operands_start = offset
            layout = layout[1:]
        if layout == "#9":
            end = operands_start
            words = []
            while self.fits(end) and self.take(end) != END_TOKEN:
                words.append(self.word(end))
                end += 4
            if not self.fits(end):
                self.problem(start, "opcode 9 without its 0x1D word")
                return None
            end += 4
            ins.operands.append(Operand("W", operands_start, words))
            ins.end = end
            ins.falls = self.is_opcode_word(end)
            if not ins.falls:
                ins.text = end
                text_end = self.data.find(b"\0", end)
                if text_end < 0:
                    self.problem(end, "message without its NUL")
                else:
                    self.strings[end] = text_end + 1
            return ins
        if layout == "#A":
            expr = self.expression(operands_start)
            if expr is None or not self.fits(expr.end):
                self.problem(start, "broadcast count past the end of the file", opcode)
                return None
            ins.operands.append(Operand("X", operands_start, expr))
            count = self.take(expr.end)
            ins.operands.append(Operand("N", expr.end, count))
            end = expr.end + 4
            if count == 0x10000:
                ins.end = end  # the broadcast path leaves the cursor at the opcode
                return ins
            if count > (len(self.data) - end) // 4:
                self.problem(end - 4, "count larger than the file", count)
                return None
            for n in range(count):
                expr = self.expression(end)
                if expr is None:
                    return None
                ins.operands.append(Operand("X", end, expr, group=n))
                end = expr.end
            ins.end, ins.falls = end, True
            return ins
        if layout == "#B":
            expr = self.expression(operands_start)
            if expr is None or not self.fits(expr.end):
                self.problem(start, "payload size past the end of the file", opcode)
                return None
            ins.operands.append(Operand("X", operands_start, expr))
            size = self.take(expr.end)
            ins.operands.append(Operand("W", expr.end, size))
            if size > len(self.data) - expr.end - 4:
                self.problem(expr.end, "payload larger than the file", size)
                return None
            payload_start = expr.end + 4
            end = expr.end + (((size >> 2) + 1) << 2)
            if size >= 4:
                saved = self.pending
                self.pending = []
                payload = self.instruction(payload_start)
                inner_targets = self.pending
                self.pending = saved + inner_targets
                if payload is not None and payload.end > end:
                    self.problem(payload_start, "payload instruction longer than its payload", size)
                    return None
                ins.payload = payload
            ins.end, ins.falls = end, True
            return ins
        result = self.operands(ins, operands_start, layout)
        if result is None:
            return None
        ins.end = result[0]
        ins.falls = opcode not in (OPCODE_GOTO, OPCODE_RETURN)
        return ins

    def decode(self) -> None:
        self.pending: list[int] = []
        for entry in self.entries:
            if entry.offset - self.body >= len(self.data) - self.body or not self.fits(entry.offset):
                self.problem(HEADER_SIZE + entry.index * ENTRY_SIZE, "entry outside the script body",
                             entry.offset - self.body)
                continue
            self.pending.append(entry.offset)
            while self.pending:
                offset = self.pending.pop()
                while self.fits(offset) and offset not in self.instructions:
                    ins = self.instruction(offset)
                    if ins is None:
                        break
                    self.instructions[offset] = ins
                    if not ins.falls:
                        break
                    offset = ins.end
                if not self.fits(offset) and offset not in self.instructions:
                    self.problem(offset, "flow runs off the end of the file")

    # Questions -----------------------------------------------------------

    def message_text(self, frame: int) -> bytes | None:
        ins = self.instructions.get(frame)
        if ins is None or ins.text is None:
            return None
        return self.data[ins.text:self.strings.get(ins.text, ins.text + 1) - 1]

    def entry_names(self) -> dict[int, list[str]]:
        names = collections.defaultdict(list)
        for entry in self.entries:
            names[entry.offset].append(entry.name)
        return names


# ---------------------------------------------------------------------------
# Text


def render_expression(words: list[int], table: Table) -> tuple[str, list[str]]:
    """An expression's words as infix text, and what looks wrong in it (an operator
    without two values, a token that pushes nothing, values left over)."""
    if len(words) == 1 and words[0] in SENTINELS:
        return SENTINELS[words[0]], []
    oddities = []
    stack: list[tuple[str, int]] = []
    i = 0
    while i < len(words):
        token = words[i]
        if token in OPERATORS:
            op = OPERATORS[token]
            if len(stack) < 2:
                oddities.append(f"'{op}' with {len(stack)} value(s)")
                stack.append((f"<{op}>", 10))
            else:
                right, rp = stack.pop()
                left, lp = stack.pop()
                p = PRECEDENCE[op]
                left = f"({left})" if lp < p else left
                right = f"({right})" if rp <= p and op != "=" else right
                stack.append((f"{left} {op} {right}", p))
                if op == "=":
                    stack.append(stack[-1])  # retail keeps both values; the bottom one is the result
        elif token >= 0x50000000:
            index = token & 0xFFFFFF
            stack.append((VARIABLE_NAMES.get(index, f"var[{index}]"), 10))
        elif token >= 0x40000000:
            stack.append((f"table[{token & 0xFFFFFF}]", 10))
        elif token >= 0x20000000:
            stack.append((f"flag[0x{token & 0xFFFFFF:X}]", 10))
        elif token >= 0x10000000:
            stack.append((f"byte[{token & 0xFFFFFF}]", 10))
        elif token >= 0x08000000:
            whole = struct.unpack(">h", struct.pack(">H", (token >> 8) & 0xFFFF))[0]
            stack.append((number(whole + (token & 0xFF) / table.divisor), 10))
        elif token >= 0x04000000:
            i += 1
            stack.append((number(as_float(words[i])) if i < len(words) else "?", 10))
        else:
            oddities.append(f"token 0x{token:X} pushes nothing")
        i += 1
    if not stack:
        return "0", oddities
    if len(stack) == 2 and stack[0] == stack[1] and words and words[-1] == 10:
        return stack[0][0], oddities
    if len(stack) > 1:
        oddities.append(f"{len(stack)} values left; the first is the result")
        return stack[0][0] + "  /* also left: " + ", ".join(t for t, _ in stack[1:]) + " */", oddities
    return stack[0][0], oddities


def text_literal(data: bytes) -> str:
    """Message text as the game stores it, between quotes. The game's own codes stay as
    they are (\\n, \\h(name), \\c, ...); Shift-JIS pairs (the brackets round a speaker's
    name) are decoded; 0x7F, the box's space inside a name, is a space; other bytes
    below 0x20 are written {xNN}."""
    out = []
    i = 0
    while i < len(data):
        c = data[i]
        if c == 0x7F:
            out.append(" ")
        elif 0x20 <= c < 0x7F:
            out.append(chr(c))
        elif (0x81 <= c <= 0x9F or 0xE0 <= c <= 0xEF) and i + 1 < len(data):
            try:
                out.append(data[i:i + 2].decode("shift_jis"))
            except UnicodeDecodeError:
                out.append(f"{{x{c:02X}}}{{x{data[i + 1]:02X}}}")
            i += 1
        else:
            out.append(f"{{x{c:02X}}}")
        i += 1
    return '"' + "".join(out) + '"'


SPEAKER = re.compile(rb"\\h\(([^)]*)\)")


def speaker_of(text: bytes) -> str | None:
    """The name a message shows in its box (\\h(...)), without the 《》 brackets; "" for
    an unnamed box (a full-width space), None when the text names nobody."""
    match = SPEAKER.search(text)
    if match is None:
        return None
    name = text_literal(match.group(1))[1:-1].strip("《》 　")
    return name


class Printer:
    def __init__(self, script: Script):
        self.script = script
        self.names = script.entry_names()
        self.oddities: list[tuple[int, str]] = []

    def label(self, offset: int) -> str:
        if offset in self.names:
            return self.names[offset][0]
        return f"L{offset - self.script.body:05X}"

    def expression(self, expr: Expression, at: int) -> str:
        words = expr.words
        ins = self.script.instructions.get(at)
        if ins is not None and expr.offset == ins.offset + 4 * ins.marker:
            words = words[1:]  # an '@' layout: the handler reads its opcode word as the first token
        text, odd = render_expression(words, self.script.table)
        self.oddities.extend((at, o) for o in odd)
        return text

    def operand(self, op: Operand, at: int) -> str:
        script = self.script
        if op.kind == "X":
            return self.expression(op.value, at)
        if op.kind == "J":
            return "-> " + self.label(op.value)
        if op.kind in "ST":
            if op.value >= len(script.data):
                return f"<string at 0x{op.value:X}, outside the file>"
            return text_literal(script.string_at(op.value))
        if op.kind == "R":
            text = script.message_text(op.value)
            return self.label(op.value) + (f" {text_literal(text)}" if text is not None else "")
        if op.kind == "N" and op.value == 0x10000:
            return "all"
        if op.kind in "NC":
            return f"#{op.value}"
        return f"0x{op.value:X}"

    def instruction(self, ins: Instruction) -> str:
        script = self.script
        mnemonic = script.table.opcodes[ins.opcode].mnemonic
        prefix = "+" if ins.marker else ""
        if ins.opcode == OPCODE_MESSAGE_FRAME:
            words = ins.operands[0].value
            head, odd = render_expression(words, script.table) if words else ("", [])
            if ins.text is not None:
                text = script.data[ins.text:script.strings.get(ins.text, ins.text + 1) - 1]
                return f"{prefix}message{' ' + head if head else ''} {text_literal(text)}"
            return f"{prefix}frame {head}".rstrip()
        parts = []
        groups: dict[int, list[str]] = {}
        for op in ins.operands:
            if op.kind == "N" and op.group < 0:
                continue
            text = self.operand(op, ins.offset)
            if op.group >= 0:
                groups.setdefault(op.group, []).append(text)
            else:
                parts.append(text)
        if ins.opcode == OPCODE_IF:
            return f"{prefix}if not ({parts[0]}) {parts[1]}"
        if ins.opcode == OPCODE_SWITCH:
            cases = []
            for values in groups.values():
                tag = int(values[0], 16)
                cases.append(("default" if tag == 0xFFFFFFFF else str(tag)) + f" {values[1]}")
            return f"{prefix}switch ({parts[0]}) {{ " + "; ".join(cases) + " }"
        handler = script.table.opcodes[ins.opcode].handler
        if handler.startswith("script_cmd_flag_") and len(parts) == 1 and parts[0].isdigit():
            parts[0] = f"flag[0x{int(parts[0]):X}]"
        for values in groups.values():
            parts.append("{" + ", ".join(values) + "}" if len(values) > 1 else values[0])
        if ins.payload is not None:
            parts[-1:] = ["{ " + self.instruction(ins.payload) + " }"]  # the size word goes
        swapped = "  ; opcode word stored little-endian" if ins.swapped else ""
        return f"{prefix}{mnemonic}" + (" " + ", ".join(parts) if parts else "") + swapped

    def dump(self) -> str:
        script = self.script
        out = []
        y, m, d, n = script.build_date
        messages = sum(1 for i in script.instructions.values() if i.text is not None)
        out.append(f"; {script.name}: {len(script.entries)} entries, {len(script.instructions)} instructions, "
                   f"{messages} messages; {len(script.data)} bytes unpacked, body at 0x{script.body:X}; "
                   f"compiled {y}-{m:02}-{d:02} ({n})")
        out.append("; Offsets count from the body. '+' marks a command the script does not wait for "
                   "(the 0xD marker): the next one starts on the same tick.")
        for p in script.problems:
            out.append(f"; problem at L{p.offset - script.body:05X}: {p.what} (0x{p.value:X})")
        flagged = {e.offset: e.flags for e in script.entries if e.flags}
        for offset in sorted(script.instructions):
            ins = script.instructions[offset]
            if offset in self.names or offset in script.jump_targets:
                names = self.names.get(offset, [self.label(offset)])
                flags = f"  ; entry flags {flagged[offset]}" if offset in flagged else ""
                out.append("")
                out.append(", ".join(names) + ":" + flags)
            out.append(f"  {offset - script.body:05X}  " + self.instruction(ins))
        dead = dead_words(script)
        if dead:
            out.append("")
            out.append(f"; {len(dead)} words no flow reaches (dead code, padding or strings nothing names)")
        return "\n".join(out) + "\n"


def dead_words(script: Script) -> list[int]:
    covered = set()
    for ins in script.instructions.values():
        covered.update(range(ins.offset, ins.end, 4))
    for start, end in script.strings.items():
        covered.update(range(start & ~3, end, 4))
    return [o for o in range(script.body, len(script.data) - 3, 4) if o not in covered]


# ---------------------------------------------------------------------------
# The static check


def message_codes(text: bytes) -> list[bytes]:
    """The backslash codes in a message, read as message_window_read_character reads
    them: a Shift-JIS pair is one character, so its second byte is never a backslash."""
    codes = []
    i = 0
    while i < len(text):
        c = text[i]
        if 0x81 <= c <= 0x9F or 0xE0 <= c <= 0xEF:
            i += 2
            continue
        if c == 0x5C and i + 1 < len(text):
            code = text[i + 1:i + 2]
            if code == b"w":
                code = text[i + 1:i + 3]
            codes.append(code)
            i += 1 + len(code)
            continue
        i += 1
    return codes


def check_script(script: Script, letters: bytes) -> dict:
    """What a script does that the game would trip over (severe), or that is odd but
    harmless or unreached by any check here (notes)."""
    severe: list[str] = []
    notes: list[str] = []
    body = script.body

    def where(offset: int) -> str:
        return f"L{offset - body:05X}"

    for p in script.problems:
        severe.append(f"{where(p.offset)}: {p.what} (0x{p.value:X})")
    # Overlaps: two instructions, or an instruction and a string, sharing bytes.
    spans = [(i.offset, i.end, "instruction") for i in script.instructions.values()]
    spans += [(s, e, "string") for s, e in script.strings.items()]
    spans.sort()
    for (a0, a1, ak), (b0, b1, bk) in zip(spans, spans[1:]):
        if b0 < a1:
            severe.append(f"{where(b0)}: {bk} overlaps the {ak} at {where(a0)}")
    for offset, opcode in script.stubs:
        handler = script.table.opcodes[opcode].handler
        severe.append(f"{where(offset)}: reaches opcode 0x{opcode:X} ({handler}), whose handler never "
                      f"moves the cursor: the script stalls there")
    printer = Printer(script)
    for ins in script.instructions.values():
        printer.instruction(ins)
        if ins.swapped:
            notes.append(f"{where(ins.offset)}: opcode word stored little-endian (the game swaps it in place)")
        for op in ins.operands:
            if op.kind == "J" and op.raw & 3:
                notes.append(f"{where(op.offset)}: jump word with low bits {op.raw & 3} (the game masks them)")
        name = script.table.opcodes[ins.opcode].handler
        if name in ("script_cmd_print_mes", "script_cmd_message_payload"):
            value = next((o for o in ins.operands if o.kind == "X" and o.offset > [r for r in ins.operands
                          if r.kind == "R"][0].offset), None)
            frame = next(o for o in ins.operands if o.kind == "R").value
            text = script.message_text(frame)
            # With a value the game turns the text's last code into \c (\e, a page end,
            # becomes a close); a text that does not end in a code loses two characters.
            if value is not None and value.value.words[:1] != [0x7F7FFFFF] and text is not None \
                    and text[-2:-1] != b"\\":
                notes.append(f"{where(ins.offset)}: shows {printer.label(frame)} with a value, so the game "
                             f"overwrites its last two bytes with \\c (it ends {text_literal(text[-4:])})")
    for at, oddity in printer.oddities:
        notes.append(f"{where(at)}: expression: {oddity}")
    # Messages: their codes, and frames nothing in the script shows.
    codes = collections.Counter()
    for ins in script.instructions.values():
        if ins.text is None:
            continue
        text = script.message_text(ins.offset) or b""
        for code in message_codes(text):
            codes[code.decode("latin-1")] += 1
            if code not in (b"n", b"wc", b"wo") and code[:1] not in letters:
                notes.append(f"{where(ins.offset)}: message code \\{code.decode('latin-1')} is not one the "
                             f"dialog box knows; it shows the backslash")
        if text.count(b"\\h(") > 1:
            notes.append(f"{where(ins.offset)}: message names its speaker twice")
    dead = dead_words(script)
    if dead:
        notes.append(f"{len(dead)} words no flow reaches")
    return {"severe": severe, "notes": notes, "codes": codes,
            "messages": sum(1 for i in script.instructions.values() if i.text is not None),
            "unshown": sum(1 for i in script.instructions.values()
                           if i.text is not None and i.offset not in script.frame_refs),
            "dead": len(dead)}


# ---------------------------------------------------------------------------
# Who says what


FACE = "script_cmd_post_object_tag03"  # actor command 3: set the object's expression (face)
CHOICE = "script_cmd_message_payload"  # a message with a list to choose from; its "speaker" is the question


def object_of(op: Operand) -> int | None:
    if op.kind != "X" or len(op.value.words) != 2 or op.value.words[0] != 0x04000000:
        return None
    value = as_float(op.value.words[1])
    return int(value) if value == int(value) else None


def lines_of(script: Script) -> list[dict]:
    """Every message line in program order, with the objects whose face a command set
    since the line before it (in the same entry): the scene sets the speaker's face
    as the line starts (docs/lip-sync.md)."""
    names = script.entry_names()
    out = []
    faces: list[int] = []
    shown_here: set[int] = set()
    entry = ""

    def face_of(ins: Instruction | None) -> None:
        if ins is not None and script.table.opcodes[ins.opcode].handler == FACE:
            obj = object_of(ins.operands[0])
            if obj is not None:
                faces.append(obj)

    def line(frame: int, via: Instruction) -> None:
        text = script.message_text(frame)
        if text is None:
            return
        choice = script.table.opcodes[via.opcode].handler == CHOICE
        out.append({"file": script.name, "entry": entry, "choice": choice,
                    "label": names.get(frame, [f"L{frame - script.body:05X}"])[0],
                    "at": via.offset - script.body, "speaker": speaker_of(text),
                    "faces": list(dict.fromkeys(faces)), "text": text_literal(text)})
        shown_here.add(frame)
        faces.clear()

    for offset in sorted(script.instructions):
        ins = script.instructions[offset]
        if offset in names:
            faces.clear()
            if ins.text is None:
                entry = names[offset][0]
        face_of(ins)
        face_of(ins.payload)
        for op in ins.operands:
            if op.kind == "R":
                line(op.value, ins)
        if ins.text is not None and offset not in script.frame_refs and offset not in shown_here:
            line(offset, ins)  # a frame shown by name from outside the script (an event's line)
    return out


PARTY = ("Vyse", "Aika", "Fina", "Drachma", "Enrique", "Gilder")
PARTY_OBJECTS = range(30000, 30006)  # the party's scene objects, in PARTY's order, in every scene
TALK_ENTRY = re.compile(r"M(\d{5})")


def talk_object(entry: str) -> int | None:
    """The object whose talk (or examine) script an entry is: the game runs entry
    "M%05d" of a touched object's id when the id is 3000 to 4999 or 6000 to 6999
    (field_ship_nearest_target, script_entry_select_number)."""
    match = TALK_ENTRY.fullmatch(entry)
    if match is None:
        return None
    number = int(match.group(1))
    return number if 3000 <= number <= 4999 or 6000 <= number <= 6999 else None


def scene_objects(lines: list[dict]) -> list[dict]:
    """Each scene object that speaks, with its name: from the talk entries (the lines
    an object's own talk script shows, not counting the party's replies), else from
    the faces scenes set as lines start."""
    talk: dict[tuple[str, int], collections.Counter] = collections.defaultdict(collections.Counter)
    faces: dict[tuple[str, int], collections.Counter] = collections.defaultdict(collections.Counter)
    for line in lines:
        speaker = line["speaker"]
        if not speaker or line["choice"]:
            continue
        obj = talk_object(line["entry"])
        if obj is not None and speaker not in PARTY:
            talk[(line["file"], obj)][speaker] += 1
        for face in line["faces"]:
            faces[(line["file"], face)][speaker] += 1 / len(line["faces"])
    out = []
    for key in sorted(set(talk) | set(faces)):
        file, obj = key
        if obj in PARTY_OBJECTS:
            continue
        if talk[key]:
            speaker, votes = talk[key].most_common(1)[0]
            how, share = "talk", votes / sum(talk[key].values())
        else:
            speaker, votes = faces[key].most_common(1)[0]
            how, share = "face", votes / sum(faces[key].values())
            if speaker in PARTY or votes < 1 or share < 0.6:
                continue
        out.append({"file": file, "object": obj, "speaker": speaker, "how": how, "lines": votes,
                    "share": share})
    return out


def speaker_table(lines: list[dict]) -> list[tuple[str, int, collections.Counter]]:
    votes: dict[str, collections.Counter] = collections.defaultdict(collections.Counter)
    counts = collections.Counter()
    for entry in lines:
        speaker = entry["speaker"]
        if speaker is None or entry["choice"]:
            continue
        counts[speaker] += 1
        for obj in entry["faces"]:
            votes[speaker][obj] += 1 / len(entry["faces"])
    return [(speaker, counts[speaker], votes[speaker]) for speaker, _ in counts.most_common()]


# ---------------------------------------------------------------------------
# Commands


def find_disc(path: Path) -> tuple[Path, list[Path]]:
    dol = None
    for candidate in (path / "sys" / "main.dol", path / "main.dol", path / "files" / "sys" / "main.dol"):
        if candidate.is_file():
            dol = candidate
            break
    if dol is None:
        raise SystemExit(f"{path}: no sys/main.dol; give the folder the disc was extracted to")
    for folder in (path / "field", path / "files" / "field"):
        scripts = list(folder.glob("*.sct")) + list(folder.glob("*.SCT"))
        if scripts:
            return dol, sorted(set(scripts), key=lambda p: p.name.lower())
    raise SystemExit(f"{path}: no field/*.sct")


def load_all(disc: Path, only: list[str] | None = None) -> tuple[Table, list[Script], bytes]:
    dol, paths = find_disc(disc)
    table = load_table(dol)
    letters = dol_reader(read_dol(dol))(MESSAGE_CODES, 11)
    missing = sorted({o.handler for o in table.opcodes if o.layout is None})
    if missing:
        print(f"note: {len(missing)} handlers have no layout in script_data.c: {', '.join(missing)}",
              file=sys.stderr)
    if only:
        wanted = {Path(n).stem.lower() for n in only}
        paths = [p for p in paths if p.stem.lower() in wanted]
    scripts = [Script(path.name.lower(), aklz(path.read_bytes()), table) for path in paths]
    return table, scripts, letters


def command_dump(args) -> int:
    table, scripts, _ = load_all(Path(args.disc), args.only)
    out = Path(args.output)
    out.mkdir(parents=True, exist_ok=True)
    index = []
    for script in scripts:
        (out / (Path(script.name).stem + ".txt")).write_text(Printer(script).dump(), encoding="utf-8")
        messages = sum(1 for i in script.instructions.values() if i.text is not None)
        index.append(f"{script.name:14} {len(script.entries):5} entries {len(script.instructions):6} "
                     f"instructions {messages:5} messages {len(script.problems):3} problems")
    (out / "index.txt").write_text("\n".join(index) + "\n")
    used = collections.Counter(i.opcode for s in scripts for i in s.instructions.values())
    lines = ["opcode  mnemonic (its Lua name, config/field_script_api.json)  handler  layout  "
             "descriptor flags/kind  uses on the disc"]
    lines += [f"0x{o.number:03X}  {o.mnemonic:32} {o.handler:46} {o.layout or '?':26} {o.flags:2} {o.kind:3}  "
              f"{used[o.number]}" for o in table.opcodes]
    (out / "opcodes.txt").write_text("\n".join(lines) + "\n")
    total = sum(len(s.instructions) for s in scripts)
    print(f"{len(scripts)} scripts, {total} instructions -> {out}/ (retail data: never commit it)")
    return 0


def command_check(args) -> int:
    table, scripts, letters = load_all(Path(args.disc), args.only)
    report = {}
    codes = collections.Counter()
    severe_files = 0
    totals = collections.Counter()
    for script in scripts:
        result = check_script(script, letters)
        codes.update(result.pop("codes"))
        report[script.name] = result
        totals["messages"] += result["messages"]
        totals["unshown"] += result["unshown"]
        totals["dead"] += result["dead"]
        totals["instructions"] += len(script.instructions)
        totals["entries"] += len(script.entries)
        if result["severe"]:
            severe_files += 1
            print(f"{script.name}: {len(result['severe'])} problems")
            for line in result["severe"][:args.limit]:
                print(f"  {line}")
        if args.verbose and result["notes"]:
            print(f"{script.name}: {len(result['notes'])} notes")
            for line in result["notes"][:args.limit]:
                print(f"  {line}")
    note_kinds = collections.Counter()
    for result in report.values():
        for line in result["notes"]:
            note_kinds[re.sub(r"L[0-9A-F]{5}|0x[0-9A-F]+|\d+|\"[^\"]*\"|M\w+", "#", line.split(": ", 1)[-1])] += 1
    used = collections.Counter(i.opcode for s in scripts for i in s.instructions.values())
    unused = [o for o in table.opcodes if not used[o.number] and o.layout and not o.layout.startswith("!")]
    print()
    print(f"{len(scripts)} scripts, {totals['entries']} entries, {totals['instructions']} instructions, "
          f"{totals['messages']} messages ({totals['unshown']} shown only by name from outside their script), "
          f"{totals['dead']} words no flow reaches")
    print(f"{severe_files} scripts with problems the game would trip over")
    print("notes:")
    for kind, n in note_kinds.most_common():
        print(f"  {n:6}  {kind}")
    print("message codes: " + ", ".join(f"\\{c} {n}" for c, n in sorted(codes.items())))
    print(f"the box's code letters (lbl_802E4C70): {letters.decode('latin-1')!r}")
    print(f"{len(unused)} opcodes with a handler that no script uses: "
          + ", ".join(f"0x{o.number:X} {o.mnemonic}" for o in unused))
    if args.json:
        Path(args.json).write_text(json.dumps(report, indent=1))
    return 1 if severe_files else 0


def command_table(args) -> int:
    """The opcode table for the C tools (field_disc_check): one line per opcode with its
    Lua name, layout, types and special, from the user's main.dol and the API table."""
    dol, _ = find_disc(Path(args.disc))
    table = load_table(dol)
    lines = []
    for o in table.opcodes:
        if o.api is None or o.layout is None:
            lines.append(f"{o.number:X}\t-")
            continue
        lines.append(f"{o.number:X}\t{o.api['lua']}\t{o.layout or '-'}\t{o.api['types'] or '-'}\t"
                     f"{o.api['special'] or '-'}")
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines) + "\n")
    print(f"wrote {out} (from the disc's main.dol: never commit it)")
    return 0


def command_speakers(args) -> int:
    _, scripts, _ = load_all(Path(args.disc), args.only)
    lines = [line for script in scripts for line in lines_of(script)]
    out = Path(args.output)
    out.parent.mkdir(parents=True, exist_ok=True)
    with open(out, "w", encoding="utf-8") as f:
        f.write("file\tentry\tlabel\tat\tspeaker\tfaces set since the line before\ttext\n")
        # A choice's "speaker" is its question; it is written in brackets.
        for line in lines:
            speaker = "-" if line["speaker"] is None else (line["speaker"] or "(unnamed)")
            if line["choice"]:
                speaker = f"[{speaker}]"
            f.write(f"{line['file']}\t{line['entry']}\t{line['label']}\t{line['at']:05X}\t{speaker}\t"
                    f"{','.join(map(str, line['faces']))}\t{line['text']}\n")
    objects = scene_objects(lines)
    with open(out.with_name("objects.tsv"), "w", encoding="utf-8") as f:
        f.write("file\tobject\tspeaker\tfrom\tlines\tshare\n")
        for row in objects:
            f.write(f"{row['file']}\t{row['object']}\t{row['speaker']}\t{row['how']}\t{row['lines']:.0f}\t"
                    f"{row['share']:.2f}\n")
    table = speaker_table(lines)
    with_face = sum(1 for line in lines if line["speaker"] and line["faces"])
    named = sum(1 for line in lines if line["speaker"])
    print(f"{len(lines)} lines, {named} with a named speaker, {with_face} of them with a face set before them; "
          f"{len(table)} speakers -> {out}")
    party = {name: votes.most_common(1)[0][0] for name, _, votes in table if name in PARTY and votes}
    print("party objects (most face votes): " + ", ".join(f"{n} {o}" for n, o in party.items()))
    by_speaker = collections.defaultdict(list)
    for row in objects:
        by_speaker[row["speaker"]].append(row)
    talkers = {row["speaker"] for row in objects if row["how"] == "talk"}
    print(f"{len(objects)} scene objects named ({sum(r['how'] == 'talk' for r in objects)} by their talk "
          f"script, the rest by faces), {len(by_speaker)} speakers, {len(talkers)} of them by talk -> "
          f"{out.with_name('objects.tsv')}")
    for speaker, count, votes in table[:args.top]:
        top = ", ".join(f"{obj} {v:.0f}" for obj, v in votes.most_common(4))
        print(f"  {count:5}  {speaker or '(unnamed)':28} {top}")
    return 0


MESSAGE_CODES = 0x802E4C70  # lbl_802E4C70: the letters of the dialog box's codes, by meaning


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    build = ROOT / "build" / "fieldscripts"
    for name, run, help in (("dump", command_dump, "readable text of every script"),
                            ("check", command_check, "the static check of every script"),
                            ("speakers", command_speakers, "who says each line, and their scene objects"),
                            ("table", command_table, "the opcode table for field_disc_check")):
        p = sub.add_parser(name, help=help)
        p.add_argument("--disc", required=True, help="the folder the disc was extracted to")
        p.add_argument("--only", nargs="+", help="these scripts only (me013a or me013a.sct)")
        p.set_defaults(run=run)
        if name == "dump":
            p.add_argument("-o", "--output", default=str(build))
        if name == "check":
            p.add_argument("--json", help="write every script's problems and notes here")
            p.add_argument("--limit", type=int, default=12, help="lines printed per script")
            p.add_argument("-v", "--verbose", action="store_true", help="print each script's notes too")
        if name == "table":
            p.add_argument("-o", "--output", default=str(build / "table.txt"))
        if name == "speakers":
            p.add_argument("-o", "--output", default=str(build / "speakers.tsv"))
            p.add_argument("--top", type=int, default=60, help="speakers printed")
    args = parser.parse_args(argv)
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
