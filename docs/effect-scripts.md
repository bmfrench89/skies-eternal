# Battle effect scripts (.std) and stage files (.sst)

How every spell, S-move, enemy special, hit reaction and battlefield is put together on
the disc, and the tool that reads them. The moddable form is designed in
the development notes; nothing converts them yet.

Where the facts come from: the byte layouts are the port's converter
(`src/formats/battle_files.c`, which every field below cites); the matching and dispatch
rules are `battle_match_build_tree`, `battle_match_find_next_run`, `battle_kind_sub_match`
and `battle_command_params_apply_to_actor` (`src/game/battle/action_ids.c`,
`commands.c`); the counts were measured on the Mac on 2026-11-18 with
`tools/effects/effects.py survey` over the extracted disc. Only counts are written here.
**A dump of a disc file is retail data: never commit one.**

## The tool

    # Readable text of one file (a command table, an action record table, or a stage archive)
    python3 tools/effects/effects.py dump <extracted>/files/bchara/<name>.std
    python3 tools/effects/effects.py dump <extracted>/files/battle/s001.sst [--raw]

    # Counts over every .std and .sst, and the byte round trip of each one
    python3 tools/effects/effects.py survey <extracted>/files [--json out.json]

    # The schema agrees with the converter's layout table, and the generated header is
    # current (tools/checks.sh runs this); generate rewrites the header after an edit
    python3 tools/effects/effects.py check
    python3 tools/effects/effects.py generate

    # The game's own converter on an extracted disc, without the game: every file to Lua
    # and back, checked byte for byte (decision 0028)
    cmake --build --preset units-only --target effect_disc_check
    build/units-only/effect_disc_check <extracted>/files [-o <dir>] [-v]

`dump` prints each scene and its commands in file order, with the field names from
`config/effect_commands.json` and zero fields left out (`--raw` keeps them). Floats are
printed as the shortest decimal that reads back to the same 32-bit value, or as
`bits(0x...)` when the word is not an ordinary number (67 words in the whole disc, where
a field read as a float holds two halfwords). The tool decompresses AKLZ itself, so it
reads the files exactly as they are on the disc.

`config/effect_commands.json` names every field of the 110 command types and 11 stage
command types. Its widths are the converter's: `check` fails if a row's sizes or field
widths differ from `battle_files.c`'s layout strings, if a name is used twice in a row, or
if a name is not an identifier. 1,606 of 2,244 fields have names from their readers; the
rest are `field_<offset>`, the way unknown functions keep `fn_<address>` (decision 0022),
until a trace says what they do. A field marked `"frames": true` is a frame count, start
or end (what a `retime` scales; 213 so far, marked by name), `"constants": "control"`
writes the field with the named bits of the top-level `constants` table
(`control.abortable`, 0x2000), and `"hex": true` writes it in hex. `records` is the action
record. The tests (`tools/effects/test_effects.py`) run on made-up tables.

The Lua form of the three kinds of file, the C reader and builder (`src/formats/effect_script.c`)
and the writer and compiler (`src/features/effects/`) are decision 0028's; the design is
the development notes. `--extract-scripts` writes the
player's files to `<scripts dir>/retail/effects/`.

## Three kinds of file

| Kind | Files on the disc | What it holds |
| --- | --- | --- |
| Command table | 217 `.std` in `bchara/` (`"%s0.STD"`, e.g. `ma0010.std`, plus `common.std` and `damage.std`); 158 distinct, 59 are byte copies under another name | Scenes of effect commands, keyed by action |
| Action record table | 215 `.std` in `bchara/` (`"%s.STD"`, e.g. `ma001.std`) and 6 in `field/`; 31 copies | Which motion each action of a character plays |
| Stage archive | 136 `.sst` in `battle/` (`sNNN.sst`, beside the `.sml` model archives) | Each battlefield's objects, lights, animations and its 9 by 9 board |

A character's two files share its name: `ma001.std` is the records, `ma0010.std` the
commands (the `0` is the variant `battle_std_table_load` appends). The prefixes are `ma`
(party), `mb` and `mg` (enemies) and `cr` (crew).

### Command tables

A 0x10-byte header (`{u16 entries, u16 4, u32 0, u32 0, u32 bytes after the header}`),
then 0x10-byte entries `{s16 id, s16 group, u32 0, s32 size, u32 offset}` through one
whose id is negative, then the payloads. Each entry names a command (group 3 is the 91
named commands of `lbl_802DD238`, group 5 the 19 of `lbl_802DE208`, most of them marked
`(FP)`) and points at its payload. Payloads start 8-aligned; the 4 bytes after a payload
whose size ends in 4 are padding that no unit reads, and on the disc they hold leftovers
of whatever tool wrote the files (non-zero in 157 of 158 tables). Two tables carry 48
bytes past the size their header declares, also unread.

Every payload starts with the same 0x10-byte header:

| Offset | Field | What |
| --- | --- | --- |
| +0x00 | `kind` | The action this command belongs to |
| +0x02 | `slot` | 0, 1 or 2 (9,048, 1,042 and 12,353 commands). `battle_command_params_apply_to_actor` reads it only while the actor is in action 0x0B or 0x20, when a command must have slot 2 and is matched against the actor's second key; what else reads it is still to trace |
| +0x04 | `sub` | Which one of the action, for actions 0x18, 0x1D and 0x1E only |
| +0x06 | `control` | Bit 0x2000: the command stops when the battle aborts effects (`battle_command_task_abort_check`) |
| +0x08 | `model` | An effect model's seven-digit id (`battle_resource_id_format_name`), loaded when the command starts; 0 for none |
| +0x0C | | Unread; 0 everywhere |

The rest of each payload is the command's own: start and end frames, positions, colours,
keyframe tables, sound numbers. 101 of the 110 types occur on the disc, 22,443 commands
in all. The most common are `PUTMODEL-` (5,145: place an effect model), `PUTMODEL`
(3,912), `UPSMOKE EX` (1,549: a rising particle spray), `UPCIRCLEEX` (1,352: a ring of
sprites), `SE REQUEST` (748: a sound), `MOTION CAMERA` (666) and `POINT LIGHT` (652).

### Scenes

A **scene** is a run of consecutive commands with the same key: the payload's `kind`,
and for kinds 0x18, 0x1D and 0x1E also its `sub` (`battle_kind_sub_match`). That is how
`battle_match_build_tree` splits a table, and the disc's tables are laid out that way:
1,828 scenes. When an actor enters an action, the battle dispatches the scenes whose key
matches the actor's `(kind, sub)` (`battle_match_dispatch_list_nodes` and its siblings),
and every command of the scene starts at once, in file order, each as a task of its own
(`battle_match_dispatch_entries`). A command's frames count from that moment: a
`PUTMODEL` with `start = 30, end = 52` appears 30 frames into the action and is gone at
52. So a scene is a timeline written as a list. The order still matters: tasks run in
the order they were made, and many effects draw random numbers (`game_rand`), so
reordering commands changes the battle's random sequence.

What the keys mean, from the data and the record tables (to be confirmed by a trace):

| Kind | Sub | Scenes | What |
| --- | --- | --- | --- |
| 0x18 | A move's number in the action table `lbl_802AD440` (0 to 35 the spells, then the specials) | 146 | Party magic and S-moves. Every party member's records send all 36 spells to one casting motion; their own files hold only their S-moves (six in `ma0010.std`), and the spells' visuals are scenes of `common.std` (22) and `damage.std` (49, the target's side) |
| 0x1D | The enemy move's number in the same table | 326 | Enemy specials, in the enemy's own file, and their hit side in `damage.std` |
| 0x1E | A system effect's number | 53 | Shared effects: `common.std` and `damage.std` hold most; called by number from the battle code (`0x1E/0x26`, `0x1E/0x29`, `0x1E/0x2B`, ...) |
| Others | none | 1,303 | The character's ordinary actions (idle, moving, the swing, hit reactions, KO, victory); the record table maps each to a motion. Their meanings are still to trace |

Scene sizes vary from one command (1,022 scenes) to 449. The longest are S-moves: one
party S-move has 227 commands. The latest start frame on the disc is 988 and the median
scene ends at frame 100.

Only 162 of the 625 move scenes (kinds 0x18 and 0x1D) contain a command that decides
who is hit (`RANGEHIT`, `COLISION BOX`, `ALLHIT`, `CONE COLISION`, `DAMAGE SET`;
[battles.md](game/battles.md) describes the three shapes). The others hit their one
target when the motion ends, or at the frame a `SET COMMAND` with 0x20000000 or a `CALL EFFECT` with
0x800 says ([modding/models.md](modding/models.md), "Its scenes", traced 2026-12-26).

The `(FP)` group is used by exactly 16 tables (`ma0100.std` to `ma0250.std`), one scene
each; what it plays is still to trace.

### Action record tables

A 0x10-byte header (`{s16 0, s16 1, u32, u32 count, u32}`) and `count` records of 0x18
bytes: `{s16 action, s16 type, s16 slot, s16 motion, u32 flags, s16 value, s16 height,
f32, f32}` (fields and readers at the top of `battle_files.c`). Each record says which
motion an action plays; for actions 0x18, 0x1D and 0x1E `value` is the sub, so a party
member has one record per spell and S-move. 5,301 records on the disc. The first float is the
number of frames the motion blends in from the pose before, the second how many of its frames pass
in one frame (seen 2026-12-26 with motions of our own; the fields keep their older names, `speed` and
`blend`). A mod may give `slot` by name instead of the disc's number
([modding/models.md](modding/models.md), "The action records").

### Stage archives

A `.sst` is an archive of 0x10-byte entries `{s32 key, u32 offset, u32 size, u32}`
(the same layout as the `.sml` model archive beside it), each entry a **stage command
buffer**: a u32 count, count + 1 records of 0x10 bytes (`{s16 type, s16 0, ...}`, the
last `-1`), then the payloads back to back, sized by type
(`battle_stage_layout_command_buffer`, run by `battle_stage_run_command_list`):

| Type | Name | On the disc | What |
| --- | --- | --- | --- |
| 0 | `MODEL_RECORD` | 1,285 | A stage object: model index, kind, position, rotation, scale |
| 1 | `LIGHT_LIST` | 136 | The stage's light and ambient colour |
| 2 | `PATH_WAVE` | 3 | Vertices that ripple along a path (water) |
| 3 | `UV_SCROLL` | 87 | A scrolling texture (clouds, waterfalls) |
| 4 | `ROTATE` | 92 | An object that turns |
| 6, 7 | `SCALAR_STEP`, `WAVE` | 0 | A step and a bob; unused |
| 8 | `UV_FLIPBOOK` | 194 | A texture that cycles through cells |
| 9 | `FACE_DIRECTION` | 97 | An object that faces a direction |
| 10 | `LIGHT_FADE` | 4 | The light fading to a colour |
| 11 | `MOVE_TO` | 1 | An object moving to a point |

The first entry of each archive ends with the **battle board**: 81 bytes, the kinds of
the 9 by 9 cells the pieces stand on (`battle_board_build_collision_grid`), and six more
unread bytes in three files. Over all 136 boards, 7,540 cells are open (0) and 3,287
blocked (1); 2, 3 and 4 are rare. In 41 entries the last payload (`UV_FLIPBOOK`) is 2
bytes short of its size; the two missing halfwords are unread.

## Round trip

`survey` rebuilds every command table and stage buffer from its parsed fields and
compares it with the disc. On 2026-11-18: every file parsed (no errors, no command
without a layout), and every rebuilt file matched the disc in every byte the game reads.
The only bytes that differ are the alignment pads and the two tables' tails above, which
no unit reads; the design's checks compare the same set of bytes.

The C converter does the same and more (`effect_disc_check`, 2026-11-18, in the Mac's Linux
shell on Endymion's disc): all 574 files (484 distinct; 217 command tables, 221 action
record tables, 136 stage archives) build back to what the game reads, convert to Lua, and
the Lua builds to the same bytes. The whole run takes under a second.

## In a mod

A mod changes these files with Lua under `effects/` (a patch adds or replaces scenes and
records, or a whole file stands in place of the disc's); the port builds the file from the
disc's at start-up. How: [modding/files.md](modding/files.md#battle-effect-scripts) and
[new-moves.md](new-moves.md) part 1. This is a fork addition (bmfrench89/skies-eternal).
