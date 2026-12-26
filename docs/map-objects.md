# Map objects in Lua

Every field map lists what it puts in the world: each person, chest, door, trigger,
effect and prop. The port can write those lists out of the player's own disc as Lua,
check that they read back to the disc's bytes exactly, and play the fields with edited
copies ([decision 0026](decisions/0026-map-objects.md)). The kinds of object and the
parameters worked out so far are listed in [modding/map-objects.md](modding/map-objects.md),
generated from `config/map_objects.json`.

This is the base for roaming enemies, sky traffic and a chest randomizer: each one is an
edit of these lists.

## Using it

    # Write every map's objects as Lua (once; again after a converter change)
    skies-eternal --disc <disc> --extract-maps ~/skies-maps

    # Check the files there against the disc, without writing anything
    skies-eternal --disc <disc> --verify-maps ~/skies-maps

    # Play with the fields' objects coming from the files, as edited
    skies-eternal --disc <disc> --map-objects ~/skies-maps --save-anywhere

`--extract-maps` and `--verify-maps` read the disc, write or check, print a summary and
exit: 0 when every file passed, 1 otherwise. They do not start the game.
`--extract-maps` ends by running `--verify-maps` on what it wrote.

## What extraction writes

Everything under `<dir>/retail/maps/`. It is retail data: never commit it, and don't share it.

| File | What |
| --- | --- |
| `<disc path>.lua` | One file per model file (`.mld`) with an object list, at the disc file's path with `.lua`: `field/a0/a000.lua` for `/field/a0/a000.mld` |
| `extraction.txt` | The converter version and the counts |

The disc has 1,791 model files; 1,480 of them carry an object list ("NMLD" at +0x14),
41,429 objects in all. The other 311 are plain models and are skipped.

A file returns its source and its objects, in the order the disc has them:

```lua
-- (made up)
return {
  source = 0x0123456789ABCDEF,
  objects = {
  { -- 0
    kind = kinds.treasure, id = 0, key = 4012,
    at = { 0.0, 0.5, -3.25 }, turn = { 0.0, 90.0, -0.0 },
    scale = { 1.0, 1.0, 1.0 },
    params = {
      parent = -1, p1 = 0, p2 = 0, p3 = 0, p4 = 0, draw = 0x1000, p6 = 0, p7 = 0, chest = 17, p9 = 0,
      p10 = 1,
    },
    links = {}, reveals = {},
    models = { 0x8840 }, ground = { 0xA260 }, motions = {},
    textures = { "ob000100" },
  },
  { -- 1
    kind = kinds.line_put, id = 1, key = 1050,
    ...
    params = {
      parent = -1, p1 = 0, p2 = 0, p3 = 0, p4 = 0, draw = 0x1, p6 = 0, p7 = 0,
      commands = {
        { key = 4, 16, 2.5 },
        { key = 7, 0xDEADBEEF },
      },
      after = { 99 },
    },
    ...
  },
  },
}
```

| Field | What |
| --- | --- |
| `source` | The **fingerprint** of the disc section the file came from: FNV-1a 64 over the header's first 16 bytes and everything from +0x18 to the end of the lists, as on the disc (`skies_map_objects_fingerprint`). The game finds a file by it, not by its path |
| `kind` | `kinds.<name>`, a strict constant: the record's 0x20-byte name, by which `field_record_spawn_object` finds its handler in `lbl_802E2888`. A misspelt kind is an error naming the closest ones |
| `id`, `key` | The record's +0x00 and +0x04 words. The game indexes a field's records by key (`lbl_80346E58`), and that is the object number the field scripts use: talk entry `M03026` is the talk script of object 3026 ([field-scripts.md](field-scripts.md)) |
| `at`, `turn`, `scale` | Position, rotation in degrees, scale (+0x44, nine floats) |
| `params` | The parameter list (+0x10): by name where one is known, `p<index>` otherwise. `p0` is the list's first word. A name and its `p<index>` are the same thing, and a file keeps loading when a parameter gets a name. Four kinds (`line_put`, `deformv`, `fscranim`, `drop`) read a command stream from word 8: `commands` holds it (`{ key = k, words... }`), and `after` the words after its end marker |
| `links`, `reveals` | Record ids linked to this one (`ground_links_wire`) and shown with it (`light_area_mark_targets`) |
| `models`, `ground`, `motions` | The record's chunk lists (+0x14, +0x18, +0x1C), as offsets into the file's chunk area |
| `textures` | The texture list (+0x20), by name. Left out when the record has none; `{}` when it has an empty one |

How numbers are written: an integer is the word as it is (decimal when small, hex when
not); a float is written with a decimal point and reads back to the same 32-bit float;
a parameter whose type is known (`config/map_objects.json`) is always written that
way. A word that is a float in one object and an integer in another is written as each
one looks, and both read back exactly.

## Editing

- **Move, turn, scale** anything: edit `at`, `turn`, `scale`.
- **What a chest holds** is not in the list: a chest's `chest` parameter is its number
  (its opened flag is 0x800 plus it), and its contents are elsewhere, most likely in the
  field's event scripts (not traced yet). Moving chests, adding or removing them is here.
- **Add an object**: copy one, give it a key no other object of the map has, and put it
  **at the end** of the list. Objects are numbered by their place in the list (the
  comments, `-- 3`) and some of the game's code finds them by that number, so inserting
  one in the middle renumbers everything after it.
  An added object spawns, but it is **drawn only while the ground the player stands on
  reveals it**: a `ground` object's `reveals` list names what is shown from it, by
  index in its own map, or by key plus 0x80000000 (2147483648) for an object of another
  map file. Add the new object to the list of each ground it should be seen from. In
  the Lower City inn, ground 0 of `a005b` reveals the basement room's objects in
  `a005ba` (key 1200 as 2147484848); a copied save point (keys 1299 and 4199) and NPC (key 3999)
  showed once 2147484947, 2147487847 and 2147487647 were added there.
- **Things to look at** are `goscript` objects (keys 3000 to 4999): A starts the field
  script's entry `M0<key>` when the player's probe touches the object's box. The box
  grows from `at` along the object's own +x by `scale` x and its own +z by `scale` z,
  turned by `turn`; it is not centred on `at`. In the runs of the bundled
  `smugglers_hollow` mod (its room is room 122b's objects), A reached a box 12.8 ahead
  of the player and one 1.2 to the side, and missed one 2.2 to the side; when several
  boxes are touched the one whose `at` is nearest the player wins
  (`field_ship_nearest_target`). Measured in runs, not read from the probe's data.
- **What `draw` says** ([modding/map-objects.md](modding/map-objects.md) has the values):
  the low seven bits pick the drawer (0 lit, 1 plain, 2 lit by the second bank, 3 effect,
  4 nothing); 0x8000 is a hard cut-out, 0x1000 sorts the see-through parts after the solid
  things, and 0x4000 with it writes no depth for them.
- **Boxes.** In a kind that has collision, a child of the model's root with 8 vertices, or
  24 at 8 places, is taken for a box to touch, and the root's children are not drawn
  (`collision_list_from_tree`, `collision_list_build_attach`). A drawn mesh must not look like that.
- **Remove an object** an event script uses and the script may stop. Hiding it is safer:
  `draw` with a mode of 9 or more clears the object's +0x04 word, which hides it (read
  from code, not yet seen in a run).
- **`models`, `ground`, `motions`** may only name chunks that some object of the same
  map already names in the same list: the game prepares those chunks when the map loads,
  and the loader reuses them. `--verify-maps` and the loader refuse anything else, with
  the object and the offset.
- **`textures`** can be any names; a list that matches a disc object's is shared with it.

## How it plays

`--map-objects <dir>` reads every `.lua` under `<dir>/retail/maps` when the game starts;
a file that does not read stops the game with the file, line and reason.

1. `model_load_relocate_mld` relocates every model file the game loads. Its first step
   now shows the file, still in disc byte order, to `skies_map_objects_capture`
   (`src/features/mapobjects/map_hook.c`), which takes the section's fingerprint. When a
   map file came from that section and differs from it, the pair is kept. A map file
   identical to the disc changes nothing, so a fresh extraction plays exactly as the disc.
2. When the field publishes the file (`field_data_publish_read`,
   `field_data_publish_memory`, `field_data_load_sync`), or a streaming loader takes it
   from a background load (`route_loader_machine` for the rooms a house loads,
   `map_cell_loader_task` for map cells), before anything walks its records,
   `skies_map_objects_publish` writes the edited records and lists into a block
   of their own, as the relocation would have left them, and points the file's header
   at it.
3. `field_data_teardown`, or the streaming loader, frees that block after the file
   (`skies_map_objects_release`).

With `--map-objects`, each map file a field loads is named in the log
(`[DEBUG: skies::maps] field/a005ba.lua: loaded`): that is the file to edit for what is
on screen.

Only field files are edited this way; battle, title and menu model files keep the disc's
objects. When two map files come from the same section (one map can sit in more than one
folder of the disc), the first edited one plays and a warning names the others.

## How it is proven

1. **The layout.** `src/formats/map_objects.c` reads a section only when it is laid out
   exactly as every one of the disc's 1,480 is: the header, the records, then record by
   record its six lists and its texture list, padded to 0x20 bytes with the text
   "GAP ". Anything else is refused rather than half read, and writing it back gives the
   same bytes.
2. **Unit tests in `tools/checks.sh`** (no disc): `tests/mapobjects/map_objects_tests.c`
   writes a made-up map and reads it back through bytes and through Lua, checks the
   refusals (unknown names, a parameter given twice, a gap, the wrong type, a misspelt
   kind), the command stream, the host form of a parameter list, the edit check and the
   folder loader. `tools/scripting/map_objects.py check` keeps the kind table, its header
   and its reference in step.
3. **On the disc.** `--extract-maps` compares every entry of `lbl_802E2888` (name and
   handler) with `config/map_objects.json` first, then writes a file only when its Lua
   reads back to the disc's section byte for byte. `--verify-maps` loads the folder as
   the game does and checks every model file of the disc against it.

## For developers

| Where | What |
| --- | --- |
| `src/formats/map_objects.{h,c}` | The section: read, write, fingerprint, the command stream, the host form of a list, the edit check |
| `src/features/mapobjects/map_lua.{h,c}` | The Lua writer and reader, and the `kinds` constants |
| `src/features/mapobjects/map_files.{h,c}` | A folder of map files, and picking the one to play for a section |
| `src/features/mapobjects/map_extract.c` | `--extract-maps` and `--verify-maps` |
| `src/features/mapobjects/map_hook.c` | `--map-objects`: capture, publish, release |
| `config/map_objects.json`, `tools/scripting/map_objects.py` | The kinds and parameters, generating `map_kinds_generated.h` and `docs/modding/map-objects.md` |
| `tests/mapobjects/` | The unit tests (made-up maps only) |

To name a parameter, add it to its kind in `config/map_objects.json` with the evidence in
its `doc` (the function that reads it), run `python3 tools/scripting/map_objects.py
generate`, and commit the three files together. Bump `SKIES_MAP_CONVERTER_VERSION`
(`map_lua.h`) when what the writer writes changes, so players know to extract again.
