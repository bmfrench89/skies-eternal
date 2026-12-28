#!/usr/bin/env python3
"""Map another region's DOL onto the US one, so the port can play from that disc alone.

The port is built from the US decomp (GEAE8P) and fills the game's data from the DOL on
the player's disc (decision 0005), by US address. The European disc (GEAP8P) carries
the same game with a language layer added: its code and data are the US ones moved
about, with strings taken out to `<language>.sot` files. This tool works out where each
US data object lives in the other DOL and writes a map (`config/regions/<id>.json`, by
address only, no bytes) that the loader (src/formats/region_dol.c) uses to build a
US-layout DOL from the other one at startup (decision 0047).

    dolmap.py generate --us <US main.dol> --other <EU main.dol> --sot <EU english.sot> \
        --id GEAP8P [--out config/regions/GEAP8P.json] [--report build/regions/GEAP8P.md]
    dolmap.py check --us <US main.dol> --other <EU main.dol> --sot <EU english.sot> --id GEAP8P

How the map is found:

1. Functions. Every US function's instructions are compared with addresses masked out
   (branch targets, SDA offsets, the halves of lis/addi pairs). Functions whose masked
   bodies occur once in each DOL anchor the alignment; between anchors the rest are
   found in order. Calls from matched functions then place functions whose bodies
   changed.
2. Data. In each pair of matched functions, the addresses the code loads (r13/r2
   relative, lis/addi pairs) pair a US data object with its place in the other DOL;
   pointers in paired data add more pairs, until nothing new turns up. Objects between
   two placed neighbours the same distance apart in both DOLs follow them; the rest are
   searched for by content.
3. Strings the other DOL no longer holds are found in its English string table
   (`english.sot`), by table and index.

The loader's recipe, which the map holds and `check` replays exactly as the loader does:
copy each run of placed initialized data; in it, turn every aligned word that is an
address in the other DOL's program into the US address of the same thing (except the
words the map lists under `keep`); write the strings from the string table; write the
`pointers` fixups. `check` compares the result with the US DOL byte for byte and
reports what differs, by US symbol; the map records the SHA-1 of the result, which the
loader checks, so a player's disc builds exactly what was reviewed.

Both DOLs and the string table come from the user's discs and are never written
anywhere but the map (addresses) and the report (symbol names and counts).
"""

from __future__ import annotations

import argparse
import bisect
import collections
import difflib
import hashlib
import json
import re
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
DEFAULT_DECOMP = REPO_ROOT / "extern/skiesrebuilt-direct"

SYMBOL_RE = re.compile(
    r"^(?P<name>\S+)\s*=\s*(?P<section>\.[a-z0-9_]+):0x(?P<address>[0-9A-Fa-f]+);\s*//"
    r"(?=.*\btype:(?P<type>\w+))(?:.*\bsize:0x(?P<size>[0-9A-Fa-f]+))?")

TEXT_SECTIONS = (".init", ".text")
INITIALIZED = (".ctors", ".dtors", ".rodata", ".data", ".sdata", ".sdata2")
ZEROED = (".bss", ".sbss", ".sbss2")
PROGRAM_LOW, PROGRAM_HIGH = 0x80003000, 0x81800000


# ---------------------------------------------------------------------------
# DOL


@dataclass
class Section:
    index: int
    offset: int
    address: int
    size: int


class Dol:
    def __init__(self, data: bytes):
        self.data = data
        self.sections: list[Section] = []
        for i in range(18):
            offset, address, size = struct.unpack_from(">I", data, 4 * i)[0], \
                struct.unpack_from(">I", data, 0x48 + 4 * i)[0], struct.unpack_from(">I", data, 0x90 + 4 * i)[0]
            self.sections.append(Section(i, offset, address, size))
        self.bss_address, self.bss_size, self.entry = struct.unpack_from(">III", data, 0xD8)
        self.sha1 = hashlib.sha1(data).hexdigest()
        self.header_sha1 = hashlib.sha1(data[:0x100]).hexdigest()  # where its sections are

    def text(self) -> list[Section]:
        return [s for s in self.sections[:7] if s.size]

    def initialized(self) -> list[Section]:
        return [s for s in self.sections[7:] if s.size]

    def bytes_at(self, address: int, size: int) -> bytes | None:
        for s in self.sections:
            if s.size and s.address <= address and address + size <= s.address + s.size:
                start = s.offset + address - s.address
                return self.data[start:start + size]
        return None

    def word(self, address: int) -> int | None:
        b = self.bytes_at(address, 4)
        return None if b is None else struct.unpack(">I", b)[0]

    def in_text(self, address: int) -> bool:
        return any(s.address <= address < s.address + s.size for s in self.text())

    def in_program(self, address: int) -> bool:
        """Text, initialized data, or the zeroed data after it."""
        if any(s.size and s.address <= address < s.address + s.size for s in self.sections):
            return True
        return self.bss_address <= address < self.bss_address + self.bss_size


# ---------------------------------------------------------------------------
# Symbols


@dataclass
class Symbol:
    name: str
    section: str
    address: int
    type: str
    size: int
    other: int | None = None   # the address in the other DOL
    how: str = ""              # what placed it
    same_body: bool = False    # a function whose masked instructions are the US ones


def load_symbols(decomp: Path) -> list[Symbol]:
    symbols = []
    for line in (decomp / "config/GEAE8P/symbols.txt").read_text(encoding="utf-8").splitlines():
        m = SYMBOL_RE.match(line)
        if m and m["type"] in ("function", "object") and m["size"]:
            symbols.append(Symbol(m["name"], m["section"], int(m["address"], 16), m["type"], int(m["size"], 16)))
    symbols.sort(key=lambda s: s.address)
    return symbols


# ---------------------------------------------------------------------------
# Instructions


def signed16(value: int) -> int:
    return value - 0x10000 if value & 0x8000 else value


LOAD_STORE = set(range(32, 56))


def masked_body(words: list[int]) -> tuple[list[int], list[tuple[str, int] | None]]:
    """The instructions with every address field cleared, and for each instruction the
    address it names, if any: ('call', target offset from the instruction) for b/bl,
    ('sda', register, signed offset) for r2/r13-relative accesses, ('abs', address)
    for the low half of a lis pair. A lis is tracked in a straight-line scan: the
    register is forgotten when anything else writes it."""
    lis: dict[int, int] = {}
    out: list[int] = []
    refs: list = []
    for w in words:
        op = w >> 26
        rd = (w >> 21) & 31
        ra = (w >> 16) & 31
        imm = w & 0xFFFF
        ref = None
        m = w
        if op == 18:  # b, bl
            li = w & 0x03FFFFFC
            if li & 0x02000000:
                li -= 0x04000000
            m = w & 0xFC000003
            ref = ("call", li) if not (w & 2) else None
        elif op == 15 and ra == 0:  # lis
            m = w & 0xFFFF0000
            lis[rd] = imm << 16
            out.append(m)
            refs.append(None)
            continue
        elif op in (14, 15) or op in LOAD_STORE:  # addi, addis, loads and stores
            if ra in (2, 13):
                m = w & 0xFFFF0000
                ref = ("sda", ra, signed16(imm))
            elif ra in lis and op != 15:
                m = w & 0xFFFF0000
                ref = ("abs", (lis[ra] + signed16(imm)) & 0xFFFFFFFF)
        elif op == 24:  # ori rA, rS, uimm: the low half of a lis/ori pair
            if rd in lis:
                m = w & 0xFFFF0000
                ref = ("abs", lis[rd] | imm)
            # ori writes rA
            lis.pop(ra, None)
            out.append(m)
            refs.append(ref)
            continue
        # Forget a register something else writes. Stores (36-47 odd/even, 52-55) write
        # no general register except the update forms' rA.
        if op in (36, 38, 44, 47, 52, 54, 60, 61):
            pass
        elif op in (37, 39, 45, 53, 55):
            lis.pop(ra, None)
        elif op in (14, 15) or (32 <= op <= 46 and op not in (36, 38, 44)):
            lis.pop(rd, None)
            if op in (33, 35, 41, 43):
                lis.pop(ra, None)
        elif op in (7, 8, 12, 13):
            lis.pop(rd, None)
        elif op in (24, 25, 26, 27, 28, 29, 20, 21, 23):
            lis.pop(ra, None)
        elif op == 31:
            xo = (w >> 1) & 0x3FF
            # logical ops (and, or, xor, nor, ...), shifts and extends write rA; the rest rD
            if xo in (28, 60, 124, 284, 316, 412, 444, 476, 24, 536, 792, 824, 26, 922, 954, 986):
                lis.pop(ra, None)
            elif xo not in (151, 183, 215, 247, 407, 439, 662, 918, 150, 0, 32, 4, 86, 54, 278, 246, 1014, 470, 982):
                lis.pop(rd, None)
        out.append(m)
        refs.append(ref)
    return out, refs


def words_of(data: bytes) -> list[int]:
    return list(struct.unpack(f">{len(data) // 4}I", data[:len(data) // 4 * 4]))


def sda_bases(dol: Dol, init_registers: int) -> dict[int, int]:
    """r2 and r13 as __init_registers sets them (lis rX, hi; addi/ori rX, rX, lo)."""
    bases: dict[int, int] = {}
    hi: dict[int, int] = {}
    for i in range(0, 0x40, 4):
        w = dol.word(init_registers + i)
        if w is None:
            break
        op, rd, ra, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
        if op == 15 and ra == 0 and rd in (2, 13):
            hi[rd] = imm << 16
        elif op == 14 and rd == ra and rd in hi:
            bases[rd] = (hi[rd] + signed16(imm)) & 0xFFFFFFFF
        elif op == 24 and rd in hi and ra == rd:
            bases[rd] = hi[rd] | imm
    return bases


# ---------------------------------------------------------------------------
# The English string table


def read_sot(data: bytes) -> list[tuple[str, list[bytes]]]:
    """`<language>.sot`: a 16-byte header (little-endian u32 table count first), then 48-byte
    entries (32-byte name, u32 offset, u32 -1, u16 string count, u16 -1, u32 byte
    size) and the tables' NUL-separated strings."""
    count = struct.unpack_from("<I", data, 0)[0]
    tables = []
    for i in range(count):
        base = 16 + 48 * i
        name = data[base:base + 32].split(b"\0", 1)[0].decode("latin-1")
        offset, _, strings, _, size = struct.unpack_from("<IIHHI", data, base + 32)
        blob = data[offset:offset + size]
        parts = blob.split(b"\0")
        tables.append((name, parts[:strings]))
    return tables


# ---------------------------------------------------------------------------
# Alignment


class Aligner:
    def __init__(self, us: Dol, other: Dol, symbols: list[Symbol], log):
        self.us = us
        self.other = other
        self.symbols = symbols
        self.log = log
        self.functions = [s for s in symbols if s.type == "function" and s.section in TEXT_SECTIONS]
        self.data = [s for s in symbols if s.type == "object" and (s.section in INITIALIZED or s.section in ZEROED)]
        self.data_starts = [s.address for s in self.data]
        self.function_starts = [s.address for s in self.functions]
        self.by_address = {s.address: s for s in symbols}
        self.votes: dict[int, collections.Counter] = collections.defaultdict(collections.Counter)

    # -- functions ---------------------------------------------------------

    def align_functions(self) -> None:
        us, other = self.us, self.other
        other_words: dict[int, list[int]] = {}
        other_masked: list[tuple[int, list[int]]] = []
        for s in other.text():
            w = words_of(other.data[s.offset:s.offset + s.size])
            other_masked.append((s.address, masked_body(w)[0]))
        # Index the other DOL's masked text by 4-word windows.
        index: dict[tuple, list[int]] = collections.defaultdict(list)
        flat: dict[int, int] = {}
        for base, words in other_masked:
            for i in range(len(words)):
                flat[base + 4 * i] = words[i]
            for i in range(len(words) - 3):
                index[tuple(words[i:i + 4])].append(base + 4 * i)
        self.other_flat = flat

        bodies: dict[int, list[int]] = {}
        for f in self.functions:
            b = us.bytes_at(f.address, f.size)
            if b is None:
                continue
            bodies[f.address] = masked_body(words_of(b))[0]

        def occurrences(body: list[int], low: int = 0, high: int = 1 << 32) -> list[int]:
            if len(body) >= 4:
                starts = index.get(tuple(body[:4]), [])
            else:
                starts = [a for a in flat if low <= a < high]
            hits = []
            for a in starts:
                if not (low <= a < high):
                    continue
                if all(flat.get(a + 4 * k) == body[k] for k in range(len(body))):
                    hits.append(a)
            return hits

        # 1. Anchors: functions of 4 or more instructions whose body occurs once in each DOL.
        us_counts = collections.Counter(tuple(b) for b in bodies.values())
        anchors: list[tuple[int, int]] = []
        for f in self.functions:
            body = bodies.get(f.address)
            if body is None or len(body) < 4 or us_counts[tuple(body)] != 1:
                continue
            hits = occurrences(body)
            if len(hits) == 1:
                anchors.append((f.address, hits[0]))
        # Keep the longest run in which both addresses increase.
        anchors = longest_increasing(anchors)
        for a, b in anchors:
            f = self.by_address[a]
            f.other, f.how, f.same_body = b, "unique body", True
        self.log(f"functions: {len(anchors)} anchors of {len(self.functions)}")

        # 2. Between anchors, in order.
        placed = sorted((f.address, f.other) for f in self.functions if f.other is not None)
        for f in self.functions:
            if f.other is not None or f.address not in bodies:
                continue
            body = bodies[f.address]
            i = bisect.bisect_left(placed, (f.address, 0))
            low = placed[i - 1][1] if i > 0 else 0
            high = placed[i][1] if i < len(placed) else 1 << 32
            # First the place the previous function's end predicts.
            prev = self.functions[self.function_starts.index(f.address) - 1] if f.address != self.function_starts[0] else None
            guess = None
            if prev is not None and prev.other is not None and prev.same_body:
                guess = prev.other + (f.address - prev.address)
                if all(flat.get(guess + 4 * k) == body[k] for k in range(len(body))):
                    f.other, f.how, f.same_body = guess, "follows", True
                    bisect.insort(placed, (f.address, guess))
                    continue
            hits = occurrences(body, low, high)
            if len(hits) == 1 or (hits and guess is not None and len(body) >= 2):
                f.other, f.how, f.same_body = hits[0], "in order", True
                bisect.insort(placed, (f.address, hits[0]))
        same = sum(1 for f in self.functions if f.same_body)
        self.log(f"functions: {same} of {len(self.functions)} with the same body")

        # 3. Calls from matched functions place the rest.
        for _ in range(4):
            calls: dict[int, collections.Counter] = collections.defaultdict(collections.Counter)
            for f in self.functions:
                if not f.same_body:
                    continue
                us_words = words_of(us.bytes_at(f.address, f.size))
                other_words_ = words_of(other.bytes_at(f.other, f.size))
                _, us_refs = masked_body(us_words)
                _, other_refs = masked_body(other_words_)
                for k, (r1, r2) in enumerate(zip(us_refs, other_refs)):
                    if r1 and r2 and r1[0] == "call" and r2[0] == "call":
                        calls[(f.address + 4 * k + r1[1]) & 0xFFFFFFFF][(f.other + 4 * k + r2[1]) & 0xFFFFFFFF] += 1
            new = 0
            for target, counter in calls.items():
                g = self.by_address.get(target)
                if g is None or g.type != "function" or g.other is not None:
                    continue
                best, n = counter.most_common(1)[0]
                g.other, g.how = best, f"called ({n})"
                new += 1
            if not new:
                break
        placed_count = sum(1 for f in self.functions if f.other is not None)
        self.log(f"functions: {placed_count} of {len(self.functions)} placed")

    # -- data ---------------------------------------------------------------

    def data_symbol(self, address: int) -> Symbol | None:
        i = bisect.bisect_right(self.data_starts, address) - 1
        if i < 0:
            return None
        s = self.data[i]
        return s if s.address <= address < s.address + max(s.size, 1) else None

    def vote(self, us_address: int, other_address: int, weight: int = 1) -> None:
        s = self.data_symbol(us_address)
        if s is None:
            return
        self.votes[s.address][(other_address - (us_address - s.address)) & 0xFFFFFFFF] += weight

    def code_references(self, changed: bool = False) -> None:
        """Votes from the addresses matched functions load; with `changed`, only from
        functions whose body changed, which the run takes last, for what is still unplaced."""
        us_base = sda_bases(self.us, self.init_registers_us)
        other_base = sda_bases(self.other, self.init_registers_other)
        if not changed:
            self.log(f"SDA bases: US r2={us_base.get(2, 0):08X} r13={us_base.get(13, 0):08X}; "
                     f"other r2={other_base.get(2, 0):08X} r13={other_base.get(13, 0):08X}")
        for f in self.functions:
            if f.other is None or f.same_body == changed or self.other.bytes_at(f.other, f.size) is None:
                continue
            us_masked, us_refs = masked_body(words_of(self.us.bytes_at(f.address, f.size)))
            other_masked, other_refs = masked_body(words_of(self.other.bytes_at(f.other, f.size)))
            for k, (r1, r2) in enumerate(zip(us_refs, other_refs)):
                if not r1 or not r2 or r1[0] != r2[0] or r1[0] == "call":
                    continue
                # A function whose body changed (placed by its calls) still names the
                # same thing with an instruction it kept in the same place: the same
                # masked instruction, after the same one.
                if not f.same_body and (us_masked[k] != other_masked[k] or
                                        k == 0 or us_masked[k - 1] != other_masked[k - 1]):
                    continue
                if r1[0] == "sda":
                    if r1[1] != r2[1] or r1[1] not in us_base or r2[1] not in other_base:
                        continue
                    a = (us_base[r1[1]] + r1[2]) & 0xFFFFFFFF
                    b = (other_base[r2[1]] + r2[2]) & 0xFFFFFFFF
                else:
                    a, b = r1[1], r2[1]
                self.vote(a, b)

    def settle_votes(self) -> int:
        new = 0
        for address, counter in self.votes.items():
            s = self.by_address[address]
            if s.other is not None:
                continue
            best, n = counter.most_common(1)[0]
            total = sum(counter.values())
            if n * 2 > total and self.other.in_program(best):
                s.other, s.how = best, f"referenced ({n}/{total})"
                new += 1
        self.votes.clear()
        return new

    def is_us_pointer(self, w: int) -> bool:
        return PROGRAM_LOW <= w < PROGRAM_HIGH and self.us.in_program(w)

    def is_other_pointer(self, w: int) -> bool:
        return PROGRAM_LOW <= w < PROGRAM_HIGH and self.other.in_program(w)

    def data_pointers(self) -> None:
        for s in self.data:
            if s.other is None or s.section not in INITIALIZED:
                continue
            a = self.us.bytes_at(s.address, s.size)
            b = self.other.bytes_at(s.other, s.size)
            if a is None or b is None:
                continue
            for k in range(0, s.size - 3, 4):
                if (s.address + k) & 3:
                    continue
                w1 = struct.unpack_from(">I", a, k)[0]
                w2 = struct.unpack_from(">I", b, k)[0]
                if w1 != w2 and self.is_us_pointer(w1) and self.is_other_pointer(w2):
                    target = self.by_address.get(w1)
                    if target is not None and target.type == "function":
                        if target.other is None:
                            target.other, target.how = w2, "pointed at"
                    else:
                        self.vote(w1, w2)

    def masked_equal(self, s: Symbol, other: int) -> bool:
        a = self.us.bytes_at(s.address, s.size)
        b = self.other.bytes_at(other, s.size)
        if a is None or b is None:
            return False
        if a == b:
            return True
        if s.size < 4:
            return False
        for k in range(0, s.size, 4):
            x, y = a[k:k + 4], b[k:k + 4]
            if x == y:
                continue
            if len(x) < 4 or (s.address + k) & 3:
                return False
            w1, w2 = struct.unpack(">I", x)[0], struct.unpack(">I", y)[0]
            if not (self.is_us_pointer(w1) and self.is_other_pointer(w2)):
                return False
        return True

    def fill_between(self) -> int:
        """Objects between two placed neighbours of the same section the same distance
        apart in both DOLs follow them; an object right after (or before) a placed one
        follows it when its bytes match."""
        new = 0
        by_section: dict[str, list[Symbol]] = collections.defaultdict(list)
        for s in self.data:
            by_section[s.section].append(s)
        for section, items in by_section.items():
            placed = [i for i, s in enumerate(items) if s.other is not None]
            for i, j in zip(placed, placed[1:]):
                a, b = items[i], items[j]
                if j - i > 1 and b.address - a.address == b.other - a.other:
                    for s in items[i + 1:j]:
                        s.other, s.how = a.other + (s.address - a.address), "between neighbours"
                        new += 1
            if section in ZEROED:
                continue
            changed = True
            while changed:
                changed = False
                for i, s in enumerate(items):
                    if s.other is not None:
                        continue
                    for n in (i - 1, i + 1):
                        if 0 <= n < len(items) and items[n].other is not None:
                            guess = items[n].other + (s.address - items[n].address)
                            if self.masked_equal(s, guess) and not self.taken(guess, s):
                                s.other, s.how = guess, "next to a neighbour"
                                new += 1
                                changed = True
                                break
        return new

    def taken(self, other: int, s: Symbol) -> bool:
        return False

    def search_content(self) -> int:
        """Initialized objects still unplaced, found by their bytes (pointers masked),
        preferring a hit between their placed neighbours."""
        new = 0
        blobs = [(sec.address, self.other.data[sec.offset:sec.offset + sec.size]) for sec in self.other.initialized()]
        by_section: dict[str, list[Symbol]] = collections.defaultdict(list)
        for s in self.data:
            by_section[s.section].append(s)
        for section, items in by_section.items():
            if section not in INITIALIZED:
                continue
            for i, s in enumerate(items):
                if s.other is not None:
                    continue
                a = self.us.bytes_at(s.address, s.size)
                if a is None or not any(a):
                    continue
                if s.size < 8:
                    new += self.place_short_string(s, a, items, i, blobs)
                    continue
                # The longest run without pointer-like words, as the search key.
                key_start, key = longest_plain_run(a, s.address, self.is_us_pointer)
                if len(key) < 8:
                    continue
                hits = []
                for base, blob in blobs:
                    start = 0
                    while True:
                        k = blob.find(key, start)
                        if k < 0:
                            break
                        candidate = base + k - key_start
                        if (candidate & 3) == (s.address & 3) and self.masked_equal(s, candidate):
                            hits.append(candidate)
                        start = k + 1
                        if len(hits) > 8:
                            break
                if not hits:
                    continue
                low = next((items[n].other for n in range(i - 1, -1, -1) if items[n].other is not None), 0)
                high = next((items[n].other for n in range(i + 1, len(items)) if items[n].other is not None), 1 << 32)
                inside = [h for h in hits if low <= h < high]
                choice = inside[0] if len(inside) == 1 else (hits[0] if len(hits) == 1 else None)
                if choice is not None:
                    s.other, s.how = choice, "found by content"
                    new += 1
        return new

    def place_short_string(self, s: Symbol, a: bytes, items: list[Symbol], i: int, blobs) -> int:
        """A string too short for the content search ("%2d", a .sdata2 format the party panel
        reads), placed at any copy of the same bytes and NUL: a copy of a string is the
        string, so the nearest one between its placed neighbours, else the first. Without
        this the European map left lbl_8034AD10 and lbl_8034AD1C empty and the field menu's
        level, HP and MP numbers blank (2026-12-15). A few floats whose bytes read as text
        are placed the same way; their bytes are the US ones either way."""
        text = a.rstrip(b"\0")
        if not text or not all(0x20 <= c < 0x7F for c in text) or len(text) == len(a):
            return 0
        key = text + b"\0"
        hits = []
        for base, blob in blobs:
            k = blob.find(key)
            while k >= 0:
                if (base + k) & 3 == s.address & 3 and (k == 0 or blob[k - 1] == 0):
                    hits.append(base + k)
                k = blob.find(key, k + 1)
        if not hits:
            return 0
        low = next((items[n].other for n in range(i - 1, -1, -1) if items[n].other is not None), 0)
        high = next((items[n].other for n in range(i + 1, len(items)) if items[n].other is not None), 1 << 32)
        inside = [h for h in hits if low <= h < high]
        s.other, s.how = (inside or hits)[0], "found by content (a short string)"
        return 1

    def other_address_of(self, address: int) -> int | None:
        """Where the other DOL holds the thing a US address points at: a placed data
        object, or a place in a function whose body is the US one."""
        d = self.data_symbol(address)
        if d is not None:
            return None if d.other is None else d.other + (address - d.address)
        i = bisect.bisect_right(self.function_starts, address) - 1
        if i >= 0:
            f = self.functions[i]
            if f.address <= address < f.address + f.size and f.other is not None:
                if f.same_body or address == f.address:
                    return f.other + (address - f.address)
                # A label in a function whose body changed (a jump table's case): the
                # one place in the other function with the same masked instructions.
                body = self.us.bytes_at(address, min(16, f.address + f.size - address))
                if body is None or len(body) < 8:
                    return None
                want = masked_body(words_of(body))[0]
                hits = []
                for at in range(f.other, f.other + f.size + 0x400, 4):
                    got = self.other.bytes_at(at, len(body))
                    if got is not None and masked_body(words_of(got))[0] == want:
                        hits.append(at)
                        if len(hits) > 1:
                            return None
                return hits[0] if hits else None
        return None

    def search_pointer_tables(self) -> int:
        """Tables of pointers (jump tables included) still unplaced: the words the other
        DOL should hold are known where their targets are placed, so the table is found
        by the longest stretch of them, and taken where 80% of its words agree."""
        new = 0
        blobs = [(sec.address, self.other.data[sec.offset:sec.offset + sec.size]) for sec in self.other.initialized()]
        for s in self.data:
            if s.other is not None or s.section not in INITIALIZED or s.size < 8 or s.address & 3:
                continue
            a = self.us.bytes_at(s.address, s.size)
            if a is None:
                continue
            words = [struct.unpack_from(">I", a, k)[0] for k in range(0, s.size - 3, 4)]
            if sum(1 for w in words if self.is_us_pointer(w)) * 2 < len(words):
                continue
            expected = [self.other_address_of(w) if self.is_us_pointer(w) else w for w in words]
            # The longest stretch of known words, as the key.
            best, start = (0, 0), 0
            for k in range(len(expected) + 1):
                if k == len(expected) or expected[k] is None:
                    if k - start > best[1] - best[0]:
                        best = (start, k)
                    start = k + 1
            if best[1] - best[0] < 2:
                continue
            key = b"".join(struct.pack(">I", w) for w in expected[best[0]:best[1]])
            hits = []
            for base, blob in blobs:
                k = blob.find(key)
                while k >= 0 and len(hits) < 3:
                    if (base + k) & 3 == 0:
                        hits.append(base + k - 4 * best[0])
                    k = blob.find(key, k + 1)
            if len(hits) != 1 and s.address in getattr(self, "weak", {}):
                hits = [self.weak[s.address]]   # where a changed function loads it
            if len(hits) != 1:
                continue
            got = self.other.bytes_at(hits[0], s.size)
            if got is None:
                continue
            agree = sum(1 for k, w in enumerate(expected)
                        if w is not None and struct.unpack_from(">I", got, 4 * k)[0] == w)
            if agree * 10 >= len(words) * 8:
                s.other, s.how = hits[0], f"pointer table ({agree}/{len(words)} words)"
                new += 1
        return new

    def run(self) -> None:
        self.init_registers_us = next(s.address for s in self.functions if s.name == "__init_registers")
        self.align_functions()
        init = self.by_address[self.init_registers_us]
        self.init_registers_other = init.other if init.other is not None else init.address
        self.code_references()
        self.log(f"data: {self.settle_votes()} placed by code references")
        for round_ in range(12):
            self.data_pointers()
            n = self.settle_votes()
            m = self.fill_between()
            c = self.search_content() if not n and not m else 0
            self.log(f"data round {round_ + 1}: {n} by pointers, {m} by neighbours, {c} by content")
            if not n and not m and not c:
                break
        # Last, what functions whose body changed load: taken when the bytes there
        # match, else kept as the place to look for a record table.
        self.code_references(changed=True)
        self.weak: dict[int, int] = {}
        for address, counter in self.votes.items():
            s = self.by_address[address]
            best, n = counter.most_common(1)[0]
            if s.other is None and n * 2 > sum(counter.values()) and self.other.in_program(best):
                if self.masked_equal(s, best):
                    s.other, s.how = best, f"referenced by changed code ({n})"
                else:
                    self.weak[address] = best
        self.votes.clear()
        for _ in range(12):
            self.data_pointers()
            n = self.settle_votes() + self.fill_between()
            n += self.search_pointer_tables() if not n else 0
            if not n:
                break
        placed = sum(1 for s in self.data if s.other is not None)
        self.log(f"data: {placed} of {len(self.data)} placed")


    def record_piece_helps(self, us_address: int, other_address: int, length: int) -> bool:
        a = self.us.bytes_at(us_address, length)
        b = self.other.bytes_at(other_address, length)
        if a is None or b is None:
            return False
        same = sum(1 for x, y in zip(a, b) if x == y)
        zero = sum(1 for x in a if x == 0)
        return same > zero

    def record_stride_at(self, s: Symbol, b: bytes, at: int, stride: int, offset: int, name_length: int,
                         count: int) -> tuple[int, int, int] | None:
        """A record table the code places (s.other, from the instructions that load it)
        but no stretch of whose fields is unique in the other DOL: the other stride is
        the one at which the most US bytes after the names have a place every record
        agrees on. Returns (name, base, other stride) as the search does."""
        full = [i for i in range(count) if (i + 1) * stride <= s.size]
        if len(full) < 2:
            return None
        best = None
        for other_stride in range(max(4, stride - name_length - 16), stride + 1):
            rows = [self.other.bytes_at(at + i * other_stride, other_stride) for i in full]
            if any(r is None for r in rows):
                continue
            agreed = 0
            for g in range(offset + name_length, stride):
                if any(all(b[i * stride + g] == row[k] for i, row in zip(full, rows)) for k in range(other_stride)):
                    agreed += 1
            if best is None or agreed > best[0]:
                best = (agreed, other_stride)
        if best is None or best[0] * 10 < (stride - offset - name_length) * 9:
            return None
        other_stride = best[1]
        name = max(name_length, stride - other_stride)
        width = other_stride - (stride - name)
        return name, at + offset + width, other_stride

    # -- tables of records that carry a name ---------------------------------

    def find_record_tables(self, sot: list[tuple[str, list[bytes]]] | None) -> None:
        """The other DOL drops the name from each record of some tables (the item,
        magic and ship tables) and fetches it from the string table, so the records
        shrink and the table moves. A US object whose names are one string table's
        strings at a fixed stride is such a table: each record's other fields are
        found in the other DOL at its own stride, and the names come from the table.
        The map gets a run per record (the fields) and a string per record (the name),
        so the loader's recipe is unchanged."""
        self.records: list[dict] = []
        if sot is None:
            return
        blobs = [(sec.address, self.other.data[sec.offset:sec.offset + sec.size]) for sec in self.other.initialized()]

        def unique(key: bytes) -> int | None:
            hit = None
            for base, blob in blobs:
                k = blob.find(key)
                if k >= 0:
                    if hit is not None or blob.find(key, k + 1) >= 0:
                        return None
                    hit = base + k
            return hit

        for s in self.data:
            if s.section not in INITIALIZED or s.size < 32:
                continue
            if s.other is not None and self.masked_equal(s, s.other):
                continue
            b = self.us.bytes_at(s.address, s.size)
            if b is None:
                continue
            fit = None
            for table, strings in sot:
                hits = []
                for i, text in enumerate(strings):
                    if len(text) < 2:
                        continue
                    # Every place the name occurs (a table can repeat a name); the stride
                    # and offset fit below drops one found inside another.
                    k = b.find(text + b"\0")
                    while k >= 0:
                        hits.append((i, k))
                        k = b.find(text + b"\0", k + 1)
                if len(hits) < 3:
                    continue
                strides = collections.Counter()
                for n1, (i1, p1) in enumerate(hits):
                    for i2, p2 in hits[n1 + 1:n1 + 9]:
                        if i2 > i1 and p2 > p1 and (p2 - p1) % (i2 - i1) == 0:
                            strides[(p2 - p1) // (i2 - i1)] += 1
                if not strides:
                    continue
                stride = strides.most_common(1)[0][0]
                if stride < 8:
                    continue
                # Count the names (not places) that fit each offset and index shift.
                shape = collections.Counter(set((p % stride, i - p // stride, i) for i, p in hits))
                shape = collections.Counter((o, d) for o, d, _ in shape)
                (offset, delta), n = shape.most_common(1)[0]
                if n >= 3 and n * 2 >= len({i for i, _ in hits}) and (fit is None or n > fit[0]):
                    # The name field holds at least the longest name found in place.
                    longest = max(len(strings[i]) for i, p in hits if p % stride == offset)
                    fit = (n, table, stride, offset, delta, longest)
            if fit is None:
                continue
            _, table, stride, offset, delta, longest = fit
            count = -(-(s.size - offset) // stride)
            found = None
            for name in range(longest + 1, stride - offset):
                piece = stride - name   # a record's fields after the name, then the next one's before it
                if piece < 4:
                    break
                # The whole stretch, or failing that a 12-byte window of it (the other
                # DOL may have changed or moved some fields; the bytes are placed one by
                # one below).
                windows = [(0, piece)] + [(q, 12) for q in range(0, piece - 12, 4)]
                for q, length in windows:
                    for k in range(min(count - 2, 6)):
                        a0 = k * stride + offset + name + q
                        h0 = unique(b[a0:a0 + length])
                        h1 = unique(b[a0 + stride:a0 + stride + length]) if h0 is not None else None
                        if h0 is not None and h1 is not None and h1 - h0 >= piece:
                            found = (name, h0 - q - k * (h1 - h0), h1 - h0)
                            break
                    if found:
                        break
                if found:
                    break
            if found is None and (s.other is not None or s.address in getattr(self, "weak", {})):
                at = s.other if s.other is not None else self.weak[s.address]
                found = self.record_stride_at(s, b, at, stride, offset, longest + 1, count)
            if found is None:
                continue
            name, base, other_stride = found
            width = other_stride - (stride - name)   # the other DOL's bytes in place of the name
            # Each byte of a record (the name aside) comes from the place in the other
            # record most records agree on: the fields after the name keep their order
            # unless another place agrees better (the other DOL moved some of them, and
            # the bytes between the name and the stretch the search found are among the
            # ones in place of the name).
            name_length = min(longest + 1, name)
            full = [i for i in range(count) if (i + 1) * stride <= s.size]
            other_rows = [self.other.bytes_at(base + i * other_stride - width - offset, other_stride) or b"" for i in full]

            def agreement(g: int, at: int) -> int:
                return sum(1 for row, i in zip(other_rows, full)
                           if at < len(row) and b[i * stride + g] == row[at])

            gaps: list[list[int]] = []
            for g in [*range(offset), *range(offset + name_length, stride)]:
                default = g if g < offset else (g - name + width if g >= offset + name else None)
                follow = gaps[-1][1] + gaps[-1][2] if gaps and gaps[-1][0] + gaps[-1][2] == g else None
                best = None
                for at in [x for x in (follow, default) if x is not None and 0 <= x < other_stride] + list(range(other_stride)):
                    agree = agreement(g, at)
                    if best is None or agree > best[0]:
                        best = (agree, at)
                if best is None or best[0] * 10 < len(full) * 9:
                    continue
                if follow is not None and follow == best[1]:
                    gaps[-1][2] += 1
                else:
                    gaps.append([g, best[1], 1])
            s.other, s.how = None, f"record table ({table})"
            self.records.append({"symbol": s, "table": table, "stride": stride, "offset": offset, "delta": delta,
                                 "name": name, "name_length": name_length, "gaps": gaps, "count": count,
                                 "other": base, "other_stride": other_stride,
                                 "width": width, "strings": len(dict(sot)[table])})
        self.log(f"record tables: {len(self.records)} ({', '.join(r['table'] for r in self.records)})")


def longest_increasing(pairs: list[tuple[int, int]]) -> list[tuple[int, int]]:
    """The longest subsequence of (us, other) pairs, sorted by us, whose other also
    increases."""
    pairs = sorted(pairs)
    tails: list[int] = []
    tail_index: list[int] = []
    previous = [-1] * len(pairs)
    for i, (_, b) in enumerate(pairs):
        k = bisect.bisect_left(tails, b)
        if k == len(tails):
            tails.append(b)
            tail_index.append(i)
        else:
            tails[k] = b
            tail_index[k] = i
        previous[i] = tail_index[k - 1] if k > 0 else -1
    out = []
    i = tail_index[-1] if tail_index else -1
    while i >= 0:
        out.append(pairs[i])
        i = previous[i]
    return out[::-1]


def longest_plain_run(data: bytes, address: int, is_pointer) -> tuple[int, bytes]:
    best = (0, b"")
    start = 0
    k = (-address) & 3
    while k + 4 <= len(data):
        if is_pointer(struct.unpack_from(">I", data, k)[0]):
            if k - start > len(best[1]):
                best = (start, data[start:k])
            start = k + 4
        k += 4
    if len(data) - start > len(best[1]):
        best = (start, data[start:])
    return best


# ---------------------------------------------------------------------------
# The map and the loader's recipe


class Translator:
    """Other-DOL address -> US address, through placed objects and functions: the last
    segment, in (other, us, length) order, that holds the address. The loader
    (region_dol.c) looks the same way, so the two always agree."""

    def __init__(self, segments: list[tuple[int, int, int]]):
        self.segments = sorted(segments)
        self.starts = [s[0] for s in self.segments]
        self.reach = []  # the furthest end of any segment up to each one
        furthest = 0
        for start, _, length in self.segments:
            furthest = max(furthest, start + length)
            self.reach.append(furthest)

    def __call__(self, address: int) -> int | None:
        i = bisect.bisect_right(self.starts, address) - 1
        while i >= 0 and self.reach[i] > address:
            start, us, length = self.segments[i]
            if address < start + length:
                return us + (address - start)
            i -= 1
        return None


def build_map(aligner: Aligner, us_dol: Dol, other: Dol, sot: list[tuple[str, list[bytes]]] | None, region: str):
    """The map: data runs, the translation segments, and the fills from the string
    table, before keep and fixups (which `recipe` works out against the US bytes)."""
    runs: list[list[int]] = []
    for s in aligner.data:
        if s.other is None or s.section not in INITIALIZED:
            continue
        if other.bytes_at(s.other, s.size) is None or us_dol.bytes_at(s.address, s.size) is None:
            continue
        if runs:
            us_end, other_end = runs[-1][0] + runs[-1][2], runs[-1][1] + runs[-1][2]
            gap = s.address - us_end
            # Contiguous in both, or separated by the same alignment padding in both.
            if 0 <= gap < 32 and s.other - other_end == gap and \
                    us_dol.bytes_at(runs[-1][0], s.address + s.size - runs[-1][0]) is not None and \
                    other.bytes_at(runs[-1][1], s.address + s.size - runs[-1][0]) is not None:
                runs[-1][2] = s.address + s.size - runs[-1][0]
                continue
        runs.append([s.address, s.other, s.size])
    segments: list[list[int]] = []
    for s in aligner.symbols:
        if s.other is None:
            continue
        length = s.size if (s.type != "function" or s.same_body) else 4
        if segments and segments[-1][0] + segments[-1][2] == s.address and segments[-1][1] + segments[-1][2] == s.other:
            segments[-1][2] += length if length == s.size else 0
            if length != s.size:
                segments.append([s.address, s.other, length])
        else:
            segments.append([s.address, s.other, length])
    for r in getattr(aligner, "records", []):
        s, stride, offset, name, width = r["symbol"], r["stride"], r["offset"], r["name"], r["width"]
        end = s.address + s.size
        for i in range(r["count"]):
            # The record's bytes, span by span, from where the other record holds them.
            for g, at, length in r["gaps"]:
                us_at = s.address + i * stride + g
                other_at = r["other"] + i * r["other_stride"] - width - offset + at
                if us_at + length <= end and aligner.record_piece_helps(us_at, other_at, length):
                    runs.append([us_at, other_at, length])
            if i >= 0:
                record = r["other"] + i * r["other_stride"] - width - offset
                us_record = s.address + i * stride
                for us_at, other_at, length in ((us_record, record, offset),
                                                (us_record + offset, record + offset, width),
                                                (us_record + offset + name, record + offset + width,
                                                 stride - name - offset)):
                    if length > 0:
                        segments.append([us_at, other_at, length])
    runs.sort()
    return {
        "id": region,
        "dol_sha1": other.sha1,
        "header_sha1": other.header_sha1,
        "us_sections": sorted([s.address, s.size] for s in us_dol.initialized()),
        "runs": runs,
        "segments": segments,
        "strings": [],
        "keep": [],
        "pointers": [],
    }


def synthesize(the_map: dict, other: Dol, sot: list[tuple[str, list[bytes]]] | None) -> dict[int, bytearray]:
    """The loader's recipe (src/formats/region_dol.c does the same): the US initialized
    sections, filled from the other DOL."""
    out = {address: bytearray(size) for address, size in the_map["us_sections"]}
    starts = sorted(out)

    def put(address: int, data: bytes) -> None:
        i = bisect.bisect_right(starts, address) - 1
        if i < 0:
            return
        base = starts[i]
        buf = out[base]
        if address - base + len(data) <= len(buf):
            buf[address - base:address - base + len(data)] = data

    translate = Translator([(o, u, n) for u, o, n in the_map["segments"]])
    keep = set(the_map["keep"])
    for us, o, n in the_map["runs"]:
        data = bytearray(other.bytes_at(o, n) or b"")
        if len(data) != n:
            continue
        for k in range((-us) & 3, n - 3, 4):
            w = struct.unpack_from(">I", data, k)[0]
            if PROGRAM_LOW <= w < PROGRAM_HIGH and (us + k) not in keep:
                t = translate(w)
                if t is not None:
                    struct.pack_into(">I", data, k, t)
        put(us, bytes(data))
    if sot is not None:
        tables = {name: strings for name, strings in sot}
        for us, table, index, *newlines in the_map["strings"]:
            text = tables[table][index]
            put(us, (text.replace(b"\\n", b"\n") if newlines else text) + b"\0")
    for us, value in the_map["pointers"]:
        put(us, struct.pack(">I", value))
    return out


def us_sections(us: Dol, the_map: dict) -> dict[int, bytes]:
    return {address: us.bytes_at(address, size) for address, size in the_map["us_sections"]}


def result_sha1(out: dict[int, bytearray]) -> str:
    h = hashlib.sha1()
    for address in sorted(out):
        h.update(bytes(out[address]))
    return h.hexdigest()


def unfilled_pointers(the_map: dict, aligner: Aligner, us: Dol, other: Dol, translate) -> list[list[int]]:
    """US pointer words no run fills, where the other DOL's data also points at the object.

    The other DOL can keep a pointer somewhere the US one has no counterpart for: the EU
    executable has no fixed capture file name (US lbl_80346858, read by capture.c), and
    picks one from a language table in .data at run time. No run reaches the US word, so
    the loader would leave it 0. When some other-DOL data word points at the object the US
    word points at (translated through the segments), the US word is that object's address
    and becomes a fixup."""
    runs = sorted((u, u + n) for u, _, n in the_map["runs"])
    starts = [r[0] for r in runs]
    reach, furthest = [], 0
    for _, end in runs:
        furthest = max(furthest, end)
        reach.append(furthest)

    def covered(address: int) -> bool:
        i = bisect.bisect_right(starts, address) - 1
        return i >= 0 and reach[i] >= address + 4

    targets = set()
    for section in other.initialized():
        for a in range(section.address, section.address + section.size - 3, 4):
            w = other.word(a)
            if aligner.is_other_pointer(w):
                t = translate(w)
                if t is not None:
                    targets.add(t)
    found = []
    for address, size in the_map["us_sections"]:
        for a in range(address + ((-address) & 3), address + size - 3, 4):
            w = us.word(a)
            if not aligner.is_us_pointer(w) or covered(a):
                continue
            if w not in targets:
                # A pointer in an object nothing placed, to data that is placed: the other
                # code addresses the data itself (the save list's icons, lbl_802EBE08).
                holder, target = aligner.data_symbol(a), aligner.data_symbol(w)
                if holder is None or holder.other is not None or holder.how or target is None or \
                        target.other is None or target.address != w:
                    continue
            found.append([a, w])
    return found


CONVERSION = re.compile(rb"%[-+ #0-9.]*[a-zA-Z]")


def escaped(text: bytes) -> bytes | None:
    """A string with newlines as the string table writes it; None when it has none."""
    return text.replace(b"\n", b"\\n") if b"\n" in text else None


def similar_string(piece: bytes, sot, room: int) -> tuple[str, int] | None:
    """The string-table string most like a US format (at least 0.75 alike, the same
    conversions in the same order) that fits in `room` bytes with its NUL; the first on a tie."""
    conversions = CONVERSION.findall(piece)
    if not conversions or len(piece) < 12:
        return None
    best = None
    for name, strings in sot:
        for index, text in enumerate(strings):
            if len(text) + 1 > room or CONVERSION.findall(text) != conversions:
                continue
            ratio = difflib.SequenceMatcher(None, piece, text, autojunk=False).ratio()
            if ratio >= 0.75 and (best is None or ratio > best[0]):
                best = (ratio, name, index)
    return None if best is None else (best[1], best[2])



def string_pieces(the_map: dict, aligner: Aligner, us: Dol, other: Dol) -> list[list[int]]:
    """Runs that build a US string the other DOL only has with a letter or two added.

    The EU executable names some files per language and keeps no copy of the US name:
    the save screen's /field/save_hrs.mll (lbl_802B69D4, fn_801A69DC) is save_hrse.mll,
    g, f and s there (0x801A7DD8 picks one by language), and the English name no longer
    fits the US object. The EU disc still holds save_hrs.mll, the same file as the US
    one, so the US string is the right one to rebuild: from at most two pieces of the
    first (lowest-addressed) other-DOL string that holds it in order and is at least 0.9
    like it. A US object that is one string and that the runs leave wrong gets those runs."""
    out = synthesize(the_map, other, None)
    starts = sorted(out)
    candidates: dict[int, list[tuple[int, bytes]]] = {}
    for section in other.initialized():
        blob = other.bytes_at(section.address, section.size) or b""
        pos = 0
        for piece in blob.split(b"\0"):
            if len(piece) >= 6 and all(32 <= c < 127 for c in piece):
                candidates.setdefault(len(piece), []).append((section.address + pos, piece))
            pos += len(piece) + 1
    runs = []
    for s in aligner.data:
        if s.section not in INITIALIZED or s.other is not None:
            continue
        i = bisect.bisect_right(starts, s.address) - 1
        if i < 0:
            continue
        base = starts[i]
        want = us.bytes_at(s.address, s.size)
        have = bytes(out[base][s.address - base:s.address - base + s.size])
        if want is None or have == want or b"\0" not in want:
            continue
        text = want.split(b"\0", 1)[0]
        if len(text) < 6 or not all(32 <= c < 127 for c in text) or want[len(text):].strip(b"\0"):
            continue
        for length in (len(text) + 1, len(text) + 2):
            found = None
            for address, piece in candidates.get(length, []):
                matcher = difflib.SequenceMatcher(None, text, piece, autojunk=False)
                blocks = [b for b in matcher.get_matching_blocks() if b.size]
                if matcher.ratio() >= 0.9 and len(blocks) <= 2 and sum(b.size for b in blocks) == len(text):
                    found = (address, piece, blocks)
                    break
            if found:
                address, piece, blocks = found
                for b in blocks:
                    runs.append([s.address + b.a, address + b.b, b.size])
                runs.append([s.address + len(text), address + len(piece), 1])  # the NUL
                break
    return runs


def object_pieces(the_map: dict, aligner: Aligner, us: Dol, other: Dol) -> list[list[int]]:
    """Runs for the rest of a placed object the other DOL split up.

    The EU executable moved scpteve.c's script message formats into its string table and
    put new ones after the first, so lbl_802D6218 (a format, then the two scripts the
    treasure command runs, at +0x34 and +0xB0, script_messages.c) is placed by its first
    bytes and the scripts come from the wrong place: the next scene's treasure command
    ran EU format text as script code (SIGBUS). From the first aligned word a placed
    object still gets wrong, the next piece comes from the other DOL's aligned place
    that matches the most bytes from there, at least 16 (the lowest address on a tie);
    at most four pieces an object."""
    out = synthesize(the_map, other, None)
    starts = sorted(out)
    windows: dict[bytes, list[int]] = {}
    for section in other.initialized():
        blob = other.bytes_at(section.address, section.size) or b""
        for k in range((-section.address) & 3, len(blob) - 15, 4):
            windows.setdefault(blob[k:k + 16], []).append(section.address + k)
    runs = []
    for s in aligner.data:
        if s.section not in INITIALIZED or s.other is None or s.size < 32:
            continue
        i = bisect.bisect_right(starts, s.address) - 1
        if i < 0:
            continue
        base = starts[i]
        want = us.bytes_at(s.address, s.size)
        have = bytes(out[base][s.address - base:s.address - base + s.size])
        if want is None or have == want:
            continue
        k = (-s.address) & 3
        pieces = 0
        while k + 16 <= s.size and pieces < 4:
            if have[k:k + 4] == want[k:k + 4]:
                k += 4
                continue
            if k == 0:
                break
            best = None
            for at in windows.get(want[k:k + 16], []):
                b = other.bytes_at(at, s.size - k) or b""
                n = 0
                while n < len(b) and b[n] == want[k + n]:
                    n += 1
                if best is None or n > best[1]:
                    best = (at, n)
            if best is None:
                k += 4
                continue
            at, n = best
            runs.append([s.address + k, at, n])
            have = have[:k] + want[k:k + n] + have[k + n:]
            pieces += 1
            k += (n + 3) & ~3
    return runs


# Text the other executable words its own way and loads from code too changed for the
# alignment to pair: US symbol -> where the other DOL keeps it, read in its code.
REWORDED = {
    "GEAP8P": {
        # The crew list's empty roles: 0x80187648 loads "??????" in the two places
        # item_panel_draw_crew_roles (US 0x80186BE4) loads its three wide question marks.
        "lbl_803467B0": 0x80349E98,
    },
}
DISC_ERROR_MESSAGES = "lbl_802F60E8"   # disc_error_messages (config/names.json)
DISC_ERROR_LINE = 0x44                 # s16 x, s16 y, char text[0x40]


def plain_text(b: bytes) -> bool:
    """Printable ASCII, newlines or Shift-JIS pairs: a string's bytes without its NUL."""
    return len(b) >= 2 and re.fullmatch(rb"(?:[\x20-\x7e\n]|[\x81-\x98][\x40-\xfc])+", b) is not None


def object_strings(blob: bytes) -> list[tuple[int, bytes]]:
    """(offset, bytes) of each NUL-separated string of an object."""
    out, pos = [], 0
    for piece in blob.split(b"\0"):
        if piece:
            out.append((pos, piece))
        pos += len(piece) + 1
    return out


def without_pointers(blob: bytes, address: int, is_pointer) -> bytes:
    """The object with its pointer words zeroed, so that its strings can be read."""
    out = bytearray(blob)
    for k in range((-address) & 3, len(blob) - 3, 4):
        if is_pointer(struct.unpack_from(">I", blob, k)[0]):
            out[k:k + 4] = bytes(4)
    return bytes(out)


def spell(text: bytes, blobs, most: int) -> list[tuple[int, int, int]] | None:
    """`text` from at most `most` pieces of the other DOL's data, the longest first match
    each time: (offset in text, address, length) each."""
    pieces, k = [], 0
    while k < len(text):
        best = None
        for base, blob in blobs:
            n = best[1] + 1 if best else 1
            while k + n <= len(text):
                at = blob.find(text[k:k + n])
                if at < 0:
                    break
                best = (base + at, n)
                n += 1
        if best is None or len(pieces) == most:
            return None
        pieces.append((k, best[0], best[1]))
        k += best[1]
    return pieces


def leftover_runs(the_map: dict, aligner: Aligner, us: Dol, other: Dol, sot, region: str) -> list[list[int]]:
    """Runs for the text and constants of US objects that nothing above placed.

    The European compiler pooled many strings in other objects than the US one, so an
    object of several strings (the ship weapons' messages, the title's paths, the save
    list's lines) has no counterpart to place, though the other DOL holds every string in
    it. Only what still reads wrong is filled, and never a string the other disc words its
    own way in a placed object:
    - a text object the other DOL's code loads with the same instruction (`weak`), or that
      REWORDED names, takes that wording when it fits: the Wanted List's "? ? ? ?";
    - a string takes any whole copy of itself in the other DOL;
    - a string the other DOL only has in parts ("/title/ts900000" and ".mld", put together
      by its code) is spelled from at most three pieces, in an object nothing placed, or
      where the placed string lost a printf conversion ("Slot %c" became "Slot A", since
      the European code has a whole message for each slot);
    - a .sdata2 constant nothing placed takes the same constant from the other .sdata2."""
    out = synthesize(the_map, other, sot)
    starts = sorted(out)
    blobs = [(sec.address, other.data[sec.offset:sec.offset + sec.size]) for sec in other.initialized()]
    # Constants come from the section the placed .sdata2 constants are in, not from chance bytes.
    homes = [s.other for s in aligner.data if s.section == ".sdata2" and s.other is not None]
    sdata2 = [(base, blob) for base, blob in blobs if homes and base <= homes[0] < base + len(blob)]
    records = {r["symbol"].address for r in getattr(aligner, "records", [])}
    filled = {at for at, *_ in the_map["strings"]}
    runs: list[list[int]] = []
    for s in aligner.data:
        if s.section not in INITIALIZED or s.address in records:
            continue
        i = bisect.bisect_right(starts, s.address) - 1
        if i < 0:
            continue
        base = starts[i]
        want = us.bytes_at(s.address, s.size)
        have = bytes(out[base][s.address - base:s.address - base + s.size])
        if want is None or have == want:
            continue
        if s.section == ".sdata2" and s.size in (4, 8) and not any(have):
            for at, blob in sdata2:
                k = blob.find(want[:4])
                while k >= 0 and (at + k) & 3:
                    k = blob.find(want[:4], k + 1)
                if k >= 0 and not any(want[4:]):
                    runs.append([s.address, at + k, 4])
            continue
        reworded = REWORDED.get(region, {}).get(s.name, getattr(aligner, "weak", {}).get(s.address))
        strings = object_strings(without_pointers(want, s.address, aligner.is_us_pointer))
        if reworded is not None and not any(have) and len(strings) == 1 and plain_text(strings[0][1]):
            text = (other.bytes_at(reworded, s.size) or b"").split(b"\0", 1)[0]
            if plain_text(text) and len(text) < s.size:
                runs.append([s.address, reworded, len(text) + 1])
                continue
        for pos, piece in strings:
            if not plain_text(piece) or not piece.isascii() or have[pos:pos + len(piece) + 1].rstrip(b"\0") == piece or \
                    s.address + pos in filled:
                continue
            got = have[pos:].split(b"\0", 1)[0]
            whole = next((a + k for a, k in ((a, b.find(piece + b"\0")) for a, b in blobs) if k >= 0), None)
            lost = CONVERSION.findall(piece) != CONVERSION.findall(got)
            if whole is not None and (not got or lost):
                runs.append([s.address + pos, whole, len(piece)])
            elif s.other is None and not got or s.other is not None and lost and len(piece) >= 12:
                for k, at, n in spell(piece, blobs, 3) or []:
                    runs.append([s.address + pos + k, at, n])
            else:
                continue
            # The NUL, where a placed neighbour's bytes are in its place.
            end = pos + len(piece)
            if end < s.size and have[end] and [r for r in runs if r[0] == s.address + pos]:
                nul = next(a + b.find(b"\0") for a, b in blobs if b.find(b"\0") >= 0)
                runs.append([s.address + end, nul, 1])
    return runs


def disc_error_runs(aligner: Aligner, us: Dol, other: Dol) -> list[list[int]]:
    """The disc-error screen's text. The US table holds three lines a message, each with its
    place; the European executable holds one string a message with newlines (0x801D2B8C, its
    table at 0x802F4E20 has the five messages of each language) and draws it at (0x44, 0xCC).
    The English ones follow each other in the US table's order, from the one that starts as
    the US one does. Each line goes to the US line's text; the places, which no European data
    holds, are disc_error.c's to give."""
    s = next((s for s in aligner.data if s.name == DISC_ERROR_MESSAGES), None)
    if s is None or s.other is not None:
        return []
    first = us.bytes_at(s.address + 4, DISC_ERROR_LINE - 4).split(b"\0", 1)[0].rstrip()
    for section in other.initialized():
        blob = other.bytes_at(section.address, section.size) or b""
        at = blob.find(first + b"\n")
        if at < 0:
            continue
        runs = []
        for message in range(s.size // (3 * DISC_ERROR_LINE)):
            while blob[at] == 0:
                at += 1
            text = blob[at:blob.index(b"\0", at)]
            lines = text.split(b"\n")
            if len(lines) != 3 or max(map(len, lines)) >= DISC_ERROR_LINE - 4:
                return []
            place = at
            for n, line in enumerate(lines):
                runs.append([s.address + (3 * message + n) * DISC_ERROR_LINE + 4, section.address + place, len(line)])
                place += len(line) + 1
            at += len(text) + 1
        return runs
    return []


def refine(the_map: dict, aligner: Aligner, us: Dol, other: Dol, sot) -> None:
    """Work out `keep`, `pointers` and `strings` against the US bytes."""
    translate = Translator([(o, u, n) for u, o, n in the_map["segments"]])
    keep, pointers = [], []
    for us_start, o, n in the_map["runs"]:
        a = us.bytes_at(us_start, n)
        b = other.bytes_at(o, n)
        for k in range((-us_start) & 3, n - 3, 4):
            w_us = struct.unpack_from(">I", a, k)[0]
            w_o = struct.unpack_from(">I", b, k)[0]
            if not (PROGRAM_LOW <= w_o < PROGRAM_HIGH):
                if w_us != w_o and aligner.is_us_pointer(w_us):
                    pointers.append([us_start + k, w_us])
                continue
            t = translate(w_o)
            if t is None or t == w_us:
                if t is None and w_us != w_o and aligner.is_us_pointer(w_us):
                    pointers.append([us_start + k, w_us])
                continue
            if w_us == w_o:
                keep.append(us_start + k)  # a number that looks like an address
            elif aligner.is_us_pointer(w_us):
                pointers.append([us_start + k, w_us])
    pointers += unfilled_pointers(the_map, aligner, us, other, translate)
    the_map["keep"] = keep
    the_map["pointers"] = sorted(pointers)
    the_map["runs"] = sorted(the_map["runs"] + string_pieces(the_map, aligner, us, other))
    the_map["runs"] = sorted(the_map["runs"] + object_pieces(the_map, aligner, us, other))

    # Strings: US bytes the runs leave unfilled or wrong, found whole in the string table.
    if sot is None:
        return
    lookup: dict[bytes, tuple[str, int]] = {}
    for name, strings in sot:
        for i, s in enumerate(strings):
            if s and s not in lookup:
                lookup[s] = (name, i)
    out = synthesize(the_map, other, None)
    strings, wording = [], []
    tables = dict(sot)
    for r in getattr(aligner, "records", []):
        s, stride, offset = r["symbol"], r["stride"], r["offset"]
        for i in range(r["count"]):
            at = s.address + i * stride + offset
            index = i + r["delta"]
            if at >= s.address + s.size or not (0 <= index < len(tables[r["table"]])):
                continue
            us_name = us.bytes_at(at, min(r["name_length"], s.address + s.size - at)).split(b"\0", 1)[0]
            text = tables[r["table"]][index]
            if us_name and text != us_name and us_name in tables[r["table"]]:
                index = tables[r["table"]].index(us_name)   # the same name at another index
                text = us_name
            if not us_name or not text:
                continue
            if text != us_name:
                # The same name spelt another way ("EU wording"), if it fits the field.
                if len(text) + 1 > r["name_length"] or \
                        difflib.SequenceMatcher(None, text.lower(), us_name.lower()).ratio() < 0.6:
                    continue
                wording.append(at)
            strings.append([at, r["table"], index])
    covered = {at for at, _, _ in strings}
    for address, size in the_map["us_sections"]:
        want = us.bytes_at(address, size)
        have = out[address]
        for s in aligner.data:
            if not (address <= s.address < address + size) or s.section not in INITIALIZED:
                continue
            k0 = s.address - address
            if have[k0:k0 + s.size] == want[k0:k0 + s.size]:
                continue
            # Split the US object into NUL-terminated strings.
            blob = want[k0:k0 + s.size]
            pos = 0
            while pos < len(blob):
                end = blob.find(b"\0", pos)
                if end < 0:
                    end = len(blob)
                piece = blob[pos:end]
                if piece and have[k0 + pos:k0 + end] != piece and piece in lookup and s.address + pos not in covered:
                    name, index = lookup[piece]
                    strings.append([s.address + pos, name, index])
                elif piece and have[k0 + pos:k0 + end] != piece and escaped(piece) in lookup and \
                        s.address + pos not in covered:
                    # The table writes a newline as a backslash and an n, as scripts do; the
                    # US code reads this string itself, so it gets the newline (1 at the end).
                    name, index = lookup[escaped(piece)]
                    strings.append([s.address + pos, name, index, 1])
                elif piece and have[k0 + pos:k0 + end] != piece and s.address + pos not in covered:
                    # The other DOL's wording of a format the US keeps whole: the closest
                    # string-table string with the same conversions that fits before the
                    # next string (the treasure messages, lbl_802D5648+0xD40.., which the
                    # EU fills from sotScptMessage at run time).
                    room = end
                    while room < len(blob) and blob[room] == 0:
                        room += 1
                    found = similar_string(piece, sot, room - pos)
                    if found is not None:
                        strings.append([s.address + pos, found[0], found[1]])
                        wording.append(s.address + pos)
                pos = end + 1
    the_map["strings"] = sorted(strings)
    the_map["eu_wording"] = sorted(wording)
    the_map["runs"] = sorted(the_map["runs"] + disc_error_runs(aligner, us, other))
    the_map["runs"] = sorted(the_map["runs"] + leftover_runs(the_map, aligner, us, other, sot, the_map["id"]))


def audit(the_map: dict, aligner: Aligner, us: Dol, other: Dol) -> dict:
    """What the report lists besides the differing objects: words in the runs that stay
    addresses in the other DOL (nothing in the US one corresponds to what they point
    at), and translated words for which two segments disagree."""
    segments = sorted((o, u, n) for u, o, n in the_map["segments"])
    translate = Translator(segments)
    fixed = {at for at, _ in the_map["pointers"]}
    keep = set(the_map["keep"])
    stays, conflicts = [], []
    for us_start, o, n in the_map["runs"]:
        b = other.bytes_at(o, n)
        for k in range((-us_start) & 3, n - 3, 4):
            w = struct.unpack_from(">I", b, k)[0]
            at = us_start + k
            if not aligner.is_other_pointer(w) or at in keep:
                continue
            t = translate(w)
            if t is None:
                if at not in fixed and us.word(at) != w:   # the same number in both is no address
                    stays.append((at, w))
                continue
            # Every segment that holds w, not just the one the loader picks.
            i = bisect.bisect_right(translate.starts, w) - 1
            places = set()
            while i >= 0 and translate.reach[i] > w:
                start, u, length = segments[i]
                if w < start + length:
                    places.add(u + (w - start))
                i -= 1
            if len(places) > 1:
                want = us.word(at)
                conflicts.append((at, w, t, want, want in places and want != t))
    return {"stays": stays, "conflicts": conflicts}


def classify(row: dict, aligner: Aligner, us: Dol, the_map: dict) -> str:
    s = aligner.by_address[row["address"]]
    b = us.bytes_at(s.address, s.size) or b""
    wording = [a for a in the_map.get("eu_wording", []) if s.address <= a < s.address + s.size]
    pointers = sum(1 for k in range((-s.address) & 3, s.size - 3, 4)
                   if aligner.is_us_pointer(struct.unpack_from(">I", b, k)[0]))
    printable = sum(1 for x in b if 32 <= x < 127 or x in (0, 10)) / max(1, len(b))
    if s.how.startswith("record table"):
        return "record table: names the other DOL changed" + (" (incl. EU wording)" if wording else "")
    if s.name.startswith("jumptable_"):
        return "jump table"
    if pointers * 8 >= s.size:
        return "pointer table"
    if printable >= 0.9 and s.size >= 8:
        return "strings not in the string table, or changed"
    if s.section in (".sdata", ".sdata2") and s.size <= 8:
        return "small constant"
    return "table the other DOL changed" if row["placed"] else "table not found"


def differences(the_map: dict, aligner: Aligner, us: Dol, out: dict[int, bytearray]) -> list[dict]:
    rows = []
    for address, size in the_map["us_sections"]:
        want = us.bytes_at(address, size)
        have = out[address]
        if want == bytes(have):
            continue
        for s in aligner.data:
            if not (address <= s.address < address + size) or s.section not in INITIALIZED:
                continue
            k0 = s.address - address
            a, b = want[k0:k0 + s.size], have[k0:k0 + s.size]
            if a != b:
                n = sum(1 for x, y in zip(a, b) if x != y)
                rows.append({"symbol": s.name, "section": s.section, "address": s.address, "size": s.size,
                             "differing": n, "placed": s.other is not None, "how": s.how,
                             "other": s.other})
    return rows


# ---------------------------------------------------------------------------
# Commands


def load_inputs(args):
    us = Dol(Path(args.us).read_bytes())
    other = Dol(Path(args.other).read_bytes())
    sot = read_sot(Path(args.sot).read_bytes()) if args.sot else None
    symbols = load_symbols(Path(args.decomp))
    return us, other, sot, symbols


def other_section(other: Dol, address: int) -> str:
    for sec in other.sections:
        if sec.size and sec.address <= address < sec.address + sec.size:
            return ('text' if sec.index < 7 else 'data') + f' section {sec.index}'
    return 'zeroed data' if other.bss_address <= address < other.bss_address + other.bss_size else '?'


def write_report(path: Path, the_map: dict, aligner: Aligner, rows: list[dict], us: Dol, other: Dol) -> None:
    found = audit(the_map, aligner, us, other)
    lines = [f"# {the_map['id']} onto GEAE8P", ""]
    functions = aligner.functions
    data = aligner.data
    lines.append(f"- functions placed: {sum(1 for f in functions if f.other is not None)} of {len(functions)} "
                 f"({sum(1 for f in functions if f.same_body)} with the same body)")
    init = [s for s in data if s.section in INITIALIZED]
    lines.append(f"- initialized data placed: {sum(1 for s in init if s.other is not None)} of {len(init)}")
    zero = [s for s in data if s.section in ZEROED]
    lines.append(f"- zeroed data placed: {sum(1 for s in zero if s.other is not None)} of {len(zero)}")
    lines.append(f"- runs {len(the_map['runs'])}, strings {len(the_map['strings'])}, keep {len(the_map['keep'])}, "
                 f"pointer fixups {len(the_map['pointers'])}")
    lines.append(f"- US objects that still differ: {len(rows)}, {sum(r['differing'] for r in rows)} bytes")
    lines.append(f"- record tables: {len(getattr(aligner, 'records', []))}; names in EU wording: "
                 f"{len(the_map.get('eu_wording', []))}")
    lines.append(f"- words left as other-DOL addresses: {len(found['stays'])}; translated words two segments "
                 f"disagree on: {len(found['conflicts'])} "
                 f"({sum(1 for c in found['conflicts'] if c[4])} where another segment gives the US word)")
    groups: dict[str, list[dict]] = collections.defaultdict(list)
    for r in rows:
        groups[classify(r, aligner, us, the_map)].append(r)
    for name, items in sorted(groups.items(), key=lambda g: -sum(r["differing"] for r in g[1])):
        lines += ["", f"## {name}: {len(items)} objects, {sum(r['differing'] for r in items)} bytes", "",
                  "| symbol | section | size | bytes differing | placed | how |", "| --- | --- | --- | --- | --- | --- |"]
        for r in sorted(items, key=lambda r: -r["differing"]):
            lines.append(f"| {r['symbol']} | {r['section']} | 0x{r['size']:X} | {r['differing']} | "
                         f"{'0x%08X' % r['other'] if r['other'] is not None else 'no'} | {r['how']} |")
    wording = the_map.get("eu_wording", [])
    if wording:
        lines += ["", f"## EU wording ({len(wording)} names)", ""]
        for at in wording:
            s = aligner.data_symbol(at)
            lines.append(f"- 0x{at:08X} in {s.name if s else '?'}")
    lines += ["", f"## Words left as other-DOL addresses ({len(found['stays'])})", "",
              "| US address | in | other-DOL value | what is there |", "| --- | --- | --- | --- |"]
    for at, w in found["stays"]:
        s = aligner.data_symbol(at)
        lines.append(f"| 0x{at:08X} | {s.name if s else '?'} | 0x{w:08X} | {other_section(other, w)} |")
    if found["conflicts"]:
        lines += ["", f"## Translated words two segments disagree on ({len(found['conflicts'])})", "",
                  "| US address | other-DOL value | loader gives | US word | another segment gives the US word |",
                  "| --- | --- | --- | --- | --- |"]
        for at, w, t, want, better in found["conflicts"]:
            lines.append(f"| 0x{at:08X} | 0x{w:08X} | 0x{t:08X} | 0x{want:08X} | {'yes' if better else 'no'} |")
    unplaced = [f for f in functions if f.other is None]
    lines += ["", f"## Functions not placed ({len(unplaced)})", ""]
    lines += [f"- {f.name} (0x{f.size:X})" for f in unplaced]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def dump_map(the_map: dict) -> str:
    """One entry per line, addresses in hex, so a change reads as a diff."""
    def h(v):
        return f'"0x{v:08X}"' if isinstance(v, int) and v >= 0x80000000 else json.dumps(v)

    out = ["{"]
    keys = list(the_map)
    for n, key in enumerate(keys):
        value = the_map[key]
        comma = "," if n + 1 < len(keys) else ""
        if isinstance(value, list):
            out.append(f'  "{key}": [')
            for i, row in enumerate(value):
                c = "," if i + 1 < len(value) else ""
                if isinstance(row, list):
                    out.append("    [" + ", ".join(h(v) for v in row) + "]" + c)
                else:
                    out.append("    " + h(row) + c)
            out.append("  ]" + comma)
        else:
            out.append(f'  "{key}": {json.dumps(value)}{comma}')
    out.append("}")
    return "\n".join(out) + "\n"


def parse_map(text: str) -> dict:
    def unhex(v):
        if isinstance(v, str) and v.startswith("0x"):
            return int(v, 16)
        if isinstance(v, list):
            return [unhex(x) for x in v]
        return v
    raw = json.loads(text)
    return {k: (unhex(v) if k not in ("id", "dol_sha1", "header_sha1", "us_dol_sha1", "english_sha1", "result_sha1", "sot", "kind", "_comment", "results") else v)
            for k, v in raw.items()}


def cmd_generate(args) -> int:
    us, other, sot, symbols = load_inputs(args)
    log = (lambda m: print(m, file=sys.stderr))
    aligner = Aligner(us, other, symbols, log)
    aligner.run()
    aligner.find_record_tables(sot)
    the_map = build_map(aligner, us, other, sot, args.id)
    refine(the_map, aligner, us, other, sot)
    out = synthesize(the_map, other, sot)
    rows = differences(the_map, aligner, us, out)
    the_map["sot"] = "english.sot"
    the_map["result_sha1"] = result_sha1(out)
    the_map = {"_comment": f"Generated by tools/region/dolmap.py from the {args.id} and GEAE8P DOLs: addresses only. "
                           "Decision 0047.", **the_map}
    Path(args.out).parent.mkdir(parents=True, exist_ok=True)
    Path(args.out).write_text(dump_map(the_map), encoding="utf-8")
    write_report(Path(args.report), the_map, aligner, rows, us, other)
    log(f"wrote {args.out}; {len(rows)} US objects still differ ({sum(r['differing'] for r in rows)} bytes); "
        f"report {args.report}")
    return 0


def cmd_check(args) -> int:
    us, other, sot, symbols = load_inputs(args)
    the_map = parse_map(Path(args.out).read_text(encoding="utf-8"))
    if other.sha1 != the_map["dol_sha1"]:
        print(f"the other DOL has SHA-1 {other.sha1}; the map is for {the_map['dol_sha1']}", file=sys.stderr)
        return 1
    out = synthesize(the_map, other, sot)
    got = result_sha1(out)
    want = us_sections(us, the_map)
    same = sum(1 for a in want if bytes(out[a]) == want[a])
    print(f"result SHA-1 {got} (map says {the_map['result_sha1']}); "
          f"{same} of {len(want)} US sections identical")
    return 0 if got == the_map["result_sha1"] else 1


def c_string(value: str) -> str:
    return json.dumps(value)


def emit_c(maps: list[dict]) -> str:
    """The maps as C tables for src/formats/region_dol.c (region_dol.h)."""
    out = ["/* Generated by tools/region/dolmap.py emit-c from the maps in config/regions; do not edit. */",
           '#include "region_dol.h"', ""]
    entries = []
    for n, m in enumerate(maps):
        p = f"map{n}"
        tables = sorted({row[1] for row in m["strings"]})
        table_index = {t: i for i, t in enumerate(tables)}
        segments = sorted((o, u, length) for u, o, length in m["segments"])
        out.append(f"static const uint32_t {p}_sections[][2] = {{")
        out += [f"    {{0x{a:08X}u, 0x{b:X}u}}," for a, b in m["us_sections"]] or ["    {0, 0},"]
        out.append("};")
        out.append(f"static const uint32_t {p}_runs[][3] = {{")
        out += [f"    {{0x{a:08X}u, 0x{b:08X}u, 0x{c:X}u}}," for a, b, c in m["runs"]] or ["    {0, 0, 0},"]
        out.append("};")
        out.append(f"/* (other, US, length), sorted. */")
        out.append(f"static const uint32_t {p}_segments[][3] = {{")
        out += [f"    {{0x{a:08X}u, 0x{b:08X}u, 0x{c:X}u}}," for a, b, c in segments] or ["    {0, 0, 0},"]
        out.append("};")
        out.append(f"static const uint32_t {p}_keep[] = {{")
        out += [f"    0x{a:08X}u," for a in sorted(m["keep"])] or ["    0,"]
        out.append("};")
        out.append(f"static const char *const {p}_tables[] = {{")
        out += [f"    {c_string(t)}," for t in tables] or ["    0,"]
        out.append("};")
        out.append(f"static const SkiesRegionString {p}_strings[] = {{")
        out += [f"    {{0x{a:08X}u, {table_index[t]}, {i}, {newlines[0] if newlines else 0}}},"
                for a, t, i, *newlines in m["strings"]] or ["    {0, 0, 0, 0},"]
        out.append("};")
        out.append(f"static const uint32_t {p}_pointers[][2] = {{")
        out += [f"    {{0x{a:08X}u, 0x{b:08X}u}}," for a, b in m["pointers"]] or ["    {0, 0},"]
        out.append("};")
        out.append("")
        entries.append(
            f"    {{{c_string(m['id'])}, {c_string(m['dol_sha1'])}, {c_string(m['header_sha1'])}, "
            f"{c_string(m['result_sha1'])}, "
            f"{c_string('/' + m.get('sot', 'english.sot'))},\n"
            f"     {p}_sections, {len(m['us_sections'])}u, {p}_runs, {len(m['runs'])}u, "
            f"{p}_segments, {len(segments)}u, {p}_keep, {len(m['keep'])}u,\n"
            f"     {p}_tables, {len(tables)}u, {p}_strings, {len(m['strings'])}u, "
            f"{p}_pointers, {len(m['pointers'])}u}},")
    out.append("const SkiesRegionMap skies_region_maps[] = {")
    out += entries or ["    {0},"]
    out.append("};")
    out.append(f"const uint32_t skies_region_map_count = {len(maps)}u;")
    return "\n".join(out) + "\n"


def cmd_emit_c(args) -> int:
    import langmap  # the European languages' strings (*-strings.json, decision 0049)
    import textmap  # the text maps (config/regions/*-text.json, decision 0048)
    maps = [parse_map(Path(p).read_text(encoding="utf-8")) for p in sorted(args.maps)]
    text = "\n".join([emit_c([m for m in maps if "kind" not in m]),
                      textmap.emit_c([m for m in maps if m.get("kind") == "text"]),
                      langmap.emit_c([m for m in maps if m.get("kind") == "strings"])])
    out = Path(args.output)
    if not out.exists() or out.read_text(encoding="utf-8") != text:
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(text, encoding="utf-8")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("generate", "check"):
        p = sub.add_parser(name)
        p.add_argument("--us", required=True, help="the US disc's main.dol (GEAE8P)")
        p.add_argument("--other", required=True, help="the other disc's main.dol")
        p.add_argument("--sot", help="the other disc's english.sot")
        p.add_argument("--id", required=True, help="the other disc's game id, e.g. GEAP8P")
        p.add_argument("--decomp", default=str(DEFAULT_DECOMP))
        p.add_argument("--out", help="the map (default config/regions/<id>.json)")
        p.add_argument("--report", help="the report (default build/regions/<id>.md)")
    p = sub.add_parser("emit-c", help="the maps as C tables for the loader (the build runs this)")
    p.add_argument("output")
    p.add_argument("maps", nargs="*")
    args = parser.parse_args()
    if args.command == "emit-c":
        return cmd_emit_c(args)
    args.out = args.out or str(REPO_ROOT / f"config/regions/{args.id}.json")
    args.report = args.report or str(REPO_ROOT / f"build/regions/{args.id}.md")
    return cmd_generate(args) if args.command == "generate" else cmd_check(args)


if __name__ == "__main__":
    sys.exit(main())
