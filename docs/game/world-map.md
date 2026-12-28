# The world map

What the world map draws around the ship, and how, as far as the port's runs and the
decomp show it. The scene is the first one the player sails: the Little Jack after
Dyne's lesson, near Pirate Isle.

## How big the world is

Smaller than anyone remembers. (Read from the code and the disc's map files, 2026-11-15;
the flying speed agrees with a `skyto` run of the port, the rest is not yet watched in a
run.)

- **The world is 16,800 by 14,400 units and wraps both ways**, so no two places are more
  than 11,063 units apart. It is cut into 7 by 6 cells of 2,400 units, one terrain file
  each (`fiel<row><column><version>.mld`; the row digit runs along z from -7,200, the
  column digit along x from +8,400 down), and
  only the ship's cell and its eight neighbours are loaded (`fn_800C7F64`,
  `fn_800C8C54`).
- **A ship class is a top speed and six pass bits** (`lbl_802E1154`). The speed is 3
  units a frame for classes 0 to 3 and 4 for the rest, and a frame's movement is cut to
  4 whatever the wind adds (`fn_800CFDF0`, `fn_800CFBF4`). The game runs 30 frames a
  second (`fn_801DC420`). So the fastest ship crosses a cell in 20 seconds, flies
  between the two farthest points in the world in 92, and goes once round it in two
  minutes twenty.
- **Upgrades open walls; they don't add speed.** Bits 1, 2, 4 and 8 pass the four kinds
  of barrier, 0x10 lets the ship above the upper clouds (to 400) and 0x20 below the
  lower ones (to -250) (`fn_80114B24`, `fn_800CF6A8`). The last classes have all six.
- **The fog is a ten-second horizon.** `fldColorsky` sets squared-exponential fog from
  420 to 1,280 units in the sky's colour (`fn_8009A700`, `fn_800D2140`), and islands,
  discoveries and cloud walls draw with the far plane at 1,200. About 2% of the world
  is on screen at a time.
- **The camera sits 15 units behind the ship**, aimed 4 above it (`fn_800C5940`). The
  islands are 50 to a few hundred units in radius, and the first version of the map
  holds 240 island pieces, 68 discovery boxes, 97 sky fish schools and 41 other ships.
- **The map screen** keeps explored squares on a 14 by 12 grid of 1,200-unit squares in
  the event flags (`fn_8016DBAC`).

What it would take to make this feel vast again is in
the development notes.

## What stops the ship

Each frame the field ship's route update (`fn_800D1630`) moves the ship by the stick
and the triggers (`fn_800CFDF0`), pushes it out of walls (`fn_8011513C`, `fn_80115EAC`,
`fn_80117290`), then asks `fn_80114950` whether the ship may hold the new position. A
refusal puts the ship back where it was that frame; the ship stops, or slides along a
wall as the push moves it sideways. The test, from the decomp:

- `fn_80115A4C` looks straight up and down for a sky surface, on the two collision
  resources `lbl_8030A3C8` names. With none, the answer is no.
- `fn_80114B24` refuses a surface the ship's class can't pass. The class is an entry of
  the 20-entry table `lbl_802E1154`, picked by `lbl_80310A1C[6]`; its flags word holds a
  bit per barrier. A surface with flag 0x8000 and type 1 or 30 (`(flags >> 8) & 0x7F`)
  needs bit 1, type 3 needs bit 2 and the ship above 150 (`lbl_80349E00`), type 5 bit 4,
  type 7 bit 8. On the world map (map 0x63) the ship can't climb above 150
  (`lbl_80349E00`) without bit 0x10, or sink below -150 (`lbl_80349E04`) without 0x20.
- The surface must be within half the class's reach of the ship vertically.
- The ship's volume must not overlap a solid volume (flags 0x4800, `fn_80222E00`).

The Little Jack after the attack on Pirate Isle is class 0: no pass bits, reach 3.
Mapped at the ship's altitude (`skymap`, 2026-10-09), the sky south of Pirate Isle is
open except over the islands and along barrier walls of types 1 and 3, thin curves a
few units thick that a vertical probe crosses in one or two points 20 units apart. The
walls enclose the sky the ship starts in, about 6 million square units around Pirate
Isle; flown straight at one, the ship stopped against it at (2157, 2138). Above 150 or
below -150 every point is refused.

## Sky fish

Schools of sky fish swim near some islands; each fish is a task (`fn_800CA3C0`) under
a school (`fn_800C926C` or `fn_800C9E40`), drawn with `fn_80293544`, which walks the
model with a vertex stream (`fn_8029638C`, `fn_80296130`). Flying close catches one: a
sound, the catch count and score in `lbl_8030CEA0` +0x17A0/+0x17A4, and the fish's item.
The first school south of Pirate Isle comes into view about 300 units from the start
of the near-Pirate Isle save.

Not every fish draws the same way, which is why only some of them crashed the port
before PR #88. A fish with an extra animation (`animation_10`) is drawn with a vertex
stream (`fn_80293544`, then `fn_8029638C` with an input record and `fn_80296130`); one
without it is drawn plainly (`fn_80292D88`, then `fn_80295E6C` and the tree walk `fn_80295738`). Whether a fish has one
is set by its school: `fn_800C926C` gives it the school model's fourth animation when the
model has four or more, and `fn_800C9E40` (and `fn_800C926C`'s other branch) the
school's selected animation (`+0xEC`). Only the streamed draw stepped the stream cursor
over the render dispatch's callback (lessons-learned, "A curated host layout only takes
effect..."), so Endymion caught fish by hand without a crash, while the school south of
Pirate Isle crashed the port as soon as it was drawn. Which schools are which by species
isn't recorded yet; that his were the plain kind is inferred from the crash needing the
stream.

## Ships that hunt you

Some ships on the world map come after the player, and flying into one starts a fight.
(Read from the code, 2026-11-15; not yet watched in a run. The map's other ships are
its `fldManshipE` and `fldManshipF` objects; which name goes with which task below has
not been matched.)

Six tasks fly a model along a route of waypoints: `fn_800F8A50`, `fn_800F9D58`,
`fn_800FA9EC`, `fn_800FB6F4`, `fn_800FC8EC` and `fn_800FD63C`. All of them only move
while the player is near enough to see them, accelerate out of a waypoint, cruise and
brake into the next, and report their distance for the ambience's volume
(`fn_800FEF9C`), which is how a passing ship is heard. Four only pass by. Two,
`fn_800F8A50` and `fn_800FB6F4`, are pursuers:

- **A territory.** The route's last words hold a point and a radius. While the
  player's ship is inside that radius, measured the short way round the world's 16,800
  by 14,400 wrap, the pursuer stops following its waypoints and steers at the ship.
- **A turn limit.** The steering (`fn_800FE688`) turns the pursuer's heading toward
  the ship by at most a set angle a frame, pitches it up to 30 degrees and banks it
  into the turn. A pursuer can be out-turned.
- **A warning.** While it hunts, a sound repeats, sooner the closer it is, and the
  pursuer publishes its bearing from the ship and one of its own textures. The world
  map's display (`fn_8016BF54`) draws that texture as a 24-pixel icon on a ring, at the
  bearing: a blip that says where the hunter is.
- **Contact.** Inside a second, smaller distance the pursuer starts its record's
  script, once (`fn_80210550`). The script does the rest. Starting a ship battle is a
  script command (`fn_80214994`), which loads a route by name (`fn_80147E2C`); a route
  numbered 500 or more is a [ship battle](ship-battles.md). While the script is
  pending the ship takes no steering (`fn_800D1630`) and no random battle can start
  (`fn_800C1C24`).
- **Memory.** A pursuer keeps a 0x70-byte snapshot under its object id
  (`fn_8008FC50`, `fn_8008F9B8`): where it was, which way it faced and what it was
  doing. The world map is rebuilt after a battle like any field, and the pursuer comes
  back where it was. It then waits until the ship has moved away before it can
  trigger again.
- **An end.** The route names an event flag. Once that flag is set, the pursuer ends
  itself whenever the map loads: a beaten ship stays beaten.

## The cloud walls are storms on a grid

The pale, translucent walls that edge the open sky are **fldStorm1** route objects
(`fn_800DCB78`), not the **fldAsterWall** objects (`fn_800DC828`) that sit in the
same scene. In Dolphin, setting all six fldAsterWall tasks to their end state leaves
the walls on screen. Doing the same to the 20 fldStorm1 tasks removes them.

The fldAsterWall objects are the **small pebbles of the rock fields**. A runtime trace
in day-night step 3 placed their draw (2026-11-15). Each frame they push the light set
and draw their models with the first renderer's ambient fixed at 1.0 a channel
(`fn_801D9CF0(lbl_80349604, ...)`), then restore it. The light's direction and colour
reach them, but the region's ambient tint does not. That is why they keep their
brightness when a light list darkens the scene.

There are 75 of them on the map, each at one place in the world: a fixed offset inside its
own 2,400-unit cell. The map comes round, so every frame a wall is put at whichever of its
images is nearest the ship (decomp: `fn_80090A7C` gives the cell centre, `fn_80090BE4` the
ship's cell). Those of the nine cells round the ship are alive, 20 to 24 at a time; in the
first scene the 20 sit at multiples of 600 and 1,200 units from their cells' corners (Dolphin
memory at frame 34,602). 67 are curved banks 350 to 2,400 units long and 300 to 700 deep,
from 250 below the ship's middle height to 150 above; 8 are flat sheets along the map's south
edge (the disc's cell files, Mac, 2026-12-26). They don't stop the ship: a separate collision
curve along the middle of each does.

A storm draws with the far plane pulled in to 1,200 units (`lbl_8034678C = -1200`).
Its model nodes are culled against that plane (`fn_80288C68`), so only the walls
within about a cell of the ship are drawn at all.

## How a wall fades

A storm sets render flag 0x400000 around its draw (`fn_801D0B48(handle | 0x405000)`).
That sends its model through `fn_80230F6C`, which draws the hierarchy twice: back
faces, then front faces. Each strip goes straight to the GPU with one shared normal
(`fn_80231360`).

The wall's transparency multiplies three things in two TEV stages (`fn_80231688`):

- the cloud texture's alpha;
- the vertex colour's alpha, which is 0xFF in the middle of a wall and 0 on its edge
  vertices (Dolphin memory: `0xFFFFFF00` and `0xFFFFFFFF`);
- a second colour channel lit by two white point lights, lights 6 and 7, set up in
  view space just behind the camera (`fn_8023182C`; positions (0, 0, 100) and
  (0, 0, 110)).

The lit channel uses distance attenuation with a tiny constant factor (k0 = 0.0033 and
0.0312, the SDK default divided by 300 and by 32). Its alpha therefore saturates
almost everywhere, and falls off only where the surface turns edge-on to the camera.
The texture and vertex alpha give the soft cloud edge.

## The sky is seven skies blended

Fly from Pirate Isle toward Valua and the sky goes from clear blue to nearly black.
Fly toward Nasr and it turns the colour of a sunset. Nothing is swapped at a border.
The world map has no sky picture at all: it computes the sky's colour every frame from
where the ship is. (Read from the code and from the map file on the disc, 2026-11-15,
then tried in Dolphin the same day: writing other colours into these tables in the
Mid Ocean recoloured the sky, fog, clouds and light on the next frame. Valua and Nasr
were not visited; their names are guesses from the positions and the look.)

The map file `a099a.mld` lists the objects that do it, under the game's own names:

- **`fldColorsky`** (`fn_8009A700`) owns the dome, a model scaled 6 that rides along
  with the ship. Its option list holds seven points on the map, each with a sky colour,
  and one more colour for the upper sky. Each frame it weighs the seven points by
  distance (`fn_80090598`, one million over the squared distance, measured the short
  way round the world's 16,800 by 14,400 wrap, then raised to the fourth power so the
  nearest point wins clearly), mixes their colours, and paints every vertex of the
  dome with the result. The mix leans a little toward the way the camera faces, so the
  sky ahead arrives slightly before the ship does.
- The same colour is handed to **the fog** (`fn_800D2C74`), so distant islands fade
  into exactly the sky behind them. In Dolphin the sky and the far haze measured the
  same to within a few levels (120, 161, 188 and 119, 159, 184).
- **Altitude bends it.** Inside the ship's normal band, -150 to +150, the colour is
  used as is. Sink below -150 and it is scaled down, reaching black at -250: the lower
  sky is dark because one line of arithmetic says so. Climb above +150 and it blends
  toward the upper sky's deep blue.
- **Three `fldCloud2` layers** (`fn_800998F4`), flat sheets at heights +150, -150 and
  -250 that follow the ship, have seven coloured points each: one sheet at the top of
  the ship's band, one at the bottom and one 100 units under that. They are tinted the
  same way: pale over the Mid Ocean, nearly black toward Valua.
- **`fldLightch`** (`fn_800F0A18`) does it for the light. Its seven points each hold an
  ambient tint and the colour and direction of the scene's one directional light, and
  it blends them into the scene's light records every frame. The islands' vertices all
  carry normals (formats `0x29` and `0x2A` in the 42 terrain files `fiel*a.mld`), so the
  land really is relit as the ship crosses the map: white light from high up over the
  Mid Ocean, dim grey toward Valua, and toward Nasr a low orange light with blue in the
  shadows.

Three of the seven skies, as the map file has them:

| Near | Sky colour | Light |
| --- | --- | --- |
| The Mid Ocean, (1200, 600) | 120, 170, 200 | white |
| Valua (presumably), (600, 5400), beside a `fldRain` lightning zone | 12, 8, 4 | grey, at 0.6 |
| Nasr (presumably), (-1500, -1800) | 130, 60, 30 | orange, 1.0, 0.7, 0.3, from low in the sky |

So the game has a night and a sunset. They are places, not times.

The six moons are objects too (`fldMoon2`, six of them, each at its own point), and the
story repaints the sky by loading another version of the whole map: there are 16 on the
disc (`a099a` to `a099q`), and the last three turn the Mid Ocean's sky from blue to
grey. A day-night option built on these tables is proposed in
the development notes.

## The Z menu shares a texture with a screen capture

Z or START on the world map opens the Map / To Bridge / Save panel (`fn_800D7B28`; the pad
code gives every Z a START). Its
parchment buttons come from the right half of a 1024×512 RGB5A3 atlas. The left
of the same texture is where the game copies the screen (`fn_80226D14`), the frame the
battle-intro swirl distorts. Dolphin's texture dump shows both halves in one texture.

## Discoveries

Out on the world map the compass starts to spin near a hidden landmark, and A finds
it. The first one, due south of the start, is the Pirate's Grave. Each discovery is a
box object (the route script `fldHakken2`, `fn_800DCF18`) that tests its found flag
(`0xB54 + id` in the event flags) and reports when the ship is inside it.

Finding one runs the script command `fn_8020DD1C` ("hakken"), in phases: it loads
`hakken%02d.mld`, the landmark's model, and the banner art from
`/field/HrsBin_Hakken.mll`; places the model and turns the camera to it; fades in a
journal card with the landmark's picture, its name and a paragraph about it; waits for
A and the message; sets the found and rank flags; plays the fanfare; and turns the
camera back. The "You have found the …" line is formatted with the discovery's title.
The card's text comes from the 89-entry discovery table `lbl_802ED258` and its text
records `lbl_802EE040`. After it, Dyne and Briggs remark on the find, and Briggs points
out that the Sailors' Guild pays for discoveries.

While the card is up, a particle effect runs around the landmark. The command allocates
a 0x44-byte request block and a 0x88-byte effect state with vertex and particle arrays
(`fn_801F5468`, `fn_8020DBC4`) and posts it to the owner actor, whose task
(`fn_8011F000`) spawns the particles at the owner with random velocities
(`fn_8012061C`), moves and fades them (`fn_801202C4`), turns each quad by its angles
(`fn_8011FE2C`) and draws them as coloured segments (`fn_8012048C`) for 15 frames
(decomp; seen in the port and in Dolphin from the same save).

## Camera views

The D-pad picks the world map camera's view while flying (camera kind 13, fn_800C56AC).
fn_800C5530 moves an index (camera state +0xE6) through the table `lbl_802E0F00` by the
pad's direction bits (Up 0x08, Down 0x04 and the two sideways bits), and the entry's low
byte is the view (+0x08), which offsets the pitch and heading from `lbl_802E0F14`. View
2 is the default chase view; Down from it reaches view 4, which looks up at Little Jack
from below, and Up twice returns above it. fn_800C5530 also forces index 4 near the
surfaces marked 0x8B or 0x8C and below the floor of route 99.
