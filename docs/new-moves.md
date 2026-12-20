# New S-moves (plan)

Status: planned (2026-12-19). Nothing on this page is built yet; it is the plan the work
follows, and it becomes the feature's page as the parts land.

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
tests in `tests/effects/effect_merge_tests.c`); to be seen on the Thor.

A mod adds or replaces scenes and records of a character's effect files without carrying
the disc's own: `effects/bchara/ma0000_std.lua` in the mod folder (named as
`--extract-scripts` names the disc's `bchara/ma0000.std`) returns what the converter
writes, with `patch = files.bchara.ma0000_std` in place of `source`:

```lua
-- mods/sky_sanctum/effects/bchara/ma0000_std.lua
local m = models -- the mod's own model ids
local tempest = {
  stage_fade { slot = 1, control = control.abortable, action = 24, flags = 0x4000 },
  motion_camera { control = control.abortable, model = m.cam_draw, finish = 40 },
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

- The magic table moves to a host array of 64 records (the disc's 62 copied in at load,
  as the port fills every retail table), with `magic_descriptions` 64 long; the weapon
  table that follows the retail one stays where it is.
- `patch.super_moves { [62] = {...} }` and `super_move_learning` take 62 and 63 (the
  growth file's 62 learning pairs get a host table of 64).
- The loops that stop at 59 learn the two: `battle_smove_list` (0x24 to 0x3B),
  `inventory_query_special_arts` (whose six rows per member get a bound check: Vyse's five
  S-moves and Six-Moon Tempest fill them), `party_member_learn_super_moves` and
  `relearn`. The combos (60, 61) keep their own menu.
- A field-script call teaches a move outright (`party_learn(member.vyse,
  super_moves.six_moon_tempest)`), for a prize; Moonberry learning works as for any S-move.

Proof: a new S-move with a copy of an existing scene appears in the menu, costs its SP,
deals its damage, survives a save and load, and a save that knows it loads in a game
without the mod (the bit is simply never listed).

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
  they are.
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

## Order and checks

1. Effect patches (part 1), proven with a recolour of an existing move.
2. Ids 62 and 63 (part 2), proven with a copied scene.
3. New model files from Blender (part 3), proven by one moon in an existing scene.
4. Six-Moon Tempest's scene (part 4), balanced in the Six-Moon Ring on the Thor.

Each part keeps `tools/checks.sh` green, adds unit tests on made-up data, and is checked
on the Thor before the next starts. No retail bytes go into git: the mod carries its own
scenes and models only.

## Open questions

- Whether the late-game spirit gauge holds 28: the costliest retail S-move, Hand of Fate,
  costs 25 (the two combos take the whole gauge). If the gauge after the Legend's Trial tops
  out lower, the cost drops to 25.
- Six rows: the field screen's S-move list holds six per member and Vyse's five plus this
  one fill it; a seventh for him would need a scrolling list.
- How a scene without a hit command lands its hit (463 of the disc's 625 move scenes have
  none): Six-Moon Tempest will carry its own `ALLHIT`, so this does not block it.
- The battle's memory for effect models: new models must fit the pools the battle sizes
  at load; to measure with the first moon.
- The per-action archive `/BEFF/D24%03d00.MLK` (loaded only when it exists): a new move
  does without one.
