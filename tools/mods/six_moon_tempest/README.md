# Six-Moon Tempest: new effect models

The battle-effect models of Vyse's Six-Moon Tempest (docs/new-moves.md part 4), all drawn
and modelled from scratch: no game data. 27 model files, ids 5000100 to 5000501, written
with `models.py new` (docs/modding/models.md "A new effect model") and read back with
`models.py export` to prove they parse; five camera files, ids 5000600 to 5000604, one per
beat; and all 32 packed into one archive, `d240620000.mlk` (the numbered name the battle
reads in place of the disc's `D2406200.MLK`, docs/new-moves.md part 3 "The move's archive").

    python tools/mods/six_moon_tempest/build.py --blender <blender.exe> [-o build/six_moon_tempest] [--write] [--look]

- `tempest_textures.py OUT_DIR`: the 27 pictures (numpy + Pillow, fixed seeds, RGBA,
  power-of-two sides 16..256). Additive models use their alpha as light.
- `tempest_models.py` (Blender 5.x, `blender -b --python tempest_models.py -- TEX_DIR OUT_DIR`):
  one `.glb` each, double-sided, Extend wrap. Blender Z is up, so the ground plane is XY.
- `tempest_look.py`: the `--look` preview (flat-shaded Blender render of each glb; it ignores
  alpha, so it checks shape, size and facing, not the glow).
- `tempest_layout.py`: the scene's layout as named constants, the one place the numbers live
  (Vyse, enemy line, moon spots, full moon, slash path, beats). The cameras, the preview
  and the scene's models use it; tune it there. See "Layout" below.
- `tempest_cameras.py`: the five cameras, a glb of one animated camera node each (a Bezier
  eye path and target path, eased in and out, a key every frame), no Blender needed.
- `tempest_preview.py` (Blender): renders each camera at its first, middle and last frame
  over stand-in boxes and spheres from the layout. Not the game's view: the field of view
  (60 degrees vertical, 4:3) is a guess.
- `build.py`: textures, models, cameras, `models.py new` per file (`--name` is the file's
  stem, `--blend` as in the table), `models.py export` read-back of the models, then the
  archive (`ninja_write.archive`, members keyed by model id, header `0x18, 62, count, -1`),
  its check, `tex_sheet.png` (every picture on a dark ground) and `camera_sheet.png`.
  `--write` copies the archive alone to `assets/mods/sky_sanctum/files/beff/d240620000.mlk`.

The archive check: `ninja.archive_members` gives 32 members with the right keys, every
model reads with `ninja.py`, every camera samples with `new_model.sample_camera` (eye never at
the target, the view turns under 30 degrees a frame).

Output folder: `tex/`, `glb/`, `camglb/`, `parts/` (the 32 .mld files, only parts of the
archive), `beff/d240620000.mlk` (the build's output), `check/` (the read-back),
`cameras.json`, `cam/` and `camera_sheet.png` (the preview), `look/`.

## Ids

File name: `e` + the 7-digit id + `.mld` (the game's `E` + id/100000 as 2 digits, the next 3
digits, the last 2).

| Id | Piece | Shape (half-size or size, game units) | Blend |
| --- | --- | --- | --- |
| 5000100..5000105 | moons: green, red, purple, blue, yellow, silver | three crossed squares, half 8 | additive |
| 5000110..5000115 | halos, same order | three crossed squares, half 14 | additive |
| 5000200 | six-moon sigil | flat square on the ground, half 30 | additive |
| 5000210 | light column | open 14-sided cylinder, radius 4, height 120 (base at 0) | additive |
| 5000220 | sparkle (four-point) | three crossed squares, half 4 | additive |
| 5000230 | dust mote | three crossed squares, half 2 | additive |
| 5000240 | ground flash ring | flat square on the ground, half 16 | additive |
| 5000300..5000305 | crescent blades, moon order | crescent in the XZ plane, 20 long | additive |
| 5000400 | silver full moon | three crossed squares, half 24 | alpha |
| 5000401 | full-moon halo | three crossed squares, half 38 | additive |
| 5000500 | tempest slash | crescent, 60 long | additive |
| 5000501 | slash glow | wider soft crescent, 60 long | additive |

Moon order everywhere: green, red, purple, blue, yellow, silver.

## Layout (tempest_layout.py)

Space is the battle effect's mode 0: the origin is Vyse's ground position, +Y up, +Z the way
he faces, towards the enemies. Vyse 18 tall.

| Name | Value |
| --- | --- |
| `VYSE`, `CHEST` | (0, 0, 0), (0, 8, 0) |
| `ENEMY_Z`, `ENEMY_XS` | 55; -20, 0, 20 (the line spans about -25..25) |
| `MOONS` (moon order) | x -30, -18, -6, 6, 18, 30 at z 55; y 30, 35.12, 37.68, 37.68, 35.12, 30 (an arc, 30 at its ends and 38 at the middle) |
| `FULL_MOON` | (0, 45, 55) |
| `COLUMN_HEIGHT`, `SIGIL_HALF` | 120, 30 (at Vyse) |
| `SLASH` | (-34, 22, 40), (0, 10, 55), (34, 2, 70) |

## Cameras (ids 5000600 to 5000604)

Frame counts: a beat of N frames is N+1 keys (frame 0 is never shown). The finish (290 to
330) goes back to the battle camera and has no file. Each path is eased in and out
(smootherstep). In the game: `motion_camera { model = 5000600, flags = 0x8000000, finish = 40 }`
and so on, at each beat's start.

| Id | Beat (frames) | Eye, first to last | Target, first to last |
| --- | --- | --- | --- |
| 5000600 | draw (0-40) | (-9, 2.5, 26) to (-12, 3.5, 30), low in front of Vyse | (0, 6, 0) to (0, 44, 0), up the column |
| 5000601 | rise (40-110) | (-8, 25, -24) to (-7, 26, -28), over his shoulder | (0, 18, 55) to (0, 38, 55), up to the moons |
| 5000602 | moonfall (110-190) | (-52, 20, 12) through (0, 25, -19.5) to (52, 24, 12) | (-26, 22, 55) to (26, 18, 55), along the line |
| 5000603 | convergence (190-240) | (-16, 3, 12) to (14, 5, 18), low | (0, 36, 55) to the full moon (0, 45, 55) |
| 5000604 | tempest (240-290) | (30, 22, -5) to (24, 26, -20), wide, from his left | (0, 12, 55) to (0, 11, 57), the slash |

The file's target is the eye plus 60 units along the view (only the direction counts), so
`sample_camera` gives points past these.
