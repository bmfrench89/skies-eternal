# New S-moves (plan)

Status (2026-12-20): built, all four parts. Six-Moon Tempest plays on the Thor from the
bundled `sky_sanctum` mod (version 12; version 13 polished the scene's light column), cast in
a battle of the Six-Moon Ring. Winning the Legend's Trial teaches it to Vyse; that was seen
in two test wins on the Thor with version 14. The page was the plan; the notes under each part
say what the runs found. A second move, Aika's Dragon Pearl (part 5), was built on 2026-12-25
and has not been in a battle yet. Left: that battle, and the open questions at the end.

What a mod will be able to do: add an S-move the game never had, with its own name,
numbers, learning, and an effect scene of its own, staged in Lua with new effect models,
textures and camera paths made in Blender. The first one is **Six-Moon Tempest**, Vyse's,
the bundled `sky_sanctum` mod's prize for the Six-Moon Ring's Legend's Trial.

## What the game already gives us

These are read from the code (file and line references were checked 2026-12-19); the
facts a plan rests on, not yet traced in a run unless said.

- **An S-move is a magic record.** The magic table (`magic_records`, 62 records of 48
  bytes: 0 to 35 the spells, 36 to 61 the S-moves) holds its name, `sp`, `power`, `kind`
  (1 an attacking S-move, 2 another), `target`, `user`, `effect` (the handler,
  `battle_action_handlers[0..0x4E]`), `status` and `status_chance`
  ([tables.md](modding/tables.md), `spells` and `super_moves`). Party moves never read the
  action table (`lbl_802AD440`); its records 36 and up are enemy moves.
- **Its id is its scene's key.** The battle menu stores the magic id
  (`battle_command_store_and_open_cursor`, slot_state.c), `battle_command_magic_and_smove`
  (board_ai.c) puts the actor in slot state 12, which is action 0x18, and the actor plays
  the scenes keyed `(0x18, id)` of its own command table (`ma0000.std` for Vyse, whose
  scenes are moves 36, 37 and 38, 50 and 51, and the combos 60 and 61) and the record
  `(0x18, id)` of its record table (`ma000.std`), which names the motion
  ([effect-scripts.md](effect-scripts.md)). No table maps one to the other.
- **Damage comes from the record.** `battle_action_damage` (command_actions.c) rolls from
  `kind`, `power` and the weapon's element; the scene's hit commands (`ALLHIT`,
  `RANGEHIT`, `COLISION BOX`, `DAMAGE SET`) decide who is hit and when.
- **The save has room for two.** Each member's learned moves are a 64-bit set
  (`CharacterRecord.learned`, one bit per magic id, `party_member_has_learned`): bits 62
  and 63 are free, so ids 62 and 63 need no change to the save.
- **Effect models are files.** A command's model id becomes `/BEFF/E%02d%03d%02d.MLD`
  (`battle_resource_id_format_name`, commands.c), a Ninja model file like the ones
  [models.md](modding/models.md) reads; `MOTION CAMERA` plays a camera from such a file.
  The mod overlay serves files the disc lacks ([files.md](modding/files.md)), so a new id
  can be a new file.
- **Sounds are numbers.** `SE REQUEST` plays entry `sound` of a fixed table
  (`battle_action_sound_ids`) from the battle's sound bank: a new move reuses the game's
  sounds.
- **The effect files convert already.** Decision 0028's converter turns every `.std` into
  Lua and back, byte for byte (`effect_disc_check`); what it lacks is a way for a mod's
  Lua to reach the battle (decision 0028's step 2).

## The parts

### 1. Effect patches: a mod's scenes reach the battle

Built 2026-12-20 (`src/features/effects/effect_merge.c`, `src/features/modfiles/mod_effects.c`,
tests in `tests/effects/effect_merge_tests.c`) and seen on the Thor the same night: a test mod
(never in a repo, as it holds the disc's scene) replaced Cutlass Fury's scene with the disc's
plus a red screen flash at its start; the log said `mod fxtest: effects/bchara/ma0000_std.lua:
1 scenes replaced, 0 added` and `bchara/ma0000.std built from the disc's with the mods' effect
scripts (322416 bytes)` (the size the desktop preflight built), and the recording of the Ring's
first trial shows the red wash coming in as Vyse draws, holding a second and fading into the
move as the disc plays it, the Spirit gauge paying its 7. The battle went on to its win.

A mod adds or replaces scenes and records of a character's effect files without carrying
the disc's own: `effects/bchara/ma0000_std.lua` in the mod folder (named as
`--extract-scripts` names the disc's `bchara/ma0000.std`) returns what the converter
writes, with `patch = files.bchara.ma0000_std` in place of `source`:

```lua
-- mods/sky_sanctum/effects/bchara/ma0000_std.lua
local m = models -- the mod's own model ids
local tempest = {
  stage_fade { slot = 1, control = control.abortable, action = 24, flags = 0x4000 },
  motion_camera { control = control.abortable, model = m.cam_draw, flags = 0x8000000, finish = 40 },
  -- ...
  allhit { control = control.abortable, start = 262 },
}
for i, moon in ipairs(m.moons) do -- Lua builds the repeats
  tempest[#tempest + 1] = putmodel { control = control.abortable, model = moon, start = 28 + 12 * i, finish = 200 }
end
return effects {
  patch = files.bchara.ma0000_std,
  scene(move(62))(tempest),
}
```

Each scene of the patch takes the place of the file's scene with the same key (all of its
commands go, and the patch's stand where the first of them stood); a key the file lacks is
added at the end. A record table's patch (`actions { patch = files.bchara.ma000_std,
record { action = 0x18, value = 62, motion = N } }`) does the same by the records' action
and value. A whole file (what `--extract-scripts` writes, edited, with its `source`) stands
in place of the disc's. Mods apply in load order, each to what the ones before made.

At start-up (`skies_mod_files_load`), for each disc file the mods change, the fork reads
the disc's bytes (`skies_disc_read`, unpacked), reads them into payloads
(`src/formats/effect_script.c`), applies the mods' files, builds the bytes and serves them
from memory through the file overlay, as a `.from` copy with a `.patch` is served. The
game's loaders read them as the disc's; no game code changes. A mod file that does not
run, names another file, or is the wrong kind is reported with its mod and path and left
out.

Proof: unit tests on made-up tables (replace in place, two runs of one key, add, records,
a whole file, and each refusal); a test patch that recolours one of Vyse's S-moves, seen
on the Thor.

### 2. Room for new S-moves: ids 62 and 63

Built 2026-12-20: tails in `src/formats/retail_data.c` (checked at every start: the log
names each tail and that its guest addresses lead back to it), the two layouts in
`config/data_layouts.json`, extra records in `src/features/tables/` (`extra` and
`extra_empty` in `config/game_tables.json`; tests in `tests/tables/tables_tests.c` and
`tools/tables/test_tables.py`), and the loops in `slot_state.c` and `party_data.c`
(`SKIES_MAGIC_COUNT`). To be seen on the Thor.

What bounded the table (surveyed 2026-12-20):

- `magic_records` (0x802C4BF0, 62 records of 0x30) is an alias into the retail image, and
  `weapon_records` starts right after it; `magic_descriptions` (0x802F6918, 62 words) is
  laid out on its own, and `weapon_descriptions` starts right after it. The menus keep
  **guest** addresses of the records (`GUEST(&magic_records[id])`, five places), so a
  record 62 kept anywhere on the host must also have a guest address that leads back to it.
- The tables cover exactly the disc's records: `super_moves` is 26 records (key 0 is magic
  id 36), `super_move_learning` 26 pairs at +0xB40 of `battle/first.lmt`, which ends there
  (0xB74 bytes). The game's copy of that file (`growth_file`, 0xB78 bytes) has 4 zero
  bytes after it, exactly where the pairs of 62 and 63 would be, and a zero pair means
  "Vyse, from 0 Moonberries".
- Loops to 59: `battle_smove_list` (its menu holds 8), the battle wheel's S-move check (36
  to 59), `inventory_query_special_arts` (six rows a member, no bound check),
  `party_member_learn_super_moves` and `relearn`. Nothing checks the learned bits when a
  save loads; `party_member_has_learned` takes any id.

The design:

- **Tails.** A table laid out on its own may run past its retail end: its ops go on past
  the retail size (`magic_records` 64 records, `magic_descriptions` 64 words, set in
  `config/data_layouts.json`). The loader fills the elements past the end from the
  table's *tail bytes* (retail layout, given before the data loads; zeros when none), and
  the tail has guest addresses of its own, from 0x80400000 (past the text extension at
  0x80360000; MEM1's guest addresses start at 0x90000000). `GUEST()` of a tail element
  gives that address and `HOST()` of it gives the element back. The tables that follow
  stay where they are.
- **Extra records in the tables.** A table can have records the disc does not: `extra = 2`
  for `super_moves` (records 26 and 27: ids 62 and 63) and `super_move_learning`. Mods
  write them as any record (`super_moves[26] = {...}`, `super_move_learning[26] = { member
  = member.vyse, moonberries = 99 }`); `--extract-tables` leaves them out. They go to the
  tails (the records, and the description words), and the learning pairs to the 4 bytes
  after the growth file's copy. With no mod those bytes are `member -1`, which no one is,
  so the loops below learn nothing new.
- **Enemies' moves** (2026-12-26): the action table (`lbl_802AD440`) has a tail of 48 records too, `moves`
  309 to 356, for the enemies a mod adds ([modding/models.md](modding/models.md), "A new enemy's model").
- **The loops** run on to 63, past the combos (60, 61), and list or learn an id only when
  its record is an S-move's (kind 1 or 2; without a mod the record is zeros, so a save
  that learned id 62 in a game without the mod lists nothing); the S-move menu and the
  special arts rows stop when full (8 and 6). The special arts rows (the field's S-move
  list and the Moonberry screen) list an added move whose learning pair does not name the
  member only once it is learned, sorted after the disc's arts. Fixed 2026-12-20 after a
  review: unlearned, its pair's 0 Moonberries made it the next art to buy whatever the
  member had fed. The Moonberry screen offered it for 0 or fewer, buying it taught nothing
  and took the fed total down to 0, and the disc's arts could no longer be bought.
- **Teaching outright** (the Legend's Trial's prize): a field-script call that sets a
  learned bit, `party_learn(party.vyse, 62)`. Built 2026-12-20 as the port's first own
  opcode, 0x10A, right after the disc's table (`skies_script_descriptor`,
  `src/game/include/script_data.h`; field-scripts.md "The port's commands"); the mod's
  prize calls it with part 4.

A new S-move's action record (`effects/bchara/ma000_std.lua` for Vyse) must not set flag
0x80000 unless the mod ships the motion it names: with it, the game plays an external motion
model named for the move (`67` + the id + `24`: `E6703624` for Cutlass Fury, inside its
archive `D2403600.MLK`), so a copy of Cutlass Fury's record for id 62 asks for `E6706224`,
which exists nowhere, and the battle stops there (seen on the Thor 2026-12-20; the log names
the file). The combos' records show the other form: flags `0x88000000` and a motion of the
character's own model (64 and 65 for ids 60 and 61; 16, the casting motion, for spells).

Proof: a test mod gives id 62 a record (a copy of Cutlass Fury's numbers, its own name),
its description and a scene (a copy of Cutlass Fury's); with the bit set (a cheat, for the
test), the move is in the battle's S-move menu and the field's Special Arts list, costs
its SP, plays its scene and deals its damage, survives a save and load, and the same save
in a game without the mod lists nothing new. Unit tests: tails (guest and host addresses,
the fill), extra records (load, refuse past the extra, extraction leaves them out).

### 3. New effect assets from Blender

- A block of effect model ids the disc does not use, named in the mod
  (`models.moon_green = 5000100`, file `/BEFF/E5000100.MLD`, and so on). An id below
  10,000,000 names `E` + `id / 100000` (2 digits) + the rest as 3 and 2 digits, and the
  number 99 names character files (`/BCHARA/E99…`); the disc's effect files use only the
  blocks 01, 02, 08, 15, 67 and 77 (counted 2026-12-19), so 50 is free. The build checks
  the block against the disc's `/BEFF/` again.
- `tools/models` writes a **new** model file from a glTF: meshes, textures (CMPR or RGB5A3,
  sized for the effect), and cameras, with no disc file under it (the writer already
  builds files from scratch for its tests). Being all new, these files go into the mod as
  they are, packed in the move's own archive (next). A camera is a file of its own, two
  position paths (eye and target) around the acting character, +Z the way he faces, at 30
  frames a second ([models.md](modding/models.md), "A camera for MOTION CAMERA");
  `motion_camera` takes `flags = 0x8000000` (as 773 of the disc's 780 do) to hold its last
  frame instead of starting over.
- **The move's archive.** When `/BEFF/D24<id>00.MLK` exists, the battle loads the models a
  move's scenes name from that archive alone (`battle_action_collect_candidates` hands them
  to `battle_start_character_archive_loader`): a model the archive lacks is never loaded,
  and the scene then reads its empty registry entry as a model and the game stops
  (`texture archive ...: texture table offset at +0x10 (0x0)`; the first moon test,
  2026-12-20). The loader reads the numbered name `D24<id>0000.MLK` (`/BEFF/%s%02d.MLK`,
  number 00, main.dol 0x802B0678) before the plain one, so the mod ships
  `beff/d240620000.mlk` holding every model the move names (its scene's, its hit scenes'
  and its cameras) and the disc's leftover `D2406200.MLK` is never read. The archive is
  `ninja_write.archive`: members keyed by model id, the header `{0x18, id, count, -1}`. A
  move id without a disc archive would ship the plain name, since the battle asks for an
  archive only when the plain name exists.
- A build script beside the mod (`tools/mods/six_moon_tempest/build.py`, like the Ring's
  hall) makes them from Blender and checks each with `models.py` (reads back, draws the
  same).

### 4. The showpiece: Six-Moon Tempest

| | |
| --- | --- |
| Who | Vyse (`user.vyse`), learned by winning the Legend's Trial (with the Six-Moon Cutlass) |
| Kind | 1, an attacking S-move, on every enemy (target 4, as Rain of Swords) |
| SP | 28 (Vyse's attacking S-moves cost 7, 14, 21) |
| Power | 45 to start (Rain of Swords hits all at 15, Pirates' Wrath one at 75), set by a balance run |
| Element | none (the weapon's, as every S-move) |
| Length | about 330 frames of the effect clock |

The scene, beat by beat (the mockups show each):

| Frames | Beat | Pieces |
| --- | --- | --- |
| 0 to 40 | **The draw.** The stage dims; a six-moon sigil wakes under Vyse; his cutlass's light climbs to the sky | stage fade, sigil model, a light column, sparkle spray, camera 1 (low, in front of him) |
| 40 to 110 | **Six moons rise** over the enemies, one every 12 frames, green to silver, each with a chime | six moon models and halos, a point light each, sound per moon, camera 2 (over his shoulder) |
| 110 to 190 | **Moonfall.** Each moon drops a crescent blade on the enemies; a flash of its colour where it lands | six blade models along their paths, ground flashes, hit sparks, camera 3 (sweeping the enemy line) |
| 190 to 240 | **Convergence.** The six moons spiral into one silver full moon above the field | the moons' paths, full moon and halo, camera 4 (looking up) |
| 240 to 290 | **The tempest.** Vyse dives through the enemies in one silver crescent slash; the hit lands here (one roll, all enemies) | slash model and glow, Vyse's leap motion (an existing one), `ALLHIT`, screen flash, camera 5 |
| 290 to 330 | **The finish.** Moon dust falls; Vyse lands back on his mark | dust spray, light back up, camera back to the battle's |

Vyse's motions stay his own (an existing leap and strike); a new motion would mean editing
`bchara/ma000.mld`, which the copy-with-a-patch form now allows, and is left for later.

Built (2026-12-20): the record is `tables/six_moon_tempest.lua`, the action records
`effects/bchara/ma000_std.lua`, the scene `effects/bchara/ma0000_std.lua`, the hit
`effects/bchara/damage_std.lua`, the archive `files/beff/d240620000.mlk` (27 models and
5 cameras from `tools/mods/six_moon_tempest/build.py`); the Legend's Trial's first win
calls `party_learn(party.vyse, 62)`. Found on the way: the battle board's +Z is the party's
side (enemies stand at z -45 to 15, the party at 30 and up), so every piece is placed in
Vyse's own space (mode 0) after an owner-only `ranbu_haichi` stands him at (0, 0, 30)
facing the enemies; a stage fade cannot hold part-way, so the stage fades slowly to black
by the convergence. `tools/mods/six_moon_tempest/SCENE.md` explains every command.

### 5. The second move: the Dragon Pearl

Built 2026-12-25 on the same ground, for the bundled `twin_dragon_pagoda` mod: no engine work,
only a mod's files. It was read in the code, held by tests without the disc and drawn on a
computer with the port's own renderer; it has not been played yet.

| | |
| --- | --- |
| Who | Aika (`user.aika`), taught by the pearl on the altar of the Twin Dragon Pagoda's summit (362z) once the twins have fallen: `party_learn(party.aika, 63)` |
| Kind | 1, an attacking S-move, on every enemy (target 4) |
| SP | 28, as the Tempest |
| Power | 300 to start. For Aika `battle_action_damage` works out 2 x (Will + power) less the target's magic defence, so the number is not on the scale of Vyse's moves; a balance run beside her own sets it |
| Element | none, and no status |
| Length | 310 frames of the effect clock |

| Frames | Beat |
| --- | --- |
| 0 to 44 | **Sigil.** Two dragons in light open round Aika over a dark lake, and the pearl wakes in the middle and rises over her head |
| 44 to 78 | **Flight.** A gold dragon rises on her left and a silver one on her right; the pearl flies out over the enemies |
| 78 to 112 | **Coil.** Both wind round the pearl |
| 112 to 183 | **Two sweeps.** Each dragon comes through the enemy line twice and leaves rings of light on the water |
| 183 to 240 | **Ring.** They close into one ring round the swelling pearl |
| 240 to 280 | **Fall.** The pearl falls; at 252 it lands with a white flash, a burst and the hit on every enemy |
| 280 to 310 | **The end.** Gold and silver scales drift down under the battle's own camera |

Its files, in the mod: the record `tables/dragon_pearl.lua`, Aika's action records
`effects/bchara/ma001_std.lua`, the scene `effects/bchara/ma0010_std.lua` (50 commands), the hit
`effects/bchara/damage_std.lua` (3), and the archive `files/beff/d240630000.mlk`: ten models and
seven cameras, 30,688 triangles, 1,422,672 bytes, all from `tools/mods/dragon_pearl/build.py`. Its
model ids are 5001100 to 5001606, and every picture's name begins with `dp_`.
`tools/mods/dragon_pearl/SCENE.md` goes through the scene's commands.

What it shows beyond the Tempest, for the next move:

- **A model can bring its own motion.** `putmodel_minus` plays the motion in the model's file
  when `phase_step` is set, so a thing that flies, winds or falls is one command and its path is in
  the file. Each dragon is one model of 59 parts with a skin stretched over its rings.
  `models.py new` does not write such files yet; `tools/mods/dragon_pearl/pearl_file.py` does.
- **What is seen through is drawn from the farthest root to the nearest**, whatever the corners do.
  A backdrop needs its root far away, or it covers the lights before it.
- **A command's fade does not reach corners that have a colour of their own.** Such a model has
  to come and go by its motion.
- **A stage's pieces go in one of two ways** when `stage_fade` runs with `flags = 0x4000`, as both
  moves run it: some thin out, others stay whole and are gone at once on the fade's last frame.
  Put that frame where nobody sees it (SCENE.md, `stage_fade`).
- **Start skips it only with the port's own skip.** The console's skip is armed for ids 36 to 59.
  With "Skip spells with Start" on, a mod's S-move is skipped as a spell is
  ([fast-forward.md](fast-forward.md), "Skipping a spell"). Without it, the scene plays to its end.
- **Names meet across mods.** The battle finds a picture by its name over every file it has
  loaded, so a move's pictures want a prefix of their own, and its model ids a block of their own.

With this move both free ids, 62 and 63, are taken by the bundled mods. A mod that brings a third
has to take one of the two, and a game can have only one move on an id.

`tests/effects/mod_moves_tests.c` holds every bundled mod that brings a move: the table loads
through the port's own loader, alone and beside the other mod's, in either order; the patches are
read and merge; the disc's own moves stay as they are, since the table changes no other S-move and
the patches hold nothing but the new one; every model a scene names is in the archive, and nothing
else is; motions and cameras last as long as they are shown; hit commands are in slot 2; no record
asks for a motion file that is not there; every member goes through the port's converters without a
warning; and the ids and the picture names of two mods do not meet.
`tools/mods/test_pagoda_rooms.py` holds the altar.

## Order and checks

1. Effect patches (part 1), proven with a recolour of an existing move.
2. Ids 62 and 63 (part 2), proven with a copied scene.
3. New model files from Blender (part 3), proven by one moon in an existing scene.
4. Six-Moon Tempest's scene (part 4), balanced in the Six-Moon Ring on the Thor.
5. The Dragon Pearl (part 5), held offline by `mod_moves_tests` and `test_pagoda_rooms.py`. Its
   first battle settles the open questions about it below.

Each part keeps `tools/checks.sh` green, adds unit tests on made-up data, and is checked
on the Thor before the next starts. No retail bytes go into git: the mod carries its own
scenes and models only.

## Open questions

- The Dragon Pearl's first battle (part 5) has to settle four things. **Her motion:** the record
  names motion 64, the one that the combos' records name for Vyse. With a number her model lacks
  Aika keeps the pose she has. If 64 does not suit her, look first in her own 0x18 records for 60
  and 61, which `--extract-scripts` writes to `effects/bchara/ma001_std.lua`. It must not be her
  casting motion (her record 0x15), or the game plays the move as a spell
  (`battle_actor_route_dispatch`). The disc says (2026-12-27) that her model has a motion 64 and that
  it is not her casting motion; her own record for 61 uses it. **The power:** 300 is a first value,
  well above that of her strongest move.
  **The timing:** the first hit should land at frame 252, with the pearl; that rests on where the
  enemies stand and on the middle of `ALLHIT`'s ring, a number of the disc's. **The sounds:** they
  are the Tempest's, and nobody has listened to them with this scene.
- Whether the late-game spirit gauge holds 28: the costliest retail S-move, Hand of Fate,
  costs 25 (the two combos take the whole gauge). If the gauge after the Legend's Trial tops
  out lower, the cost drops to 25. **Answered 2026-12-20: it does.** The party's gauge is the
  sum of the four members' own maximums, capped at 99 (`src/game/system/inventory.c`, the
  party totals at 0x2D0 of `party_derived_stats`, which a battle copies into
  `party_spirit->limit`). On the Thor, the party at the trial-4 checkpoint (Vyse, Aika, Fina
  and Gilder) held 52 in the Legend's Trial, and the trial-1 party already held 22. So 28
  stays.
- Six rows: the field screen's S-move list holds six per member and Vyse's five plus this
  one fill it; a seventh for him would need a scrolling list.
- How a scene without a hit command lands its hit (463 of the disc's 625 move scenes have
  none): Six-Moon Tempest will carry its own `ALLHIT`, so this does not block it.
- The battle's memory for effect models: new models must fit the pools the battle sizes
  at load; to measure with the first moon.
- The per-action archive `/BEFF/D24%03d00.MLK` (loaded only when it exists): a new move
  does without one. Ids 62 and 63 are not free of it, though (checked 2026-12-20): the
  disc has `D2406200.MLK` to `D2406700.MLK`, and `damage.std` has target scenes keyed
  `(0x18, 62)` to `(0x18, 67)` (rising rings and a pink tint, with their models
  1062xx and so on in those archives). Nothing on the disc plays them: no action record
  table has an `(0x18, 62..67)` record, the menus stop at 61, enemies cast spells 0 to
  35 only, and items do not use action 0x18. They look like six cut moves. A new move 62
  or 63 would play its leftover as its hit, so the mod replaces both scenes in
  `effects/bchara/damage_std.lua` with its own. Its models cannot be loose `E50…` files
  beside the leftover archive, though: with the archive there, the battle looks for them
  only inside it (part 3, "The move's archive"). The mod's own `d240620000.mlk` is read in
  its place and the disc's file stays as it is.
