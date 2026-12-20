#!/usr/bin/env python3
"""Patches for copies of disc files (docs/modding/files.md, "A copy with a patch").

A mod that copies a disc file (`<path>.from`) can change the copy with `<path>.patch`: steps
that build the new file from the disc file's bytes, copying stretches of them or adding
bytes the patch carries. So a mod ships only what it made (a room's new geometry and
textures, the offsets that point at them), never the disc's bytes; the port applies the
patch at start-up (src/features/modfiles/mod_patch.c, which has the format).

    python3 tools/models/patch.py make <disc file> <edited file> -o <file>.patch
    python3 tools/models/patch.py apply <disc file> <file>.patch -o <edited file>
    python3 tools/models/patch.py show <file>.patch

The disc file may be AKLZ-packed (as the disc holds it): the patch is made on its unpacked
bytes, as the game reads them. `make` checks its own patch by applying it, and says how
many of the result's bytes the patch adds; `show` lists the steps.
"""

from __future__ import annotations

import argparse
import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

MAGIC = b"SKPT"
VERSION = 1
END, COPY, ADD = 0, 1, 2
BLOCK = 16      # the shortest stretch worth a copy step (a step is 9 bytes)


def unpacked(data: bytes) -> bytes:
    if data[:4] == b"AKLZ":
        import ninja
        return ninja.aklz(data)
    return data


def make(source: bytes, result: bytes) -> bytes:
    """Steps that build `result` from `source`: the longest copies first found greedily."""
    index: dict[bytes, list[int]] = {}
    for i in range(0, len(source) - BLOCK + 1):
        index.setdefault(source[i:i + BLOCK], []).append(i)
    steps: list[tuple] = []
    pending = bytearray()
    p = 0
    n = len(result)
    hint = None  # where the last copy ended in the source: edits keep most bytes in order
    while p < n:
        best_at, best_len = -1, 0
        key = result[p:p + BLOCK]
        if len(key) == BLOCK:
            candidates = index.get(key, ())
            if hint is not None and hint in candidates:
                candidates = [hint] + [c for c in candidates if c != hint][:15]
            else:
                candidates = list(candidates)[:16]
            for s in candidates:
                length = BLOCK
                while p + length < n and s + length < len(source) and result[p + length] == source[s + length]:
                    length += 1
                if length > best_len:
                    best_at, best_len = s, length
        if best_len >= BLOCK:
            if pending:
                steps.append((ADD, bytes(pending)))
                pending = bytearray()
            steps.append((COPY, best_at, best_len))
            p += best_len
            hint = best_at + best_len
        else:
            pending.append(result[p])
            p += 1
    if pending:
        steps.append((ADD, bytes(pending)))
    out = bytearray(MAGIC)
    out += struct.pack("<IIIII", VERSION, len(source), zlib.crc32(source), len(result), zlib.crc32(result))
    for step in steps:
        if step[0] == COPY:
            out += struct.pack("<BII", COPY, step[1], step[2])
        else:
            out += struct.pack("<BI", ADD, len(step[1])) + step[1]
    out += bytes([END])
    return bytes(out)


def steps(patch: bytes):
    if patch[:4] != MAGIC:
        raise ValueError("not a patch")
    version, slen, scrc, rlen, rcrc = struct.unpack_from("<IIIII", patch, 4)
    if version != VERSION:
        raise ValueError(f"a patch of version {version}")
    at = 24
    out = []
    while True:
        kind = patch[at]
        at += 1
        if kind == END:
            return (slen, scrc, rlen, rcrc), out
        if kind == COPY:
            out.append((COPY,) + struct.unpack_from("<II", patch, at))
            at += 8
        elif kind == ADD:
            (length,) = struct.unpack_from("<I", patch, at)
            out.append((ADD, patch[at + 4:at + 4 + length]))
            at += 4 + length
        else:
            raise ValueError(f"a step of kind {kind}")


def apply(source: bytes, patch: bytes) -> bytes:
    (slen, scrc, rlen, rcrc), todo = steps(patch)
    if len(source) != slen or zlib.crc32(source) != scrc:
        raise ValueError("made for other bytes than these (another region's disc or another file)")
    out = bytearray()
    for step in todo:
        if step[0] == COPY:
            _, at, length = step
            if at + length > len(source):
                raise ValueError("a step copies past the end of the disc file")
            out += source[at:at + length]
        else:
            out += step[1]
    if len(out) != rlen or zlib.crc32(out) != rcrc:
        raise ValueError("the patch builds other bytes than it names")
    return bytes(out)


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="command", required=True)
    m = sub.add_parser("make", help="a patch from the disc file to the edited file")
    m.add_argument("disc_file"); m.add_argument("edited"); m.add_argument("-o", "--output", required=True)
    a = sub.add_parser("apply", help="the edited file from the disc file and a patch")
    a.add_argument("disc_file"); a.add_argument("patch"); a.add_argument("-o", "--output", required=True)
    s = sub.add_parser("show", help="a patch's steps")
    s.add_argument("patch")
    args = p.parse_args(argv)
    if args.command == "make":
        source = unpacked(Path(args.disc_file).read_bytes())
        result = Path(args.edited).read_bytes()
        patch = make(source, result)
        if apply(source, patch) != result:
            raise SystemExit("the patch does not rebuild the edited file")
        Path(args.output).write_bytes(patch)
        _, todo = steps(patch)
        added = sum(len(s[1]) for s in todo if s[0] == ADD)
        copied = sum(s[2] for s in todo if s[0] == COPY)
        print(f"{args.output}: {len(patch)} bytes, {len(todo)} steps; of the file's {len(result)} bytes "
              f"{copied} come from the disc's and {added} from the patch")
    elif args.command == "apply":
        source = unpacked(Path(args.disc_file).read_bytes())
        Path(args.output).write_bytes(apply(source, Path(args.patch).read_bytes()))
    else:
        (slen, scrc, rlen, rcrc), todo = steps(Path(args.patch).read_bytes())
        print(f"from {slen} bytes (CRC {scrc:08x}) to {rlen} bytes (CRC {rcrc:08x}), {len(todo)} steps")
        for st in todo:
            print(f"  copy {st[2]} bytes from {st[1]:#x}" if st[0] == COPY else f"  add {len(st[1])} bytes")


if __name__ == "__main__":
    main()
