#!/usr/bin/env python3
"""Compare two lists of a frame's draws, draw by draw.

The --trace-gx draws hash says that a frame drew something else, not what. Aurora's draw
trace also writes every GX draw of the frames asked for, with its uniform bytes:

    AURORA_TRACE_DRAW_LIST=build/draws/main.bin AURORA_TRACE_DRAW_PARTS=build/draws/main.txt \\
        AURORA_TRACE_DRAW_FRAMES=898-902 <the run, with --trace-gx>
    tools/scene/draw_list_diff.py build/draws/main.txt build/draws/task.txt --frame 900

Frames count from 0 at the trace's first. (The list of hashes itself is for
tools/regress/draw_list.py.) This pairs the draws by what
they draw (vertices, indices, texture, pipeline) in order, then says which draws are missing,
extra or moved, and for each pair which parts of the uniform differ: the projection, the
matrix the draw uses, and what follows the matrices (colour registers, lights, channel
colours, constants, fog, texture scales: which of them are there depends on the pipeline, so
those are given as words after the matrices). Matrices a draw does not use and texture scales
its shader does not read are left out: they are leftovers, and change no pixel.

The lists hold matrices and colours of a run, so keep them under build/.
"""

from __future__ import annotations

import argparse
import collections
import difflib
import struct
import sys
from dataclasses import dataclass

VIEWPORT, PROJECTION, MATRIX, MATRICES = 4, 16, 12, 10
LINES = 4  # words before the projection in a line or point draw
SCALES = 8 * 16  # bytes of texture coordinate scales


@dataclass
class Draw:
    at: int
    pipeline: str
    texture: str
    vertices: int
    vertex_hash: str
    indices: int
    index_hash: str
    matrix: int
    alpha: int
    words: tuple[int, ...]

    @property
    def geometry(self) -> tuple:
        return (self.vertices, self.vertex_hash, self.indices, self.index_hash)

    @property
    def key(self) -> tuple:
        return (*self.geometry, self.texture, self.pipeline)


def load(path: str, frame: int) -> list[Draw]:
    draws = []
    with open(path) as f:
        for line in f:
            p = line.split()
            if len(p) < 13 or int(p[0]) != frame:
                continue
            # Aurora's trace_draw: frame, hash, pipeline, texture, vertices' and indices' hashes,
            # matrix, vertex and index counts, instances, alpha, unread scales' offset, uniform.
            raw = bytearray.fromhex(p[12])
            if (unread := int(p[11])) >= 0:
                raw[unread:unread + SCALES] = bytes(SCALES)
            words = struct.unpack(f"<{len(raw) // 4}I", raw)
            draws.append(Draw(len(draws), p[2], p[3], int(p[7]), p[4], int(p[8]), p[5], int(p[6]), int(p[10]),
                              words))
    return draws


def as_float(word: int) -> float:
    return struct.unpack("<f", struct.pack("<I", word))[0]


def parts(draw: Draw) -> dict[str, tuple[int, ...]]:
    """The uniform by part. A perspective or orthographic matrix has 0 in its second word;
    a line draw has four words before it, which only moves everything by four alike."""
    at = VIEWPORT
    out = {"viewport": draw.words[:at], "projection": draw.words[at:at + PROJECTION]}
    at += PROJECTION
    for name in ("position matrix", "texture matrices", "normal matrix"):
        block = draw.words[at:at + MATRIX * MATRICES]
        out[name] = block if name.startswith("texture") else block[draw.matrix * MATRIX:(draw.matrix + 1) * MATRIX]
        at += MATRIX * MATRICES
    out["after the matrices"] = draw.words[at:]
    return out


def describe(name: str, a: tuple[int, ...], b: tuple[int, ...], limit: int) -> str:
    if len(a) != len(b):
        return f"{name}: {len(a)} words against {len(b)}"
    where = [i for i in range(len(a)) if a[i] != b[i]]
    shown = ", ".join(f"[{i}] {as_float(a[i]):.7g} -> {as_float(b[i]):.7g}" for i in where[:limit])
    return f"{name}: {len(where)} words: {shown}{' ...' if len(where) > limit else ''}"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("a")
    parser.add_argument("b")
    parser.add_argument("--frame", type=int, required=True)
    parser.add_argument("--draws", type=int, default=40, help="the most differing draws to print")
    parser.add_argument("--words", type=int, default=8, help="the most words to print of a part")
    args = parser.parse_args()
    a, b = load(args.a, args.frame), load(args.b, args.frame)
    print(f"frame {args.frame}: {len(a)} draws against {len(b)}")
    if not a or not b:
        return 1

    by_key: dict[tuple, collections.deque[Draw]] = collections.defaultdict(collections.deque)
    for draw in b:
        by_key[draw.key].append(draw)
    pairs, lost = [], []
    for draw in a:
        if by_key[draw.key]:
            pairs.append((draw, by_key[draw.key].popleft()))
        else:
            lost.append(draw)
    extra = sorted((d for q in by_key.values() for d in q), key=lambda d: d.at)

    # What is left shares its geometry with something on the other side, or is new there.
    by_geometry: dict[tuple, collections.deque[Draw]] = collections.defaultdict(collections.deque)
    for draw in extra:
        by_geometry[draw.geometry].append(draw)
    unmatched = []
    for draw in lost:
        if by_geometry[draw.geometry]:
            other = by_geometry[draw.geometry].popleft()
            extra.remove(other)
            what = [n for n, x, y in (("pipeline", draw.pipeline, other.pipeline),
                                      ("texture", draw.texture, other.texture)) if x != y]
            print(f"  {draw.at} -> {other.at}: same geometry ({draw.vertices} vertices), other {' and '.join(what)}")
            pairs.append((draw, other))
        else:
            unmatched.append(draw)
    for name, draws in (("only in the first", unmatched), ("only in the second", extra)):
        print(f"{name}: {len(draws)}")
        for d in draws[:args.draws]:
            print(f"  {d.at}: pipeline {d.pipeline} texture {d.texture} vertices {d.vertices} {d.vertex_hash}")

    pairs.sort(key=lambda p: p[0].at)
    order = [y.at for _, y in pairs]
    kept = sum(m.size for m in difflib.SequenceMatcher(None, sorted(order), order, autojunk=False).get_matching_blocks())
    print(f"paired: {len(pairs)}, of which {len(pairs) - kept} moved in the order")

    counts: collections.Counter[str] = collections.Counter()
    printed = 0
    for x, y in pairs:
        px, py = parts(x), parts(y)
        differing = [n for n in px if px[n] != py[n]]
        if x.alpha != y.alpha:
            differing.append("destination alpha")
        if not differing:
            continue
        counts.update(differing)
        counts["draws with any difference"] += 1
        if printed < args.draws:
            printed += 1
            print(f"  {x.at} -> {y.at}: {x.vertices} vertices, pipeline {x.pipeline}, texture {x.texture}")
            for name in differing:
                if name in px:
                    print(f"      {describe(name, px[name], py[name], args.words)}")
    print("differing parts:", ", ".join(f"{n} {c}" for n, c in counts.most_common()) or "none")
    return 0


if __name__ == "__main__":
    sys.exit(main())
