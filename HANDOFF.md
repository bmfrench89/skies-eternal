# Handoff: where the fork stands, and what is next

Written 2026-12-28 at the end of a night's session on the PC with the Thor, for whoever takes over: the owner, or
the next Claude session. Replace it at the end of each session rather than adding to it.

**In one line:** two big mods are built and wait for a person's hand, eye and ear: the Twin Dragon Pagoda (version 27) and the
Crewless Ship (version 3). The pilot has played both on the Thor.

## Where the work is

| What | Where |
| --- | --- |
| The live project | `bmfrench89/skies-eternal`, branch **`claude/sharp-lamport-ga46rb`** |
| The renderer, a submodule | `bmfrench89/aurora`, branch of the same name, commit `297efa9` |
| Frozen, an archive | `bmfrench89/skiesofarcadiadecomp`. Leave it alone |

**The fork's `main` holds none of this.** It is still upstream's code of 2026-12-16. Everything of
the fork's own is on the branch above, so a new session has to start from that branch. Its base is
upstream's v2.0.1.

Open the next session on `skies-eternal`, not on `skiesofarcadiadecomp`, choose the branch above,
and say "Read HANDOFF.md, then continue". The `aurora` fork only needs attaching when the renderer
itself is to be changed.

## What the last session did

1. **Upstream's v1.6.3**, then **v2.0.0** and **v2.0.1**, were merged. 2.0 draws the game from a scene layer in Rust, and the launcher is Rust
   too, so the build needs cargo and `rustup target add aarch64-linux-android`. The fork's switch for the second screen is in
   `src/launcher/src/options.rs` now. A test that links the converters without save states takes `tests/formats/state_stub.c`.
2. **Slice 9 of the pagoda** (versions 24 and 25): random battles in nine rooms, notes on the second screen, the README, and the
   play-through on the Thor. The notes under slice 9 in [docs/twin-dragon-pagoda.md](docs/twin-dragon-pagoda.md) have the results.
3. **Three ways for a battle to stand still for ever** were found by playing and mended, in the game's own code and marked `skies:`:
   a dodge cut off by the end of a turn, a hurt stance that ends as a move begins, and battle effect 0x47, which the disc's table has
   nothing for (Hushing Mist and Glint use it).
4. **The pilot** can keep a party alive now (`battles mend`, [docs/bot.md](docs/bot.md)), and `--trace-events` says what a battle
   waits for (`stands`, [docs/routes.md](docs/routes.md)).
5. **Mods can put notes on the second screen** (`note:` lines in `mod.txt`,
   [docs/modding/disc-mods.md](docs/modding/disc-mods.md)).
6. **More room for mods:** story-battle rows 256 to 319, and people of a mod's own in the disc's towns
   ([docs/modding/rooms.md](docs/modding/rooms.md)).
7. **The Crewless Ship**, whole: the lamplighter who starts the hunt, the six pirates in their towns, the ship battle, the
   boarding, the duel with the captain on his deck, and the end. [Its page](docs/crewless-ship.md) says how it is made and what
   was seen on the Thor.
8. **[The mod guide](docs/mods-guide.md)**, a short page for players with pictures of every mod of the fork.

**Last checked:** the 43 steps of `tools/checks.sh`, on 2026-12-29 with the Crewless Ship's version 3; what the Thor played of that mod is at
the end of [its page](docs/crewless-ship.md). Before that, all 52 checks of `tools/bench/checks.py`, on the 2.0 merge. On the Thor, on copies of the memory card: the
seven fights, the random battles of four rooms, the Dragon Pearl, the flight to the island and back, the second screen's notes and
its Save button on the world map, Sky Sanctum and Smugglers' Hollow. Most of it ran sped up. The flight, seven rooms and three of the
fights also ran at the game's own pace. That was on the 1.6.3 base. On 2.0 the Thor has played, sped up unless noted: all seven fights of the
pagoda (the twins at the game's own pace too), the Six-Moon Ring's six, the flights to Sky Sanctum and Smugglers' Hollow, a save state
made in the twins' fight and loaded in the same run and after a fresh start, and the start of a New Game+ (from a copy of the test save
with flag 0x232 set by hand). Language mods, and a New Game+ played on, are still to be tried there.

## What only the owner can do

Play it. The pilot walks, fights and reads, but it does not judge:

- whether the lightning bridge and the wind are fair to a hand on the stick;
- whether the sounds fit. They were picked by number and nobody has heard them;
- whether the twins are right now. The owner found them too tough, and version 27 brings them to about a quarter above a story boss;
- how large the pagoda looks beside the Delphinus, and whether the camera is squeezed near the walls of the small rooms h, x and y.

## Next

First the owner's own play, from the test saves: the Twin Dragon Pagoda, then the Crewless Ship. Their list comes before anything
new, and the strength of the bosses above all.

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
