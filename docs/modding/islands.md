# An island of your own on the world map

(This is the fork's; the original port has no such thing.)

A mod can hang an island in the sky: one flies to it, its name comes up, and A lands there.
Three things make one:

| Part | Where in the mod | What it says |
| --- | --- | --- |
| the model | `files/field/<name>.mld` | how it looks, what of it is solid, where one lands. `models.py island` makes it of a Blender scene, and nothing in it is from the disc |
| `islands.lua` | beside `mod.txt` | where on the map it stands, and what it is called |
| the landing | `events/add/me099.lua` | what A does there |

The Twin Dragon Pagoda's rock over Yafutoma is made this way
([its islands.lua](../../assets/mods/twin_dragon_pagoda/islands.lua),
[its scene](../../tools/mods/twin_dragon_pagoda/isle.py)).

You need what [rooms.md](rooms.md) needs, but for the last line of its list: there is no
floor to walk on here.

## The shortest island

Delete the Cube of a new Blender file and make these objects. Give the two meshes a
material each, with a colour of its own.

| Object | What it is |
| --- | --- |
| a cone of radius 60 and depth 80 at Z -40, turned over (180 degrees about X) | the rock |
| a UV sphere of radius 20 at the origin | the hill on it |
| `solid`, an empty (Sphere) at Z -20, scale 45 | a ball that the ship cannot get into, for the rock |
| `solid.001`, an empty (Sphere) at Z 5, scale 20 | another, for the hill |
| `landing.4099`, an empty at Y -75, Z 5 | where one lands |

Leave the empties' Size at 1: their scale is what counts. Then:

    python tools/models/models.py island my_isle.blend -o my_isle/files/field/my_isle.mld --blender <blender>

It says what it made:

    my_isle: 1006 triangles in 548 strips, 2090 vertices, 0 textures (0 bytes), 66208 bytes
    size: x -60 to 60, y -80 to 20, z -60 to 60
    landing: 4099 at 0, 5, 75
    solid: solid, radius 45 at 0, -20, 0
    solid: solid.001, radius 20 at 0, 5, 0

`my_isle/islands.lua` puts it 250 to the west and 400 to the north of Yafutoma's landing:

```lua
island {
  file = "my_isle.mld",
  near = 4035,
  at = { 250, 400 },
  height = 40,
  turn = 90,
  landings = { [4099] = { name = "My Island" } },
}
```

`my_isle/events/add/me099.lua` says what A does at landing 4099 ([field-scripts.md](field-scripts.md),
"Adding to a disc script"):

```lua
function M04099()
  available(flag(flags.f043F) == 0)
  set(flags.f043F)
  say(text.my_isle, 1)
  clear(flags.f043F)
  return
end
```

and `my_isle/text/add/me099.lua` holds the words:

```lua
return {
  my_isle = { "Nobody\x7Fis\x7Fhome.\\e" },
}
```

The folder goes where [stages.md](stages.md) says under "Trying it". The log then has these
lines, the first two as the game starts and the last as the map comes up:

    island my_isle.mld: 250, 400 from landing 4035, at height 40
    1 island(s)
    skies::islands: my_isle.mld: at -4750, 1400, height 40

(The two numbers of the last are made up here: they are the disc's landing and yours together.)

## Where it stands: islands.lua

| Field | Meaning |
| --- | --- |
| `file` | the model file's name in `files/field`: small letters, digits and `_`, at most 31 characters with `.mld` |
| `near` | the key of a landing of the disc's map (4035 is Yafutoma's). The island hangs from it, so you need no place on the map. It is the `NNNN` of the landing's entry `M0NNNN` in the world map's scripts |
| `at` | `{ x, z }`: so far from that landing, 1,200 at the most each way. Without `near`, the place on the map: x from -8400 to 8400, z from -7200 to 7200 |
| `height` | the height of the island's own middle, -500 to 500 |
| `turn` | degrees, against the clock seen from above. Without it, 0 |
| `landings` | `[key] = { name = "...", reach = N }` for each landing of the model, four at the most |
| `name` | what comes up over the picture, 27 letters at the most |
| `reach` | how close the camera must be for the name and for A, 10 to 600. Without it, 120 |

**The compass is the other way round here.** On the world map x grows to the **west** and z to
the **north**, while in a room -z is the north. So Blender's +Y, a room's north, is the
**south** of an island. With `turn = 180` it looks the other way.

**How high.** A ship flies between -150 and 150 until the last chapters. Then the Delphinus gets
through the clouds at 150 and up to 400. So an island above 200 or so is one for the end of the
game, and nobody can land there before.

**How large.** One Blender unit is one of the game's. The camera is some 15 units behind the
ship, the disc's islands are 50 to some hundreds of units across, and the sky's haze begins at
420 and hides everything from about 1,200 on. The map wraps round, and so does an island at its
edge.

An island is loaded while the ship is in its part of the map or in one beside it, as the
disc's are; there are 7 by 6 parts of 2,400 units. All of the mods together may have 16
islands. When two mods have an island with the same file name, the later one's is there. Two
islands cannot have a landing with the same key: the later file is then left out, and the
log says so. It also says so when the map's scripts have an entry of that key already.

## What the names mean

| Name | Meaning |
| --- | --- |
| `landing.<key>` | where one lands. An empty will do, and it is not drawn. The key is 1 to 9999 |
| `solid`, `solid.001`, `solid rock`, ... | a ball the ship cannot get into. An empty is as large as it is scaled, a mesh as large as it is. It is not drawn |
| anything else | what one sees |

**Solid.** The game pushes the ship out of balls, and an island is as many of them as fill it.
A flat rock is several side by side. The ship finds every hole, so look at them from the side
and from above, and lay them so that they overlap. The pagoda's rock has 29
(`SOLID` in [isle.py](../../tools/mods/twin_dragon_pagoda/isle.py)). Leave the landing open.

The pilot can tell you what holds: `sailto X Z 4 HEIGHT` flies straight at a place, and
`skymap FILE` writes where the ship can be ([autopilot.md](../autopilot.md)).

**Landing.** The name comes up when the camera is within `reach` of the landing and it is
less than 35 degrees off the middle of the picture. So put it off the pier or the beach,
where the ship lies, and not up in the town.

## Looks

Surfaces, pictures and see-through materials are as rooms.md says under "Looks", with these
differences:

- **The light is the map's.** Its one light and its tint change with the place and, with the
  day and night option on, with the hour. The island is lit as the disc's are. What you bake
  (`--bake`) is multiplied with that light, so bake only the shade that is there at any hour:
  a World of even light does, and it leaves the corners and the underside darker.
- **What shines by itself** (a material with an emission) is drawn as it is, by day and by
  night: a lit window, a lantern.
- It has no moving parts, and no picture of it runs.
- The tool turns round the faces whose back alone the ship can see, from above, below and all
  sides. That needs the `.blend`; a `.glb`'s faces must look the right way already.
- The game keeps pictures by their names, so the tool puts the file's name before each. Give
  the file a name that no other mod's has.

`--detail` is 16 by default, `--texture-size` 256.

## Landing in a room, and leaving it

A landing's entry fades out and asks for the room; the pagoda's is in
[events/add/me099.lua](../../assets/mods/twin_dragon_pagoda/events/add/me099.lua):

```lua
function M04362()
  available(flag(flags.f043F) == 0)
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 0, none, 1)
  go.convert_duration(30)
  go.fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  warp_request_stage(files.me362a_sct)
  return
end
```

The room goes back with `warp_request_stage(files.me099a_sct)`. The map's own start script
does not know your room, and puts the ship at its first place. So a mod wraps it: a room
leaves its route and letter in variable 15 (route 362, letter a: 3620), and 10000 there tells
the script to put the ship back where it stood when it left the map.

```lua
function around.init()
  if var.v15 == 3620 then
    var.v15 = 10000
  end
  init_disc()
  return
end
```

## What an island cannot do yet

- It has no mark and no name on the map screen: the names there are a table of 29 places in
  the program.
- It is there from the beginning of the game to the end. Its height is the one way to keep it
  for later.

## What the tool prints

| Line | Meaning |
| --- | --- |
| `sides:`, `baked:` | as for a room, seen from a ship that goes round it |
| the summary, `size:` | triangles, strips, vertices, pictures and their bytes; how far it reaches from its middle, y up |
| `landing:`, `solid:` | each landing and each ball, in the game's x, y and z |

| Note (the file is still good) | What to do |
| --- | --- |
| it has no landing | add an empty named `landing.<key>`, or nobody can go there |
| nothing of it is solid | add balls named `solid` |
| a landing has its number in its name | name it `landing.4099` |
| it is no ball | make its three scales the same. The ship is kept out of the ball round it |
| a picture was made a new size | check that it still looks right |
| anything about a material or a property | as rooms.md has it, "What the tool prints" |
