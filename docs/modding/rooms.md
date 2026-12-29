# A room of your own

`models.py room` turns a Blender scene into a room of the game: what you see, the floor the
player walks on and the things to press A at. The file holds nothing from the disc, so a mod
can ship it as it is. A short script of the mod's own says where the player comes in and what
the things do.

You need:

- This repository: the commands run from its root.
- Blender 4.2 or newer (the tool was tried with 4.2, 4.5 and 5.0 to 5.3), or a Python that has
  its `bpy` module. On a Mac give `--blender /Applications/Blender.app/Contents/MacOS/Blender`,
  not the application.
- Python 3.10 or newer with `numpy` and `Pillow`.
- The game's disc and Skies Eternal, to walk in the room.
- For floor materials named `wall` or `ceiling`: the decompilation under `extern/` checked
  out, or `--dol <your disc's sys/main.dol>`.

## The shortest room

Make these objects. The names in Blender's outliner say what each one is.

| Object | What it is |
| --- | --- |
| any meshes, under any other name | what is drawn: a floor, four walls |
| `walk`, a mesh with a material named `floor` | where the player can walk. It is not drawn |
| `touch.4000`, a box before the door | what the player presses A at |
| `start`, an empty (Arrows) | where the player comes in, facing away from its Y arrow: its front, -Y in Blender |

Delete the Cube and the Camera of a new Blender file first: the cube would be drawn, and the
camera gives a script line of its own. For the commands below, make the floor and `walk`
squares 80 units a side around the origin, the box 16 wide, 5 deep and 20 high with its
middle at Y 41.5, Z 10, across the north (+Y) edge, and `start` at Y -25, turned 180 degrees
about Z. Then:

    python tools/models/models.py room my_room.blend -o a363a.mld --blender <blender> --plan plan.png

`blender` is found by itself when it is on the path or named by `$BLENDER`. Without Blender
at hand, give a `.glb` in place of the `.blend`. Export it with Custom Properties, Cameras
and Apply Modifiers on and Use Vertex Color on Active. With the exporter's own settings
`kind`, `key` and the other properties, the cameras, the modifiers and painted colours are
lost without a word. The command
prints what it made, two lines for your script and what the player can reach:

    a363a: 10 triangles in 2 strips, 12 vertices, 0 textures (0 bytes), 1 things, 1568 bytes
    script: route_command_kind1(0, 0, 0, 25, 180)
    script: camera_effect1_vector28(0, 23, 27, 0)
    walk: from the start the player gets to 1640 places 2 units apart, x -40 to 40, z -39 to 39
    touch.4000: reached from 8, -33 facing 180, 6.0 units ahead

(With the four walls as one mesh. As objects of their own they make more strips and
vertices, and a `sides:` line when one faces outward.)

A room is named `aNNNx.mld` and its script `meNNNx`: a number from 000 to 499 and a letter
(the game takes 500 and up for ship battles). Take a number that neither the disc nor
another mod uses: `--extract-scripts` writes one `retail/events/meNNNx.lua` for each script
of the disc ([field-scripts.md](field-scripts.md)), and the bundled mods use 360 to 362
([their table](../../assets/mods/README.md)). The mod's folder:

    my_room/
      files/field/a363a.mld           the room
      files/field/me363a.sct.from     one line: field/me101b.sct
      events/me363a.lua               the script
      names/files.lua                 return { me002a_sct = "me002a.sct" }

The `.from` file makes the script's name exist, as a copy of one of the player's own
scripts ([files.md](files.md), "Copies of disc files"). Your Lua then plays in its place
([field-scripts.md](field-scripts.md), "Field scripts in a mod"):

```lua
-- events/me363a.lua
function init()
  set(flags.f043F)                        -- hold the player while the room starts
  clear(flags.f0D80)                      -- a flag of your own
  route_command_kind1(0, 0, 0, 25, 180)   -- the start, as the tool printed it
  camera_effect1_vector28(0, 23, 27, 0)   -- the camera, from the player's feet
  return
end

function loop()
  if flag(flags.f0D80) == 0 then
    fn_8020170C(30)                       -- fade in from black
    set(flags.f0D80)
    clear(flags.f043F)                    -- hand the player back
  end
  return
end

function M04000()                         -- touch.4000: A at the door
  set(flags.f043F)
  fade_to_black(30)
  clear(flags.f043F)
  warp_request_stage(files.me002a_sct)    -- out, to the disc's scene me002a
  return
end
```

Put the folder in your scripts folder's `mods/` ([files.md](files.md), "Where the files
go"), and start the game straight in the room ([start-scene.md](../start-scene.md)):

    skies-eternal --disc <disc> --start-scene me363a

If `mods/load_order.txt` is there (the launcher writes it), add the line `my_room` or turn
the mod on in the launcher. A folder it does not list is not loaded, and the title comes up
instead.

The pilot ([routes.md](../routes.md)) can walk it for you: add `--route door.txt` with
these lines. Its headings count 65536 to a turn, so the walk check's 180 is 32768.

    map 363 a
    interact 4000 8 -33 32768
    stop

**A way in.** `--start-scene` is only for trying the room out: in play nothing leads to it
yet. Add to one of the disc's scripts with a file `events/add/<script>.lua`, such as an
`around.` function on one of its entries that ends in `warp_request_stage(files.me363a_sct)`
([field-scripts.md](field-scripts.md), "Adding to a disc script"), and list
`me363a_sct = "me363a.sct"` in `names/files.lua`. A line `place: 363 <name>` in `mod.txt`
names the room in saves ([disc-mods.md](disc-mods.md)). When a room has several doors, the
room before it sets a flag and `init` picks the start by it, as `me362b.lua` does.

In a real mod, take flags from 0xC00 to 0xDFF, which no disc script uses, and keep clear of
the ones the bundled mods take ([their table](../../assets/mods/README.md)).

## What the names mean

| Name, or custom property | Meaning |
| --- | --- |
| `walk`, `walk.001`, `walk_stairs`; property `walk` | the floor of the room, or of the thing it hangs under. Never drawn |
| `touch.<key>` (also `touch_<key>`, `goscript.<key>`) | a box for the script's entry `M0<key>`. A mesh's bounds are the box; an empty is 16 units a side. Property `shape` = `sphere` or `capsule` changes its shape |
| `start`, an empty | the start and the facing, for the walk check and the script line. One a room; `--start X Y Z HEADING` replaces it |
| a camera | a `camera_effect5(...)` line: a camera that stays at that place and turns to look at the player, to use instead of the one that follows. Which way the Blender camera looks, and its lens, are not used |
| property `kind` (with `key`, and `params`) | a map object of its own, of that kind ([map-objects.md](map-objects.md)). Its meshes and its children are its look; a `walk` mesh under it is its own floor |
| anything else | the room |

Keys of things to touch:

| Keys | The script's entry starts when |
| --- | --- |
| 3000 to 4999 | the player presses A at the box |
| 6000 to 6999 | the player walks into it |

The box does nothing without its entry in the script.

An object's custom properties are at the foot of Blender's Object Properties tab, a
material's at the foot of its Material Properties tab. Those of a mesh, in the tab with the
green triangle, say nothing. The names are in small letters. A list such as `params` can be
typed as text: `[-1,0,0,0,0,1]`.

`key` is 1 to 32767 and no two things share one. Blender names a copy of `touch.4000`
`touch.001`, which is key 1: type the new key. `params` is a list of numbers, the kind's
parameters from index 0. Index 0 is -1 (hangs on nothing) or, for a thing with a floor of
its own, the key of another such thing that it rides on, and index 5 is how it is drawn: the
tool writes 1 (the picture times the vertex colours, no light of the game's) unless you say
otherwise; 0 or 2 put the game's light on it as well. A list that ends before index 7 is
filled out to there with the tool's own. What a kind takes after that has to be in the list.

## Size and axes

One Blender unit is one game unit. Blender's Z is the game's up (Y), and Blender's +Y is
the game's north (-Z). The tool prints and takes game coordinates. Heading 0 faces south,
90 east, 180 north.

| What | Size in units |
| --- | --- |
| The hero's height | about 12 (what the walk check assumes) |
| The camera that follows | looks at a point 14 above the player's feet, from at most 50 away, tilted about 11 degrees down. It begins where your script line says: the tool prints 27 behind and 23 above. It stays over the `walk` mesh, `wall` faces included, and comes nearer where that ends. Lay `wall` faces beyond the edge where it needs room, and let the player come in about 18 before the edge behind them: at 9 it hangs over their head. Keep a slanting edge one straight line: where the floor ends beside the camera, it is drawn in to where that edge's line crosses its view of the player, and a row of steps gives it such lines. Only floors guide it, so it goes through a lantern or a tree that hangs where it flies, 20 to 30 above the floor: hang things higher than 32, or keep them low |
| How near to stand to press A | the box begins at most 9 ahead of the player's middle (what the walk check allows; the game has been seen to reach further) |
| The narrowest passage | about 8 across, and that only straight along it: whoever steps off its middle line catches on the edges. Leave 13 where the player has to go, and 15 where they have to turn round: the feet go 6.8 ahead of the middle, so on 13 whoever comes facing one side cannot face the other |
| The highest step | 3 up or down for each 1.7 walked |

The player needs floor under the middle and under two points 6.8 ahead of it and 4 to each side.

## The floor

The game has no walls, only floors. The player stops where the `walk` mesh
stops. A wall that you draw stops nobody.

The material's name says what kind of floor a face is:

| Material | The face |
| --- | --- |
| `floor`, or any name that does not begin with `wall`, `ceiling`, `zone`, `floor_zone` or `ground_` | plain floor |
| `wall` | the player cannot stand on it; the camera passes over it |
| `ceiling` | floor to walk on; the camera is held down to it |
| `zone0` to `zone9` (or `floor_zone0` to `floor_zone9`) | floor of that encounter zone. Random battles want two more files of the room's name: the rates (`.ect`, [tables.md](tables.md), `encounter_route`), which the tool does not write, and the enemies (`_ep.enp`), for which a `.from` file can name a disc map's. The pagoda's `encounters.py` and `gen_rooms.py` make both; without them nobody comes |
| `ground_<number>`, or a custom property `ground_flags` | any stored value ([models.md](models.md), "The walkable floor") |

- A face may point either way; the tool turns it up. Upright faces are left out, so
  stairs can be treads with risers, or a ramp.
- **Columns** need no holes. Cut the floor so that the column's footprint is faces of its
  own and give those `wall`.
- **Of one floor only one face answers at a point**, the upper one. A bridge, or a balcony
  over a floor, needs an object of its own: property `kind` = `ground`, a `key`, and its
  `walk` mesh under it. Its ends must meet the floor below.
- **The floor below has to end where a bridge or a stair begins.** The game asks the floor
  object the player stands on first, and the others only where that one has no face. So
  delete the lower floor's faces under the whole ramp (a `wall` face still answers), or the
  player walks on beneath it. Under the level part of the bridge the lower floor goes on.
- Do not put a ceiling over floor in the same `walk` mesh. It hides that floor from the
  player. Give a ceiling an object of its own (`kind` = `ground`).
- Each floor is linked to the 16 nearest other floors, and the player can cross only
  between linked ones.

## Looks

A surface is its picture times its material's base colour times its vertex colours. It is
what Blender shows in the Standard view with no lamps. A textured face needs a UV map.

**What a material may be.** A Principled BSDF or an Emission.

- Its colour is made of one plain colour, one Image Texture and one Color Attribute, or of some
  of these, multiplied (Mix nodes set to Color and Multiply, with a factor of 1). Where all
  three are used, multiply the picture by one of the others first, and the result by the third.
- Its Alpha is made the same way, with Math nodes set to Multiply. "See-through parts" below
  has the rest. The alpha of a Color Attribute counts only where the material's Alpha is made
  with it, and the material's colour has to be made with that attribute too.
- The picture lies by a UV map, any of the mesh's, and may go through one Mapping node that
  moves it, turns it about Z or repeats it. Its Color Space is sRGB for a colour. A picture
  whose colours are an Alpha is Non-Color.
- Groups are fine, with values typed on them or not, and so are muted nodes.

A file cannot hold more, and Blender's exporter passes over the rest without a word: other
shaders, two shaders mixed, a colour that nodes work out (Noise, Color Ramp, Hue/Saturation),
box projection, UDIM tiles, a picture that is not where the `.blend` looks for it. With a
`.blend`, the tool names such a material in a `note:` line and says what comes out in place of
it. Where the note says so, bake what the material shows to a picture (Render Properties,
Bake) and use that.

A material that glows is drawn in the light it gives ("Light" below), so of its Base Color
nothing is seen where its Emission Color has a picture. A wall with lit windows is one picture
of both. The holes stay those of its Alpha.

**Copies.** With a `.blend`, what a render draws is written: instances of collections, what
Geometry Nodes or particles scatter, copies on the vertices or faces of an object, and the
lamps that come with them. The settings for renders count, and not those for Blender's
windows: a modifier's camera icon, a subdivision's Render levels. A stone that an Object Info
node scatters may itself be switched off for renders, and so may a block that only cuts a
doorway. A collection of which you place instances is best left out by its checkbox, for with
its camera icon off its instances are gone as well. A `touch.4000` in one keeps its key, so
place it once, or give each its own box. A bake gives each copy its own light, and
each costs as many triangles as the first. Hair, points and volumes have no faces, and a
`note:` names what is left out for that.

**Fronts and backs.** The tool takes it that the game draws only the front of a solid face,
where Blender shows both. With a `.blend`, it looks at each piece from above the floors: a
piece of which the back is what shows is turned round, and a face seen from both sides,
such as a banner, gets a second face. The `sides:` lines name what it changed. A `.glb`
gets none of this, so point its normals into the room.

**See-through parts** are chosen by the material:

| Alpha in Blender | Exported as | In the game |
| --- | --- | --- |
| nothing on Alpha | OPAQUE | solid, clear texels too |
| the picture's alpha through a Math node (Greater Than, Round, or 1 minus Less Than) | MASK | a hard cut-out, at the material's cutoff |
| the picture's alpha wired straight or times a number, or a number below 1 | BLEND | what is behind shows through |
| custom property `effect_blend` on the material: `opaque`, `alpha` or `additive` | | replaces the above; `additive` is for glows and beams of light |

The game sorts see-through faces after the solid ones, a whole object at a time, by the
distance of the object's origin. They write no depth. All of the room's are one object at
the room's origin, and overlapping sheets in it are drawn in their own order, not by
depth. Where that matters, make each sheet an object with `kind` = `wall`, its origin in its
middle. A `wall` object's see-through part is split off by itself, as an object with a key of
its own (the tool says which): a script that hides the one still leaves the other, so make
what a script shows and hides two objects yourself. Other kinds are drawn one way, so keep
their see-through parts in objects of their own.

**Pictures.** Each side becomes the nearest power of two from 8 to 256
(`--texture-size 128` or `64` caps it lower). Mipmaps are written. Names are the file's
name, then the picture's (`a363a_stone`), 31 characters at most: the game finds pictures
by name over every file it has loaded, so keep the file's name your own.

| Picture | Bytes of texture memory |
| --- | --- |
| 256 x 256, solid or cut-out | 43,776 |
| 256 x 256, part see-through | 174,816 |
| 128 x 128, solid or cut-out | 11,008 |
| 128 x 128, part see-through | 43,744 |

Texture memory is 12 MB for everything loaded at once, scripts included
([files.md](files.md), "What to know"). For a full room made with the tool, the Twin
Dragon Pagoda's Great Gate Hall has about 15,000 triangles in 3,000 strips, 29 pictures of
0.7 MB and a file of 1.1 MB. No limit has been measured.

## Light

The room's light is all in its vertex colours. Your Blender lamps do not light anything in
the game by themselves, and they do not light the hero: the game sets the same light at the
start of every room, white, shining down toward the south-east, with 0.4 of it from all around.

- **By hand:** paint vertex colours. Of several colour attributes one is used for the whole
  object: the one that its materials show, or the active one where they show none.
- **`--bake 64`** (samples; needs the `.blend`): Cycles works out what your lamps, glowing
  materials and world throw on every corner and multiplies it into the vertex colours.
  With no lamp and no glow only the world lights it (a new file's grey world, dimly); with
  no world either, every corner gets `--least`.
- `--detail 8` (the default): with a bake, the longest edge a drawn face keeps, so that light
  can change along it. A larger number means fewer faces. An object's own custom property
  `detail` counts in place of this for it and for what its Geometry Nodes scatter; 0 leaves
  its edges as they are.
- `--least 0.02` (the default): what the darkest corner gets, 1 being white.
- **Glowing materials** (an Emission, or a Principled BSDF with an Emission Strength above 0)
  are drawn in their emission colour times its strength, and a bake does not darken them. A
  strength below 1 dims them. Where the Emission Color of a Principled BSDF has no picture and
  the Base Color has one, that picture is drawn, in the emission's colour.
- **Light through an object**, such as a paper shade: turn off its Object > Visibility >
  Ray Visibility > Shadow. With Diffuse off too it is taken for light in the air, such as a
  beam: it is in no lamp's way and nothing bounces off it.
- The floor to walk on and the boxes to touch throw no shadow.

- **Light Linking** of a lamp is not gone by: it lights everything, and a `note:` says so.

The `.blend` is never saved over. What is switched off for renders is left out, whether by the
camera icon of the object or that of its collection, and so is a collection whose checkbox is
off. The eye and the screen icon change nothing. A thing with Ray Visibility > Camera off is
not drawn, and it throws its shadow. Set on the instance of a collection, Ray Visibility counts
for all that comes with it, for lamps from Blender 4.5 on.
`walk`, `touch.` and `start` count even when they are switched off for renders, so you can
hide them from your own renders, by themselves or as a collection.

## Things that move

Nothing you animate in Blender moves: the tool writes no motions, and everything stands as it does
at the frame the `.blend` was saved at. A mesh with an armature goes in with the pose it has; a
`.glb` with one is refused.
Some kinds move by themselves. Each is an object with `kind`, `key` and `params`:

| Kind | What it does | Parameters |
| --- | --- | --- |
| `walluv` | its picture scrolls: running water | 8 and 9: how far its texture coordinates move across and down the picture a frame, in 1/1024 of it. Above 0 the picture moves to its left (8) or up (9). A waterfall: `[-1,0,0,0,0,1,0,0,0,-4]` |
| `roll1` | it turns about its origin | 8 the axis: 0 +x, 1 -x, 2 +y, 3 -y, 4 +z, 5 -z (the object's own axes: x is Blender's X, y its Z, z its -Y; they turn with it when it is turned about Blender's Z). 9 whole degrees a frame. `[-1,0,0,0,0,1,0,0,4,2]` |

A `walluv` picture's texture coordinates may run 16 repeats either way at most (other
surfaces 128), and the game repeats the picture. The walk check looks at neither the
scrolling nor the turning, so look at them in the game.

## What the tool prints

| Line | Meaning |
| --- | --- |
| `sides:` | what was turned round or doubled |
| `baked:` | how many corners were lit, the mean light, the part left in the dark |
| the summary | triangles, strips, vertices, pictures and their bytes, things, file size |
| `script:` | lines for your script's `init` |
| `walk:` | where the player can get to from the start |
| `touch.<key>:` | where to stand to use that box, and which way to face |

| Note (the file is still good) | What to do |
| --- | --- |
| no face of its material has an area | delete the flat faces |
| some of it is see-through and some is not | make the see-through part its own object |
| upright faces of its walk mesh are left out | nothing, if they are risers |
| its `detail` is not one number | give it one number, or 0 to leave its edges as they are |
| a render draws hair (points, a volume) there, which has no faces | make a mesh of it, if it is to be seen |
| faces of its floor lie under others | give the upper or lower floor an object of its own |
| the player never gets onto the floor of `<kind> <key>` | end the floor beside it where it begins ("The floor"); nothing, if nobody is to get there |
| it stands still | give its `params` the numbers 8 and 9 ("Things that move") |
| it has no mesh, so nothing of it is drawn | nothing, if meant |
| a property `...` says nothing here, or is on its mesh, or is a material's | write it as "What the names mean" has it, and where |
| it has `key` and no `kind`, so it is no thing of its own | give it a `kind` |
| a thing to touch has its number in its name | name it `touch.4000`, with the key your script has |
| material `...`: | see "What a material may be" |
| material `...`: its node group is empty, or of a file that is not there | give it the group again, or take it out |
| the picture of its alpha lies another way than the one it shows | lay both by the same UV map, moved the same way |
| `<file>`: this file is not there, or without ... | in Blender: File, External Data, Find Missing Files |
| it is left out, for its collection is switched off for renders, and that is of another file | switch it on for renders in that file |
| Light Linking says what it lights | nothing, if it may light everything |
| its materials show the colour attributes `...` and `...` | have all its materials show one, or make two objects of it |
| it is turned under an object that is scaled unevenly | apply that object's scale in Blender (Object, Apply, Scale) |
| a picture was made a new size | check that it still looks right |

A `problem:` line means the room was written but cannot be played as it is (the command
exits with 1):

| Problem | Meaning |
| --- | --- |
| no start | add `start`, or give `--start` |
| the start is not on the floor; the start is at another height | move it onto the `walk` mesh |
| the player does not fit at the start | there must be floor ahead; move the `start` empty or turn it |
| a touch answers for keys 3000 to 4999 and 6000 to 6999 only | change the key |
| the player cannot reach it | bring the box nearer the floor, or the floor to the box |

A line that begins `room:` means nothing was written, and says why: a key used twice, missing
or not 1 to 32767, a kind the game has no name for, a flat box, a `shape` or an `effect_blend`
that is none of those above, a textured face with no UVs, a picture that is not inside the
`.glb`, texture coordinates that run too far, a floor material's name it does not know, a
second `start`, no `walk` mesh or one of upright faces alone, a `walk` under a thing to touch,
nothing to draw, a property that is not a number, a parameter with a fraction where the kind
takes a whole number, an object whose scale is 0 on an axis, or a thing with a floor that hangs
on a key no thing with a floor has.

## The walk check and the plan

The command walks every room it writes by the game's floor rule, and
`models.py walk a363a.mld --start X Y Z HEADING [--plan plan.png]` does it again for any
room file. It does not know what a script does.

The plan is drawn from above, north up. Floors are grey, lighter where higher, and barred
faces are red. Green dots are where the player can get to. A box is amber when it can
be reached, with a line from the place to stand, and red when it cannot. The blue mark is the start.

## Limits, and what such a room does not have

- Only what the scene says is in the room. There are no people, chests or save points
  unless you add objects of those kinds, and the walk check knows nothing of them.
- Nothing is solid but the edge of the floor and its `wall` faces. The player walks through the boxes
  to touch and through what you draw: cut the floor, or give it `wall` faces, under a chest or
  a counter.
- Music and sounds are the script's business.

## People in a disc town

A mod can put somebody into one of the disc's own towns without a change to a disc file. The people come in a small
`.mld` file of the mod's own, and the town's script is added to so that it asks for the file:

1. **The file.** [`tools/mods/crewless_ship/town_file.py`](../../tools/mods/crewless_ship/town_file.py) writes it: a
   `Figure` is a fighter's model file as a `man` who stands still, a `Touch` is the box before them that answers to A
   (keys 3000 to 4999). It goes into the mod's `files/field/`, and gets a name in `names/files.lua`.
2. **The script**, `events/add/<the town's script>.lua` ([field-scripts.md](field-scripts.md), "Adding to a disc
   script"). It asks for the file once a visit, in `loop`, where the disc's own rooms ask for the people of a scene:

```lua
function around.init()
  if var.v15 == 10000 then                  -- back from a battle
    clear(flags.f07F0)
    clear(flags.f0740)                      -- this town's own flag for "its people are in place"
  end
  init_disc()
  return
end

function around.loop()
  if flag(flags.f07F0) == 0 then            -- a flag the game clears when a room is entered
    set(flags.f07F0)
    request_file_wait(files.a008bcm_mld)
    object_shown(3790, 2)                   -- seen from every floor of the town
    object_shown(4790, 2)
  end
  loop_disc()
  return
end

function M04790()                           -- A at the box with the key 4790
  ...
end
```

`object_shown(key, 2)` is needed: a town's floors list what is drawn from them, and they do not know the mod's people.
Without it the figure is there, but nobody sees it, and its box does not answer. Pick keys that no object of the town has.

**A battle in a town that has none on the disc** needs the `init` above. After a battle the game loads the room again, with
10000 in `var.v15`, but it keeps the flags of the visit (0x700 to 0x7FF). A disc room with battles clears its own in `init`; a
town without them does not, and the screen stays black. So clear yours, and those the town's `loop` puts its people in
place by, but not the one that guards the `switch(var.v15, ...)` for the way in, or the player starts at the door. Then,
after `loop_disc()`, put the player back and take the black away:

```lua
    apply_route_snapshot()
    camera_selector_idle()
    select_ship_map(9000)
    fn_8020170C(30)
    -- what is said now; at the end clear(flags.f043F), or the player cannot move
```

**Moving somebody during a scene.** `post_object_tag04(key, x, y, z, 0, heading, 0, none)` puts a person somewhere at
once, and with `var.v10` as the key the one who is played, after `create_slot_object(key)`. `route_command_kind1` is for the way in: in the
middle of a scene the player only gets there when the scene ends.

**An `A` that does nothing any more.** The game starts nothing new while a command of the script is still open, and the
script that left it open ends without a word. The usual one is a fade (`create_objects_tag1d` and `create_objects_tag1e`, with or without
`go.`) of an object that `create_slot_object` was not called for: it is never answered. Take the object first and give it back after with
`create_event_object`, or show and hide it with `object_shown`, which needs neither. `--trace-events` names the open command
(`waiting`, [routes.md](../routes.md)).

[`gen_towns.py`](../../tools/mods/crewless_ship/gen_towns.py) writes all of it. Played on the Thor on 2026-12-28 in Maramba's port,
with Cinder Moll of the Crewless Ship: seen, spoken to, fought, there again after, and gone when she had said her last.

## A worked example

The Twin Dragon Pagoda's rooms are made by scripts. The Great Gate Hall is the one to read:

| File | What it shows |
| --- | --- |
| [`gate_hall.py`](../../tools/mods/twin_dragon_pagoda/gate_hall.py) | the scene: walls, columns, a stair, lamps, the floor, the boxes, the start |
| [`kit.py`](../../tools/mods/twin_dragon_pagoda/kit.py) | the pieces it builds with, and how its materials glow |
| [`parts.py`](../../tools/mods/twin_dragon_pagoda/parts.py) | what the pagoda's rooms share: columns, lanterns, doors, chests, the dragons |
| [`build_rooms.py`](../../tools/mods/twin_dragon_pagoda/build_rooms.py) | the build: pictures, scene, `models.py room` with a bake |
| [`me362b.lua`](../../assets/mods/twin_dragon_pagoda/events/me362b.lua) | its script (written by `gen_rooms.py`): a start for each door into it, doors, a spring |

    python tools/mods/twin_dragon_pagoda/build_rooms.py --blender <blender> b

It leaves `b.blend` and `plan.png` in `build/pagoda/b`, to open and look at. The seven other
rooms of its floor are in
[`floor_one.py`](../../tools/mods/twin_dragon_pagoda/floor_one.py) (letters c to i). Room c,
the Lantern Corridor, shows a puzzle: lanterns that a script lights are objects with keys of
their own, shown and hidden by `object_shown`
([field-scripts.md](field-scripts.md)).
