# Bringing a disc mod over

Most Skies of Arcadia Legends mods from before the port are **disc mods**: they ship whole
game files (an edited executable, the battle files' enemy records, the field maps' enemy
tables), made with ALX and laid over an extracted disc with GCRebuilder. The port changes
the same things with small Lua files that name what they change and carry only the new
values ([enemy-scripts.md](enemy-scripts.md), [../game-tables.md](../game-tables.md)).
`tools/mods/disc_mod.py` compares a disc mod's files with your own disc's and writes those
Lua files, so a disc mod can be shared as a port mod without a byte of the game in it.

The port's bundled Hard Mode was made this way ([bundled mods](#bundled-mods)).

## What you need

- Your disc's files, extracted (Dolphin's "Extract Entire Disc", or GCRebuilder's export
  of `root`): the folder with `battle/`, `field/` and `sys/main.dol`.
- The mod's files, laid out the same way (`battle/`, `field/`, and its executable as
  `sys/main.dol` or `&&systemdata/Start.dol`).
- The names the patches use (items, moves, spells, enemy ships): the `retail/` folder that
  `--extract-tables <folder>` writes. The scripts folder's own `retail/` has every name but
  the tables' (`names/enemy_ships.lua`), so it does for a mod that changes no table.
- The units-only build's `enemy_ai_lua`, which turns a changed enemy program into Lua with
  the port's own converter and proves each one against its program on every path:

      cmake --preset units-only && cmake --build --preset units-only --target enemy_ai_lua

## Running it

    python3 tools/mods/disc_mod.py --title "Some Mod" \
        --retail ~/discs/legends-us --mod ~/mods/some-mod/root \
        --names ~/skies-tables/retail \
        --out ~/mods/some_mod

A mod made for another region's disc (Hard Mode was made for the European one) has an
executable laid out differently. Give `--region-dol` that region's unmodified executable
and the mod's, and the executable's tables are compared there, record by record, and
written for yours:

    --region-dol ~/discs/legends-eu/sys/main.dol ~/mods/some-mod/root/sys/main.dol

The battle and field files are the same on every region's disc, so they need nothing more.

`--tables` names the data tables to compare ([../game-tables.md](../game-tables.md)): the
executable's (weapons, shops, spells, enemy ships, ...) and `battle/first.lmt`'s (the
experience curve, magic grades), comma-separated, or `all`. The default is `enemy_ships`.
`first.lmt`'s tables are compared only for a mod made for your region's disc.

## What it writes

| File | What | The port's call |
| --- | --- | --- |
| `enemies.lua` | each changed enemy's stats, drops and AI | `patch.enemy(files.battle.ecinit013, 0, { stats = ..., ai = ... })` |
| `formations.lua` | the field maps' random battles | `patch.formations(files.field.a017a_ep, { [3] = ... })` |
| `story_battles.lua` | the story battles' rows in `battle/epevent` | `patch.event_battles(files.battle.epevent, { [12] = ... })` |
| `ships/r530a.lua` | a ship battle's rules (`field/r530a.tec`), found by your disc's file's fingerprint | `ship_ai { source = ..., turns = ... }` ([ship-api.md](ship-api.md)) |
| `tables/<table>.lua` | the executable's and `first.lmt`'s tables the mod changes (`--tables`), names and descriptions included | a table file ([../game-tables.md](../game-tables.md), "In a mod") |
| `rules.lua` | the numbers in the game's code the port's rules name (a shop's hold limit, Prophecy's power, the encounter rate's factor), found in the mod's executable | `rules { shop_hold_limit = 10 }` ([rules.md](rules.md)) |
| `UNCONVERTED.txt` | whatever the patches could not say, then what the tool assumed to convert the rest (a record file cut short keeps the disc's last bytes) | |

Only fields that differ are written. A changed enemy program is written as `ai` when every
enemy on the disc that shares it changes the same way, and as `own_ai`, that enemy's alone,
when they part ([enemy-scripts.md](enemy-scripts.md), "Patch"). Copy the folder into the
scripts folder's `mods/` and turn it on in the launcher.

## What it cannot do

`UNCONVERTED.txt` lists it, and the tool prints it:

- **New files** (a new enemy model, new music, a new effect) and changed files the port
  does not read as tables or scripts (models, sound, field scripts). They are listed by
  folder and kind, with how many are changed and how many new.
- **Code changes**: some mods edit the executable's code, constants or text as well as its
  tables. For a mod made for your region's disc, the tool counts the bytes that differ
  outside the tables (and the tables' names and descriptions, which it writes) and lists
  where (by address, to look up in the decomp's `symbols.txt`); they need a port feature,
  a rule ([rules.md](rules.md)) or a Lua hook of their own. The executable is compared
  section by section, so a mod whose tool padded the file's end is compared all the same.
- **Pointers** in a table (a shop's title): an address in the mod's executable, so a
  changed one is listed rather than written.
- **Records the disc holds byte for byte alike** in the story battles' file that the mod
  changes differently: the port patches them as one. (In battle files and on the field
  maps the tool writes such a change for each file with `{ here = true }`, and a world-map
  block changed apart from the others with `{ block = n }`.)
- **Encounter rates** (`.ect`): not written yet.

## Bundled mods

The port ships a few mods inside the game, written into the scripts folder's `mods/` on
start and **off** until the player turns one on in the launcher (Mods, Installed mods). A
bundled mod's `mod.txt` says so (`starts: off`). When a new version of the port brings a
new `version:`, the game moves the old copy aside to `mods/_<mod>-<old version>` (a folder
starting with `_` never loads) and writes the new one, so edits to a bundled mod are kept
but stop playing; copy a bundled mod under another name to make it your own. A mod you
delete comes back, turned off, the next time the game starts. The files are built into the
program from `assets/mods/` (`cmake/EmbedFolder.cmake`, `src/features/modfiles/bundled_mods.c`),
and only the port's own scripts folder gets them, not one given with `--scripts`. Each bundled mod's `README.md` says where it came from, what it changes and how it
was converted, and its `LICENSE.txt` is its author's.

Each bundled mod is its author's work, credited in its `README.md`, in its `mod.txt`
(`author:`, and `link:` to the original's page, which the launcher shows beside the mod
with an "Original page" button) and here:

| Mod | Author | Original | License |
| --- | --- | --- | --- |
| Hard Mode 1.0 (`hard_mode`) | Marcel Renner (Taikocuya) | https://github.com/Taikocuya/SOALHM | zlib |
| Maeson 1.51 (`maeson`) | Maeson | https://www.romhacking.net/hacks/2859/ | none given; shipped with credit |
| Sky Sanctum (`sky_sanctum`) | bmfrench89 | https://github.com/bmfrench89/skies-eternal | the fork's (MIT) |
| Smugglers' Hollow (`smugglers_hollow`) | bmfrench89 | https://github.com/bmfrench89/skies-eternal | the fork's (MIT) |
| Rare Finds (`rare_finds`) | bmfrench89 | https://github.com/bmfrench89/skies-eternal | the fork's (MIT) |
| Twin Dragon Pagoda (`twin_dragon_pagoda`) | bmfrench89 | https://github.com/bmfrench89/skies-eternal | the fork's (MIT) |

A mod's `mod.txt` may carry `author:` and `link:` (an `http://` or `https://` page) too.
A mod that adds a route may name it with `place: <route> <name>` lines (a fork addition):
the second screen then shows that name in the route's rooms, and the save list names a save
made there with it, as the bundled `sky_sanctum` mod's `place: 360 Sky Sanctum` does
(printable ASCII, up to 27 characters; a later mod's name for a route wins). Without one,
a new room shows the name of the place the player came from, since its save location is
still that room's.
`note: <route> <letters> [0x<flag>] <text>` lines say what the second screen shows under the party in the
route's rooms (a fork addition): `letters` are the rooms, with spans (`b-i`, `ajz`). A line without a flag
is a heading. A line with one is a thing to do, ticked off once the flag is set, as in
`note: 362 b-i 0xD02 Gold Scale I`. A room shows its first six, of up to 27 characters each, and only where
the game has no map of its own for the room.
