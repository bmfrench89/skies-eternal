#!/usr/bin/env python3
"""Compares two draw lists of the same run, one with draws left out of it.

    draw_list.py FULL LESS [--frames N]

Each is written by a run with `--trace-gx FILE` and AURORA_TRACE_DRAW_LIST=LIST in its
environment (aurora's lib/gfx/recording.cpp, trace_draw): a hash of every GX draw by itself,
with its pipeline, textures, vertices, matrices, lights and colours, a frame at a time.
AURORA_TRACE_DRAW_FRAMES=A-B keeps the list to those frames; a frame takes some 40 KB.

A change that only leaves draws out (SKIES_OFF_SCREEN, src/features/graphics/off_screen.c)
must leave a list that FULL contains, in order: a draw of LESS that FULL's frame does not have
in its place was drawn differently, for example under lights a draw left out would have set.
Prints the first such frames and how many draws were left out; the exit code is 1 when there
are any.
"""

import argparse
import sys
from array import array

MARK = (1 << 64) - 1


def frames(path):
    """Yields (frame, its draws' hashes)."""
    number, draws, head = None, [], False
    with open(path, "rb") as f:
        while True:
            data = f.read(8 << 20)
            if not data:
                break
            words = array("Q")
            words.frombytes(data[: len(data) // 8 * 8])
            for word in words:
                if head:
                    number, draws, head = word, [], False
                elif word == MARK:
                    if number is not None:
                        yield number, draws
                    head = True
                else:
                    draws.append(word)
    if number is not None and not head:
        yield number, draws


def misplaced(full, less):
    """The places in `less` of draws that `full` does not have there."""
    wrong, at = [], 0
    for i, draw in enumerate(less):
        try:
            at = full.index(draw, at) + 1
        except ValueError:
            wrong.append(i)
    return wrong


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("full")
    parser.add_argument("less")
    parser.add_argument("--frames", type=int, default=20, help="how many frames that differ to print")
    options = parser.parse_args()

    compared = different = draws = left = wrong_draws = 0
    less = frames(options.less)
    for number, all_draws in frames(options.full):
        other = next(less, None)
        if other is None or other[0] != number:
            print(f"frame {number}: the other list has {'no more' if other is None else other[0]}")
            return 1
        compared += 1
        draws += len(all_draws)
        left += len(all_draws) - len(other[1])
        wrong = misplaced(all_draws, other[1])
        if wrong:
            different += 1
            wrong_draws += len(wrong)
            if different <= options.frames:
                print(f"frame {number}: {len(wrong)} of {len(other[1])} draws are not in the full list's {len(all_draws)}, "
                      f"the first at {wrong[0]}")
    if next(less, None) is not None:
        print("the second list goes on after the first ends")
        return 1
    print(f"{compared} frames, {draws} draws, {left} left out; {wrong_draws} draws in {different} frames drawn differently")
    return 1 if different or compared == 0 else 0


if __name__ == "__main__":
    sys.exit(main())
