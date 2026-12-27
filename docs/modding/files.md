# Replacing disc files

A mod can put whole files in place of the disc's: a model file written by
[`tools/models`](models.md), or any other file the game opens by its path. The game
reads the replacement wherever it would have read the disc's file
([decision 0029](../decisions/0029-mod-files.md)).

## Where the files go

Lay the files out as the disc is, under a folder named `files`:

    <scripts folder>/mods/
      load_order.txt              optional, as for the enemy scripts' mods
      pink_village/
        files/
          field/a002a.mld         plays in place of the disc's /field/a002a.mld

The scripts folder is the port's own (`~/Library/Application Support/Skies
Eternal/scripts` on the Mac), or the one `--scripts <dir>` names; its mods load in the
order [enemy-scripts.md](enemy-scripts.md#load-order) describes, so a mod can bring Lua
and files together. `--no-scripts` turns the mods' files off with the rest of the mod.

For trying a file out, `--files <dir>` reads one folder laid out the same way, without
making a mod:

    skies-eternal --disc <disc> --files build/mods --save-anywhere

**A later folder wins:** mods in load order, then `--files`. Names match the disc's
whatever their case. Files and folders starting with `.` (`.DS_Store`) are left out.

The log names each file as it is put in place, and ends with a count:

    skies::files: mod pink_village: field/a002a.mld in place of the disc's
    skies::files: 1 disc files replaced and 0 added by mods

A line `field/a201z.mld field/a201a.mld` in a folder's `aliases.txt` adds the first name as a
copy of the second ([soa-editor.md](soa-editor.md)).

A path the disc does not have is added as a new file; the game opens it only where
something names it. A mod can add whole files of its own beside its copies, such as a
room's map made by `models.py room` ([rooms.md](rooms.md)), a battle stage made by
`models.py stage` ([stages.md](stages.md)) or an island for the world map made by
`models.py island` ([islands.md](islands.md)). A file that cannot be read is reported and
skipped; under `--files` the game then does not start.

## Copies of disc files

A mod can also add a file that is a copy of one of the player's own disc files under a
new name, without carrying the file: a text file named for the new path plus `.from`,
whose first line names the disc file.

    sky_sanctum/
      files/
        field/a360a.mld.from      field/a101b.mld
        field/me360a.sct.from     field/me101b.sct

At start-up the port lends each from the disc the game runs from, as the languages lend
theirs, and the game reads it wherever it opens the new path. A map copied this way can
be warped to (`warp_request_stage "me360a.sct"`) as a new route, 360 here. The mod holds
only text, so it can be shared. The log names each copy:

    skies::files: mod sky_sanctum: field/a360a.mld is a copy of the disc's field/a101b.mld

A room needs its files under the new name: at least the map (`aNNNx.mld`) and its script
(`meNNNx.sct`); the disc's room may also have `aNNNx.ect`, `aNNNx_ep.enp`, extra parts
(`aNNNxa04.mld`) and an effects file (`beff/f291NNNx.mlk`). This is a fork addition
(bmfrench89/skies-eternal), first used for the Sky Sanctum mod's rooms.

### A copy with a patch

A copy can also be changed: `<path>.patch` beside the `.from` holds steps that build the
new file from the disc file's bytes, each copying a stretch of them or adding bytes the
patch carries. A room with walls and floors of a mod's own (a model file written by
`models.py import`) is shared this way: the patch carries the new geometry and textures
and the offsets that point at them; the disc's bytes stay on the player's disc.

    sky_sanctum/
      files/
        field/a360d.mld.from      field/a028e.mld
        field/a360d.mld.patch     (made by tools/models/patch.py)

`tools/models/patch.py make <disc file> <edited file> -o <path>.patch` makes one (the disc
file as the disc holds it; the patch is made on its unpacked bytes, as the game reads them)
and checks it rebuilds the edited file; `apply` rebuilds the file from a patch, `show` lists
its steps. At start-up the port builds the copy from the disc and the patch once and serves
it from memory:

    skies::files: mod sky_sanctum: field/a360d.mld is a copy of the disc's field/a028e.mld, changed by field/a360d.mld.patch (943808 bytes)

Several copies of one disc file can share a patch: a second line in the `.from` names it, as
a path under the mod's `files` folder, in place of the `.patch` beside it. Several rooms
built on one disc room can so have the same new walls (the Twin Dragon Pagoda's first
versions did, before its rooms were [made in Blender](rooms.md)):

    my_mod/
      files/
        field/a362c.mld.from      field/a028g.mld
                                  field/halls.mld.patch
        field/a362d.mld.from      field/a028g.mld
                                  field/halls.mld.patch
        field/halls.mld.patch

The log then names the shared patch (`changed by field/halls.mld.patch`). A second
line that is not a `.patch` under the mod's files (an absolute path, a drive, or `..`), or
names no file, is refused with a warning and the plain copy stands.

The patch names the length and CRC-32 of the bytes it was made for and of the file it
builds. Made for other bytes (another region's disc, where the file differs), or damaged,
it is refused with a warning that says why, and the plain copy stands. The format is in
`src/features/modfiles/mod_patch.h`. This is a fork addition (bmfrench89/skies-eternal),
first used for the Sky Sanctum's Six-Moon Ring.

Before shipping a patch, check that what it adds is the mod's own: `make` says how many of
the file's bytes come from the disc's and how many from the patch. An edit that moves the
disc's own data around (a texture re-encoded, a model written anew from the disc's) puts
those bytes in the patch.

The script's copy only stands for the mod's own `events/meNNNx.lua`. When the mod's field
scripts cannot play in a run (a European language, or one of its rooms' scripts does not
compile: [field-scripts.md](field-scripts.md) "Field scripts in a mod"), a file of the mod
at `field/<script>.sct`, or its `.from`, beside an `events/<script>.lua` is left off, so the
room does not exist rather than playing the copied room's script.

## Battle effect scripts

A mod can change the battle's effect files (the S-moves' and spells' scenes, `bchara/*.std`)
without carrying them: a Lua file under `effects/`, named as `--extract-scripts` names the
disc file (`effects/bchara/ma0000_std.lua` for the disc's `bchara/ma0000.std`), returns the
converter's table ([decision 0028](../decisions/0028-effect-scripts-as-lua-tables.md)) with
`patch = files.bchara.ma0000_std` in place of `source`. Its scenes replace the disc file's
scenes with the same key and the others are added; with `source` instead, the file stands
whole in place of the disc's. The port builds the file from the disc's at start-up and
serves it as the disc's:

    skies::effects: mod sky_sanctum: effects/bchara/ma0000_std.lua: scenes 1 replaced, 0 added
    skies::files: mod sky_sanctum: bchara/ma0000.std built with the mods' effect scripts (322416 bytes)

A whole file without `source`, under a name the disc lacks (`effects/bchara/mg3000_std.lua`),
makes a new file: a new enemy's scenes and action records
([enemy-scripts.md](enemy-scripts.md), "New story-battle enemies"). Another mod can then
patch it like one of the disc's.

The details, and what it is for (new S-moves), are in [new-moves.md](../new-moves.md)
part 1. This is a fork addition (bmfrench89/skies-eternal).

## What to know

- **The file replaces the whole disc file.** A model file written by `models.py import`
  is uncompressed, which the game's loader takes as it takes the disc's compressed
  files. It needs as much memory once loaded as the disc's would after decompressing,
  plus whatever the edit added. Watch the textures: the game's texture memory is 12 MB
  (twice the console's; 12.5 MB with the European scripts), shared with scripts and more,
  so `import` keeps each texture's format and size; when a file's
  textures do not fit, the log says `skies::textures: texture ... did not fit in the
  texture memory` and the field crashes soon after.
- **Reads are timed as the disc's, so loads take longer.** The port times disc reads as
  a GameCube drive would (decision 0015); a replaced file's reads are timed at the disc
  file's place, with the new file's length. An uncompressed model file is a few times
  the disc's compressed one, so its field loads a little later, and a pad recording
  made without the mod can drift from where it was recorded (the 2026-11-18 test's
  autopilot walk stopped at another spot with the mod).
- **A replaced file is retail data** when it started from your disc (as every
  `models.py import` output does): share the edit (the glTF you changed, or how to make
  it), not the file, or a patch from the disc's file to it on a copy ("A copy with a
  patch" above), which carries only what changed.
- **Map object lists and model files.** `--map-objects` names the file it edits by a
  fingerprint of its object section ([map-objects.md](../map-objects.md)). A model edit
  that changes a motion, or a model reference inside that section, changes the
  fingerprint, so a map object edit of the same file stops applying (the log shows no
  `loaded` line for it). For now, don't combine the two on one file.
- The converters (`--extract-scripts`, `--extract-maps`, `--extract-tables`) read the
  disc's own files: the mods' files are put in place only after they have run.

## Checking it worked

The `skies::files` lines at start-up are the record: the game opens most files by
entry number, which `SKIES_DVD_TRACE=1` does not log. The test of 2026-11-18 tinted every texture of Pirate Isle's village
(`field/a002a.mld`) magenta and stretched one model, through `--files` and through a
mod folder (the log line names `mod <name>`, and the frames were identical to the
`--files` run's); the result is in [models.md](models.md#playing-an-edited-model).
