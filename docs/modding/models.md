# Models, animations and cameras

`tools/models/models.py` (decision [0027](../decisions/0027-models-as-gltf.md)) turns
the game's model files into glTF 2.0 (`.glb`), which Blender and most 3D tools open, and writes edited glTF back into the game's files. It
reads your own disc's extracted files; what it writes stays under `build/` and is never
committed.

```
python3 tools/models/models.py export <extracted>/files -o build/models --root <extracted>/files
python3 tools/models/models.py import <extracted>/files/field/a002a.mld build/models/field/a002a.glb -o build/mods/a002a.mld
python3 tools/models/models.py roundtrip <extracted>/files --root <extracted>/files
```

Needs Python 3.10 or newer with `numpy` and `Pillow`, and a C compiler (`cc`) for the
fast AKLZ decoder (without one, a slow Python decoder is used).

## What gets exported

The disc holds about 1,800 model files (`.mld`) and 570 archives of them (`.mlk` battle
characters, `.sml` stage sets); an archive exports as a folder with one `<key>.glb` per
member. A full export of the disc is about 7,700 files.

A model file is a list of *records*: the objects of a place (a building, a door, the
player, an effect), each with a position, rotation and scale, up to a few *model
references* (Ninja chunk models: trees of nodes with geometry), *motions* (keyframe
animations of those trees) and *cameras*. In the glTF:

- **Scene nodes are records**, named as the game names them, placed where the record
  places them. Extras: `record` (its number in the file), `local_id`, `key`,
  `rotation_degrees`.
- **Under each record, a holder node per model reference** (`<record>.<k>`, extras
  `model_reference`), and under it the node tree (`<record>.<k>.node<i>`, extras
  `ninja_flags`).
- **Geometry**: a tree whose every vertex belongs to the node that draws it (scenery,
  props) gets a mesh on each node. A tree that shares vertices between nodes (the
  characters) gets one skinned mesh (`<record>.<k>.skinned`) with a joint per node.
- **Materials**: base colour from the texture and the material colour, vertex colours
  where the model has them, unlit where the game draws it unlit, `BLEND` for the
  transparent pass, double-sided (so that both sides can be seen while editing; the game
  picks the sides it draws by the pass, not by the material). Extras keep what glTF has no
  field for: the strip flags, the blend factors, the texture chunk's word, and the raw
  material and texture chunks.
- **Textures** are decoded from GameCube formats to PNG, named as in the file's
  texture archive.
- **Animations**: each motion of a record, for each tree it fits, as
  `<record>.motion<n>.model<k>`, baked at 30 frames a second (the game's rate). Extras
  `record`, `motion` and `model_reference` say which (record names repeat within a
  file). A motion that fits two trees is exported for each; edit one of them. Only the
  channels the motion has are exported; a node it leaves alone keeps the rest pose of
  whichever tree plays it, so a channel added in a tool overrides that, and one deleted
  gives the node back to its rest pose.
- **Shape animations** (the game's shape motions, which move a node's vertices
  themselves rather than its bones): morph targets on the meshes of the tree they fit,
  one for each set of vertex positions (or normals) the motion keys, named
  `shape<n>.vertices.node<i>.key<k>` (`targetNames` in the mesh's extras), and a weight
  animation `<record>.shape<n>.model<k>` that plays the motion (the two keys around each
  frame, blended). Extras `record`, `shape`, `model_reference`, `frames`, `type`.
- **Cameras**: each camera path as an animated perspective camera (`<record>.camera<n>`;
  60° field of view, as the ship battle camera sets it).

`--without goscript,doorwall` leaves out records by name. Some records are logic objects
(script triggers `goscript`, ladders `hasigo1` and `hasigo3`, `doorwall`) whose models
show as plain boxes; the `wall` and `walluv` records are real scenery (trees, potted
plants, whole houses). Strips the game shows as nothing export fully clear: those it
blends with (zero, one), and untextured ones it multiplies with what is behind (blend
(destination colour, zero)). The disc has 1,256 such boxes and 146 specks, inside
Pirate Isle's potted plants (white), the townspeople and creatures (grey 178); none
shows in the game, and glTF, which cannot multiply, drew them as opaque or dark boxes.
Extras keep `multiply`, the colour and the factors (`blend`, named per slot:
`dst_colour` in the source slot is the destination's colour). Eight multiplies with
vertex colours export as an ordinary blend.

**Compared with Dolphin (2026-11-18):** Pirate Isle's village (`field/a002a.mld`, three
viewpoints) and the opening's deck battle stage (`battle/s001.sml`, three frames) match
the game's geometry, textures and placement. The sky is a separate file
(`a002ahiru.mld`, the daytime sky dome). The one difference, an opaque white box
around ten of the potted plants, was the plant's own node 1: an 8-vertex box blended
as a multiply by white, which draws nothing in the game, and which the exporter showed
as an opaque box when its colour's alpha was 255 (the other plants' boxes have alpha 0,
which hid them by chance). It now exports clear.

## Editing and writing back

Open the `.glb`, edit, and export it again as `.glb` (keep the node names and extras:
the importer finds the records and model references by them). Then:

```
python3 tools/models/models.py import <the disc file> <edited .glb> -o <new file>
```

In Blender: set the scene's frame rate to 30 first (Output Properties > Frame Rate;
at Blender's default 24 an animation's last frames are cut off), File > Import > glTF
2.0, edit, then File > Export > glTF 2.0 with the
format *glTF Binary* and *Include > Custom Properties* ticked (the extras ride on custom
properties). Blender puts an armature node above a skinned character's bones and may
re-orient them; the importer folds that node away and takes vertices through the
skin's bind matrices, so either is fine. Keep the node names.

For an archive, give the folder of `<key>.glb` files; members without a file keep their
bytes. The output is uncompressed, which the game's loader accepts, and laid out as the
disc's archives are: the first member right after the entries, each 8-byte aligned (the
port's `skies_battle_archive_to_host` logs any other layout as malformed).

The importer compares the glTF with a fresh export of the original and writes only what
changed:

- **A model reference whose tree changed** (geometry, materials, textures used, node
  transforms) is written anew as a chunk after the model part, and the reference
  points at it. A rigid tree gets one vertex chunk per node and its triangles; a skinned
  tree writes each vertex from the joints that hold it (weighted chunks where several
  do, as the game's characters are made) and draws every triangle from the last node.
  Up to four joint weights per vertex are kept. Records may share one reference (the
  things to look at in a room often name one box between them, and a record can share
  its model with a door's box); a changed tree under a shared reference gets a reference
  of its own, which the record's model list then names, so the other records keep theirs.
- **A changed animation** becomes a new motion (position, angles and, when animated,
  scale; keys only where linear interpolation needs them).
- **A changed image** replaces the texture in the disc texture's own format, at its size
  and with its mipmap levels (CMPR encoded anew, CI4 and CI8 keeping the disc's palette
  when every colour is in it), so the file's textures take the memory they took on the
  disc. The game's texture memory is 12 MB (twice the console's), shared with scripts and
  more; a file that no longer fits leaves its last textures out and the field crashes (the
  log names the texture that did not fit). `--exact-textures` stores changed images as
  RGBA8 instead, which is exact but up to eight times larger; import warns when a file's
  textures grow. A new image name adds a texture (CMPR, or RGB5A3 when it has
  part-transparent texels).
- **A changed camera** becomes a new camera motion: the node's translation is the eye
  and its rotation looks down -Z at the target. The eye gets keys where linear
  interpolation needs them (a disc camera with a spline eye comes back linear, the same
  at every whole frame); the target gets a key a frame, at the distance from the eye the
  disc's camera had at that frame (100 units past its end), since the game steps the
  target rather than interpolating it. The other keys the camera carries (channels 7
  and 8) are kept; a camera with channels no reader is known for is left as it was, and
  import says so. The field of view is not part of the file (the game sets it).
- **A changed shape animation** (its weights, or any of its morph targets) becomes a new
  shape motion. A moved target vertex moves the vertex records it was drawn from (in a
  skinned mesh, through the node's matrix and its share of a shared vertex); then every
  frame is baked from the weights (glTF's base + weight × (target − base)) and keyed
  where linear interpolation needs it. The mesh's vertices must be the exported ones:
  another tool may re-index them (they are matched by position), but adding or removing
  vertices, or renaming or reordering the morph targets, is refused and import says so.
- Everything else keeps its original bytes; a glTF imported unchanged gives back the
  original file byte for byte. `--rebuild` writes every model, motion, shape motion and camera anew.

Not written back yet: `.mll` archives. A node tree's
shape (adding or removing nodes) can change, but the record's motions then no longer
fit it; re-export the animations together with it.

## A new effect model

`import` needs the disc's file under the edit, so what it writes carries game bytes and a
mod cannot ship it. `new` writes a model file from a glTF alone:

    python tools/models/models.py new moon.glb -o e5000100.mld [--name e5000100] [--blend additive|alpha|opaque]

The glb holds one or more mesh objects (triangles, UVs, optional vertex colours) under
the scene's nodes, which become the model's node tree with their transforms; skins,
animations and (with meshes in the file) cameras are ignored (a skin is refused). Each material has a base colour
picture (a PNG) or a plain colour. Pictures must be a power of two from 8 to 256 on each
side; the tool says so and writes nothing otherwise. They are written as new textures
(CMPR, or RGB5A3 when some pixels are part clear), named as the picture is (without
`.png`, at most 31 characters). The game finds a texture by its name, ignoring case, over
every file it has loaded: a second one of a loaded name is not loaded and shows the first
one's picture. So give each picture a name nothing else uses, such as one that starts with
your mod's. Blender's texture "Extension" sets the wrap: `Extend` clamps, as sprites want.

Every strip is drawn unlit and without a specular highlight. `--blend` sets how it meets
the picture behind it: `additive` (source alpha, one; the default, for glows and
sparks), `alpha` (source alpha, one minus source alpha) or `opaque` (the same factors, as
the disc's opaque-picture discs have them, but not in the alpha pass: a picture with no
clear texels shows solid, and the effect command's fade still works on it). That fade does
not reach corners that have a colour of their own: such a model has to come and go by its
motion. Each is written as the disc's effect models of that kind are: the material chunk
0x2113 (additive) or 0x2513, strip flags 0x1B (alpha pass, double sided; 0x13 for
`opaque`), the texture chunk 0x0408 (mipmap D-adjust 4, which every disc chunk has; the wrap
bits are the sampler's), the node flags 0x17 on an identity node, the reference flags 0x160
and global index 0 of the disc's single-picture glows. A material
overrides it with a custom property `effect_blend` (Blender: Material, Custom
Properties) of the same words. A material that is double-sided in the glTF (Blender:
Backface Culling off) gets the strip's double-sided flag. The game's strip drawers do not
read that flag; they pick the sides by the pass. The record's name is the glb's file name
unless `--name` gives one.

The file is one record with one model reference, laid out as the disc's effect models
are. It holds no disc bytes, so a mod can ship it as is under `files/beff/E50xxxxx.mld`
(ids 5000000 to 5099999 are free on the disc). `export` reads it back like any other.

### A camera for MOTION CAMERA

A glb with camera nodes and no meshes gives a camera file: `models.py new cam.glb -o
e5000200.mld`. The effect command `MOTION CAMERA` (`motion_camera { model = 5000200,
flags = 0x8000000, finish = 40 }`) plays it as the battle's camera.

The game does not read an `NCAM` camera here (those are the ship battle's). It reads two
position motions of the file's record, the eye's path and the target's path, and looks
from one at the other; the tool writes them. The file ends in an empty texture table, as
the disc's camera files do: the battle loader registers the textures of every model a move's
archive holds, and a file without a table (0 at +0x10) stops the game. Each camera node gives
a pair, in the order
of the nodes' names, compared as text (`cam10` comes before `cam2`); the command's
`random_count = n` picks one of the first n pairs at random, and with none the first
plays.

Authoring a camera:

- **Space.** Positions are in the glTF's own axes and units, which are the game's: Y up, one
  unit as the models use (a character's fade radius is 11 units; the disc's targets sit 7
  to 9 units up, at a character's chest). With the command's default `mode` (0, 522 of
  the disc's 780 `MOTION CAMERA` commands) they are in the acting character's space:
  origin at his position on the ground, Y up, and **+Z the way he faces**, towards the
  enemies (the game turns both points by his rotation and adds his position every
  frame, so the shot follows his facing). A camera 40 units out on +Z looks back at him;
  the enemy line lies ahead, on +Z (one disc shot aims at a point 32 units ahead; the
  `ranbu_haichi` of the same scene places enemies 55 units ahead). With `mode = 2` (137
  commands) the numbers are in the battle's world space, no turn, with the character's
  height added to Y (the disc's one static shot of this kind sits 40 units out on +Z
  and looks at the origin). The other modes (1, 3 to 6) attach to the character's
  partner or add an offset; they are not checked here.
- **Eye and target.** The camera node's translation, under its parents' transforms, is the
  eye. The camera looks down its own -Z, so its rotation sets where the target is: a point
  100 units along the view (an extra `target_distance` on the camera node changes it;
  the game uses only the direction from the eye to the target). Animate the camera node
  itself, not its parents: a parent's own animation is not read. Roll is not kept (the
  game's camera is level), nor is the field of view (the game sets it).
- **Frame rate and length.** 30 frames a second, as the game's effect clock runs: a key
  is written for every frame from 0 to the last one the animation reaches, and the camera
  runs that many frames (at least 2). The game's clock steps before it samples, so frame
  0 is never shown (the disc's cameras start the same way): frame 1 is the first on
  screen. Without `flags = 0x8000000` (the "play once" bit; 773 of the disc's 780
  commands set it) the camera starts again from its start when it ends; with it, it holds
  its last frame until the command's `finish` frame (with `finish` not past `start`, it
  ends with the motion). `start` and `finish` are effect-clock frames, as for every
  command, so `finish = 40` cuts a 60-frame camera at 40.
- **Between keys.** The game interpolates a key against the one before as that key's value
  plus the difference times (frame / the later key's frame), which is only right when
  the earlier key is frame 0, so every frame is a key and nothing is left between them.
- **Contents.** The file has one record with an empty one-node tree (the disc's camera files
  hold no geometry), so `export` skips it as "no geometry". With meshes in the glb the
  cameras are ignored (the tool says so), since a file's motions belong to its model:
  put cameras in a glb of their own.

Study on 2026-12-20 (`MOTION CAMERA` params, `battle_camera_path_effect_task`,
`battle_key_animation_step_two_stream`, and the disc's `D2403600.MLK`, member 103660, used
by Vyse's scene 36 at its frames 0 to 27): the file's motions are 29 frames each. The eye
runs from (-12.35, 21.58, 39.63) at frame 1 through (-15.61, 18.69, 36.67) at frame 14 to
(-15.00, 1.64, 18.68) at frame 28 (up and in front of him, swooping low), the target from
(1.03, 7.46, -0.19) through (1.03, 7.72, -0.19) to (1.03, 9.00, -0.19) (his chest and
face). Run in the game on 2026-12-20: the Six-Moon Tempest's cameras, written by this
tool, play on the Thor (`assets/mods/sky_sanctum`).

## A new enemy's model

A fork addition (bmfrench89/skies-eternal). An enemy a mod adds with `copy_of` can wear a model of
the mod's own: `model = 300` in its `patch.enemy` ([enemy-scripts.md](enemy-scripts.md), "New
story-battle enemies"). The number is from 200 to 999. The first enemies made this way are the
pagoda's twin dragons (`assets/mods/twin_dragon_pagoda`, models 300 and 301; its thunder oni is
302 and its mirror maiden 303), and everything here was found while making them: read in the battle's code and seen in
the port's own battle code running without the disc. Nothing of it has been seen on a device yet.

### The files

| File in the mod | The game asks for | What it is |
| --- | --- | --- |
| `files/bchara/mg300.mld` | `/BCHARA/MG300.MLD` | the model, its pictures and its motions |
| `effects/bchara/mg300_std.lua` | `/BCHARA/MG300.STD` | the action records: which motion each action plays |
| `effects/bchara/mg3000_std.lua` | `/BCHARA/MG3000.STD` | the scenes of its actions: light, sound, cameras, the moment of the blow |
| `files/beff/f050001ac.mlk` | `/BEFF/F050001AC.MLK` | the effect models and cameras its scenes name |
| `tables/<any name>.lua` | | its moves: `moves` 309 to 404 are free ([game-tables.md](../game-tables.md), "Extra records") |

The first three must be there; when one is missing the log says which, and the enemy wears its
source's model. The archive is wanted only when the scenes name effect models. Its number is the
model's plus 128, in hexadecimal: 300 + 128 = 428 = `1ac`. The battle's intro loads it and keeps
it for the whole battle.

### The model file

- One record, with one model reference. At most 128 nodes.
- **The last node, in the order of the tree, is the point others aim at**: the cameras, the
  numbers, the lights. Make it an empty node, a child of the root, at the height of the chest.
- The corners carry a place and a normal and no colour of their own (`FADING` in
  `tools/mods/dragon_pearl/pearl_file.py`). Corners with a colour can neither fade when the enemy
  falls nor change colour when it is hit.
- Every motion runs 30 frames a second. Motion 0 may not be the entrance: the battle takes an
  entrance with motion 0 for one that has none.
- **The name tag.** The name beside an enemy's health line is a picture in its own model file: 64 by
  64, RGB5A3, named `ts` and something of the mod's own. The name is in rows 32 to 47, and what
  does not fit goes on in the left half of rows 48 to 63. No part of the model has to use it. The
  first picture named `ts...` in the record's list is taken. **Without one the enemy shows
  neither a name nor a health line.** (`twin_tags.py` draws the twins' tags.)
- A picture's name counts over every file that is loaded. Two files may share a name only when the
  picture is the same.

### The action records

`mg300_std.lua` is a whole file: `return actions { record {...}, ... }`. The first record is the
enemy itself (`action = 0, type = 0`): `speed` is how far it walks a frame, `blend` how many degrees
it turns a frame, `height` where its number stands, and flag 0x00400000 says it is wider than one
square. The others have `type = 1` and give an action its motion:

| Action | When | Needed |
| --- | --- | --- |
| 0x01 | its entrance | always |
| 0x02 | it stands | always |
| 0x03 | it turns to its target | no |
| 0x04, 0x05 | its attack beside its target; from where it stands | always, both |
| 0x06 | it walks | when its `flags` let it |
| 0x07 | it stands, badly hurt | no |
| 0x08 | a critical attack | always |
| 0x09, 0x0A | it strikes back at an attack from beside it; from afar | when its `rank` is not 0 |
| 0x0B, 0x20 | it is struck; by magic, a move or a critical attack | always; no (0x0B is taken) |
| 0x0C | it is struck while it guards | when its program guards |
| 0x0D | it dodges | no (0x0B is taken) |
| 0x0E | it falls | no, but see below |
| 0x18, `value` = N | it casts spell N | for each spell its program uses |
| 0x1D, `value` = N | its move N | for each move its program uses |

**A record that is missing where one is needed does not show as an error: the battle waits for
ever.** `mod_fighters_tests` looks for each.

- `slot` is the routine that plays the action. The disc numbers them in a table of its own, so a
  record may give the routine's **name**: `"enemy"` (the record of the enemy itself),
  `"entrance"` (0x01), `"acting"` (0x02 to 0x08, 0x18, 0x1D), `"reaction"` (0x0B, 0x0C, 0x0D, 0x20). The
  counters are 11 and 12 and the fall is 13: the code itself says those.
- `speed` is how many frames the motion blends in from the pose before, and `blend` how many of the
  motion's frames pass in one frame: 1.0 plays it as it was made. (The names are older than
  the knowledge.)
- Flags: 0x08000000 plays once and holds the last frame; 0x00800000 goes on and nobody waits for
  its end (standing); 0x01000000 goes on until it has arrived (walking); 0x10000000 does not turn to
  its target first; 0x04000000 starts over when it is asked for again while it plays. The last is
  for the four `reaction` actions alone: any other action with it never ends.

### What it may do on the board

The `stats` field `flags` is made of these bits (read in the battle's code):

| Bit | Meaning |
| --- | --- |
| 0x001 | It walks. |
| 0x004, 0x008 | The squares it may stand on: the ground, and the squares of the stage's kind 0x7C. With neither, nothing is checked and it may stand where another stands. |
| 0x020 | It stays where it is while others act. |
| 0x040 | It strikes, and strikes back, hand to hand. |
| 0x080 | It strikes from afar (always with 0x020; now and then with 0x040), and strikes back at a blow from afar. |
| 0x400 | It keeps facing its target while it stands. |
| 0x800 | It can dodge. Without it a blow whose roll misses still counts as a hit. |

`width` and `height` are its squares (a square is 15 units, the board nine by nine), and the place in
an event row is its lowest corner. An enemy strikes back only when its `rank` is not 0 and a roll says so.

### Its scenes

A scene of `mg3000_std.lua` belongs to an action (`action(0x04)`), a move (`enemy_move(309)`) or the
entrance (`system(0)`), and its frames run with the motion's.

- **When the blow lands.** Without a word of the scene it lands at the end of the motion.
  `set_command { options = 0x20000000, countdown = 30 }` lands it at frame 30, and the turn still
  ends with the motion. `options = 0x10000000` alone holds the turn and sends the one who is struck
  an action of its own, `value`: with none there the battle stops.
- **A move on several** lands with `allhit { start = 54 }` on all it was aimed at.
- **What is shown on the target.** The scenes of `damage.std` play by themselves on those who are
  hurt, and on nobody who is healed. `call_effect { first = 32, second = 0x1D, first_14 = 313,
  selector = 3 }` plays one at frame 32 on those `selector` names: 0 its own side, 1 the other
  side, 2 itself, 3 the target of the action, 4 the fighter in slot `value`. `flags` say where the
  scene is: 0 `damage.std`, 0x8000 `common.std`, 0x20000000 the enemy's own file, where the scene's
  number is `first_14` plus 300. 0x800 also lands the action, `mode` frames later; add 0x1000, or the
  end of the motion lands it again. The effect models such a scene shows have to be in the archive of the
  one who acts. Only the fighters of this battle have theirs in memory, and a model that is not there ends
  the game: so two enemies can share a scene of `damage_std.lua` only if both archives hold its models.
- **Its cameras.** `motion_camera` as above, "A camera for MOTION CAMERA": mode 0 is the space of the
  one who acts, 3 the target's, 2 the world. Past its last key a shot stands still, so the last
  one can last as long as the scene.
- **Its fall** (`action(0x0E)`). `chara_fade { selector = 5 }` fades the enemy itself, but the
  battle's own camera undoes that every frame: a `motion_camera` of the scene's own has to
  run for its whole length. `damage_set { value = 0, value_12 = 150 }` keeps the battle waiting for
  150 frames, and `fade_in_start` a few frames later, with no `fade_in_duration`, ends the fade once
  the battle has taken the fallen one away. A file without this scene gets the disc's common
  one, and one line in the log.
- **A blow with an ailment.** Effect 0x47 does its damage and then rolls for `status`, with `status_chance` in a
  hundred; the stat of the one who acts in `value_1e` against the one of the target in `value_1f` moves the chance.
  Its scene is that of any blow. The disc's own table has nothing for this effect and no move on the disc uses it;
  the port fills it in (`skies_effect_damage_and_silence` in `status_window.c`), and the ailment it gives is silence.
  Effect 0x46 is the same for an ailment that takes the turn away (confusion): one who is already unable to act is
  only hurt. Effect 9 is sleep alone, with no damage (Shirasagi's Lullaby). Sleep has no end of its own: a blow that
  lands wakes the sleeper, or a cure does.
- **More than one hit.** A move lands once, and that is when its number shows. A scene can still make the one it is aimed
  at start back before that: `colision_box { start = 35, finish = 0, velocity = { 0.0, 0.0, 400.0 }, flags = 0x400 }`
  sends a point straight out from the one who acts, and whoever stands where it comes to starts back, unhurt. This one is
  off the board with its first step. A point that met nobody finds the target of the action, so it is always that one,
  about two frames after `start`. The last hit is the one that lands (Raikirin's Twin Hoof). It has
  to be over before the motion is, for the turn waits for it.
- **A move that does nothing** has effect 2, the battle's empty one. It is for a wind-up (Raikirin's Gathering Storm):
  effect 0 would be a blow at himself.
- **A call.** A move of effect 0x2B brings the enemy in its `value_18`, at the frame of
  `call_chara { ready = 30 }`. The one that comes takes the first free slot, on a square the battle
  picks, or in a fallen one's slot on that slot's own (`summons_fill_fallen`). From then on it is the target of the move, so a `motion_camera` with `mode = 3` that starts a few frames
  later stands before it wherever it lands (Hayate's Crow Call). A scene it plays itself (`call_effect` with
  selector 4) needs its slot, which is only known when just one can be free.

### Checking it

`build/units-only/mod_fighters_tests` reads every fighter the bundled mods bring, all of its files
together: every record and motion it can be asked for, every effect model its scenes name, its
name tag, that its blows land, and the models of the scenes it calls. `mod_models_tests` opens every
model file as the game does. `pagoda_fights_tests` plays the program of each and stops at an action its
model has no record for. All are in `tools/checks.sh`.

### A body made of clay

The pagoda's guardians are made by scripts too, from nothing, with the tools in
`tools/mods/twin_dragon_pagoda/guardians/`. For a figure with shoulders, a belly and a face, tubes and boxes are
not enough, so the body is modelled in clay first:

1. **The shape** (`sculpt.py`, `<name>_shape.py`). A body is a list of balls, limbs and boxes, each melted into
   what is there before it, or cut out of it, with a blend that says how soft the join is. Such a shape can tell for any
   point how far it is from the surface. Its unit is the battle's: a person is about 17 high.
2. **The skin** (`sculpt_blender.py`, run by Blender 5). The clay is cut into a fine even net, thinned to some
   thousand triangles, and laid flat for its picture. The result is one JSON file for a body.
3. **The paint** (`paint.py`). For each point of the picture the clay is asked again: its true normal, how
   much open sky it sees, which part it belongs to. So a crease or a muscle that the few triangles cannot hold is still
   there in the picture, with its shadow.
4. **What it wears** (`gear.py`, `trims.py` for cords, tassels and lacquer, `feathers.py` for wings): horns, claws,
   hair, cloth, rope, drums, a club, as small meshes of their own that hang on a joint. **A face is seen from its front only**, so each must be wound to look outward.
5. **How it moves** (`bones.py`, `<name>_moves.py`). Poses with times; feet and hands are put at places and the
   knees and elbows follow; hair and cloth swing after the body by themselves, and are kept from sinking into it
   (`Spring`, `behind`). `where()` tells how low a hand or a foot comes, which finds one that sinks into the ground.
   `Player` plays a motion back, so a light can be put where a hand or a mirror will be.
6. **Its lights and cameras** (`<name>_lights.py`, `lights.py`, `shots.py`), which go into its archive.

**A long body** (`kiri_body.py`, `kiri_moves.py`) has clay only for its head and jaw. The rest is a pipe over a chain of
rings, one joint each. The joints hang side by side on one parent, not one on the other: so a pose is a line in
space, and each ring is put on it at its own length along the line (`laid`), with its back turned the way the line's
own says. The line can lie in a coil, stand up and strike without a joint adding up what those before it did. What to look
for is a kink: the angle between two rings has to stay small against their distance, most of all where the neck leaves the
coil. The mist it lies in is two skirts seen through, the lower one first in the tree (below, "Parts that come and go").

```
python tools/mods/twin_dragon_pagoda/build_guardians.py --blender <blender, or a python with bpy> --write
```

It builds, checks both scripts of the fighter against what the files hold, and copies them into the mod. With
`--skins FOLDER` it takes the skins an earlier run left there and needs no Blender: about 20 seconds.

A long motion with much hair and cloth is most of the file. `FINE` in a fighter's `_moves.py` says how far a
curve may be off before it gets another key.

### Parts that come and go

A node of the model with the flag 8 is not drawn, and the battle looks at the flag in each frame. So a fighter can carry
things in its file that are not seen yet (`Part.hidden` in `tools/mods/dragon_pearl/pearl_file.py`), and its script
shows and hides them with `self.show_part` ([enemy-scripts.md](enemy-scripts.md), "Phases"). Utsusemi has six moons in
her mirror, one part each, and her script shows the one she turns away in that round. Hayate has a whirlwind round
him, one part, while it shields him. Shirasagi has a halo before she sings, and three feathers on her back that are
in the file to be seen, and that her script hides one by one as she uses them. Raikirin has a storm on his back once he
has called it, and a light on his horn while he holds a bolt. Kiri-orochi has mist at his jaws before he calls a shade.

- The script needs the part's number, and nothing in a battle tells of a wrong one: another part would come and go. So
  `build_guardians.py` and `mod_fighters_tests` compare the parts in the file with the numbers in `enemies.lua`
  (`FIRST_MOON`, `WIND`, `FIRST_FEATHER`, `HALO`, `MANTLE`, `CHARGE` and `MIST`; a new one needs a row in the test's `SHOWN`).
- **A part that is seen through is drawn last.** The parts are drawn in the order of the tree, and what is drawn also
  hides what comes after it and lies behind it, light or not. The whirlwind stood first in the tree at first, and
  there was no Hayate in it. Only a texel with an alpha of 0 hides nothing, so such a picture needs an alpha of its
  own (`rgba8`), not black where it is empty.
- `round_begins` is the place for it, as for the ratings: before the party chooses.
- **A scene can do it too**, at a frame of its own: `set_command { options = 0x00040000, countdown = 50, value = 81 }`
  shows the part 81 of the one who acts at frame 50, and `value = -81` hides it. So Raikirin's mantle comes with the
  strike that brings it. It is an addition of the port's, and works in the scene of an added move only (309 and up);
  the disc's own scenes are read as they always were. It is only for the look of the thing: a scene can be cut short, so
  `round_begins` still says each round what is seen and what is not.

### A light on something that moves

The battle draws a fighter **one frame ahead** of the lights that go with it. Beside a slow hand nobody sees it; on a
mirror that turns a quarter in ten frames, a star on the glass would lie next to the glass. Ask `Player` for the place one
frame later than the light's own frame (`mirror_path` in `utsusemi_lights.py`). A star on a surface is best a flat card
lying on it, not one that turns to the camera: that one is cut in half where it goes into the surface.

## Playing an edited model

Put the file `import` wrote in a mod's `files/` folder at the disc file's path
(`<scripts folder>/mods/<your mod>/files/field/a002a.mld`), or try it with
`--files <dir>` (`<dir>/field/a002a.mld`); [files.md](files.md) has the details. The
game then reads it wherever it would read the disc's. To share it, ship a patch from the
disc file to it (`tools/models/patch.py`, files.md "A copy with a patch") rather than the
file, which holds the disc's bytes.

Tried on the Mac on 2026-11-18: every texture of Pirate Isle's village tinted magenta
and one villager's mesh stretched 60% taller, imported (`158 textures written`, the
texture archive exactly the disc's 2,825,216 bytes, the file 4.7 MB uncompressed against
3.9 MB) and played through `--files` and through a mod folder: the whole village shows
magenta (walls, ground, save point, minimap), with no errors. Each texture on the disc
(111,946 of them, in every format) re-encodes to its disc length; CMPR comes back within
2.6 of its decoded colours, the others exact or within 1. Two battle-effect textures
whose palette is kept outside the image are stored as RGBA8.

## The walkable floor

Where the player can walk in a town or dungeon is not the picture: it is a mesh of floor
faces of its own, in the `GRND` or `GOBJ` chunk a record lists
([field-collision.md](../game/field-collision.md)). There are no walls as such. A wall is
where the floor stops, or a face flagged as no floor. `tools/models/ground.py` reads and
writes these chunks in `.mld` files:

```
python3 tools/models/models.py ground list room.mld
python3 tools/models/models.py ground export room.mld <record> -o floor.glb
python3 tools/models/models.py ground import room.mld <record> floor.glb -o new.mld
python3 tools/models/models.py move room.mld <record> --position 10 0 -40 --rotation 0 90 0 -o new.mld
```

`ground list` shows each record with a floor: its index, name, key, chunk kind, triangle
count, bounds and flags values. `<record>` is its name, or its index when names repeat.
`ground export` writes the floor as one mesh in the record's own space, with one material
for each flags value. `ground import` puts a mesh back, as the kind of chunk the record
had (`GRND` when it had none). If the faces are the ones the file holds, its contents are
written as they were (a compressed file comes out uncompressed, as with `move`, and the game
loads either). `move` sets a record's position, rotation (degrees) or scale, which moves its
model and its floor together.

**Flags.** The file holds a decimal number for each face, and the game turns it into bits
with a table for each digit. The tens digit is the encounter zone (the low four bits), so
zone 3 is 30. The hundreds and thousands digits set higher bits: the hundreds digit picks
the sound of a step (1 also gives the step a wake), and the thousands digit the kind of
surface. Leave both at 0 unless you want that. The ones digit:

| Digit | Bits | The face |
| --- | --- | --- |
| 0 | none | plain floor |
| 1 | 0x6800 | no floor for the player, the other characters or falling things; the camera passes |
| 2 | 0x7800 | no floor for any of them, and the camera stops there |
| 3 | 0x1800 | floor, but the camera stops following there |
| 4 | 0x1400 | floor, marked as a ceiling to the camera |
| 5, 6, 7 | 0x0100, 0x1200, 0x1300 | not barred; what these do is not worked out |
| 8, 9 | none | plain floor |

The bits the game tests: 0x4000 with 0x0800, no floor for the player; 0x2000 with 0x0800,
none for the other characters and falling things; 0x1000 with 0x0800, the camera stops;
0x0400, a ceiling to the camera.

A face's flags come from its material: the custom property `ground_flags` (the stored
number) when there is one, else the material's name: `floor`, `wall` (digit 1),
`ceiling` (digit 4), `zone0` to `zone9` or `floor_zone0` to `floor_zone9`, or
`ground_<number>`. For `wall` and `ceiling` the tool reads the ones-digit table from the
decompilation under `extern/`; without it, give `--dol <extracted>/sys/main.dol`. In
Blender, turn on custom properties in the glTF export, or use the names.

To make a whole room, look and floor together, see [rooms.md](rooms.md); for the place a
battle is fought in, [stages.md](stages.md); for an island on the world map,
[islands.md](islands.md).

**Limits and things to know.**

- Every face must point up, walls and ceilings too. A face that points down is never
  found (the import warns).
- A face with no area is refused. A face standing exactly upright is accepted, but the
  game then finds it anywhere on its line in the grid cells it touches. Leave walls out
  instead: no floor is a wall.
- A grid holds 32,767 cells and each mesh about 8,000 triangles. The writer picks the
  cell size and splits meshes itself (`--cell` sets the size). A node tree (`GOBJ`) is
  written as one mesh of at most 21,844 corners.
- An edited `GOBJ` floor becomes one node. Scripts that carry the player on a moving
  node of the old tree will not work with it.
- The player needs about 8 units of floor across to walk.
- Where floors lie over each other, the higher face is listed first, so a bridge is
  found from on it. Faces that cut through each other have no right order.

The C test `tests/formats/ground_tests.c` runs the game's own loading and floor queries
on made-up files this writes (`tools/checks.sh`). It has not been walked on a disc or a
device yet.

## How it is checked

`models.py roundtrip` exports every model file on the disc, imports it unchanged (which
must give the same bytes) and rebuilt (`--rebuild`), and compares the rebuilt file with
the disc's as the game would draw it (`tools/models/roundtrip.py`): every triangle's
corners in model space, texture coordinates, texture and wrap, vertex colours, material
colour, blend and strip flags; every node's matrix at every frame of every motion; and
every texture's pixels. Triangles are compared per material, so the order in which the
rebuilt file draws its materials may differ from the disc's.

On the disc (2026-11-18, at 046de83): all 8,808 model files on the disc give back
their bytes when imported unchanged and draw the same when rebuilt, except five `beff`
archives that are malformed on the disc (a member runs past the end of the file) and
are skipped. The full export is 7,732 `.glb` files and 3.1 GB (1,071 model files hold
only logic records and no geometry), about two minutes on an M-series Mac; the round
trip of the whole disc takes about 40 minutes. Getting there found eight things the
tools now handle: a joint at gimbal lock (Vyse's hand), record and texture names that
repeat within a file, wrap bits with clamp and mirror both set, walls drawn unlit (no
normals), black vertex colours, a blend op after the material chunk, texture
coordinates at the bottom of their range, and motions that key only some nodes of a
record holding two trees (the field fish).

## Looking at an export without a 3D tool

`tools/models/render/render.js` renders a `.glb` to a PNG headlessly (three.js in
Playwright's Chromium): `npm install && npx playwright install chromium` in that
folder, then `node render.js <file.glb> <out.png> "yaw=200&pitch=15&zoom=0.6"`. The
query can hide records (`hide=goscript,hasigo1,hasigo3,doorwall`, the logic boxes of
Pirate Isle; `wall` and `walluv` records are real scenery), pose an animation (`anim=<name>&t=<s>`)
or look through an exported camera (`gcam=0`); `index.html` lists the options.

## The formats

What the tools read, from the decomp's model, motion and texture code
(`src/engine/resource/model_file.c`, `src/engine/render/chunk_cpu.c`, `motion.c`,
`material.c`, `texture.c`). All big-endian.

**Model file** (after AKLZ decompression): `{s32 record count; u32 records; u32; u32;
u32 texture table; "NMLD"}`, 0x68-byte records `{u32 local id; u32 key; u32 lists[6];
u32 texture list; char name[0x20]; f32 position[3]; f32 rotation[3] (degrees); f32
scale[3]}`. The lists are `{s32 count; u32 items[count]}`: linked records, records
shown with it, parameters, model references, ground collision, and chunks (motions,
cameras, morph motions). A model reference is `{s32 NJCM offset; u32 flags; s32 NJTL
offset; u32}`, offsets counted from the reference. The texture archive ends the file:
`{u32 count}`, 0x2C-byte entries `{char name[0x20]; u32; u32; u32 size}`, zeros, then
the GVR images. The game shrinks the loaded block to the texture table's start, so new
chunks go before the table.

**Ninja chunk** (`NJCM`): `{tag; u32 length; body}` and a POF0 list of the body's
pointer words. Nodes are 0x34 bytes `{u32 flags; model; f32 position[3]; s32 angles[3];
f32 scale[3]; child; sibling}` (0x38 with flag 0x400, a quaternion). Flags: 1, 2, 4
leave out position, rotation, scale; 8 hides the node; 0x20 turns about Z last
(Ry·Rx·Rz instead of Rz·Ry·Rx); 0x40 takes no motion record. Angles count 0x10000 to a
turn. A model is `{vertex list; polygon list; f32 centre[3]; f32 radius}`.

Vertex chunks `{u32 type | flags << 8 | words << 16; u32 index | count << 16}`: 0x29
position and normal, 0x2A plus an RGBA8 colour, 0x2C plus a weight word `{index;
weight16}` (weights scaled by 1/255, which the game sets at boot, so a vertex's shares
add up to 255; flags 0 start a vertex, others add to it), into
one shared vertex buffer that later nodes draw from. Polygon list ops (16-bit): 4 and 5
cache and replay the rest of a list; 8 to 0xF bind a texture (word bits 0x2000, 0x8000
clamp and mirror S, 0x1000, 0x4000 the same for T; the next unit the texture number);
0x10 to 0x3F set material colours (bit 1 diffuse, 2 ambient, 4 specular) and the blend
factors; 0x40 to 0x42 draw triangle strips (no texture coordinates, or 1/256 or 1/1024
units), flags 0x01 unlit, 0x08 transparent pass, 0x40 environment map.

**Motion** (`NMDM`): `{node records; u32 frames; u16 type; u16 interpolation}`, a record
per tree node without flag 0x40 `{u32 keys[n]; u32 counts[n]}`, keys `{u32 frame;
values}`; channels by type bit: 0x1 position, 0x2 angles, 0x2000 quaternion, 0x4 scale.
Interpolation 0x40 makes position and scale a cyclic Catmull-Rom spline; angles turn the
short way. **Shape motion** (`NSSM`): `{node records; u32 frames; u16 type; u16 channels}`, type
0x10 a vertex track and 0x20 a normal track per node (`channels & ~0xC0` of them), a
record `{u32 keys[n]; u32 counts[n]}` for each tree node without flag 0x80, in walk
order; keys `{u32 frame; u32 value array}`, the array holding a position (or normal) for
every vertex record of the node's vertex list, blended linearly between the two keys
around the frame (shape_morph_between_keys). **Camera** (`NCAM`): `{node record; u32 frames; u16 channel mask; u16 flags}`, one
record `{u32 keys[n]; u32 counts[n]}` with n = flags & 0xF tracks, one per channel set
in the mask, in order. Channel 0 is the eye (`{u32 frame; f32 x, y, z}`, a spline with
flags 0x40), 6 the target (the same keys, stepped: key frame * count / frames), 7 and 8
`{u32 frame; s32}` (stepped; the ship battle camera ignores them). The battle's
`MOTION CAMERA` reads no `NCAM`: it takes two `NMDM` motions (type 3, interpolation 2, so
two tracks per node record, the position keys first and the angle track empty; the key
count is read at +8 of the record) from the record's motion list, items 2k (eye) and
2k + 1 (target), and uses their position keys only.

**GVR texture**: `GCIX` (global index) and `GVRT` chunks; GX formats CMPR, RGB5A3,
RGBA8, RGB565, CI4 and CI8 with their palettes, all decoded by `gx_texture.py`.
