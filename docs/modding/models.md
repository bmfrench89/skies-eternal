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
  transparent pass, double-sided (the game draws without culling). Extras keep what
  glTF has no field for: the strip flags, the blend factors, the texture chunk's word,
  and the raw material and texture chunks.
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
bytes. The output is uncompressed, which the game's loader accepts.

The importer compares the glTF with a fresh export of the original and writes only what
changed:

- **A model reference whose tree changed** (geometry, materials, textures used, node
  transforms) is written anew as a chunk after the model part, and the reference
  points at it. A rigid tree gets one vertex chunk per node and its triangles; a skinned
  tree writes each vertex from the joints that hold it (weighted chunks where several
  do, as the game's characters are made) and draws every triangle from the last node.
  Up to four joint weights per vertex are kept.
- **A changed animation** becomes a new motion (position, angles and, when animated,
  scale; keys only where linear interpolation needs them).
- **A changed image** replaces the texture in the disc texture's own format, at its size
  and with its mipmap levels (CMPR encoded anew, CI4 and CI8 keeping the disc's palette
  when every colour is in it), so the file's textures take the memory they took on the
  disc: the game's texture memory is the retail size, and a file that outgrows it leaves
  its last textures out and the field crashes (the log names the texture that did not
  fit). `--exact-textures` stores changed images as RGBA8 instead, which is exact but up
  to eight times larger; import warns when a file's textures grow. A new image name
  adds a texture (CMPR, or RGB5A3 when it has part-transparent texels).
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
`{u32 frame; s32}` (stepped; the ship battle camera ignores them).

**GVR texture**: `GCIX` (global index) and `GVRT` chunks; GX formats CMPR, RGB5A3,
RGBA8, RGB565, CI4 and CI8 with their palettes, all decoded by `gx_texture.py`.
