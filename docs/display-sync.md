# Display sync

The GameCube shows 59.94 fields a second (1001/60000 s each), and the game draws one picture
every two of them. Displays refresh at their own rate, usually a little different: the
Odin 2 Portal's panel, once calibrated, runs at 120.07 Hz, which is 60.04 pairs of refreshes
a second. The game's pictures then slide against the refreshes, and about every ten seconds
one is held a refresh longer than the rest: a 33 ms picture in a run of 16.7 ms ones at
`--fps 60` (the Android test pass, s30 frames 5927 to 14617, 0.16% judder). Any 60 Hz screen
does the same, the Mac's included; only the interval changes.

Display sync removes it the way an emulator's "sync to host refresh" does: when the display's
refresh puts a whole number of refreshes in one of the game's ticks, within 0.5% (0.6% to
stay synced, so a panel near the edge does not drop in and out),
the game ticks on the refreshes instead of the console's clock. On a 60 Hz screen that is
0.17% faster than the console; nobody can see it. The sound goes with it: the AI's buffers end
as much sooner, so the game still makes the console's sound frames a tick, and the output
plays them as much faster (2.9 cents sharper, well under what an ear can tell).

It is on by default; `--no-display-sync` (the launcher's **Sync to display**, Graphics) keeps
the console's clock.

## Where it works

It needs the system's own record of when its display refreshes. A display's stated rate is no
measure: a TV running at 59.94 Hz says 60, and ticking at 60.00 would make the very judder
display sync is meant to remove.

| Platform | Source | Notes |
| --- | --- | --- |
| Android | Choreographer (`AChoreographer_postVsyncCallback` from Android 13, else `postFrameCallback64`, a looper thread of its own) | the panel's rate after frame_rate.c's rate request, whatever it is; from Android 13 also the latch deadline |
| macOS | `CVDisplayLink` on the display under the window | follows the window to another display |
| Windows | the DWM's last vertical blank after each `DwmFlush` | the DWM's timing is the primary display's; on another display at another rate sync stays off |
| Linux, Steam Deck | none yet | the console's clock |

`src/host/display_clock.c` numbers the refreshes (a late callback that missed one counts
two), fits a line through the last 256 and gives the period to a few parts per million and a
refresh time to microseconds, on SDL's clock. It is trusted after 96 refreshes on one
numbering (under a second at 120 Hz) when they sit on the line (RMS distance under 2% of a
refresh), starts again when the rate changes (eight of the last 32 refreshes more than 15% of
one off the numbering, or single steps growing rare: a 120 Hz panel moved to 60), and stops
being trusted half a second after the last refresh it saw (an app sent to the background; a
CVDisplayLink's refresh time is one still to come, so the age is signed).
Where the platform also states the display's rate (not Android, whose stated rate is the one
before the rate request), the two must agree within 0.2%. A lapse while synced keeps the last
refresh, extrapolated, for up to 2 s: the Mac's ProMotion display now and then reports
refreshes up to 2 ms off the grid, and the clock starts again.

## What it changes

`src/host/vi.c`, once a tick, before the game's retrace wait (`display_sync_update`):

- **The field.** With k refreshes in the console's tick (2 at 60 Hz, 4 at 120, 3 at 90, 8 at
  240; 144 and 165 Hz have no whole number and keep the console's clock), a field lasts k/2
  refreshes. That is the host's field clock, or under `--pace` the real time a field of the
  virtual clock takes. Fast-forward divides it as it divides the console's.
- **The phase** (`sync_lock`). Each tick's start is held a set time after a refresh (0.5 ms
  to begin with): an eighth of the error comes off each tick, at most 0.25 ms, so it settles
  within about a second and never moves a tick visibly. Without it the tick would still slide,
  slowly, by whatever the estimate missed. Fast-forward and the spell skip pause it. At the
  game's own 30 pictures a second, where the platform gives the latch deadline, that set time
  is steered (below).
- **The sound.** `skies_ai_host_period` shortens the AI's 5 ms buffer on the host's clock by
  the same ratio; under `--pace` the buffers keep the virtual clock and the pace does it.
  `skies_audio_output_rate` plays the output faster by the ratio, under the queue's own
  0.2% lean, which would otherwise sit at its limit.

Under `--fast` without `--pace` nothing changes and no refresh is timed, so the replay suite
runs as before. Under `--pace` only the real time between ticks moves: the virtual clock, and
every trace a replay compares, is the same.

## Where a picture is shown

At the game's own rate (no `--fps`), a tick's picture is presented when the tick's work is
done, its start plus however long the game took, not at a time of its own. A present queued
after the compositor's latch deadline for a refresh is shown a refresh later. Locked to a
fixed place after a refresh, the presents of a scene whose work time puts them near that
deadline fall either side of it by how long each tick took, and the pictures alternate
between three and five refreshes: judder. Without sync the tick's slow slide against the
refreshes passes the deadline only now and then; a fixed lock can park on it.

On the Odin 3 (2026-12-21) the deadline sat 5.33 ms after each refresh (Choreographer's
earliest frame timeline), and SurfaceFlinger's own times agreed: a picture queued later than
about 5.5 ms into a refresh on the panel's grid was shown a refresh later. In s30's route 299
field the game's work time moved the presents onto it for about 40 seconds.

So `sync_presented` notes when each such present is done, measured from its tick's start
(the lock's own error taken off, so a steer still settling is not counted twice). Every 4
presents it takes the median of the last 16 and, when that puts the tick's place over half a
millisecond from where it should be, moves the place there: the presents are then done half a
refresh and 1.5 ms (`lead`) before the deadline, the farthest they can be from it. The 1.5 ms
is the queue after the present returns (0.5 to 1.5 ms on the Odin 3, joined by time with
SurfaceFlinger's queue times) and the GPU's work (about 1 ms, its ready times). The lock then
carries the tick there at its usual pace, within a few ticks. The first version looked every
31 presents and lagged the work time's swings: route 299 in a full s30 run still had stretches
of a second or two on the deadline (4.7% judder).
`--fps` keeps the fixed place: its pictures are presented at times of their own.

The deadline comes from Android 13's `AChoreographer_postVsyncCallback`. Elsewhere (macOS,
Windows, older Android) no deadline is known and the place stays fixed; the trace still logs
where the presents land.

## Tunables and traces

`SKIES_DISPLAY_SYNC` takes comma-separated settings:

- `offset=<ms>`: how long after a refresh a tick starts (default 0.5).
- `trace=<ticks>`: every that many ticks, logs the timed rate, the refreshes a tick, the field,
  how far the ticks started from their place (mean and worst) and the clock's restarts; the
  refreshes by step, those off the numbering, the single step's range, the fit's RMS and SDL's
  clock against the source's; the field changes, the lock's net move, the game's speed against
  real time beside the speed meant, the sound queue, its playback ratio and the pace's lag.
  With sync off it logs the last four, to set beside a synced run. Synced, it also logs the
  presents at the game's own rate: when they were begun and done after a refresh (circular
  mean), how often they steered the place, the place, and the deadline and when a picture
  queued then is shown.
- `nolock`: the rate without the phase lock.
- `fixed`: keeps the tick's place at `offset`, without steering it from the presents.
- `lead=<ms>`: how long before half a refresh ahead of the deadline the presents are steered to
  (default 1.5).
- `presents`: a log line for each present at the game's rate: when it returned on
  CLOCK_MONOTONIC (SurfaceFlinger's clock), its time after a refresh, the period and the place.
- `off` (or `0`): as `--no-display-sync`.

The log says when sync starts (`display sync: the display refreshes 120.070 times a second,
so the game ticks every 4 refreshes, 0.168% faster than the console, the sound with it`), and
when it stops.

## Checks

- The replay suite (plain, `--merge-draws`, `--fps 120`) runs under `--fast`: nothing it
  compares can move.
- The Android test pass (`tools/android/perfpass.py`) plays under `--fast --pace`, so it
  measures display sync: the judder share on a long stretch (s30) should fall to 0, the
  pictures a second to the panel's own rate, with no new sound gaps.
- On the Mac, `SKIES_DISPLAY_SYNC=trace=300` in a played or paced session shows the lock.
- A long run with `SKIES_AUDIO_TRACE` should show the output neither running dry nor dropping
  frames: the output's rate and the AI's agree.

## Results

Mac (2026-12-21, the built-in 120 Hz display, the opening with sound and a focused window):

- Paced and synced: 120.000 Hz, 4 refreshes a tick, held through the whole run and six of the
  display link's restarts; ticks 0.000-0.29 ms from their place; the game at 1.0005-1.0011 of
  the console's speed (1.0010 meant); the sound queue 30-40 ms; the output ran dry 0 times and
  dropped 0 frames. Without sync: 1.000, 32-60 ms, 0 and 0.
- On the host's clock, synced: ticks within 0.18 ms; the queue 45-67 ms at a ratio of about
  1.0007; 0 and 0. Without sync: about 50 ms; 0 and 0.

Odin 3 Portal (2026-12-21, the panel at 119.85-119.93 Hz, s30 to frame 14700 under `--fast
--pace`, perfpass; judder is the share of pictures off the step):

| Run | Pictures/s | Judder | Route 299 field | Route 13 field | Sound |
| --- | ---: | ---: | ---: | ---: | --- |
| `--fps 60`, main | 59.13 | 0.95% | | 0.04% | |
| `--fps 60`, sync | 59.39 | 0.91% | | 0.02% | 0 dropped |
| 30 pictures, main | 29.97 | 1.52% | 4.94% | 0.91% | |
| 30 pictures, sync with a fixed place | 29.98 | 2.46% | 11.90% | 0.72% | |
| 30 pictures, sync, steered | 29.98 | 0.70% | 2.74% | 0.32% | 0 dry, 0 dropped |

Odin 2 Portal (2026-12-21, the calibrated panel at 120.17-120.25 Hz, s30 to frame 14700):

| Run | Pictures/s | Judder | Route 299 field | Route 13 field | Sound |
| --- | ---: | ---: | ---: | ---: | --- |
| `--fps 60`, main | 59.81 | 0.24% | 0.47% | 0.20% | 0 dry, 0 dropped |
| `--fps 60`, sync | 59.96 | 0.08% | 0.37% | 0.02% | 0 dry, 0 dropped |
| 30 pictures, main | 29.97 | 5.42% | 12.97% | 3.66% | 0 dry, 0 dropped |
| 30 pictures, sync, steered, 0.3% gate | 30.05 | 3.18% | 12.05% | 1.41% | 0 dry, 0 dropped |
| 30 pictures, sync, steered, 0.5%/0.6% gate | 30.06 | 2.24% | 5.17% | 1.56% | none logged |

At 120.24 Hz four refreshes are 0.30% shorter than the console's tick, on the 0.3% gate the
tick check then had: sync dropped out and back three times in the run. The gate is now 0.5%
to start and 0.6% to stay, and held all run. Pictures only the latch moved off the step: main
2.54%, steered 0.59%.

Route 299's field alone (s30 to 3500), two runs each: main 2.6% and 2.9%; a fixed place 8.5%
and 7.2% (4.7% off, 5.8% at 4 ms, 6.9% at 8 ms); steered 2.1% in four runs, then 4.6% and 1.9%
for the final version. Of the pictures off the step there, those whose queue times were 33 ms
apart, so that only the latch moved them: main 0.3-0.7%, a fixed place 4.5-4.7%, steered
0.04-0.35%. The rest, about 8-11% of intervals in every build, follow the game's own uneven
ticks in that field, which no lock can take out.

Before these numbers, three bugs were found and fixed: a refresh time still to come read as a
stale one on the Mac (sync flapped off and on), a re-anchor of `--pace` that put the anchor
after now (the game ran 6-13% fast on the Odin 3 and the sound queue dropped 2,947 frames;
the development notes), and the Mac's ProMotion display link reporting refreshes off the
grid (one fit came out at 120.38 Hz). The replay suite (plain, `--merge-draws`, `--fps 120`)
matched main throughout.
