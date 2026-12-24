#!/usr/bin/env python3
"""Text that the retail data loader swaps as words or halfwords (local only: it needs the DOL).

    tools/port/textscan.py <main.dol>

A string swapped as words comes out scrambled ("/SOUND/F3" as "UOS/F/DN"), and nothing without the
disc's bytes can tell: the units that copied the two known ones did so through an int struct, which
is what the layout follows (the development notes, "A path swapped as words"). This lists each
stretch config/retail_data.json swaps whose bytes, as they are on the disc, read as text: its
address, the label it starts in, and how many characters. It prints no text: the disc's own data
stays out of logs and git. A hit that is a string belongs in config/data_layouts.json as bytes.
"""

from __future__ import annotations

import bisect
import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
WIDTH = {"h": 2, "w": 4, "d": 8}
TEXT = re.compile(rb"[A-Za-z0-9 _/.%:!?,'\-\n]{8,}")


def dol_reader(data: bytes):
    """A function (address, size) -> bytes over the DOL's 18 sections, None outside them."""
    words = [int.from_bytes(data[i:i + 4], "big") for i in range(0, 0xD8, 4)]
    sections = [(words[18 + i], words[i], words[36 + i]) for i in range(18) if words[36 + i]]

    def read(address: int, size: int) -> bytes | None:
        for start, offset, length in sections:
            if start <= address and address + size <= start + length:
                return data[offset + address - start:offset + address - start + size]
        return None
    return read


def main() -> int:
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    read = dol_reader(Path(sys.argv[1]).read_bytes())
    layout = json.loads((REPO / "config/retail_data.json").read_text())
    symbols = {}
    for line in (REPO / "extern/skiesrebuilt-direct/config/GEAE8P/symbols.txt").read_text().splitlines():
        m = re.match(r"(\w+) = \.\w+:0x([0-9A-Fa-f]{8});", line)
        if m:
            symbols[int(m[2], 16)] = m[1]
    addresses = sorted(symbols)
    base = int(layout["image"]["start"], 16)
    runs = [(base + at, count, stride, WIDTH[kind]) for at, kind, count, stride in layout["image"]["swaps"] if kind in WIDTH]
    for label in layout["symbols"].values():
        runs += [(int(label["address"], 16) + op[0], op[3], op[4], WIDTH[op[2]]) for op in label["ops"] if op[2] in WIDTH]
    hits = 0
    for address, count, stride, width in sorted(runs):
        if stride != width:
            continue
        data = read(address, count * width)
        for m in TEXT.finditer(data or b""):
            if len(re.findall(rb"[A-Za-z]", m[0])) * 2 < len(m[0]):
                continue
            at = address + m.start()
            label = symbols[addresses[bisect.bisect_right(addresses, at) - 1]]
            hits += 1
            print(f"0x{at:08X} {label}: {len(m[0])} characters swapped {width} bytes at a time")
    print(f"textscan: {hits} stretch(es) that read as text")
    return 1 if hits else 0


if __name__ == "__main__":
    sys.exit(main())
