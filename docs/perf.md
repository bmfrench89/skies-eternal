# CPU performance: the toolkit and what changed

The port runs three busy threads of about equal cost: the game thread, aurora's FIFO
processor (the decoder: it turns the GX command stream into draws) and aurora's render
worker (it encodes the draws for the GPU through Dawn). The CPU plan of 2026-12-14 named
fourteen changes; this page holds how they are measured and proved, and what each one
did. Measured figures are in the commit messages and the table below; profile shares
are only where a change was looked for.

## Measuring

`tools/perf/bench.py` (macOS) replays the suite's opening session flat out
(`--fast --mute`, 35,000 fields) through `tools/run/run.py` and samples each thread's
CPU time twice a second with `tools/perf/thr.c`, a small helper that reads
`proc_pidinfo` thread times. Threads are told apart by name: `Main thread` is the game,
`Aurora FIFO processor` the decoder, `Aurora render worker` the render worker.

```
tools/perf/bench.py run [--build PRESET|BINARY] [--label LABEL] [--runs 3] [--frames 35000]
                        [--extra-args="ARGS"] [--env NAME=VALUE ...]
tools/perf/bench.py compare LABEL_A LABEL_B
```

`run` writes `build/perf/<label>/result.json`: each run's CPU seconds per thread and wall
time, and the medians per 1,000 fields. `compare` prints the two side by side with the
change per thread. Run it with the Mac otherwise quiet (no other replay runs; the load
average is in the result) and with three runs; differences under about 2% are noise.

### On the Steam Deck

`tools/perf/deck_bench.py` runs the same session on the Deck itself, with the builds
alternating, and reports the same threads per 1,000 frames together with the wall time.

1. Copy one source tree per build to the Deck, submodules included, without `.git` and
   `build`: `rsync -a --exclude .git --exclude /build TREE/ deck@steamdeck.local:skies-overlap/NAME/`.
   Copy `tools/perf/deck_bench.py` beside them.
2. Build each in an Ubuntu 22.04 distrobox (`skies-build` on Endymion's Deck), about six
   minutes a tree: `cmake --preset linux-x64-steamdeck`, then `cmake --build --preset
   linux-x64-steamdeck`.
3. Set the power limit in Steam's quick menu (10 W for the numbers below), stay in Game
   Mode with no game running, and start the series so that it outlives the ssh session:

```
systemd-run --user --collect --working-directory=$HOME/skies-overlap \
    -p StandardOutput=file:$HOME/skies-overlap/bench.log \
    python3 deck_bench.py run . full main overlap main+merge overlap+merge
python3 deck_bench.py table . full
```

`+merge` adds `--merge-draws`, `+serial` sets `SKIES_DECODE_OVERLAP=0`, and `+probe` writes
`SKIES_OVERLAP_PROBE`'s file into the run's folder, for `tools/perf/overlap_probe.py`. A
run takes about three minutes. The disc and font are the installed game's, only read; the
runs have their own settings and cards. Every run also keeps its `--trace-rng` file, which
must be the same for all of them.

### On Android

`tools/android/opening_bench.py` runs the same opening (its `--press` route and cheat) on a
handheld over adb, from a debug APK installed beside the player's as a package of its own:
`tools/android/perf_apk.sh TREE SUFFIX` builds TREE's release library and installs it as
`io.github.itsendymion.skieseternal.perf<SUFFIX>`, with the disc and font copied from the
player's install. Two builds go in as two packages (`old` and `new`), and a series alternates
them, three runs of each, each starting with the GPU below 40 C:

```
tools/android/opening_bench.py old build/odin/x/old-1 --fast                       # merge-draws on: Android's default
tools/android/opening_bench.py new build/odin/x/new-1 --fast --arg=--no-merge-draws
```

Per 1,000 frames between frame 1,000 and the end it reports wall time, each game thread's CPU
seconds and gigacycles (`time_in_state`: ticks at each clock, times the clock, since simpleperf's
counters are not offered there) and the GPU's busy share. Every run's `--trace-rng` file must be
the same. The figures in "Results (2026-12-15)" were taken the same way.

Compare a series pair by pair (old-X-n against new-X-n, which ran back to back), not by medians
across it: the device's own state moves between pairs. The Odin 3 Portal stays in Performance
mode Standard with the fan on Smart, and it adapts its clocks by itself. On 2026-12-17 at about
20:37 UTC every run from then on was about 23% faster for both builds (opening with merge-draws
3.65 to 2.84 s per 1,000 frames) for the same gigacycles; the little cores' floor read 1.9968 GHz
and fan_mode 4, and it went back later in the same series. A run can also go 50% slow with
Android's thermal status 0 and the same floors. So each run now waits for thermal status 0 as
well as a cool GPU and records the clock floors, fan mode and thermal status it saw; a pair whose
two runs differ by far more than the builds can (one run 20% or more off its neighbours) is left
out and said so. A build that adds pipelines the starter shader cache lacks compiles them in its
first run on a fresh install (an extra thread of 1.7 gigacycles per 1,000 frames): warm each
package up with one untimed run first. `PERF_APK_NO_INSTALL=1 perf_apk.sh` builds an APK without
installing it, so builds can be made while a series runs.

## Proving

Two per-frame hashes, written by `--trace-gx FILE` (src/devtools/trace.c, aurora's
`aurora_gx_trace_begin`/`aurora_gx_trace_take`), one line per frame:
`frame stream draws`.

- **stream**: every byte the game hands aurora's FIFO, with host pointers replaced by the
  guest address they point to (a pointer outside game memory hashes as "unmapped"), and
  aurora's object ids and data versions left out. A change to how the game side writes
  the stream (items 1, 5, 12) must leave it identical.
- **draws**: the draw list aurora hands the render worker: each pass's attachments and
  load operations, viewports and scissors, and for each draw its pipeline, its textures by
  content (a hash of the texture's source bytes and format, or a copy's source), its
  samplers, the bytes of its vertex, index and uniform ranges and its counts. A change in
  aurora that must not change what is drawn (items 2, 3, 6) must leave it identical.

`tools/regress/regress.py record` passes `--trace-gx`, and `compare` requires both hashes
to match. The hashes skip a replayed frame (`--fps`).

The draw hash is only stable if aurora reads game memory at a fixed point, and the picture
is only right if that point is where the console's GPU reads it: after the CPU has moved on
(the hideout torches, the s37 Moon Stone Cannon, the development notes). By default
(`SKIES_ARRAY_READ=drain`, src/sdk/gx_draw.c) the frame's first draw holds the commands
back from aurora until the frame's end or GXDrawDone, and aurora reads arrays and textures in
place then; a wait before a free waits only for the commands aurora already has
(`wait_published`), unless its block was handed to the held ones. With free waits forced
(`SKIES_FREE_DRAIN=always`) the draws were identical in all 198,741 frames of the five
replay sessions. It costs no CPU but the decoder's overlap with the game's frame: runs flat
out took 4 to 10% longer on the Mac, 1% on the Odin 3. `=learned` keeps the overlap by copying
small arrays at the draw and only the arrays it has seen rewritten after a draw at the
drain (it can still differ in the first frame an array is rewritten, s37 43866), and `=draw`
copies every small array at its draw, which is wrong for the torches. A called display list
made only of primitives, BP and XF loads (the disc models') is read for the highest index
each attribute takes, and its arrays are set to that rather than to their bounds (up to
65,536 entries); `SKIES_LIST_REACH=0` sets them to their bounds again.

Changes that cannot be proved by a hash have a shadow mode, which runs the new rule beside
the old and stops on the first difference. `SKIES_SHADOW` takes a comma-separated list:

| `SKIES_SHADOW=` | Checks |
| --- | --- |
| `guest` | The retail-symbol table (item 5) finds the same symbol as the binary search. |
| `textures` | A texture or TLUT that keeps an earlier identity (item 2) has the bytes it had then. |
| `frees` | A free that would skip its wait (item 11) is not read by aurora during the wait. |
| `rewrites` | Logs (does not stop on) every range handed to aurora (arrays, textures, TLUTs) that the game rewrites before the next drain, with the frame and the handing code's address: memory aurora reads at a moment that depends on thread timing. |

`tools/perf/fmaf_check.c` compares `__builtin_fmaf` with the C library's `fmaf` bit for
bit (item 4), and `tools/perf/dsp_diff.sh [BASE]` runs the DSP mixer of a base revision and
of the working tree over random voices and compares everything they write (item 10).

## The changes

| Item | What | Where | Switch back |
| --- | --- | --- | --- |
| 1 | A primitive's vertices are written straight into its buffer and handed to aurora in one copy (`GXParamData`); a vertex format's layout is worked out once | src/sdk/gx_draw.c, src/prelude/skies_prelude.h | |
| 2 | A texture object whose state matches an earlier one's, over memory not written since, keeps that one's identity, so aurora does not hash the texture again | src/sdk/gx_objects.c | `SKIES_TEXTURE_IDENTITY=0` |
| 3 | The game thread hands the decoder draws in batches of 32 (or 16 KB), and wakes it only when it sleeps | aurora lib/gx/fifo.cpp | `AURORA_FIFO_DRAW_BATCH=1` |
| 4 | The game's `fmaf` calls are `__builtin_fmaf`, one instruction on arm64 and x86-64-v3 | game sources | |
| 5 | A guest address in MEM1 converts inline; a retail one finds its symbol through a table | src/prelude/skies_prelude.h, src/formats/retail_data.c | |
| 6 | The decoder remembers the frame's last eight pipelines and hashes a configuration once | aurora lib/gx/command_processor.cpp, lib/gfx/pipeline_cache.cpp | |
| 7 | The render worker skips a bind group set that repeats the pass's last | aurora lib/gfx/encoding.cpp, lib/gx/pipeline.cpp | `AURORA_BIND_GROUP_REBIND=1` |
| 9 | The copy backdrop's change check hashes with XXH3 | src/sdk/gx_copy.cpp | |
| 10 | The DSP mixer reads a voice's format once and keeps its ramps in locals | src/host/dsp.c | |
| 11 | heap_free waits for the decoder only when the block holds memory handed to it since the last drain | src/sdk/gx_objects.c, src/sdk/gx_sync.cpp | `SKIES_FREE_DRAIN=always` |
| 12 | The game's `memcpy` and `memset` are inline | src/prelude/skies_prelude.h | |

### Texture identity (item 2)

Aurora caches a texture under its object's id and data version. The game builds a texture
object for every textured draw, and each init gave aurora a new id, so every bind hashed
the whole texture again. The adapter keys an object by everything that sets its state (the
init and LOD arguments, the data pointer) and gives a matching object the earlier one's
identity while no byte of the texture was written since. Writes are stamped by 4 KB page
from aurora's data cache callback (`OSSetCacheRangeCallback`: the game's `DCFlushRange`,
`DCStoreRange` and `DCInvalidateRange`, which it calls after writing memory the GPU reads
and before a DMA fills it), from heap_free, disc reads, ARAM reads and copy signatures
(`skies_gx_memory_written`). A writer that does none of these leaves a stale texture;
`SKIES_SHADOW=textures` finds it, and the fix is a `skies_gx_memory_written` call where it
writes.

### Waiting on frees (item 11)

A free used to wait for the decoder to finish everything. Every pointer the decoder reads
is handed over in three places (gx_draw.c's `set_array`, `GXLoadTexObj`, `GXLoadTlut`),
which mark their pages with the number of drains so far; a drain counts one more and marks
again what is still bound. A free waits only when its block has a page with the current
count. A new way of handing aurora game memory must call `skies_gx_hand`.

## Results (2026-12-15)

Measured flat out (`--fast`) on the same replay stretch, before the plan (its toolkit alone,
da63cf3) and with it as landed (5ecea08). "Fewer draws" is the launcher's
merge-draws option (item 13, still off by default).

| Machine | Measure | Before | After |
| --- | --- | --- | --- |
| Mac | CPU s per 1,000 fields, all threads | 3.76 (game 1.15, decoder 1.02, render 1.28) | 2.34 to 2.49 |
| Odin 3 | billion CPU cycles per 1,000 frames | 18.93 | 10.93 (42% fewer) |
| Odin 3 | s per 1,000 frames | 4.65 | 4.21 |
| Odin 3, fewer draws | billion cycles; s per 1,000 frames | 14.63; 3.73 | 10.41; 3.58 |
| Steam Deck, 10 W | CPU s per 1,000 frames | 11.03 | 7.64 (31% less) |
| Steam Deck, 10 W | s per 1,000 frames | 5.07 | 5.52 (9% slower) |
| Steam Deck, 10 W, fewer draws | CPU s; s per 1,000 frames | 9.26; 5.08 | 7.72; 6.11 |

The Mac's "before" was measured on a quiet machine and "after" on a busy one (2.34 quiet,
for the plan without read-at-drain, whose game thread costs the same: 0.89 against 0.91).
At real speed every machine keeps the game's pace with less CPU. Flat out, the Deck is
slower because read-at-drain serializes the game and decoder threads: with fewer draws on,
they ran at the same time 49% of the time before and 1% after, and that option's extra
decoder work (about 0.45 s per 1,000 frames) is no longer hidden. The GPU is not the limit
there (busy 42% of the time). Letting the decoder finish a frame while the game starts the
next is the follow-up ("Decoder overlap", below).

## Decoder overlap

Read-at-drain (`SKIES_ARRAY_READ=drain`, src/sdk/gx_draw.c) holds a frame's commands until
its end and lets aurora read the game's arrays and textures in place, so the game thread
waits at every frame's end while the decoder reads. When the game runs faster than real time
(`--fast` not paced, fast-forward, a game or pace speed above 1) and no high frame rate
pictures or hidden tick are involved, the frame's end now hands the frame to aurora without
waiting (`aurora_end_frame_deferred`, src/host/vi.c `end_tick_frame`) and the game runs the
next frame while aurora reads it.

- **Aurora** (lib/aurora.cpp, lib/gx/fifo.cpp) publishes the frame's commands in their own
  read buffer and gives the game a spare one to write the next frame into. The pending frame
  is finished (decoded, encoded, shown if due) at the next frame's end or at the first drain
  before it; game-thread calls that read or change the recorder's state
  (`aurora::sync_game_thread`) finish it first.
- **The write barrier** (src/host/write_barrier.c) protects the pages the frame handed aurora
  (`skies_gx_hand`) read-only with `mprotect` (Windows: `VirtualProtect` and a vectored
  exception handler). A write there faults; the handler waits for aurora to have read the
  frame, lifts the protection and lets the write go again. Kernel writes (disc and memory card
  reads) lift it before they start (`skies_barrier_before_write`), and a frame end with such a
  read in flight on a handed page ends serially. A fault on another thread waits at most
  50 ms; one on aurora's FIFO thread lifts without waiting.
- **The frame hook** (`aurora_set_frame_hook`) lifts the barrier and waits for `--fast`'s
  pipelines once aurora has decoded the frame, and writes the frame's `--trace-gx` line once
  it has ended, so the hashes stay per frame.
- After a deferred end the next frame is held from its start (`skies_gx_hold_frame`), which
  hands aurora again whatever is bound, so heap-free waits and the next guard cover it.

Switches: `SKIES_DECODE_OVERLAP=0` ends every frame serially, as before (so does any
`SKIES_ARRAY_READ` but `drain`). The overlap is on by default on macOS and Linux;
Windows and Android are untested and take `SKIES_DECODE_OVERLAP=1`.
`SKIES_OVERLAP_PROBE=FILE` keeps the serial end and records, per frame, when the next frame
first writes a page the frame handed aurora; `tools/perf/overlap_probe.py FILE` summarises
it as the gain a barrier and an ideal overlap would give.

Proof: the replay suite matched main in all 27 sessions, against 5ecea08 and again against
767b15e (the opening and s35-sail's GPU-noise captures as on main). The barrier is hit in
95% of the opening's frames (s35-sail 97%, the shops 69%, fr-menus 67%), and no thread but the game's ever lifted it without waiting.

Results (2026-12-15), the opening flat out, medians per 1,000 frames:

| Machine | Build | Wall s | Game CPU s | All threads CPU s |
| --- | --- | ---: | ---: | ---: |
| Steam Deck, 10 W | main 767b15e | 5.53 | 2.96 | 7.61 |
| Steam Deck, 10 W | overlap | 4.51 (18% less) | 3.28 | 7.83 |
| Steam Deck, 10 W | overlap, `SKIES_DECODE_OVERLAP=0` | 5.51 | | |
| Steam Deck, 10 W, fewer draws | main; overlap | 6.02; 4.93 | | |
| Mac, quiet | main; overlap | within noise | 0.890; 0.976 | 2.365; 2.483 |

On the Deck the GPU went from busy 42% of the time to 54%, and the overlap beats the plan's
"before" (5.07 s, 5.08 s with fewer draws). The extra CPU is the game thread's, mostly the
`mprotect` calls (about 0.5 ms a frame); keeping pages protected across frames that hand
them again would save most of it. The probe predicted 9% (barrier) and 42% (ideal): the
next frame first writes a handed page about 31% of the way in, and 4% of frames never do.
It is pessimistic because aurora usually finishes before that first write.

### Reading along with the scene

With high frame rate pictures there is no deferred end: a tick is closed, and replayed, before the next begins, so the
decoder's work stood alone at the tick's first drain. On the world map that is the first group of stones, or the clouds: at
Sailors' Island in busy traffic the Steam Deck's game thread waited about 5 ms of a tick of 31 there (2026-12-31, 4b2959e3).

The scene path records a tick's draws and makes them together once the tasks are done, so what the game rewrites after a
draw has been rewritten by then. `skies_gx_read_along` (src/sdk/gx_draw.c) lets go of the held commands for that stretch:
aurora decodes them as the game thread writes them, and the end waits for what is left. Only on the world map, and with the
real clouds or the fine stones on, whose own drains would read everything there anyway; `SKIES_READ_ALONG=0` holds them as
before. A tick at Sailors' Island takes 27.9 ms for 29.8 on the Deck, and 18.1 for 21.4 on open water (2027-01-01).

Only in a flush that drew 800 strips or more a tick before: on the Deck 5,240 by Sailors' Island, 958 on open water, 454 by a cloud
wall. There the game thread took fewer cycles for a tick (18.4 million for 19.3), but the Deck's processor then ran at 2.3 GHz
for 3.1, and the tick took 1.9 ms longer. A tick has several flushes, so each is told by its place in it.

One thing is still written meanwhile: a tick's writes to its models (scrolling texture coordinates, mostly), which the scene
takes back and does again one by one between the draws. So it names them beforehand, and the first draw that has aurora
read one of them holds the commands again until the next drain, where they are all done. `SKIES_SHADOW=rewrites` ends its
line with "while aurora was reading along" for a range that changed without that.

### Joining a model's strips

The game sends a model a strip at a time, about five vertices each, and points the texture coordinate array at the strip's own
before each. By Sailors' Island a tick had 6,572 strips, and each cost the Steam Deck about 3 us in all: read by the decoder,
paired with the tick before's, and read again for every picture between ticks. So a strip that follows another of the same
model with nothing but that array set between them goes on the end of it (`join_*`, src/sdk/gx_draw.c): two corners repeated, three
after an odd strip, and the later strips' indices counted from the first one's coordinates. A tick there took 23.2 ms for
30.8 (Steam Deck, 2027-01-01). Only on the world map, and with pictures between ticks; `SKIES_JOIN=0` leaves every strip alone.

- A pose (true poses) has to end its runs where the draw does, or its shapes do not match the draw's and it goes unused: what
  a pose leaves out of the state calls `skies_gx_pose_end`.
- A strip whose coordinates change from tick to tick (running water) is left alone: aurora blends those between two ticks by the
  array's own stride, and a run's is a halfword. Joined, the waterfalls stood still between ticks.
- A strip that none follows goes the same way, as a run of one. The array's stride is written into the shader, so a run (a halfword)
  and a strip with the game's own stride need two pipelines, and aurora can't merge the one with the other.
- Pictures differ by 1 or 2 levels in a few dozen pixels, as they do with `--merge-draws`: the pixels on the edges between two
  strips.

Debugging under the barrier: a debugger stops at every barrier fault. In lldb, before `run`:

```
settings set platform.plugin.darwin.ignored-exceptions EXC_BAD_ACCESS
process handle SIGBUS SIGSEGV -n false -p true -s false
```

Attaching to a game already running still stalls at the first fault; start that game with
`SKIES_DECODE_OVERLAP=0`.

### What a draw costs a phone's graphics chip

By Sailors' Island in traffic the Odin 2 spent 5.9 of a picture's 16.1 ms on what is solid, for 29,000 vertices: about 4.9 us a draw, whatever its size
(the same vertices in 2,535 more draws, `--no-merge-draws`, took 12.5 ms more; 2026-12-31, 4fef67e1). The state between two draws cost only 0.5 ms with nothing drawn. An
Odin 3 takes 0.8 us a draw. Two things an Adreno driver does ahead of every draw made up much of it, and aurora (f085a87) now spares it both:

- **It copies the uniform block into the chip's constants when a shader picks a matrix in it by an index**, all 30 of them. A draw
  without matrix indices in its vertices now has only the three or four it reads (`AURORA_SMALL_UNIFORMS=0` gives all 30).
- **Immediates set between two draws cost both stages' constants again.** They are a row of the frame's storage buffer now, which the
  vertex shader finds by the draw's first instance (`AURORA_DRAW_TABLE=0` sets them as before). The buffer holds 8 MiB a picture; its ranges
  stand 16 bytes apart since a7f2a25, where Metal's 256 had filled it at 16,200 draws.

Graphics time in ms a picture, storm, two runs each (2027-01-01):

| | Odin 2 before | now | Odin 3 before | now |
| --- | ---: | ---: | ---: | ---: |
| Sailors' Island | 16.12 | 14.69 | 6.42 | 4.80 |
| Open water | 13.22 | 12.71 | 4.87 | 4.37 |

The Steam Deck is the same with both. Tried and left out: all matrices in the storage buffer (15.69 for 15.45), and merging draws whose finished
state is the same though the game set it again (60 draws fewer of 1,170, 0.2 ms).

Aurora's shaders changed their text, so the first start after such an update compiles them all: about three minutes on either Odin for 15 s,
with the notice in the corner; the game runs at its speed meanwhile.

## Dawn (item 8)

The prebuilt Dawn package (encounter/dawn releases) is an optimized build without
assertions (no `HandleAssertionFailure` call sites in the hot encoders). Its two hottest
functions on the render worker, `RefCounted::GetRefCountPayload` and
`ErrorMonad::IsError`, are three-instruction accessors defined in .cpp files, so every
use outside their own file is a call: the package is built without link-time
optimization. Building Dawn from source (aurora's `vendor` provider) with ThinLTO would let
them inline; that costs a from-source Dawn build on every platform and has not been
measured yet.

## Left out on purpose

Link-time optimization or -O3 across game code: game code calls functions through
declarations that disagree with their definitions, by design, and relies on behaviour the
port defines for retail's undefined reads; whole-program optimization may exploit both.
Turning off `-ftrivial-auto-var-init=zero` or `-ffp-contract=off`: both define behaviour
retail left to chance or to CodeWarrior.

## The Vita branch's speed-ups on Android (2026-12-17)

The Vita branch (a development branch, scratch/vita-game/README.md) found its
speed-ups on a 2011 handheld; these are the ones that apply to every host, each brought to main,
proved with the replay suite against main and timed on the Odin 3 (Odin 3 Portal, Android 15)
flat out on the opening, three runs of each build alternating, merge-draws on (Android's default)
and off. Kept only where the Odin 3 shows a gain, except the first, which is about matching retail.

| Change | Replay suite | Odin 3, s per 1,000 frames (merge on; off) | Odin 3, gigacycles per 1,000 frames (merge off) | Kept |
| --- | --- | --- | --- | --- |
| The game's own fdlibm and rotations (src/sdk/msl_math.c, mtx_trig.c) | RNG, captures and cards identical in all 27 sessions; the GX hashes differ in 20 (from frame 897 to 2822), as rotations now land on retail's last bits | 3.704 to 3.707; 4.234 to 4.236 (no change) | 13.35 to 13.48 (within noise) | yes: the same numbers on every host |
| Skip repeat work for characters drawn twice: the layered pass leaves out trees and parts with no see-through strip, and a character's second draw in one pass takes the first's joints (chunk_scan.c, chunk_cpu.c, draw_command.c, motion.c) | RNG, captures and cards identical in all 27 sessions; the draw hash differs from frame 389, where a few untextured quads carry another texture's size in a texcoord scale their shader never reads (a texture the skipped work would have loaded) | 3.697 to 3.644 (1.4% faster); 4.246 to 4.231 (0.4%) | 13.56 to 13.06 (3.7% fewer); game thread 5.23 to 4.87, and 4.88 to 4.53 with merge on | yes |
| Leave out a combiner setup asked for again with nothing changed in between (TEV_HELD in src/engine/render/state.c, from the Vita branch's 14f535ab; aurora counting every combiner write, display list and raw BP write) | RNG, captures, cards and draw hashes identical in all 27 sessions; only the stream shorter | pairs against item 2: −0.9% and −1.5% with merge on (a third pair straddled a clock shift); −0.4%, −0.1% and +0.2% off | +1.3% and +4.4% with merge on; −0.6%, +0.1% and −0.2% off: no saving | no: the 30 to 40 register writes it saves cost the Odin 3 next to nothing |
| Leave out BP, XF and CP register writes and matrix loads that repeat what is held since the last display list or raw write (aurora's command writer) | RNG, captures and cards identical; pictures identical bit for bit to the build without it, but for the two s35-sail frames that differ run to run; the draw hash differs because draws the repeats had split now merge. In the opening about 90% of BP, 98% of XF register and 95% of matrix loads repeated | pairs against item 5's build: −0.9% and +0.2% with merge on; +0.3% and −0.1% off (two pairs left out: one with a first-run pipeline compile, one with a run 50% slow) | −1.4% and −0.3% with merge on; −0.5% and −1.2% off: within the ±2 to 4% that pairs of item 3 showed | no: within noise, for a large change to aurora |
| No alpha test where a clear pixel changes nothing: a pipeline that blends by source alpha, writes no depth and whose test drops only alpha 0 gets a shader without the test, its alpha-0 pixels blended at exactly 0 (aurora's pipeline.cpp, shader.cpp) | RNG and cards identical, draw hashes identical. Pictures not bit for bit: first written, a few pixels moved 1 to 5 levels in 7 sessions (alpha under half a level, dropped by the test, blended untested); with alpha 0 made exact, still 1 to 11 pixels by 1 to 5 levels at 5 captures (opening 21500, ja-battle 8680, s35 12200 and 31000, s35-sail 12200), where two runs of one build agree | warmed-up pairs against item 3's build: +0.4% with merge on, +0.3% off; the first series −0.0% and −0.4% off (its merge-on pairs spoiled by a first-run compile and a throttled run) | +0.4% with merge on; −0.2%, +0.4% and +0.2% off | no: no gain on the Odin 3, whose GPU here waits on the CPU (77 to 87% busy), and not exact |

## The Odin 3's fast cores (2026-12-22)

The Odin 3's Snapdragon 8 Elite has six cores that may reach 2.23 GHz and two that
may reach 3.51 GHz. `simpleperf` over session 39's heaviest shot (a cutscene of 7,000 draws a tick from
tick 35,349, `--fps 60 --widescreen`) had not one sample of the game's on the two fast ones, in three
profiles of three (nor in a fourth without the first cause below), while the tick took 27 ms and the governor dropped to one picture. Two causes:

- aurora held every thread to the cores that share the last level of cache with the one its first
  thread started on. That is every core on most phones (the Odin 2's share an L3), but the 8 Elite's
  clusters share none, so it was the slower six, in ten launches of ten. On Android a domain that
  leaves out a core is no longer applied (aurora 6c52484).
- Without it Android still left the threads there (3 runs of 6 dropped to one picture): its scheduler
  moves a thread up at 95% of a slower core, and the game's thread, which waits for its next tick,
  was at 76%.

So `src/host/fast_cores.c` asks: after two ticks running of 18 ms of work or more, the game's thread
and aurora's FIFO processor (which it waits for as it closes the tick's stream) are kept to the fast
cores, until the work has been 14 ms or less for 60 ticks. A scene that turns heavy again within five
seconds doubles that wait. They are not kept there throughout, because an easy scene lets those cores
clock down and the same tick then took longer (11.9 ms against 9.4). It needs at least two fast cores a
fifth faster than the rest, so nothing changes on the Odin 2, which has one. `SKIES_FAST_CORES=0` and
`=1` give either way throughout.

By itself, without the skip, on main of 2026-12-22 (f0c0f4aa, one run): 21.6 ms in the heavy shot, 10.0
in the easy stretch, two pictures in every tick from 34,300 to 36,300.

The same profile had 1.6 ms a tick, over three threads, in the stubs through which a shared library
calls its own functions; libmain.so is now linked with `-Bsymbolic-functions`.

Work for a tick's pictures, in ms, on the Odin 3 with the off-screen skip of
a development branch in every build. The first two rows are the means of three alternated
runs each; the others are one pair.

| Stretch | Before | Stubs and pin only | With the switch |
| --- | --- | --- | --- |
| Session 39, ticks 35,349 to 35,400, at 60 | 26.8, dropped to 30 in 3 runs of 3 | 26.1, dropped in 1 of 3 | 21.6, never dropped |
| Session 39, ticks 36,000 to 36,100 (easy), at 60 | 9.5 | 9.2 | 9.2 |
| Session 40, ticks 12,500 to 14,100, at 60 | 21.3 | | 17.8 |
| Opening, ticks 6,500 to 7,300, at 60 | 18.8 | | 17.3 |
| The Valuan deck in it, ticks 6,986 to 7,048 | 24.3 | | 20.7 |
| Session 39's heavy shot at 120 | 28.3, with 2.3 pictures a tick | | 25.5, with 3.4 |

At 120 the heavy shot used to take the pictures down to one a tick for the rest of the run (720
ticks); it now goes to three for 300 ticks and back to four.

Ten minutes of session 39 from tick 34,300 at 60, one run each: neither was throttled, the fast cores
ended at 41 C before and 38 C with the switch (one reading of 49 C with it), and 600 ticks were held at
30 pictures a second before, 1 with it. Single ticks over 33.4 ms: 9 before, 25 with it, none past
37.5 ms. Power from USB was about the same
(3.2 to 3.4 W); the battery's own figures did not move while it was plugged in and say nothing.
