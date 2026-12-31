# High frame rate (`--fps`)

`--fps <n>` shows up to n pictures a second where the game draws 30: 60 or 120 on most
displays, 90 on a Steam Deck OLED. The game itself still runs exactly as on the console,
29.97 ticks a second.
Between two ticks the port redraws the latest tick several times, moving the camera,
models, colours and scrolling textures part of the way from the tick before. How it
works, and the measurements behind this page, are in
the development notes.

```sh
skies-eternal --disc <disc> --fps 120
```

`--fps display` picks n from the display's refresh rate (the launcher's "Match the
display"): the refresh over 29.97 a tick, rounded down within 5%, so 60 Hz shows 60, 144 Hz
and 165 Hz 150, 240 Hz 240 ([graphics-options.md](graphics-options.md)).

`--fps-lead <n>` is the same feature with the extra pictures ahead of the game instead of
behind it ([below](#--fps-lead-pictures-ahead-of-the-tick)). Use one or the other.

## Caveats

These are the things a player could notice, and the reason for each.

### It is smoother, not faster

- **The game still thinks 30 times a second.** Controls are read, characters decide and
  the game's state moves on 30 times a second, as on the console. The extra pictures
  only show the moments in between, so the game looks smoother but does not respond any
  faster. Making the game itself run at 60 or 120 is a separate, much larger project
  (the development notes).
- **About 33 ms of extra delay.** An in-between picture needs the tick it leads to, so
  everything is shown one tick (a thirtieth of a second) later than without `--fps`.
  Most players won't feel it; anyone sensitive to input lag can use `--fps-lead`
  instead, which shows the pictures ahead of the tick (below), or leave both off.

### Some things still move at 30

- **Flipbook animation:** fire, smoke, some effects and some water (Crescent Isle's
  shore) are a series of drawn frames, many of which the game changes only every 2 to 4
  ticks, as on the console. There is no in-between frame to show. An experiment cross-fades glowing (additive) flipbooks such as sparkles from one
  frame to the next: `SKIES_FPS=crossfade=1`. It is off by default, because where many
  identical particles are drawn together it can fade one particle's frame into its
  neighbour's.
- **Text typing out:** one letter a tick is the game's typing speed, not a stutter.
- **The battle bar's lists** go a whole row at a time, so they are shown as each tick has them.
- **Sudden changes** such as a flash, a switch of colour or a texture jumping to another
  frame are shown as they are, not blended, since a blend would smear them.

### Some ticks are shown at 30

The port shows a tick as it is, with no pictures in between, whenever blending could
show something wrong:

- **Camera cuts.** Blending across a cut would smear the old scene into the new one, so
  the tick of a cut is shown once. That is the right picture; nobody sees a cut move.
- **When something in an in-between picture needs a shader that is still being built,** the
  first time a machine meets it. The picture before stays on the screen instead of one with
  the clouds or a spell's glow missing. The game's own pictures still come, so motion drops to
  30 for a moment. After 10 seconds in a row the in-between pictures are shown as they are, so
  a shader that never gets ready can't hold them back for good. Under `--fast` without
  `--pace` none is held.
- **When the game frees a great deal of memory the tick drew from** (more than 512 blocks or
  16 MB, a change of scene). Up to that the port keeps a copy of what the tick drew from, and
  the in-between pictures are drawn from the copy. Before 2026-12-22 any tick whose freed
  memory the game had used again was shown at 30, though in the scenes measured its pictures
  would have been right; that was most of the judder left on the Odin 2 Portal (the development notes, "Frees").
- **The first frame of a screen copy effect** (the battle-start swirl, the underwater
  ripple in the diving suit's halls). The in-between pictures repeat the copy, but the
  tick that starts the effect, and any tick that copies onto a picture it has just drawn
  from, is shown once.
- **When the game itself slows down.** A tick that takes longer than a thirtieth of a
  second holds its last picture until the next tick, as it would without `--fps`.

### Rare odd pixels

Each draw in a tick is paired with the same draw in the tick before. Where the game
draws many identical pieces close together, a pairing can occasionally be wrong for one
in-between picture: a few dozen stray pixels, usually at the screen's edges in fast
motion. Measured at 12 to 64 pixels a picture in towns, battles and the world map, out
of millions.

### Displays and machines

- **Pick the rate your display refreshes at.** The rate is rounded to a whole number of
  pictures a tick (2 for 60, 3 for 90, 4 for 120, 5 for 144 or 150). On a display whose refresh
  isn't a multiple of 30, pictures can't line up evenly with the refresh, and motion
  judders a little.
- **On the Mac each picture waits for the display's refresh** (Metal has no mode that
  neither waits nor tears; `vsync_wanted` in `src/app/main.c`), so a rate above the
  display's shows no more pictures and a late picture waits for the next refresh. On the
  M5 Pro at 120 Hz in full screen, `--fps 120` showed 3.94 pictures a tick (3.95 without
  the wait) on a clear screen, fewer with other windows over the game.
- **It costs more.** Each tick is drawn once more than the pictures shown (5 times for
  4 pictures). On an M5 Pro a picture costs 1 to 3.5 ms on average of the 8.3 ms a
  120 Hz refresh allows, more in busy battles. Slower graphics or a laptop on battery may not keep up, and power use rises.
- **It never slows the game.** Each picture waits for the GPU, and they are made while
  the game waits for its next tick, so a GPU that can't make them in time would hold the
  game back, and its sound with it (made in step with the game, it runs dry and
  crackles). When 20 of the last 30 ticks come more than 6% late, or make their
  in-between pictures too late for their own refresh (more than one refresh after the
  picture's place in the tick, or not at all), and the game ran more than 3% slow over them or half of
  them lost pictures, the port makes one picture a tick fewer,
  down to none extra (the ticks shown as they are), and logs how many ticks were of each
  kind and the game's speed; after 10 seconds of ticks on time it tries one more, waiting
  twice as long each time that fails (at most 2 minutes). Where the count had held for more than
  10 seconds before, only the view of the moment was too much, and it tries again after 2. `SKIES_FPS=govern=0` turns this
  off. A tick whose pictures miss their refresh keeps time, so before 2026-12-17 the
  governor never saw it: it showed fewer pictures than asked, unevenly.
  Late ticks alone don't count since 2026-12-30: after two or three of 35 to 40 ms a tick leaves its extra picture out,
  is over in 19 and the game is on time again. An Odin 2 in a storm's flight with every look on (`--fps 60`) went down to 30 for that
  five times in 90 seconds, at 99 to 101% speed and with 4 to 9 of 30 pictures lost: 43 shown a second, where
  `govern=0` showed 54 (standing at (1400, 1365) 38 and 50). Now it shows 58 there and 56 standing, more than `govern=0`, whose clouds are never
  marched coarser, and evenly: 97% and 92% of the pictures one refresh after the last, for 61% before (Android's display times, 92c2dc95). Ten minutes
  standing kept 55 to 56 a second at 680 MHz and 61 to 63 °C. At `--fps 120`, too much for it, it goes down to two a tick in 2 seconds, as before, and
  stays there. An Odin 3 shows 60 and 120 as before. `SKIES_FPS=strict=1` is the old way, to compare, and
  `governlog=N` logs the first N ticks after each change.
  With the weather the clouds give way first: when 8 of the last 30 ticks are late, their march
  goes from 140 lines to 120, then to 100, on a handheld, and by eighths down to half its lines on a computer, and back once
  5 seconds of ticks kept time (`ease_clouds`; not with `govern=0`, so a forced picture's time is always that of all the lines).
  They don't go back up in the 150 ticks after a try for one more picture, which would then fail on the two together.
  Clouds without the weather do too, a handheld's from 360 lines down to 154. Without `--fps` the clouds give way when the last 30 ticks
  took more than 5% too long together (`skies_frame_rate_plain_tick`).
  With the pictures ahead of the tick (`--fps-lead`, `--quick-controls`) the places count
  from the tick's first picture, which has to wait for the tick to be drawn. Counted from
  the tick's start, that one was late in every tick at 120 on an Odin 3 Portal, and the
  governor halved the pictures of a game that was showing them evenly (2026-12-23).
  On the Odin 2 Portal with cel shading, bump maps and the HD pack, a picture took
  17.7 ms of GPU at 1080p, and `--fps 120` ran the game at 53% speed before this
  (2026-11-23).
- **A heavy scene moves to the fast cores on Android.** Where a device has two or more cores at
  least a fifth faster than the rest (the AYN Odin 3), the game's thread and the one that decodes
  its drawing go there while a tick's pictures take 18 ms of work or more, and leave once they
  have taken 14 ms or less for two seconds. Android does not do it by itself, as neither thread
  fills a slower core (docs/perf.md, "The Odin 3's fast cores"). `SKIES_FAST_CORES=0` leaves the
  cores to Android.
- **The sound keeps flowing while the pictures are made.** The game's sound frames are
  handed out on the game thread (docs/audio.md, "The game thread hands out each frame"), and
  the end of a tick (closing its stream, ending its frame hidden) is followed by the
  in-between picture. On Alfonso's bridge at 60 on the Odin 2 Portal that took 22 ms with
  nothing handed out. The sound's catch-up limit was then 20 ms, so 9% of the sound frames
  were dropped and the sound crackled while the game kept time. Since 2026-12-18 the
  retrace poll hands them out between the tick's end and its picture, and the limit is
  40 ms.
- **Pictures beyond the display's refresh are dropped.** Every picture's present waits
  for a refresh, so asking for more than the display shows slows the game too: on a
  desktop the port lowers the rate to the display's refresh at startup. On Android it
  asks the system for the chosen rate instead (Android may otherwise show an app at 60
  on a 120 Hz panel), and the governor above covers a request that isn't granted.
- **Where the display shows one picture a refresh, a picture is blended by its refresh.**
  An in-between picture is made once the tick's own work is done (closing its stream and
  pairing its draws), and in a busy scene on a handheld that work alone can take half a
  tick. Blended by the time it was made, such a picture shows the scene further on than
  where the display shows it: on Alfonso's bridge at 60 on the Odin 2 Portal the tick's
  work took 17 ms, the pictures were finished 8 and 25 ms apart, and the in-between one
  was blended at 0.56 on average and up to 0.76, while Android showed every picture
  16.8 ms apart, so motion stepped a little long, then short (issue 1, an AYN Thor Pro,
  2026-12-17). When Android takes the rate request, it shows the pictures evenly (on the
  Odin's 120 Hz panel, every other refresh), so the port blends picture k of n at k/n.
  Elsewhere it still blends by the time made, which is when a display that shows a
  picture as it comes sees it. Where Android isn't asked (`SKIES_FPS=askrate=0`), the
  Odin shows the bridge's pictures at the next 120 Hz refresh, and about a quarter of
  them come 8 or 25 ms apart: the tick's own work still makes them unevenly, which
  blending can't fix.
  `SKIES_FPS=slots=1` or `slots=0` picks one.
- If the window is minimized or paused, no pictures are made.
- **`--merge-draws` (Graphics: Fewer draws) is what makes 120 reachable on a handheld.**
  The game sends a busy village as about 3,000 draws of ten vertices, because it
  invalidates the vertex cache before every primitive and points each one at a texture
  coordinate array of its own; on a tile-based GPU every draw is paid for in the binning
  pass and again in every bin. With the option, aurora carries those small arrays in the
  vertex stream and merges the draws that then share state: about 440 draws. On the Odin
  2 Portal (governor off, 680 MHz) the village with cel shading went from 13.7 to 5.6 ms of
  GPU a picture, and `--fps 120` holds 111 to 113 pictures a second with cel shading,
  alone or with bump maps and the HD pack (2026-11-23). It is on by default on Android
  (`--no-merge-draws` turns it off, [android.md](android.md) "Defaults") and off elsewhere
  because the pictures are not byte-identical: where a merged triangle meets an earlier
  one, the GPU can shade fragments of both in one 2x2 quad, so the texture's level of
  detail along that edge comes out slightly different (aurora's
  `aurora_gx_merge_small_draws`; `AURORA_MERGE_SMALL_DRAWS=1` does the same).

### Other options

- **`--fast` without `--pace`** (scripted runs) turns it off: there is no real time to
  put pictures in.
- `--bloom` and `--cel-shade` (outlines and light bands) work with it: the glow and the
  lines are drawn again over every in-between picture.
- **Captures (`--capture`)** save each tick's own frame as before, and the in-between
  pictures beside it (`frame_<tick>_<k>.png`). A capture makes its tick late, so capture
  runs set `SKIES_FPS=fixed=1` to make every picture anyway.
  `SKIES_CAPTURE=pictures` saves only the in-between pictures: the tick's own frame is
  never shown (the last picture, at blend 1, is), so aurora skips drawing it unless
  something reads it back, and capturing it would draw it again.

## `--fps-lead`: pictures ahead of the tick

```sh
skies-eternal --disc <disc> --fps-lead 120
```

`--fps` makes its in-between pictures from the last two ticks, so it can only show where
things were: every tick appears about a tick (33 ms) after the game computed it.
`--fps-lead` shows each tick as soon as it is drawn and makes the pictures after it by
carrying the camera, models and scrolling textures on in the direction they were moving
(extrapolating). Nothing waits for the next tick, so the delay `--fps` adds is gone. The
game itself is untouched, as with `--fps`: it still reads the controls 30 times a second.

What is different from `--fps`:

- **A guess can overshoot for one tick.** When something stops, starts or turns sharply,
  the pictures after the tick still carry it on the way it was going, by up to three
  quarters of a tick's movement at 120 fps, and the next tick puts it back. Vyse stopping
  short, the camera ending a swing, a battle character landing a jump.
- **Colours and fades keep `--fps`'s timing.** A fade that guessed ahead could flash
  past its end, so colours, fog and fades are blended between the last two ticks as
  `--fps` does, a tick behind the motion. Nobody sees a fade 33 ms late.
- **Everything in "Some things still move at 30" and "Some ticks are shown at 30" above
  applies as it is.** Cuts, flips of colour, flipbooks and text are shown as the tick has
  them.

`SKIES_FPS=lead=<0..1>` sets how far ahead: 1 (the default) shows each tick the moment it
is drawn; 0.5 shows pictures half a tick ahead of `--fps`'s, halving both the delay and the
overshoot; 0 is `--fps`'s timing. The other tunables below work with either option.

### What it costs and buys, measured

On the Mac (120 Hz display, 2026-11-15, on the s35 sail replay while the machine was busy
with other builds). Delay is from the tick that read the controls to the first picture
showing its result, averaged over 300 ticks (`SKIES_LATENCY`, below):

| | first picture showing the tick | whole tick shown |
|---|---|---|
| no option (30 fps) | 34.6 ms | 34.6 ms |
| `--fps 120` | 13.2 ms (a blend of it) | 34.1 ms |
| `--fps-lead 120` | 12.4 ms | 12.4 ms (17 ms at worst) |

Overshoot, as stray pixels a picture (a pixel is stray when a channel lies more than 64
levels outside the range between the two ticks around the picture, at 2560×1920; mean over
49 ticks with `fixed=1`). This counts about 50 times what the method in
the development notes count, so compare columns only:

| stretch | `--fps` | `--fps-lead` (lead=1) | lead=0.5 |
|---|---|---|---|
| hideout, standing | 5,292 | 5,342 | |
| hideout, walking | 17,199 | 18,412 | |
| world map, sailing | 1,487 | 1,838 | 1,536 |
| battle | 2,625 | 9,130 | 3,568 |

Walking and sailing barely change: their motion is steady, so a guess lands where the
next tick does. Battles are where the guess pays: camera sweeps that slow to a stop, and
effects that turn, carry on past where the next tick puts them (the worst is a battle
spell's scrolling smoke, carried on past the tick where it slows). lead=0.5 takes most of
that back for half the gain in delay. Both options showed 99% of their pictures on time
over the same sail.

`SKIES_LATENCY=<ticks>` logs, every this many ticks, the delay from the tick that read the
controls to the first picture showing it and to the picture showing all of it, average
and worst.

## `--quick-controls`: the stick between ticks

With `--fps` or `--fps-lead`, the ship on the world map, Vyse on foot and the camera behind them answer
the stick between the game's ticks, instead of at the next one (the launcher's "Quicker controls"). It is
`--fps-lead` with `SKIES_FPS=live=1`, and the development notes, "The next
tick, early", says how it works and what was measured. The game plays the same. Everything
the player does not steer is carried on as `--fps-lead` does, so it can overshoot for a tick.

To compare, the cheats menu's Tools page (L + R + Start, then Y) has a line for it: off, the pictures
are as `--fps` (or `--fps-lead`) alone shows them. The line is there only with the option.

## Stretched time (`SKIES_STRETCH`)

The game's steps and the picture run apart: `--fps` shows it a thirtieth of a second at a time, and
`SKIES_STRETCH` for as long as it likes. From a frame on, each step of the game takes longer than the
one before, down to a standstill, and then they quicken again, while pictures come at a steady rate
under a camera that circles the scene. While a step is held the game waits inside
VIWaitForRetrace, so none of its code runs; every picture is the kept tick drawn again, between
the step before it and itself. It was written for the 2.0 video:

    SKIES_FPS=govern=0 SKIES_STRETCH="at=28910,lead=1.3,hold=2.3,tail=0.6,turn=70,ahead=48,right=18,above=-3,centre=1,closer=14,log=/tmp/stretch.csv" \
        skies-eternal <disc> --fps 120 ...

The settings are at the top of `src/features/graphics/stretch.cpp`. `log=` writes, for each picture, how
many steps and pictures there have been, and how many of each came in the last second; `film=<folder>` saves
every picture and counts time in pictures, however long each takes (works under `--fast`).

This is no slow motion for play: the sound runs on, and the game sees no controller while a step is
held. A live battle's ring has its own ([live-battles.md](live-battles.md#slow-time)).

## Tunables

`SKIES_FPS="name=value,..."` adjusts the blending for testing; the defaults are meant
for play. `slow=<ms>` logs each tick whose work for its pictures took longer than that,
and `from=<tick>` makes no pictures before that tick; the replay suite's high frame rate
record uses both. `slots=0` blends every
in-between picture by the time it was made, as before 2026-12-17, where Android would
blend it by its refresh ("Displays and machines" above), and `askrate=0` doesn't ask
Android for the rate, to see what a device that ignores the request shows. `blend=0` turns blending off (every picture is the tick itself, exactly as
without `--fps`), which is how a suspected `--fps` glitch can be checked. The full list
is in the development notes and
`src/features/graphics/frame_rate.c`.
