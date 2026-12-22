# The Android test pass

`tools/android/perfpass.py` plays recorded sessions on an Android handheld in real time and
measures how they play: stalls, judder, the pictures a second, `--fps`'s governor and blending,
sound gaps, heat, clocks, memory and power. It is how problems like the AYN Thor Pro's stutter
on Alfonso's bridge and the half-second stop at the intro logo (itsendymion/skies-eternal#1,
2026-12-17) get found before players reach them. It runs on the Mac, with the devices on USB.

```sh
tools/android/perfpass.py devices                       # serials and which device each is
tools/android/perfpass.py install --device SERIAL       # this checkout, as its own app
tools/android/perfpass.py run --device SERIAL --playlist quick --config fps60
tools/android/perfpass.py status                        # where each device's pass is
tools/android/perfpass.py report build/android-perf/<label>
tools/android/perfpass.py compare build/android-perf/<old>/<device> build/android-perf/<new>/<device>
tools/android/perfpass.py restore --device SERIAL       # the device's settings, after a pass was stopped
```

The pass plays its own app, `io.github.itsendymion.skieseternal.perfpass` ("Skies PERF pass"),
which `install` builds from the checkout and installs beside the player's with
`tools/android/perf_apk.sh` (docs/perf.md, "On Android"), copying the disc and font across. The
player's install, card and settings are left alone, and a release-signed install there is no
obstacle. `--package` (before the command) picks another app.

Run one pass a device, each in its own process (`--device`); a long one detached
(`nohup ... > build/android-perf/<label>-<device>.out 2>&1 &`). A pass that stops picks up
where it was when run again with the same label: sessions with a result are skipped
(`--fresh` runs them again). The label is the checkout's commit unless `--label` says.

## What it plays

The playlists are in `tools/android/perfpass.json`:

| Playlist | What | Real time |
| --- | --- | ---: |
| `smoke` | boot, the intro logo, the start of the opening | 2 min |
| `quick` | the opening to frame 9000 (boot, the logo, Alfonso's bridge, the first battles), the first ship battle and the story after it (`blackbeard-story`), the hideout shop at its torches | 25 min |
| `full` | a play-through: the opening from a new game, then Endymion's sessions 21 to 44 in story order | about 19 h |

An item is a replay-suite session by name (the development notes, `tools/regress/sessions.json`)
or Endymion's play sessions by number (`"play": "21-44"`: `padN.txt`, or `padN-r1.txt` where a
re-timed one exists, `cheatN.txt`, `argsN.txt` and `cardN` from `SKIES_PLAY`). `to` stops at a
frame; `from` runs at full speed up to a frame and in real time after it (`--pace-from`), to
measure one stretch of a long session. Sessions 1 to 20 have no copy of the card they started
from, so the full pass goes from the opening's end straight to session 21.

Each session plays with the settings of a config (`--config`, several comma-separated):
`default` (the Android launcher's defaults: widescreen, fewer draws, 30 pictures a second),
`fps60`, `fps120` and `handheld` (cel shading at 60).

The game runs under `--fast --pace`: its clock is held to real time and the replay is exact,
as when Endymion plays. Two things differ from play on the device. Under `--pace` a frame
waits for the shader pipelines it draws with, where play would draw it without them (so a
compile shows as a stall, and the report says so when the log names it). And the pass
writes its own traces (each frame's time, the player's position), which cost little.

Before the first session, the pass plays the title once and waits for the starter shader
cache to be compiled into the device's own ("shader pipelines compiled" in the log). Right
after an install that takes about a minute (the footer's "Compiling shaders"), and on the
Odin 2 Portal's smoke run (2026-12-17) a session started cold measured it: four stalls of 67 to
87 ms and four times the judder that went away with the cache warm. A session whose log shows
the compile taking over 20 s gets a "cold shader cache" warning.

## What it measures

While a session plays, the pass keeps, in `build/android-perf/<label>/<device>/<session>/<config>/`:

- `frametime.txt` (`--trace-frame-time`): each frame's host time and its own time on the
  game's clock. A **stall** is host time past the game's own time: a frame that waits for a
  load is the game's wait and not counted, one that waits for the host is.
- SurfaceFlinger's present times for the game's layer, read twice a second (it keeps the last
  128): the **pictures a second**, **judder** (pictures shown off the regular step by more than
  half a refresh: 33.3 ms at 30, 16.7 at 60 on the Odins' 120 Hz panels) and **dips** (windows
  of two seconds under 95% of the rate asked for). Stretches where the game itself waits
  (loads, the console's own slowdown) are left out.
- The game's log (`logcat.txt`): the scene, from the cheat engine watching the route and main
  mode words (the same watches as the replay suite); `--pace` falling behind
  (`SKIES_PACE_TRACE`); sound gaps (`SKIES_AUDIO_TRACE`); with `--fps`, whether Android took
  the rate request, the governor dropping pictures, how the in-between pictures were blended
  (0.5 on average when they are blended by their refresh), how many came too late for their
  refresh, and how much of a tick their work took (`SKIES_FPS=stats=150,slow=50`).
- `samples.jsonl`, every 2 s: GPU busy share, clock and its thermal cap, temperatures (GPU,
  CPU, skin), CPU clocks and whether they are capped, the battery's level, temperature and
  power, the game's memory; every 6 s each thread's CPU time; every 10 s Android's thermal
  status.
- `pos.txt` (`--trace-pos`), compared with the recording's `posN.txt`: where the replay left
  what Endymion played (a fix that changes a battle's length moves the pad's later presses;
  regress.md says how to re-time one). What follows still counts for performance.
- A 640-pixel screenshot every two minutes (`shot-*.jpg`), to see the scene a finding names.
  A stall or judder within a second and a half of one is the screenshot's and is left out.

## What it flags

`result.json` holds the numbers and the findings, `report.md` says them, and the run's
`report.md` (written at the end, or by `report`) has a line a session and every fail. Each
finding names its frame, how far into the session, the scene and the nearest screenshot.

| Finding | Warn | Fail |
| --- | --- | --- |
| stall (beyond the game's own frame) | 50 ms | 150 ms |
| judder (share of pictures off the step, a scene over 5 s) | 2% | 5% |
| rate dip (under 95% of the asked rate) | any | 10 s or longer |
| the game's speed in a scene | under 98% | under 93% |
| `--fps`: governor dropped pictures | | any |
| `--fps`: in-between blend off 0.5 | 0.02 | 0.05 |
| `--fps`: in-between pictures too late | 0.5% | 2% |
| `--fps`: a tick's work for its pictures | half a tick | 80% |
| `--fps`: Android didn't take the rate request | yes | |
| sound gaps | 1 | 5 |
| Android's thermal status | 2 (moderate) | 4 (critical) |
| GPU temperature | 85 C | 95 C |
| memory (resident) | 1,500 MB | 2,500 MB |
| memory growth over the session | 200 MB | 500 MB |
| the game crashed or stopped early | | yes |
| the replay left the recording | yes | |
| device clocks: the session began at CPU caps the device doesn't normally have | yes | |

The levels are in `perfpass.json` (`thresholds`); a device's own go under `devices`.
`report --reanalyse` reads the raw files again after a change. The two fixes of 2026-12-17 set
the scale: the intro logo stopped the screen for 488 ms (a stall), and on the bridge at 60
the in-between pictures were blended at 0.56 on average and up to 0.76 (an uneven blend), with
a tick's work at 17 ms of 33 (half a tick).

`compare` takes two runs of a device and lists, for each session they share, what got worse:
judder share up 1 point, the 99th percentile interval up 4 ms, GPU busy up 8 points, the GPU 4 C
hotter, 100 MB more memory, the tick's work 2 ms longer, the worst stall 50 ms longer, or a
fail the old run didn't have. It exits 1 if anything did.

## Looking after the device

- It changes three settings and puts them back at the end (or with `restore`, from
  `device-state.json`, if it was stopped): stay awake while plugged in, the screen timeout
  (30 minutes) and the media volume (down to 1; `--loud` leaves it).
  Stop a pass with `kill <pid>` (or Ctrl-C): either stops the game and puts the settings
  back before it exits, also when it was started in the background.
- It never uninstalls an app: that deletes the app's folder, the disc and textures with it.
- Each session plays a copy of its card, pushed to `files/perfpass/<session>` and deleted
  after; the player's card is never written.
- Before each session it waits for a battery under 25% to charge back to 60%, and for the GPU
  to cool to 45 C (at most ten minutes), so heat from one session doesn't count against the
  next. The Odins take more than a USB port gives under load.
- It records the installed APK's hash with each session, so a build installed by something
  else in the middle of a pass shows.
- Disc and font: the first disc image in the app's folder and `font_western.bin` there.
- The AYN Odin 3 Portal's firmware keeps only error and fatal lines from apps in the system
  log (every saved Odin 3 log since 2026-12-10 has none of the port's info lines, and
  `log.tag` properties and a reboot don't change it). The pass reads the game's info lines,
  so on that device it starts the game with `SKIES_LOG_AS_ERROR=1`, which writes every line
  at error priority with its own level first (`[INFO] ...`); `perfpass.json`'s `devices`
  entry says so. The pass's own marks are written at error priority everywhere.
- A USB drop doesn't end a session. The Odin 3 Portal's link drops for 2 to 20 s about two
  minutes into a run (2026-12-17) while the game plays on: the pass waits up to ten minutes
  for the device, reopens its log, shells and present reader, and carries on. The reopened log
  starts again from the top of the device's buffer, so what happened while the link was down
  is still read (once: the analysis drops the repeated lines). Each drop is in `meta.json`
  (`link_drops`: when, at about which frame, for how long) and the session gets a "link drops"
  warning; a session whose device didn't come back fails "link lost" at the frame it reached,
  and the next `run` with the same label plays it again. The setup around a session (the disc
  check, the push, the game's start) waits out a drop the same way.
- It copies a card by making each of its folders with the shell first and pushing the files
  into them: the Odin 2 Portal refuses `adb push` making folders under the app's folder
  ("secure_mkdirs failed").
- Every 10 s it checks the game still has the screen. Another app in front (another tool
  launching the player's install on the same device, 2026-12-18) fails the session
  "interrupted", and the next `run` plays it again. One device, one tool at a time.
- A session that read no presented pictures gets a "no presents" warning listing the layers
  SurfaceFlinger named for the game, so a layer name a newer Android changed shows. Android 15
  lists each layer as `RequestedLayerState{<name> parentId=N}` and `--latency` answers that
  wrapper with zeros; the pass reads the name inside it (the `(BLAST)` one, with its `#id`).
- `--shots N` spaces the screenshots N seconds apart, and `--shots 0` takes none (not even
  after a stall). On the Odin 3 Portal the one drop of a run where the shots were otherwise
  clean came in the middle of one (`exec-out screencap -p`, about 6 MB of PNG over USB).
  Behind the Mac's second hub its link was reset 26 times in the first 7 minutes of the full
  pass (2026-12-18), nearly every time while a screenshot crossed it: its `devices` entry in
  `perfpass.json` turns the shots off there (`care`), and the kernel log (`dmesg`: dwc3
  `request ... was not queued to ep0out`, then the PHY's 2, 100, 500 mA steps) shows the
  reset coming from the host's side.
- It notes the device's fan mode, performance mode and clock floors with each session: the
  Odin 3 in Standard mode with the Smart fan moves its floors on its own (docs/perf.md).
- A **device clocks** warning means the session began at other CPU caps than the device's
  normal ones (`cpu_caps_mhz` in its `devices` thresholds). Compare such a session only with
  others at the same caps (the development notes, the Odin 2 Portal on 2026-12-21).

## Between releases

A release doesn't wait for a pass, only for a smoke test of its APK (Endymion, 2026-12-20; [release.md](release.md)). Now and then,
run `quick` at `default` and `fps60` on the Odin 2 Portal (the Snapdragon 8 Gen 2 of the AYN Thor
Pro) and the Odin 3 Portal, and `compare` each with the last release's run, to catch frame rate
and frame pacing problems. Run `full` when there is a day for it, after a change to the renderer,
`--fps`, aurora or the game's pacing.
