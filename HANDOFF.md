# Handoff: where the fork stands, and what is next

Written 2027-01-01, at the end of a cloud session that had no Thor and no disc, to go on **on the PC with the Thor plugged in**.
For whoever takes over: the owner, or the next Claude session. Replace it at the end of each session rather than adding to it.

**In one line:** the second screen has been made anew and has to be looked at on the Thor; the two big mods still wait for a
person's hand, eye and ear: the Twin Dragon Pagoda (version 27) and the Crewless Ship (version 3).

## Start here, on the PC

Open a session in the PC's `skies-eternal` folder and say "Read HANDOFF.md, then continue". The first job is to see the new second
screen on the Thor.

**1. Get the branch.** Look at `git status` first: if the folder holds changes of its own, commit or stash them, never discard them.

```sh
git fetch origin
git switch claude/youthful-thompson-44cfej       # or, the first time: git switch -c <that name> --track origin/<that name>
git pull --ff-only
git submodule update --init                      # the renderer stays at 297efa9
```

**2. Build and install the test app**, with the PC's own tools, as before ([docs/android.md](docs/android.md), "Building and
installing"). It has to be built on the PC: Android updates an app in place only when the same key signed it.

```sh
cmake --preset android-arm64-release && cmake --build --preset android-arm64-release
python3 tools/android/pipeline_seed.py install
gradle -p platforms/android assembleDebug -PskiesNativeBuildDir=$PWD/build/android-arm64-release
adb install -r platforms/android/app/build/outputs/apk/debug/app-debug.apk
```

That is `io.github.bmfrench89.skieseternal.dev`. It stands beside the app that is played and has a folder and saves of its own, so
look at everything there first. Update the played app only once the second screen is right and the owner says so.

**3. Turn it on.** It is off by default now: Graphics, "Second screen". A scripted run that skips the launcher needs `--companion`
in its command line.

**4. Look**, on copies of saves, in the order under "Next". For a picture of the bottom screen, `adb shell dumpsys SurfaceFlinger
--display-id` lists the displays' ids, and `adb exec-out screencap -d <id> -p > bottom.png` takes one. (That is how Android does it
in general; it was not tried from here.) The pictures show the game: none of them goes into the repository.

**5. If something is wrong**, this is where to look. All of it is in `src/features/companion/` and, in the app's Java folder, the
four files `Companion*.java`:

| What one sees | Where |
| --- | --- |
| Nothing on the bottom screen | `adb logcat`, for `skies::companion`: "the second screen's companion is on", then "showing on display". The first missing: the option is off. Only the second: `CompanionPresentation.pick` |
| The page stays at the title, or is empty | the library and the app are of different builds: the snapshot's version (9) differs, and the app reads nothing |
| A wrong face, or a letter in its place | `read_portraits` in `companion.c`; which model is whose |
| Wrong or odd names of regions, places, crew, items | `companion_book.c`; the texts come from the disc |
| The ship stands or heads wrong on the chart | the map fields in `companion.c`, `followShip` in `CompanionBoard.java` |
| Clouds or places differ from the game's map screen | `fill_progress` in `companion.c`, against `worldmap_screen_init_state` and `worldmap_hotspots_refresh` |
| Text too small, something cut off, colours | `CompanionBoard.java` (the pages), `CompanionArt.java` (colours, frames, icons). Try changes with `preview.py`, half a minute, before building the app |
| The game is slower with it on | `skies_companion_frame` on the game's side; how often `CompanionBoard.poll` asks to look again on the app's |

A change to the snapshot's or the book's layout is a change in C and in `CompanionState.java`, and a new version number.
`tools/android/test_companion_layout.py` tells when the two differ.

`preview.py` wants Java 21 and Python 3.11 or later, and fetches about 460 MB the first time. Its `--game` wants Linux.

**6. At the end:** put what was seen on the Thor into [docs/companion.md](docs/companion.md) (the frame rate too; the old figure
there is of the first version), run `tools/checks.sh`, commit, and push to the same branch.

## Where the work is

| What | Where |
| --- | --- |
| The live project | `bmfrench89/skies-eternal`, branch **`claude/youthful-thompson-44cfej`** (it goes on from `claude/sharp-lamport-ga46rb`) |
| The renderer, a submodule | `bmfrench89/aurora`, branch `claude/sharp-lamport-ga46rb`, commit `297efa9` |
| Frozen, an archive | `bmfrench89/skiesofarcadiadecomp`. Leave it alone |

**The fork's `main` holds none of this.** It is still upstream's code of 2026-12-16. Everything of
the fork's own is on the branch above, so a new session has to start from that branch. Its base is
upstream's v2.0.1. Upstream is at v2.0.3; a trial merge conflicts in `docs/routes.md`, the renderer's commit, and five files of
the battle and the pilot (`battle_driver.c`, `battle_watch.c`, `pilot.c`, `battle_access.c` and its header). It was not kept.

Work in `skies-eternal`, not in `skiesofarcadiadecomp`. The `aurora` fork only needs touching when the renderer itself is to be
changed.

## What upstream's owner asked for (2026-12-28)

Endymion would take the fork's work in several pull requests against upstream's `main`, each about one thing:

1. the second screen, as an option that is off by default;
2. the fixes for battles that stand still;
3. what the new mods need from the port;
4. then the mods. Whether they ship with the game or are downloads of their own is not decided.

He works in a private repository, brings a change in with its author named, and it goes out with the next release. None of these has
been opened. The owner wanted the second screen better first, and says when.

## What the last session did

1. **The second screen, made anew** ([docs/companion.md](docs/companion.md)). Before, it was one page of text and bars. Now it has
   tabs: the town's map or the world chart (with the ship, clouds over what is not explored, a compass and a course to set), the
   party with gear and stats, the inventory, a journal and settings, and a battle page with the faces of both sides. It has light
   and dark paper, and lays itself out for other sizes of screen.
2. **It is off by default now**, as upstream wants it. Who had it on by default has to turn it on once: Graphics, "Second screen".
3. **A preview tool** (`tools/android/companion_preview/preview.py`) draws every page without a handheld, and with `--game` runs the
   game's own side of it on a made-up game and checks every value on the app's side.
   `tools/android/test_companion_layout.py` holds the two sides' layouts together and is part of the checks.

**Last checked** on 2026-12-30: all 46 steps of `tools/checks.sh` and the Linux and arm64 builds (`checks.py --builds`; the two
Blenders were not set up, and no model tool changed), the preview at four sizes with `--game`, and the companion's code once under
the address and undefined-behaviour sanitizers. **None of the second screen's new pages has been seen on the Thor or with the disc.**
The app itself was not packaged either: Google's Android tools can't be reached from a cloud session.

What the Thor has played of the mods is at the end of [the Crewless Ship's page](docs/crewless-ship.md) and in
[docs/twin-dragon-pagoda.md](docs/twin-dragon-pagoda.md). Language mods, and a New Game+ played on, are still to be tried there.

## What only the owner can do

Look at the second screen on the Thor (what to look for is under "Next"), and play the mods. The pilot walks, fights and reads, but
it does not judge:

- whether the lightning bridge and the wind are fair to a hand on the stick;
- whether the sounds fit. They were picked by number and nobody has heard them;
- whether the twins are right now. The owner found them too tough, and version 27 brings them to about a quarter above a story boss;
- how large the pagoda looks beside the Delphinus, and whether the camera is squeezed near the walls of the small rooms h, x and y.

## Next

**The second screen on the Thor.** Nothing of the new one has run there, nor with the disc. In this order:

1. Each page in a town, a dungeon, the sky, a battle and a ship battle, on light and dark paper (the wheel's first switch). Is the
   text large enough at arm's length, and is every button easy to hit?
2. The party's faces, on the Party page: the companion takes `bchara/ma000.mld` to `ma005.mld` for Vyse, Aika, Fina, Drachma, Enrique and Gilder, in
   that order. That was worked out from the code and never seen.
3. The regions' and places' names on the chart, the clouds against the game's own map screen, and whether the ship on the chart
   heads the way it does above.
4. The frame rate with it on and off, in the intro's throne room and over the sky.
5. A battle's page from the first turn to the last, then the app left and opened again.

Then its pull request, on the owner's word: a branch from upstream's `main` without what is the fork's alone (`skies_mod_place`,
`skies_mod_notes` and the notes on the page, and the `--game` part of the preview, which wants the offline bench).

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
  whole or in part. The fork is public.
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
