# The Six-Moon Ring's hall

The Sky Sanctum mod's arena (room 360d, `assets/mods/sky_sanctum`) is a copy of the disc's
room 028e with every wall, floor and fitting replaced by new models made for the mod. This
folder builds them, and the patch the mod ships them in
(`assets/mods/sky_sanctum/files/field/a360d.mld.patch`; docs/modding/files.md, "A copy
with a patch").

    python3 tools/mods/six_moon_ring/build.py --disc <extracted disc>/files --blender <blender 5.x> --write-patch [--look]

Needs the player's own extracted disc (the room's file, `field/a028e.mld`), Blender 5.x,
and Python 3.10+ with numpy and Pillow (as `tools/models`). The build is reproducible: the
same scripts give the same patch, byte for byte.

## The pieces

- `hall_textures.py OUT`: the hall's 14 pictures, drawn with numpy and Pillow (the lapis
  floor, the ivory walkway and walls, the night sky through the arches, gold, bronze, a
  crescent frieze, banner cloth, moon crystal, marble, the champions' stele, the font's
  water, shadow stone, white). Each takes the name and size of a texture of the room's
  file, so the import puts it in that texture's place and format: the file's texture
  memory stays the disc's (the game's is the retail size).
- `hall_build.py`: `blender -b --python hall_build.py -- TEX OUT.glb [PREVIEW.png]`. Builds
  the hall in the game's coordinates as ten meshes and lights them in their vertex colours
  (the game draws the room unlit: texture times vertex colour): a moonlight from above and
  the six moon fires. It is laid out on the room's walkable floor, which the hall cannot
  change (the room's ground collision stays the disc's): the sunken fighting floor (y -1,
  apothem 31.6), the walkway (y 0, out to 40.7), and the fittings where the collision
  leaves room for them (the moon font's dais north-west, the victors' dais east, the two
  posts before it, the pockets beside the gate). The altar's alcove and the brazier niches
  open in the walls where the scripts' trigger boxes are (events/me360d.lua).
- `hall_graft.py ROOM.glb HALL.glb TEX OUT.glb`: empties the room's `ground`, `walluv`,
  `wall` and `pchangemot` records, makes each hall mesh a node of `ground`'s tree, and puts
  the new pictures in place of the same-named ones. The effects, trigger boxes and records
  keep their bytes.
- `hall_look.py`: `blender -b --python hall_look.py -- ROOM.glb OUT.png [views]` renders a
  room as the game draws it, to check a build without the game.

The patch adds about 690 KB (the new geometry and pictures) and copies the rest from the
disc's file; `patch.py make` prints the split. Nothing of the disc's is in it beyond
short generic runs (a unit normal, a white vertex colour).
