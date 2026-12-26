# A battle stage of your own

`models.py stage` turns a Blender scene into the place a battle is fought in: the floor,
the walls that step aside for the camera, the sky, what moves, the light on the fighters and
the cells nobody can stand on. It writes two files that hold nothing from the disc, so a mod
can ship them as they are. A script then asks for its battle on that stage.

You need what [rooms.md](rooms.md) needs, but for the last line of its list: there is no
floor to walk on here.

## The shortest stage

Delete the Cube of a new Blender file, make these objects, and give each mesh a material
with a colour of its own.

| Object | What it is |
| --- | --- |
| `floor`, a plane 250 units a side around the origin | where the fight is. What has none of the properties below is the court: it stays where it is, and the light of the battle falls on it |
| `north`, an upright plane 250 wide and 60 high at Y 125, with the custom property `side` = `north` | a wall. It fades as the camera backs into it, and is gone behind it |
| `dome`, a UV sphere of radius 500, with the custom property `sky` = 1 | what is seen past the wall. The battle's light leaves it alone |
| `light`, an empty (Single Arrow), turned 150 degrees about X | the light on the fighters. Its arrow points the way the light falls |

An object's custom properties are at the foot of Blender's Object Properties tab. The same
panel is on the tab of its mesh, where a property says nothing. Then:

    python tools/models/models.py stage my_stage.blend -o my_stage/files/battle/s201.sml --blender <blender>

It writes `s201.sml` (the models) and `s201.sst` (what they do) side by side, makes the
folder for them if it is not there, and says what it made:

    sides: faces turned round, whose back is what shows: dome (512)
    s201: 964 triangles in 67 strips, 490 vertices, 0 textures (0 bytes), 3 pieces, 12120 and 760 bytes
    piece: court, 2 triangles
    piece: north, 2 triangles, steps aside to the north
    piece: dome, 960 triangles, unlit

(A few strips more or fewer are fine.)

A `.glb` does in place of the `.blend`, exported as rooms.md says. The faces must then look
the right way already, for only the `.blend` gets them turned: a sphere made in Blender
looks outward, and as a dome in a `.glb` it is black. The tool says so when it finds one.

**The number.** A stage is `battle/sNNN.sml` and `battle/sNNN.sst`, NNN from 000 to 255.
Take one from 150 up that neither the disc nor another mod has. The game's code treats those
as plain numbers, the port lets their walls fade, and the pagoda's stage is 200. A mod that
adds a file the disc lacks gets a line in the log as the game starts:

    mod my_stage: battle/s201.sml added (the disc has no such file)

If it says `in place of the disc's` instead, the disc has that stage, and you have replaced it
in every battle fought there.

## Trying it

Put the folder `my_stage` in your scripts folder's `mods/` ([files.md](files.md), "Where the
files go"). If `mods/load_order.txt` is there (the launcher writes it), add the line
`my_stage` or turn the mod on in the launcher: a folder it does not list is not loaded.

The pilot ([routes.md](../routes.md)) can ask for a battle on any stage. With this in
`fight.txt`:

    map 2 a
    fight 24 201 event
    stop

the command below starts a new game in a scene of the disc, and there event battle 24
(Veltarn) on stage 201:

    skies-eternal --disc <disc> --start-scene me002a --route fight.txt --invincible

Photo mode ([photo-mode.md](../photo-mode.md)) stops the fight and lets you fly round the
stage. While a route plays, only P on the keyboard opens it; then the controller flies too.

A mod's own script asks for a battle with four numbers: 1 for a story battle, its row in
`epevent.evp` ([enemy-scripts.md](enemy-scripts.md), "A battle for the party you have"), the
stage, and the way the picture breaks up (0 to 9):

```lua
request_battle(1, 255, 201, 3)
```

The disc's scripts ask for rows up to 246, and the bundled mods use 247 to 255
([their numbers](../../assets/mods/README.md)): row 255 is the Twin Dragon Pagoda's. Two mods
can share a row when each writes it as a function that answers only while a flag of its own
is set, as the pagoda does ([enemy-scripts.md](enemy-scripts.md), "A row that changes with the
story"). With a plain table there, one mod's fights may get the other's enemies.

A stage whose files are not there ends the game, so ship both.

## What the names and properties mean

Properties can sit on an object or on one that it hangs under. Objects with the same `piece`
are one piece: they move, fade and are lit together, and one of them says how. Without
`piece`, an object that has one of the properties below is a piece of its own, with what hangs
under it.

| Name, or custom property | Meaning |
| --- | --- |
| `piece` | the name of the piece the object belongs to |
| `side`: `north`, `south`, `east`, `west` or `top` | a wall on that side of the fight, or a ceiling. It cannot move |
| `plane`, with `side` | how far from the middle the wall stands, on that side of it, so never below 0; for `top`, how high the ceiling is. Without it, where the piece's innermost point is: give it where something of the piece reaches far in |
| `sky`: 1 | the battle's light leaves it alone: a sky, a far view, a flame, a lantern |
| `turn`: seconds | it turns once round in that time, about the object's own origin. Above 0 it turns against the clock, seen from above; below 0, with it. Three numbers are turns about x, y and z (Blender's X, Z and -Y). 0 is no turn |
| `bob`: distance, seconds | it goes that far up and down from where it stands, once in that time |
| `scroll`: across, up | how many of its own widths and heights its picture runs in a second. It must be the only picture of its piece |
| `light`, an empty | the way the light on the fighters falls. Its properties `ambient` (what they get without the light) and `colour` are three numbers each, red, green and blue, 0 to 1 |
| `blocked`, `blocked.001`, or what hangs under an empty named so | cells of the board where nobody can stand. Not drawn |
| anything else | the court |

Write the properties in small letters, as they are here. A lamp or a camera of Blender's goes
into no file. Lamps are for `--bake`, also one that is named Light.

## Size, camera and board

One Blender unit is one game unit. Blender's +Y is the game's north, Z is up, and the middle
of the stage is the origin. Put the top of the floor at height 0: the game stands the
fighters there and lays their shadows there, whatever the stage looks like.

**The camera has no test for the stage.** It flies through what is in its way.

| Shot | Where the camera is |
| --- | --- |
| as the battle begins | one time in two on a circle 110 units out and 80 high, the other time over the middle at 80 and winding outward to 110. It may look up first: the picture's upper edge is then 52 degrees over the horizon |
| the overview, which shows the whole fight | 105 units out in a small fight, up to 135 in one that is spread out, 150 with two large bodies, and as high as it is far out. While the player chooses, it turns all the way round, and goes down to 20 high at the same distance. It keeps to the middle of the fighters, which need not be the middle of the stage |
| commands, attacks and spells | anywhere near the fighters, down to 1 unit over the floor, and now and then as far out as the overview |

So:

- Put what stands upright 155 units out or more, or give it the `side` it is on. The tool
  asks the overview's places for what hides the fight, and names it. What is less than 10
  high hides nothing.
- A wall with a `side` fades over the last 45 units as the camera backs into it, and is not
  drawn once the camera is 2.5 past it. What hangs on the wall belongs to its piece. A wall
  counts as facing one way alone: the ones at a slant go with the east or the west. (In a
  stage numbered below 150 nothing fades here: a wall is whole until then, and gone at once.)
- A ceiling, `side` = `top`, goes the same way as the camera rises. At 122.5 or higher it is
  whole in the first shot. From the overview it is going or gone.
- Where there is no wall the camera sees to the horizon. Behind everything is black, so close
  every view with a sky, also the one down past the edge of the floor. It may be as large as
  you like.

**The board** is 9 by 9 cells of 15 units, the middle one at the origin. The party has the
four rows to the south, the enemies the five to the north. A `blocked` mesh closes the cells
whose middle is in its bounds; it is for a place where something stands that you have drawn.
The tool prints the board when a cell is closed. A story fight's row says where each body
begins, and the game does not ask whether that cell is blocked. The tool refuses to block the
cells that the bundled mods' fights begin on:

| | Y | X |
| --- | --- | --- |
| the enemies | 45 | -30, 0, 30 |
| | 30 | -45, -30, 0, 30, 45 |
| the party | -30 | -30, 30 |
| | -45 | -15, 15 |

A body with no place of its own is put on free cells at random, and the game looks for them
for ever if there are none, so leave room for a body three cells wide on both sides.

## Looks

Surfaces, pictures and see-through materials are as rooms.md says under "Looks", with these
differences:

- **The light.** The court and the walls answer to the battle's light, as the fighters do:
  a spell that darkens the stage darkens them. The tool gives every corner of them the same
  share of it, so what you baked or painted looks in the game as in Blender. Without `colour`
  the light is as strong as that takes; with one of your own, or with a light that comes in
  low, the tool says how bright the court is. What turns about x or z goes lighter and darker
  as it turns, unless it is `sky`.
- **See-through faces write depth**, which a room's do not: what is behind one and drawn
  after it does not show through it. The solid faces come first, and then the see-through
  ones, a whole piece at a time:
  - The piece whose origin is farthest from the camera comes first. That is its own origin
    for one that turns, its plane for a wall, and the middle of the stage for all that stand
    still. Those come in the order of their names, first what the battle's light falls on and
    then what is `sky`.
  - In a piece the faces that are turned away from the camera come first. The tool turns
    round the ones that never face it, so this is about those the camera goes round.
  - Then the `additive` ones come before the rest, and each kind in the order of their
    pictures' names.

  So name what is farther out first: of two pictures `a_clouds` and `b_haze` in one piece,
  both show when the clouds are behind the haze. An `additive` glow before clouds needs a
  piece of its own, with a name that comes after theirs.
- **Pictures** may be 512 on a side with `--texture-size 512` (256 is the default). A
  battle's texture memory is the same 12 MB, and the fighters and spells need most of it.

`--bake`, `--least` and `--detail` work as for a room (rooms.md, "Light"); `--detail` is 16 by
default. A piece that moves takes the light it has where it stands in Blender. Two things
about a sky:

- The lamps light it too, and where they do not reach it is black. Give a sky, a flame or a
  lantern a material that shines by itself.
- A dome keeps a Sun out, and then everything in it is dark. Turn off the dome's Object >
  Visibility > Ray Visibility > Shadow.

An object's own custom property `detail` counts for it in place of `--detail`; 0 leaves its
edges as they are. What is `sky` keeps its long edges by itself.

## Things that move

| Property | What the game can do |
| --- | --- |
| `turn` | 2,185 seconds is the slowest |
| `bob` | any distance, once in 0.1 seconds or more. With `turn`, about the upright axis alone |
| `scroll` | 0.12 to 15 of a picture a second, in steps of 0.12. The picture must repeat, 127 times at most the way it runs, and on 6,000 triangles at most |

The tool takes the nearest the game has, and prints it. A piece with a `side` cannot move.
Nothing you animate in Blender moves.

## What the tool prints

| Line | Meaning |
| --- | --- |
| `sides:`, `baked:` | as for a room, seen from the places a battle's camera goes to |
| the summary | triangles, strips, vertices, pictures and their bytes, pieces, the size of the two files |
| `piece:` | a piece, its triangles and what it does. `court` is what has no property |
| `board:` | the board, when cells of it are closed |

| Note (the files are still good) | What to do |
| --- | --- |
| ... in the way of the camera that shows the whole fight at N of 768 places | move it out, give it a `side` if it does not move, or live with it if N is small |
| the camera sees only the backs of its faces | turn them round (Mesh, Normals, Flip), or give the tool the `.blend` |
| a property ... says nothing here, or is on its mesh | write it as the table above has it, on the object |
| material ...: | the file cannot hold what Blender shows of it (rooms.md, "What a material may be") |
| no face of its material ... has an area | delete the flat faces |
| its `detail` is not one number, a render draws hair there, its materials show two colour attributes, a file is not there, Light Linking | as rooms.md has it, "What the tool prints" |
| it is a lamp, and lamps are for a bake | make the light on the fighters an empty |
| it is over the middle of no cell of the board | make the `blocked` box larger, or give the thing another name if it is there to be seen |
| ... side of the board has no free place three cells wide | block fewer cells |
| the light shows the court at ... | nothing, if you meant the court to be that bright |
| the game's own code treats stage N in a way of its own, or the walls of a stage below 150 do not fade | take a number from 150 up |
| a picture was made a new size | check that it still looks right |

A line that begins `stage:` means that nothing was written, and says why. The tool reads
back what it wrote, and refuses to leave files that would stop the game.

## A worked example

The Moon Court, where the seven fights of the Twin Dragon Pagoda are, is made by scripts:

| File | What it shows |
| --- | --- |
| [`moon_court.py`](../../tools/mods/twin_dragon_pagoda/moon_court.py) | the scene: a floor with its medallion, a rail, columns and beams in four pieces that step aside, a sky with a moon, a sea of clouds that turns, lanterns that drift |
| [`moon_court_textures.py`](../../tools/mods/twin_dragon_pagoda/moon_court_textures.py) | its pictures |
| [`build_court.py`](../../tools/mods/twin_dragon_pagoda/build_court.py) | the build: pictures, scene, `models.py stage` with a bake |

    python tools/mods/twin_dragon_pagoda/build_court.py --blender <blender>

It has about 23,200 triangles in 3,900 strips and 22 pictures of 0.5 MB, in files of 1.6 MB.
No limit has been measured. It leaves `moon_court.blend` in `build/moon_court`, to open and
look at.
