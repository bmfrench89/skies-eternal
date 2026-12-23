# Function coverage

Which game functions have run on the host, where and how often, and what they did. A
function that has never run can hide a bug that no route has reached; this is how to see
which ones are left, and how to watch one that has.

## The function trace build

A build configured with `-DSKIES_FUNCTION_TRACE=ON` (the `macos-trace` preset) compiles
every game source (`src/game`, `src/engine`, `src/musyx`) through a copy in which
`tools/coverage/wrap.py` has put a wrapper around each function definition:

```c
void bump(int *counter, int by);                                 /* for the body's own calls */
static void skies_traced__bump(int *counter, int by) { ... }     /* the original body */
void bump(int *counter, int by) { /* count, maybe log or skip */ skies_traced__bump(counter, by); }
```

Every call of the function, from any source or through a pointer, goes through the
wrapper, which records the call in `src/devtools/coverage.c`. The copy keeps the
original's line numbers (everything added sits on existing lines) and names it with
`#line`, so compiler messages and the debugger point at the real source. Of the 8,114
definitions in the game's sources, only the nine variadic debug printers are left as
they are; `tools/coverage/test_wrap.py` fails on any other definition the scan cannot
read, and on a wrapper that changes what a fixture computes. The build has the same
global symbols as a normal one (checked with `nm` on the units-only build, 2026-11-16).

A function defined `void` whose callers use its result (retail returns whatever r3
holds) works in a normal build only while the compiler leaves the result register alone;
the wrapper doesn't, so the trace build is where such a function shows. MusyX's
`hwTransAddr` crashed every `--trace-fn` run until it got its real signature
(the development notes, "Host runtime and aurora"); the replay suite matched a normal
build's exactly once it had.

The records cost a few instructions per game call, which a `--fast` replay barely
notices; `--trace-fn` logging costs what it writes. The trace build is for runs, not
for play: `tools/run/play.sh` skips a build folder named `*trace*`.

```bash
cmake --preset macos-trace && cmake --build --preset macos-trace
```

On Linux, add `-DSKIES_FUNCTION_TRACE=ON` to any preset. The option was called
`SKIES_FUNCTION_COVERAGE` when it used clang's coverage hooks (until 2026-11-16), and
that name still turns it on.

## The function index: what ran, where, how often

`--trace-coverage <file>` writes every game function that ran, one line each: its name,
retail address (from the marker above it), source, call count, the frames of its first
and last call, and up to four callers (the game function running when it was called,
`(host)` when host code called it, `+` when there were more). The file is rewritten
every 3,000 frames and at exit, a soft reset or a fatal error, so a run that is stopped
keeps most of it; a soft reset keeps the run before it (the restarted process drops the
trace flags).

The replay suite keeps one per session:

```bash
tools/regress/regress.py record --build macos-trace --label trace-<commit> --coverage
tools/coverage/report.py build/regress/trace-<commit> \
    --index build/coverage/index.tsv --unreached build/coverage/unreached.tsv
tools/coverage/report.py build/regress/trace-<commit> --show battle_x,fn_8001A2B4
```

The report prints how many of the game's functions each session and all of them
reached, by module. `index.tsv` has a row per function and session that reached it
(`function address module source session calls first_frame last_frame callers`), and
`unreached.tsv` the functions no session reached (`module function address source`):
the list a new recorded session should aim at. `--show` answers "where do I see this
function run?": each session that reached it, with the frames and the callers, which is
what `--trace-fn` needs next.

The files come from runs of the disc, so they stay under `build/`.

## Watching one function: --trace-fn

`--trace-fn <names>` (comma-separated: names, `fn_<address>` or `0x<address>`, so a
function renamed since a note was written is still found) logs each call of those
functions to `--trace-fn-log <file>` (default `trace-fn.txt`):

```
12114 > battle_x(slot=3, record=0x90123400, scale=1.5) from battle_turn_run
12114     record@ 03 00 00 1e 00 00 00 00
12114   > battle_y(record=0x90123400) from battle_x
12114   < battle_y = 7
12114 < battle_x = 1
12114     record@after 03 00 00 1f 00 00 00 00
```

A line starts with the frame (the presented frame count, as `--trace-rng` and the cheat
files count). `>` is a call, with each argument by its parameter name and the function
it was called from; `<` is the return, with the result. Integers print in decimal when
they are small and in hex otherwise; floats as floats; pointers as guest addresses (MEM1
at 0x90000000, retail data and functions at their retail addresses), so they can be
looked up in the decomp and in Dolphin, or as `host:<address>` (the stack, host memory);
a struct passed or returned by value as its first 32 bytes. Nested traced calls are
indented.

- `--trace-fn-frames A-B` (or `A-`) logs only those frames, for a function that runs
  every frame.
- `--trace-fn-bytes N` (up to 256) adds the first N bytes behind each pointer argument
  on the call, and again on the return (`@after`) when the call changed them: the
  quickest way to see what a function writes. The bytes are the host's (little-endian,
  host layout), read safely, so a bad pointer prints nothing rather than crashing.
- `--trace-fn-max N` stops after N lines (default 200,000) and says so.

With the replay suite: `regress.py record --build macos-trace --only s35 --trace-fn NAME
--extra-args="--trace-fn-frames=12000-12500 --trace-fn-bytes=32"` leaves
`build/regress/<label>/s35/trace-fn.txt`.

## Seeing what breaks without it: --knock-out

`--knock-out <name[=value],...>` runs the game with the named functions' bodies skipped.
A void function does nothing; one with a result returns 0, or the value after `=`
(written to the result's low bytes). The run logs how many calls it skipped. To see
what a function is for, replay a session that reaches it with it knocked out and
compare with the same trace build's own run:

```bash
tools/regress/regress.py record --build macos-trace --label trace-base --only s35 --keep-captures
tools/regress/regress.py record --build macos-trace --label ko-battle_x --only s35 --keep-captures --knock-out battle_x
tools/regress/regress.py compare --state-only trace-base ko-battle_x
```

`compare` names the first frame where the random numbers part and the captures that
differ; the kept PNGs show how. A knocked-out function can leave the game in a state
it never reaches otherwise, so a crash or a hang after it is information, not a port
bug.

## Confirming a function's doc comment

Doc comments say how their description was confirmed (`Confirmed:` in the function
comment, AGENTS.md). About 150 still say "read from code" or "not seen in a run". With
the index:

1. `report.py <record> --show NAME`: a session and frame where it runs (or that none
   does, which the comment should say).
2. `regress.py record --build macos-trace --only <session> --trace-fn NAME
   --extra-args="--trace-fn-frames=<first>-<first+600> --trace-fn-bytes=32"` and read
   the calls against the comment's In, Out and Side effects.
3. Where the comment says what the function is for in the game, `--knock-out NAME` and
   look at the captures that change.
4. Update `Confirmed:` with the session, the frames and what was seen.

## The first count (2026-10-09)

Endymion's sessions to Pirate Isle and through Shrine Island, and the opening route to the
world map, ran 2,987 of 6,097 game units (49%).

## Trap units

Before the import (decision 0021), a decomp unit the port could not compile was a
"trap": the build linked a stub that stopped the game when it was called, so coverage
never saw it. The shop's comparison page fn_801B28D4 was one, and the first shop stopped
on it (lessons-learned). PR #88 ported all eight that were left (six included a header
generated from the disc). None remain, and every game function is now a source under
`src/`. A function nothing defines still gets a trap stub from `tools/port/linkgen.py`
(`docs/inventory/BOOT.md` lists them).

## Auditing what hasn't run

The bug the never-run code is most likely to hold is a 64-bit pointer view of retail-layout
data: a struct with a pointer member, or a `*(void **)` cast, over a block the console laid
out with 32-bit words (decision 0008). Shrine Island hit three such families in one day
(the vertex set, sprite groups, a triangle record). Of the 1,845 never-run units without an
override, 483 declare pointer members or casts. Eight agents read them against their callers,
creators and the override headers; about 85 were real or likely hazards, in some 45
families: the shop screen's state and item lists, menu callbacks reading the wrong task
slot, the camera input's transition word, interpolation sets, ship-battle tables and
records, route effect states, trails, pad vibration, and more. Each family was fixed in an
override (with a second agent reviewing it against the decomp), and the routes and
Endymion's sessions replay identically after the fixes.

Left open by the audit:

- fn_8010A834 (the moon's render quad, lbl_80305D10) read the effect quad at offsets that
  disagree with fn_8009076C. It uses `src/game/include/effect_quad.h` since 2026-12-23: until
  then each moon was drawn as a line a pixel tall in another part of the sky.
- src/game/field/fn_800D5584.c probably looks up command keys in headers the model loader
  converted word by word, as fn_800C5EE8 had to; its key 2 and 3 lookups may miss.
- fn_80096814 passes a 0x28-byte input to fn_8022DAE8, which copies 0x40 bytes from it.
- `config/data_layouts.json` could curate lbl_803118DC and lbl_8031191C (camera inputs,
  +0x3C a guest-address word); the readers are right without it.
