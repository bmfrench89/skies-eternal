# Handoff: where the fork stands, and what is next

Written 2026-12-27 at the end of a long cloud session, for whoever takes over: the owner, or the
next Claude session. Replace it at the end of each session rather than adding to it.

**In one line:** the Twin Dragon Pagoda is at version 22 with slices 1 to 8 of 9 built. Slice 9,
the polish, is next and starts with the random battles. Nothing that the last session built has been
played on the Thor or run with the disc.

## Where the work is

| What | Where |
| --- | --- |
| The live project | `bmfrench89/skies-eternal`, branch **`claude/sharp-lamport-ga46rb`** |
| The renderer, a submodule | `bmfrench89/aurora`, branch of the same name, commit `50456cd` |
| Frozen, an archive | `bmfrench89/skiesofarcadiadecomp`. Leave it alone |

**The fork's `main` holds none of this.** It is still upstream's code of 2026-12-16. Everything of
the fork's own is on the branch above, so a new session has to start from that branch. Its base is
upstream's v1.6.2.

Open the next session on `skies-eternal`, not on `skiesofarcadiadecomp`, choose the branch above,
and say "Read HANDOFF.md, then continue". The `aurora` fork only needs attaching when the renderer
itself is to be changed.

## What the last session did

1. **The slowness on the Thor.** The build `perf83` had been made without optimisation; v1.5.0
   itself is not slower. The Android packaging now refuses such a build and says why. The fix has
   not been measured on the Thor ([docs/android.md](docs/android.md)).
2. **Upstream's v1.6.2** was merged, with fixes where it met the fork's own features.
3. **The pagoda**, slice by slice, with notes under each in
   [docs/twin-dragon-pagoda.md](docs/twin-dragon-pagoda.md):

| Slice | What | Version |
| --- | --- | --- |
| 3 | the seven fights reviewed, their rules made to hold | 4, 5 |
| 4 | Aika's new S-move, the Dragon Pearl | 7 |
| 5 | the room and battle-stage builders for Blender, the gate hall, the arena | 6 to 8 |
| 6 | all 26 rooms made new, with their puzzles; no copy of a disc room is left | 9 to 14 |
| 7 | bodies, motions and moves for the twins, the six guardians and their helpers | 15 to 21 |
| 8 | an island of its own in the sky above Yafutoma, and the landing on it | 22 |

4. **The tools that lived only in the cloud machine** are in the repository now: the offline bench,
   the set-up of a bare machine, the parallel checks, and the model of the fights (below).

**Last checked, on the code of version 22 and these tools:** all 40 steps of `tools/checks.sh`
passed, the Linux program and the arm64 library build, and the model tools' tests pass in Blender
5.2.2 and 5.3.1. Rooms, sky and fights were run in the offline bench. The set-up below was tried on a
fresh clone, and the same checks pass there; the system packages were already on that machine, so
their list alone is untried on a bare one. No APK was made here (Gradle's
Android plugin cannot be fetched), and GitHub runs no checks for this branch.

## What only the owner can do

None of this blocks slice 9, but the sooner it is done the less has to be redone.

1. **On the PC, one command.** Paste what it prints into the session. It answers what the pagoda had
   to guess about the disc: whether stage 200 is free, Aika's motion, how large the borrowed creatures
   are, what stands near the island and which side of it is lit.

   ```
   python tools/mods/twin_dragon_pagoda/disc_facts.py <the disc's files folder>
   ```
2. **Build for the Thor** with the **release** preset (never `debug`, also for tests), after
   `git submodule update --init`. Install over the last build, never by uninstalling. Judge the speed on
   the second start, since the first one compiles shaders.
3. **Work through the list** in `docs/android.md`, "The fork's next run on the Thor". For the pagoda,
   these first:
   - how smooth it is in the air near Yafutoma and at the pier, the pillar hall, the rain garden and
     the summit in the rain, and in the fights with three on the enemy's side;
   - the pagoda's size beside the Delphinus, whether her wings touch the pier, and the sky behind it;
   - on foot from the ship to the gate, and that the camera comes back to the player;
   - whether the lightning bridge and the wind are fair;
   - whether the sounds fit. They were picked by number and nobody has heard them;
   - whether the fights are too easy or too hard.

## Next: slice 9, the polish

In this order. One piece at a time, each finished, checked and pushed.

1. **Random battles on each floor**, none on the dock. What is known:
   - A floor face's low four bits are its encounter zone. The room builder writes them from a floor
     material's name, `zone1` to `zone8` ([docs/modding/rooms.md](docs/modding/rooms.md)).
   - A room gets battles when `a362x.ect` (rates) and `a362x_ep.enp` (enemies and formations) exist for
     it. How the roll works is in [docs/game/random-encounters.md](docs/game/random-encounters.md).
   - Enemies carry stats and looks from the disc, so the two files must be **copies made on the
     player's machine** by a `.from` file, as Sky Sanctum does (`a360a.ect.from`), never files in here.
     A `.patch` can change a copy. `docs/twin-dragon-pagoda.md` says that the Lua enemy patches do not
     reach a patched copy; look again whether that still holds before building on it.
   - To choose: which disc rooms suit each floor's level (36, 38, 40), and whether the battles are
     fought on a disc stage or on the pagoda's arena, stage 200. Without the disc these stay guesses,
     so keep them in one small table.
   - Puzzle rooms (the lanterns, the wind, the lightning bridge) are best left without battles.
2. **The companion's notes:** what the second screen says in the pagoda
   ([docs/companion.md](docs/companion.md)).
3. **Balance.** `fight_model.py` plays each fight hundreds of times in seconds. Change the leanings in
   `enemies.lua` only after a played run, or say that it rests on the model alone.
4. **The mod's README**, and the plan's status line.

## Working here

```sh
tools/bench/setup.sh blender android            # a bare Ubuntu 24.04, as root
export PATH=$PWD/../skies-tools/python/bin:$PATH
python3 tools/bench/bench.py build              # then room, sky, fight: docs/offline-bench.md
python3 tools/bench/checks.py                   # tools/checks.sh in three lanes, about 2 minutes
python3 tools/bench/checks.py --builds          # and both builds and both Blenders, up to 6 more
python3 tools/mods/twin_dragon_pagoda/fight_model.py 38 heal2 200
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
  upstream's improvements in is welcome. No pull request in the fork either unless it is asked for.
- **On the Thor:** no root and nothing through its root service, "Install unknown apps" stays off, the
  media volume at 0, frame generation off. Never uninstall an app to install over it, never touch the
  real card, and close the game before a session ends. Any other downloaded program needs the owner's
  word first. The device's serial and the PC's paths are in the notes on the PC.
- **Never say that something was seen on the Thor or with the disc when it was not.** The bench's
  pictures are the bench's.

### Things that cost time once

- **Bump `version:` in the mod's `mod.txt` with every push that changes its folder** (next: 23). The
  device installs a bundled mod again only when that number changes.
- The room scripts and `names/files.lua` are written by `gen_rooms.py`, the models and rooms by the
  `build_*.py` beside it. Change the generator and run it, never what it wrote.
- Never two builds of `build/linux-x64-release` at once. `checks.py --builds` is one.
- Picture names must differ over all the bundled mods. `mod_models_tests` checks it.
- The game's sources (`src/game`) take no `<string.h>` or `<stdint.h>`. The fork marks what it adds there
  with a comment that begins with "skies:".
- A float is never converted straight to an unsigned integer. `tools/port/floatcast.py check` finds it.
- The fork leaves upstream's `CHANGELOG.md` and `docs/decisions/` alone.
- Lines keep to 118 characters in Python and Lua, 120 in C. Docs are in plain, short sentences.

### Numbers in use

| What | Taken | Free |
| --- | --- | --- |
| The mod's flags, 0xD00 to 0xD3F | listed at the top of `gen_rooms.py`; 0xD20 to 0xD26 choose the fight | 0xD3F |
| Enemies | 49 to 58 (41 to 48 are Sky Sanctum's) | |
| Models | 300 to 309 | |
| Enemy moves | 309 to 347 | 348 to 356 |
| Story-battle row, stage, S-move, route | 255, 200, 63, 362 | |

## Known and left as it is

- The map screen has no mark and no name for the island; its names are a table of 29 places.
- While a fallen guardian fades, the arena's see-through clouds are not drawn behind it.
- The ink bands on Ikazuchi's raised arm are slightly torn.
- The Sanctum Warden's prism chips lag a round below a quarter of its HP (Sky Sanctum).
- After a lost story battle, "I quit." closes the app on Android.
- `perf_apk.sh`, `perfpass.py` and `opening_bench.py` name upstream's app, not the fork's. The two
  GitHub workflows fetch aurora from upstream.
- The camera is squeezed near the walls of the small rooms h, x and y.
