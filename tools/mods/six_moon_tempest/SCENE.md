# Six-Moon Tempest: the effect commands its scene uses

What each command of the battle scene does, read from the code and the disc's scenes on
2026-12-20, for writing `scene(move(62))` (docs/new-moves.md part 4; the numbers it places
pieces at are `tempest_layout.py`). Nothing here has been seen in the game yet; "uncertain"
marks what is read but not proven. Field names are `config/effect_commands.json`'s (the Lua
names). Disc scenes are cited as "retail example" with the command's shape only, never
their bytes.

Frames: every command of a scene starts at once when the scene does and counts its own
frames from there (docs/effect-scripts.md "Scenes"), so `start`, `finish` and the like are
frames of the scene. A command's first drawn frame is `start + 1` (the task sets itself up
on frame `start`, `battle_attached_effect_tweaked_task` case 1, and draws from the next
frame).

## Where a model stands: `putmodel_minus`

The command for one model (5,340 on the disc). Handler `battle_command_putmodel_minus_start`
(commands.c), per frame `battle_attached_effect_tweaked_task` (command_screen.c).

| Field | Meaning | Evidence |
| --- | --- | --- |
| `model` | the effect model's id; the file is the move's archive member | commands.c `battle_command_putmodel_minus_start`; new-moves.md part 3 |
| `flags` low nibble | where `base` is measured from: 0 relative to the acting character (his position and facing, `battle_object_local_to_world`), 1 world coordinates (`battle_vector_copy`), 3 relative to his weapon node (`battle_character_aim_at_last_node`), 4 and 5 attached to joint `parameter` of his model | the task's `switch (flags & 0xF)`; retail examples with 0, 1, 3, 4, 5 |
| `flags` 0x00800000, 0x20000000 | additive-style output; every one of 2,220 disc `putmodel_minus` commands has 0x800000 | `battle_effect_render_context_init`; disc survey |
| `flags` 0x04000000 | drawn as a billboard sprite, not a model; not used by our meshes | the task's `draw_quad` branch |
| `base` | the position, measured as the nibble says | `battle_vector_copy(&base, &current)` in state 1 |
| `velocity` | added to the position every frame in `active_end` to `active_reset` (frames of the scene; when `active_end` is not below `active_reset`, the window ends at `finish`), counting only frames from `start` on; a straight move, no easing; the position stays where it ended | the task, state 3: `if (frame >= active_end && frame < active_reset) current += velocity`; state 1 sets `active_reset = finish` |
| `initial` | rotation in degrees about x, y, z, set once (times 182.04445 into binary angles) | state 1, `words_28 = 182.04445 * initial` |
| `word_delta` | degrees a frame added to that rotation, always when `word_start == word_end` (both 0), else from `word_start` to `word_end` | state 3 |
| `initial_vector`, `vector_delta`, `vector_start`, `vector_count` | the scale (x, y, z), 1,1,1 for its own size; each frame from `vector_start`, for `vector_count` frames, `vector_delta` is added; never below 0 (`second_delta`, `second_start`, `second_count` is a second such ramp) | state 3; retail examples growing a ring (`initial_vector` 0.5, `vector_delta` 5) |
| `active`, `fade_in` | fades in over `fade_in` frames from frame `active` (0 fade_in: at once); invisible before | state 1 and 3, `progress` from -1 to 0 |
| `finish`, `fade_out` | from frame `finish` fades out over `fade_out` frames (0: ends at `finish`), then the task ends | state 3 |
| `start` | the frame it begins (first drawn the next) | state 1 |
| `parameter` | the joint for modes 4 and 5; 0 for modes 0 and 1 | `battle_effect_attachment_matrix_create` |
| `pair` | texture-cell pair for the first drawable chunk; unused here | state 1 |

Scale is about the model's own origin, so a model with its base at y 0 (the light column)
grows upward when only y is scaled. A model stays where its `velocity` left it after the
window, so a path of several straight legs is several commands in a row, each starting
where the last finished (the new one's `start` equal to the old one's `finish`: the old draws
its `finish` frame and the new its `start + 1`, no gap, when `fade_out` is 0).

Uncertain: the order the three rotations apply in, and the sign of a roll (the slash's
`SLASH_ROLL` in the Lua is a guess to flip if it looks wrong); how `flags` bit 0x20000000 and
0x800000 differ in blend (the disc always sets 0x800000, so ours do too).

## Where things stand in the scene (space)

- **Mode 0** is relative to the acting character, +Z the way he faces. Mode 1 is world
  coordinates. Cameras of `motion_camera` (mode 0) use Vyse's space too (models.md "A
  camera for MOTION CAMERA").
- **`ranbu_haichi`** moves characters to world positions: `position`/`scale` place the
  owner (x, y, z and a heading in degrees; the y is kept as the owner's own), `position_24`/
  `scale_30` its partner, `battle_character_resolve_partner`'s character (the owner's chosen
  target). From frame `start` the owner and partner are held there; at `finish` they go back.
  With `position_24` and `scale_30` all zero, or when the partner is the owner, only the
  owner moves. The disc's Cutlass Fury places Vyse at (0, 0, 0) heading 0 and the target at
  (0, 0, 55.1) heading -180: a single target, 55 ahead of Vyse. That is no guide for an
  all-enemy move: world +Z is the PARTY's side (below), and a first version of ours that put
  pieces at world z 55 hung them among Aika and Fina on the device. Ours is now an owner-only
  ranbu (no `position_24`/`scale_30`): Vyse at world (0, 0, 30), heading 180 (facing -Z),
  and every piece in mode 0. Evidence: `battle_command_ranbu_haichi_task`
  (command_lights.c); the heading is **uncertain** until seen on the device (-180 faces +Z
  in the retail example, so 180 should face -Z).
- **The board** is 135 units square, 9 by 9 cells of 15, centred on the world origin; the
  enemy side is rows 1 to 5 (z -45 to 15, middle row 3 at -22.5), the party's rows 6 and up
  (z 30 and more; docs/game/battles.md; `battle_character_mark_grid_cells`: cell =
  (67.5 + coordinate) / 15, rows along z). So with Vyse at world z 30 facing -Z, the enemy
  half's middle is about 55 ahead of him (local z 55), the party behind him. The target is
  not moved, so the line is an estimate from the board's middle; other enemies stand on
  their cells. **Uncertain**; the scene spreads its pieces across x -30 to 30 around it.
  `magic_haichi` (id 0x3A, rings up to 8 characters round the owner or partner) is an
  untried way to place enemies exactly. A mode 0 piece takes Vyse's place and heading once, on
  its first frame (`battle_effect_attachment_matrix_create`), and keeps them: if his motion (64)
  moved him, the pieces would stay where they started.

## Moving a model over time

There is no easing or path command for a model: a straight leg is `velocity` over a window; a
curve is several legs; a swirl is legs through a turning point. Rotation is `word_delta`,
growth `vector_delta`. Lua can build the legs in a loop (new-moves.md part 1).
`move_model` (id 12) is the one with a collision callback (projectiles) and `fade_model`
(id 18) binds a model to a joint; neither is used.

## Lights

- **`point_light`** (`battle_command_point_light_task`, command_lights.c): a light at
  `source`, placed as `type`'s low nibble says (0 actor, 1 world, 3 weapon, 4 and 5 a joint of
  the actor by `argument`). Its colour `target` ramps from 0 to the vector over
  `first_duration` frames from `start`, holds to `finish`, and ramps back over
  `second_duration` after it, then the light is released. `resource_index` picks one of
  light slots 1 to 3 (the disc uses only those): a task whose slot is held by another task
  ends at once, so two lights at the same moment need two slots. `base_first`/`base_second`
  are two scalars handed to the light (its near and far range, from the disc's values: 3 to
  116, 11 to 26, 51 to 72). Retail examples: Rain of Swords, Cutlass Fury, the combo. The
  scale of `target` is **uncertain** (the disc uses 1 to 5 and also 45 and 66); ours stay
  under 3.5.
- **`stage_light`** (`battle_command_stage_light_task`): drives stage light `resource_index`
  (0 the main one): its three vectors move to `first_source`, `second_source` (and a fixed
  default direction) over `first_duration` frames from `start`, hold to `finish`, then go
  back to what they were over `second_duration`. Which of the two sources is the key light and
  which the ambient is **uncertain**; ours follow Cutlass Fury's shape (blue first, grey
  second).
- **`stage_fade`** (`battle_command_task_four_timed_actions`, overlays_trails.c;
  `battle_stage_start_fade_bit28` to `bit31`, pieces.c): four timed actions: at frame
  `threshold`, dim the stage's first channel over `action` frames; at `threshold_14`, start
  the second dimming over `action_16`; at `threshold_18`, bring the first back over
  `action_1a` frames; at `threshold_1c`, the second back over `action_1e`. Thresholds count
  from the scene's start; an action of 0 is skipped. `flags` 0x4000 holds a stage flag while
  the task runs, and with it some kinds of piece stay whole and go all at once
  (`tools/mods/dragon_pearl/SCENE.md`, `stage_fade`). A dim cannot be held part-way: each
  object's value falls by 1/`action` per frame to -1, where it is not drawn at all (pure
  black), and resets to 0 when neither flag is set (`battle_stage_backdrop_motion` /
  `battle_stage_foreground_motion`, pieces.c). The only softening is a slow dim: ours is 220
  frames for the first channel and 160 for the second (black late), back at 296 over 20.
  Cutlass Fury's own is 16 and 16. Which is the background and which the characters is
  **uncertain**.

## Screen flash and fade

**`texscreen`** with no `model` and `flags = 0x20200000` is a full-screen coloured quad
(`battle_texture_flash_task`, overlays_trails.c): opacity rises over `fade_in` frames from
`fade_in_start` (not before `start`), holds to `finish`, then falls over `fade_out`;
`red`, `green`, `blue` its colour (0x20000000 draws it additive: blend values 8 and 10).
Retail examples: Rain of Swords' five white flashes, Cutlass Fury's white flash at its
end (fade_out 16). `stage_fade` (above) is the fade of the field; `chara_fade` fades
characters by `selector` (0 other party members, 1 the enemies, 5 the owner), which the
scene does not use.

## Sound

**`se_request`** (`battle_command_se_request_task`, command_fades.c): at frame `start`
plays entry `sound` of `battle_action_sound_ids` (via `battle_action_sound_id_at`), on
channel `channel` (7 in the disc's scenes) at `priority` (0, or 1). `mode` 6 picks at random
one of `sound`, `sound_24`, `sound_26`; modes 4 and 5 wait for a trigger; `finish` is
read only by modes 2 to 4. Retail commands carry `control = 0x8000` (not abortable). The
ids are the disc's own: ours are borrowed by what the disc plays them with (28 a cast
opener, 81 three soft pings in a row in the heal scene, 25 the hit thud of kinds 0x21 and
0x23, 111 and 49 sparkling ticks, 62 and 95 a shot's whoosh, 115 after a burst). The table
has no names and nobody has listened to them for this: **uncertain**, and all in one block
of constants at the top of the Lua. The disc's S-move scenes play no `se_request` at all
(their sound is elsewhere), so there is no move-sound example to copy.

## Cameras

**`motion_camera`** plays a camera file from the move's archive (models.md "A camera for
MOTION CAMERA"): `model` the id, `flags = 0x8000000` hold the last frame until `finish`,
`start`/`finish` scene frames (the camera's own frame 1 is the frame after `start`), `mode`
0 Vyse's space, 2 world space. 773 of the disc's 780 use 0x8000000. Our five are
5000600 to 5000604, one per beat; a beat of N frames is a camera of N+1 keys.

**`system_camera`** is the battle's own camera director, not a camera file: `mode` picks the
shot (7 to 9 and 18 look at, 10 and 11 swing round a point, 1 glide to the target, 2 follow
the partner, 0 orbit then cut, 14 frame a pair), `flags` its options, from `start` to
`finish` (`battle_command_system_camera_task` and its `battle_camera_action_*`, command_camera.c).
It is what the disc's scenes put after their last `motion_camera` to hand the view back;
Rain of Swords (also an all-enemy S-move) ends with `flags = 0x84001000, mode = 10`, ours the
same. What each flag bit does is **uncertain**.

## Landing the hit on every enemy: `allhit`

`battle_command_allhit_start` and `battle_expanding_ring_task` (command_lights.c): from frame
`start` a ring of radius 0 grows by `rate` units a frame around `battle_ring_origin` (a
constant in rodata, taken to be the stage centre; not read), and each enemy of the owner
(`battle_characters_on_opposite_sides`) the ring reaches (3D distance from the origin less
than the radius) is selected once, which starts the owner's action on it
(`battle_object_prepare_update`), the hit and the hit-side scene (`damage.std`, keyed by
the move). A `rate` of 0 starts the radius at 202.5, which reaches all of them in one frame.
Once the radius passes the board's edge (67.5, `battle_point_xz_within_67_5`) it is
multiplied by 1.5 for one last pass (so every enemy within about 100 to 115 is reached) and
the task ends. The disc's `allhit` commands all use a `rate` of 7 to 8 and a `value` of 0
or -2147483648 (`value` below 0 is passed on as a flag of `battle_object_prepare_update`;
its meaning is not read). So the first target, 55 from the centre, is reached about 8
frames after `start`, an enemy at the centre on `start`; the scene starts the ring at 258
to land the first hit at 262. Evidence: the code, and 9 retail examples. No `set_command` goes with it: Cutlass Fury's `set_command` (options
0x20000000) re-issues the owner's saved command after `countdown` frames, which is how a
single-target move lands, and Rain of Swords, the all-enemy one, has none.

## The hit side: `damage.std`

The target's scene keyed `(0x18, 62)` is dispatched on each struck enemy (new-moves.md
"Open questions"); its commands carry `slot = 2` as the disc's do (the match in
`battle_command_params_apply_to_actor`, commands.c, takes only slot 2 while the character is
in action 0x0B or 0x20) and mode 0 is relative to the struck enemy.

## Characters

**`chara_color`** (`battle_command_chara_color_task`, overlays_trails.c): tints the owner
(in a hit scene, the struck enemy) with `red`, `green`, `blue`: intensity `initial` rises by
`rate_in` a frame in `in_start` to `in_end` up to `limit`, and falls by `rate_out`
(negative) in `out_start` to `out_end`; the task ends when the intensity drops below 0 or
both windows are past. The tint colour is global: a second `chara_color` with another colour
at the same time only sets its own target's colour. Retail examples: the combo and every
damage scene. **Uncertain**: the units of `limit` (0.4 to 1.0 on the disc).

## Left out (to try later)

`motion_pause` (hold Vyse's pose; needs his motion's frames), `weapon_cont` and `fade_model`
(the cutlass's glow, by joint), `chara_fade`, `pul_pack` (controller rumble),
`magic_haichi` (arranges up to eight characters on a ring round the owner or his partner:
a way to put every enemy on a known line, `battle_command_magic_haichi_task` in
command_fades.c; untried) and the particle sprays `upsmoke_ex`, `sparc`, `upcircleex`,
whose many unnamed fields are not read yet.
