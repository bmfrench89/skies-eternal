# Handoff: where the fork stands, and what is next

Written 2027-01-02, on the PC with the Thor plugged in. For whoever takes over: the owner, or the next
Claude session. Replace it at the end of each session rather than adding to it.

**In one line:** the second screen is out in upstream's v2.4.0 ([#8](https://github.com/itsendymion/skies-eternal/pull/8)), and the
first fault a player reported, enemies' portraits too small for their rings, is mended in both trees with what a test of the whole
second screen showed after it, and waits for Endymion as [#13](https://github.com/itsendymion/skies-eternal/pull/13);
the two big mods still wait for a person's hand, eye and ear: the Twin Dragon Pagoda (version 27) and the Crewless Ship (version 3).

## Start here

Open a session in the PC's `skies-eternal` folder, the only one there is, and say "Read HANDOFF.md, then continue". The branch is
`claude/youthful-thompson-44cfej`.

The Thor's builds are made in WSL (Ubuntu-22.04, `~/se`), not in the Windows folder: the key there is the one that signed the test
app, and Android updates an app in place only with the same key. `~/se` takes its commits from the Windows folder.

```sh
cmake --build --preset android-arm64-release
python3 tools/android/pipeline_seed.py install
gradle -p platforms/android assembleDebug -PskiesNativeBuildDir=$PWD/build/android-arm64-release
adb install -r platforms/android/app/build/outputs/apk/debug/app-debug.apk
```

That is `io.github.bmfrench89.skieseternal.dev`, with a folder and saves of its own. Update the played app only once the owner says
so. The second screen is off by default: Graphics, "Second screen", or `--companion` in a scripted run.

## Where the work is

| What | Where |
| --- | --- |
| The live project | `bmfrench89/skies-eternal`, branch **`claude/youthful-thompson-44cfej`** |
| The second screen's fixes for upstream | branch **`pr/second-screen-portraits`**: five commits on upstream's v2.4.0, open as [#13](https://github.com/itsendymion/skies-eternal/pull/13) since 2027-01-02 |
| Done with | `pr/second-screen` (in v2.4.0) and `pr/battle-start-race` (v2.4.0 has the same line of its own) |
| The renderer, a submodule | `bmfrench89/aurora`, branch `claude/sharp-lamport-ga46rb`, commit `297efa9` |
| Frozen, an archive | `bmfrench89/skiesofarcadiadecomp`. Leave it alone |

**The fork's `main` holds none of this.** It is still upstream's code of 2026-12-16. Everything of the fork's own is on the first
branch above. Its base is upstream's v2.0.1, and upstream is at v2.4.0 now. A trial merge with v2.0.3 conflicted in
`docs/routes.md`, the renderer's commit, and five files of the battle and the pilot (`battle_driver.c`, `battle_watch.c`, `pilot.c`,
`battle_access.c` and its header). It was not kept, and nothing later has been tried.

## What upstream's owner asked for (2026-12-28)

Endymion would take the fork's work in several pull requests against upstream's `main`, each about one thing:

1. the second screen, as an option that is off by default;
2. the fixes for battles that stand still;
3. what the new mods need from the port;
4. then the mods. Whether they ship with the game or are downloads of their own is not decided.

Endymion works in a private repository, brings a change in with its author named, and it goes out with the next release. The first,
the second screen, went out with v2.4.0 on 2027-01-02: #8 reads "closed" there, since it was brought in by hand. The others are
not open.

## What the last session did

1. **Saw the second screen on the Thor**, the fork's build and the pull request's on v2.3.0: the sky, a landing, a dungeon, three
   story battles, ship battles, the results, the tabs, both papers, the buttons, leaving and coming back, sleep and wake.
2. **Mended what that showed:** a second ship battle in one session stopped the game; the ship's heading before it has moved; an
   empty chart while a battle's results show; the heading naming the place flown from; two regions' names on each other; and a page of
   a game nobody had loaded, through the title's intro (now the logbook's cover).
3. **Checked the chart against the game's own map screen**, with two opposite patterns of explored squares set by a cheat file.
4. **Measured it:** 59.6 and 59.7 pictures a second with it, 59.8 without ([docs/companion.md](docs/companion.md)).
5. **Found a rare stop that is upstream's:** the battle-start capture uploads a texture while the FIFO's thread changes passes. Mended
   here (`src/sdk/gx_copy.cpp`) and on a branch of its own.
6. **Put screenshots in the second screen's page**, for the people who play ([docs/companion.md](docs/companion.md)), from the Thor.
7. **Mended Endymion's three points about the second screen**, each seen on the Thor: only a built-in screen is used (tried with a
   simulated external display, not a real television); no work is done without one (0.5 µs a frame, from 152); and a save state's
   load drops what was remembered of the game's memory. That last one was a real crash: a state saved without the option as a room
   changed, then loaded with it.
8. **Found a fault of upstream's on the Thor:** after a sleep and a wake the top screen sometimes stays black. Plain v2.3.0 did it
   on the second wake of two. Not looked into, and told only in a line of the pull request.
9. **Mended the enemies' portraits** (2027-01-02, reported on Discord): a common enemy's fills 24x24 of its 32x32 corner of the
   name tag, and the whole corner was drawn. Measured on the US disc's 177 tags: 120 common enemies and one boss are 24x24, the
   party and the other bosses 32x32. Seen on the Thor in two battles, and the docs' picture of a battle was taken again.
   A state loaded into a battle had also lost the place's name in the heading: it is part of the state now, seen there too.
   **The black top screen after a wake** (8) did not come in six sleeps and wakes of six on v2.4.0.
10. **Tested the whole second screen on the Thor** (2027-01-02), with a build that logs what the page is told: every different
   line-up of the disc's story battles against the disc's own table, the 62 ship battles that can be played, 64 rooms, 14 saves, a
   new game's opening, the ending, a game over, save states, the buttons. What it showed, mended in both trees:
   - in a battle the page read the saved records, which change only as a battle is won or left, so MP, falls and statuses stood still;
   - a lost battle's page, the game over and the title's scenes showed the party as it was before;
   - **the heading on foot named the last save point used**, not the room. It now uses a save state's name for it
     (`skies_state_area`). The save location, `script_byte_variables[0x2C]`, is no good for that: only a used save point sets it;
   - in the Dark Rift and the other skies the ship jumped on the chart;
   - small things on the page: "0 / 0", a "Weakened" tag, the "Next level" number, and the page over a game on the bottom screen.
   The made-up game's test had not run since ce548ff, for want of a second screen. It runs again and holds these cases.
   Crashes met that are not the second screen's: the disc's event battles 250 to 255 are empty rows; ship battles 504, 510, 570 and
   571 lack a file ([docs/bot.md](docs/bot.md)); and the pilot's jump to another ship battle right after 540 or 541 meets a
   sonar map that is being freed (after 540 with the second screen off too). After a game over the app closes, as upstream has it.
   In the Sky Sanctum one line of text runs past the picture's right edge ("humming with old Moon Stone power"). Not mended.
11. **One folder on the PC.** `skies-eternal-v2` was a second working copy (a git worktree) of the same repository, made for the v2.0.0
   merge. All its commits are on GitHub. If it is still there, close what has it open, then run
   `git worktree remove --force ../skies-eternal-v2` in `skies-eternal`.

**Last checked** 2027-01-02, on both trees as they are now: `tools/checks.sh` passed, the arm64 build of the portraits' branch was
made, and the preview tool drew every page. One step fails on the PC for upstream's v2.4.0, "The Android log": its crash report
test finds no stack on Ubuntu 22.04. Its `--game` part needs Python 3.11, a newer C++ library and a
virtual display, which the PC's Ubuntu 22.04 lacks. It passed there with stand-ins for them, kept outside the repository. On 24.04
it runs as `tools/bench/setup.sh` sets it up.

**Not seen yet:** other discs and languages on the second screen, and the Chinese translation with it. What the Thor has played of the
mods is at the end of [the Crewless Ship's page](docs/crewless-ship.md) and in [docs/twin-dragon-pagoda.md](docs/twin-dragon-pagoda.md).
Language mods, and a New Game+ played on, are still to be tried there.

## What only the owner can do

Say whether the second screen is right (is the text large enough at arm's length, is every button easy to hit?), and play the mods.
The pilot walks, fights and reads, but it does not judge:

- whether the lightning bridge and the wind are fair to a hand on the stick;
- whether the sounds fit. They were picked by number and nobody has heard them;
- whether the twins are right now. The owner found them too tough, and version 27 brings them to about a quarter above a story boss;
- how large the pagoda looks beside the Delphinus, and whether the camera is squeezed near the walls of the small rooms h, x and y.

## Next

**The pull requests**, each on the owner's word: the second screen's fixes are open (#13), and the fixes for
battles that stand still come next. What is the fork's alone stays out of upstream's
second screen (`skies_mod_place`, `skies_mod_notes` and the notes on the page, and the `--game` part of the preview). A fault mended in one of
the two trees has to be mended in the other.

Then the owner's own play, from the test saves: the Twin Dragon Pagoda, then the Crewless Ship. Their list comes before anything new
there, and the strength of the bosses above all.

Ideas that wait: a map of the pagoda on the second screen, a name for the island on the map screen (its names are a table of 29
places in the program), and a build for Windows, which nobody has tried with these mods yet.

## Working here

```sh
tools/bench/setup.sh blender android            # a bare Ubuntu 24.04, as root
export PATH=$PWD/../skies-tools/python/bin:$PATH
python3 tools/bench/bench.py build              # then room, sky, fight: docs/offline-bench.md
python3 tools/bench/checks.py                   # tools/checks.sh in three lanes, about 2 minutes
python3 tools/bench/checks.py --builds          # and both builds and both Blenders, up to 6 more
python3 tools/mods/twin_dragon_pagoda/fight_model.py 38 heal2 200
python3 tools/android/companion_preview/preview.py --game    # the second screen's pages, half a minute
```

The rhythm so far: the owner says "Continue", one piece is built, looked at in the bench, checked and
pushed, a short film is sent (the bench's pictures, put together with ffmpeg), and the report ends with
what is next.

### Rules that stand

- **No game data in any repository.** Nothing from the disc: no file, table, text, picture or sound,
  whole or in part. The fork is public. Screenshots in the docs are the exception: the owner asked for them, and upstream's
  `CONTRIBUTING.md` allows them.
- **Commits and pushes to the owner's two forks are fine** without asking, on this session's branch.
  Never to `main`, `fork/*`, `wip/*` or anyone else's repository.
- **Nothing goes upstream:** no pull request, issue or comment on `itsendymion`'s repositories. Taking
  upstream's improvements in is welcome. No pull request in the fork either unless it is asked for. (The pull requests that
  Endymion asked for are the owner's to call: each waits for their word.)
- **On the Thor:** no root and nothing through its root service, "Install unknown apps" stays off, the
  media volume at 0, frame generation off. Never uninstall an app to install over it, never touch the
  real card, and close the game before a session ends. Any other downloaded program needs the owner's
  word first. The device's serial and the PC's paths are in the notes on the PC.
- **Never say that something was seen on the Thor or with the disc when it was not.** The bench's
  pictures are the bench's.

### Things that cost time once

- **A file pushed to the app's folder on the Thor needs `chmod 660`**, or the game says there is no memory card. A save keeps the name
  it was made with: renamed, it is ignored.
- **Upstream's build can't load the fork's mods.** In the test app, run it with `--no-scripts`.
- The pilot's `fight N STAGE` wants a formation the map has; over the open sky there is none and the game stops. Story battles work
  anywhere: `fight 65 68 event`, `fight 23 69 event`, `fight 38 67 event`.
- `adb shell input gamepad keyevent BUTTON_Y` opens the map screen in flight, once the picture has faded in.
- A button sent that way lasts only a moment, and the message about rumble in a new game misses it. `--press` with
  `tools/routes/opening-antonio.txt` and an empty card goes through the whole opening.
- **Give a test card story flags that go together.** With 0x209 set and 0x17B not, the world map's script stands still and
  the ship can land nowhere. That looked like a fault of the port and was not.
- **Bump `version:` in the mod's `mod.txt` with every push that changes its folder** (next: the pagoda 28, the Crewless Ship 4). The
  device installs a bundled mod again only when that number changes.
- The room scripts and `names/files.lua` are written by `gen_rooms.py`, the models and rooms by the
  `build_*.py` beside it. Change the generator and run it, never what it wrote.
- Never two builds of `build/linux-x64-release` at once. `checks.py --builds` is one.
- Picture names must differ over all the bundled mods. `mod_models_tests` checks it.
- The game's sources (`src/game`) take no `<string.h>` or `<stdint.h>`. The fork marks what it adds there
  with a comment that begins with "skies:".
- A float is never converted straight to an unsigned integer. `tools/port/floatcast.py check` finds it.
- The fork leaves upstream's `CHANGELOG.md` and `docs/decisions/` alone.
- Which enemy ship a ship battle is against is a number in the ship's model file, not in the script. A copy of a disc's ship
  fights as that ship until it is changed (`put_record` in `tools/mods/crewless_ship/ghost_ship.py`).
- A thing from a mod's own file in a room is only drawn with `object_shown(key, 2)`: the floor's draw list does not know it. In a
  scene it shows either way, which hides the mistake.
- A mod copied to the device by hand keeps the `version:` of the installed app's own copy. With any other number the app puts its
  own files back at the next start.
- A battle stage is made for who fights on it. On stage 40 the enemy's side is open water, and 85 and 136 are too dark to see
  anybody. Look at a new one on the Thor before settling on it.
- Before somebody is put into a town, look what the disc has there: a ferryman hid one pirate, and another one's talk covered the
  foot of a ladder. `tools/models/models.py walk` shows the floor and what can be touched.
- In classic battles `used_move_this_round()` tells of the round before. The helpers at the top of the Crewless Ship's
  `enemies.lua` tell of this one.
- `party_work_out_vyse_title` and `party_title_name_record` set story flags. To know Vyse's title, read `party_derived_stats` + 0x2DA.
- Lines keep to 118 characters in Python and Lua, 120 in C. Docs are in plain, short sentences.

### Numbers in use

| What | Taken | Free |
| --- | --- | --- |
| The mod's flags, 0xD00 to 0xD3F | listed at the top of `gen_rooms.py`; 0xD20 to 0xD26 choose the fight, and 0xD3F is for test saves | |
| Enemies | 49 to 58 (41 to 48 are Sky Sanctum's, 25 to 31, 33 and 34 the Crewless Ship's) | |
| Models | 300 to 309, the Crewless Ship 310 to 318 | from 319 |
| Enemy moves | 309 to 347, the Crewless Ship 348 to 374 | 375 to 404 |
| Story-battle row, stage, S-move, route | 255, 200, 63, 362 | |
| The Crewless Ship's other numbers | [its page](docs/crewless-ship.md) | |

## Known and left as it is

- The fights with Hayate and with the twins fall from 60 pictures a second to 30 now and then, for 2 to 10 seconds, on 1.6.3 and on 2.0
  alike. The GPU is under 20% busy: the time goes to pairing each tick's draws with the last tick's (`match` in aurora's `replay.cpp`).
- A spell begins with a pause of about 0.3 seconds, and some hitch for 0.1 second about once a second. Those are the game's waits for
  sound files, at the pace of the GameCube's drive (`src/sdk/dvd.c`), at the same ticks on both versions.
- In a New Game+ the pagoda's guardians, the hunt's pirates and the Six-Moon Ring's echoes would be raised twice: their `stats`
  follow the party's level, and `skies_new_game_plus_enemy` then raises them like any other enemy (about a fifth more attack and
  defence at level 50, by its table).
- The Astral Trial (Sky Sanctum) beat a level 38 party that only attacks and heals.
- The map screen has no mark and no name for the island; its names are a table of 29 places.
- The island's name runs over the end of its plate as the ship comes near, and one cloud under the island has a black patch
  (seen on the Thor, 2026-12-28).
- While a fallen guardian fades, the arena's see-through clouds are not drawn behind it.
- The ink bands on Ikazuchi's raised arm are slightly torn.
- The Sanctum Warden's prism chips lag a round below a quarter of its HP (Sky Sanctum).
- After a lost story battle, "I quit." closes the app on Android.
- `perf_apk.sh`, `perfpass.py` and `opening_bench.py` name upstream's app, not the fork's. The two
  GitHub workflows fetch aurora from upstream.
- The camera is squeezed near the walls of the small rooms h, x and y.
