# Dragon Pearl: the battle effects of Aika's new S-move

Everything Aika's Dragon Pearl shows in battle (magic id 63, the prize of the Twin Dragon Pagoda;
[docs/new-moves.md](../../../docs/new-moves.md) part 5): ten models that move, ids 5001100 to 5001400,
and seven cameras, 5001600 to 5001606, packed in one archive, `d240630000.mlk`. All of it is made
from nothing by the scripts in this folder: no game data goes in.

    python tools/mods/dragon_pearl/build.py --blender <blender.exe, or a python with bpy>
        [-o build/dragon_pearl] [--write] [--look]

`--write` copies the archive into the mod, `assets/mods/twin_dragon_pagoda/files/beff/d240630000.mlk`.
A build takes a few seconds and gives the same bytes every time. What happens in the scene, frame
by frame, and why each command is there: [SCENE.md](SCENE.md).

## The scripts

- `pearl_layout.py`: where and when everything is, the one place the numbers live (Aika, the enemy
  line, the pearl's three places, the beats, each piece's first and last frame). Start here.
- `pearl_models.py` (Blender 5.x): the dragons' solid parts, the head, the jaw, the legs and the
  tail's tuft. Rough cages rounded by subdivision, with the open air each corner sees kept as its
  shade. Writes `parts.json`.
- `pearl_flight.py`: the way each dragon flies, one track that the head runs along and the body
  follows.
- `pearl_dragon.py`: a dragon, 59 parts: 31 rings that a scaled skin is stretched over, the solid
  parts, the whiskers, and the light round the body.
- `pearl_pieces.py`: the night, the sigil, the pearl, the rings and blows on the enemy line, the
  burst, the shed scales, and the strike on each enemy.
- `pearl_cameras.py`: the seven cameras, an eye and a target a frame.
- `pearl_textures.py OUT_DIR`: the 15 pictures (numpy and Pillow, fixed seeds). Every name begins
  with `dp_`: the game finds a picture by its name over every file it has loaded.
- `pearl_file.py`: the writer of the model files, on top of `tools/models/ninja_write.py`. It does
  what `models.py new` does not: a motion in the file, a skin over many parts, strips lit by a
  picture of light, and pictures of plain grey light.
- `pearl_look.py`: draws the finished archive with numpy alone: `storyboard.png` (each beat near its
  first frame, at its middle and at its last, through the beat's own camera, with stand-ins for
  Aika, three enemies and the arena) and `models.png` (each model alone). `build.py --look` runs it;
  about a minute. It is not the game's renderer: the battle's lights and tint are not in it.
- `build.py`: all of the above, then the checks, then the archive.

The build stops when a file does not read back as it was made, a motion ends before its piece does,
a camera is shorter than its beat, its view turns more than 12 degrees in a frame or its eye comes
near Aika or a dragon, or the rows of the mod's scene files (`effects/bchara/ma0010_std.lua`,
`damage_std.lua`) are not those of `pearl_layout.py`. The mod's side of the move is held by
`tests/effects/mod_moves_tests.c`.

Output folder: `parts.json`, `tex/` (the pictures, to look at), `parts/` (the 17 files), `beff/`
(the archive), and with `--look` the two pictures.

## The models

File name inside `parts/`: `e` + the 7-digit id + `.mld`. Frames are the scene's; a model's motion
starts with its command and runs a row a frame. Aika is 18 units tall.

| Id | Piece | Frames | Parts | Triangles | Bytes | How it is drawn |
| --- | --- | --- | --- | --- | --- | --- |
| 5001100 | gold dragon | 41 to 265 | 59 | 11,516 | 391,648 | solid, lit by a picture of light; a glow round it |
| 5001101 | silver dragon | 41 to 265 | 59 | 11,516 | 377,984 | the same |
| 5001200 | sigil: a pearl's whirl, a key pattern, two dragons in light, a border of clouds | 2 to 280 | 7 | 402 | 79,488 | light (added) |
| 5001230 | 26 gold scales | 252 to 309 | 27 | 624 | 56,448 | solid, lit by a picture of light |
| 5001231 | 26 silver scales | 252 to 309 | 27 | 624 | 56,640 | the same |
| 5001240 | marks: 20 rings of light on the water, 12 blows, 52 glints | 112 to 238 | 105 | 2,032 | 131,456 | light |
| 5001300 | pearl: a ball with depth, a halo, flames | 10 to 254 | 19 | 2,532 | 135,744 | solid and lit; the rest light |
| 5001310 | burst: heart, dome, two rings, pillar, 12 rays, 34 sparks | 250 to 281 | 58 | 518 | 72,224 | light |
| 5001320 | strike, on each enemy hit | 0 to 20 of the hit | 6 | 72 | 20,832 | light |
| 5001400 | night: sky, lake, mist, clouds, stars | 4 to 298 | 8 | 852 | 87,712 | see-through and light; the only one that fades |

The archive: 17 members, 30,688 triangles, 1,422,672 bytes. The pictures are 221,280 bytes of it,
none larger than 256 a side.

## Layout (pearl_layout.py)

Space is the battle effect's mode 0, as the Six-Moon Tempest's: the origin is Aika's place on the
ground, +Y up, +Z the way she faces, towards the enemies.

| Name | Value |
| --- | --- |
| `ENEMY_Z`, `ENEMY_XS` | 55; -20, 0, 20 (three stand-ins; the rings of light lie from x -40 to 40) |
| `WAKE` | (0, 26, 4), where the pearl wakes to, over her head |
| `HIGH` | (0, 40, 55), where it hangs over the enemies |
| `LAND` | (0, 4, 55), where it strikes |
| `DROP`, `STRIKE` | frames 240 and 252: the pearl falls, and lands |

## Cameras

A beat of N frames is N + 1 keys, since a camera's first key is never shown. The view is 60 degrees
up and down, and always level. In the scene: `motion_camera { model = 5001600, flags = 0x8000000,
start = 0, finish = 44 }` and so on.

| Id | Beat (frames) | Eye, first to last | Target, first to last |
| --- | --- | --- | --- |
| 5001600 | sigil (0 to 44) | (4, 47, 27) down to (-13, 7, 43), from above her to low before her | (0, 0, 3) to (0, 17, 2) |
| 5001601 | flight (44 to 78) | (-5, 15, -33) to (-3, 20, -40), behind her | (0, 15, 20) to (0, 33, 52), up after the pearl |
| 5001602 | coil (78 to 112) | (33, 33, 92) round to (-20, 40, 109), on the enemies' side | (0, 38, 55) to (0, 39, 55), the pearl |
| 5001603 | gold sweep (112 to 146) | (17, 14, 9) round Aika to (-13, 17, 12), before the line | (54, 20, 62) to (-18, 14.5, 55), with gold's head |
| 5001604 | silver sweep (146 to 183) | (-30, 20, 107) to (13, 19, 110), behind the line | (-58, 15, 46) to (8, 14, 49), the way back |
| 5001605 | ring (183 to 240) | (-25, 4.5, -19) to (-15, 4, -32), low by her side | (0, 31, 55) to (0, 36, 55), the ring |
| 5001606 | fall (240 to 280) | (24, 13, -27) to (29, 22, -38), wide, behind her | (0, 32, 55) to (0, 14, 55), the line |
