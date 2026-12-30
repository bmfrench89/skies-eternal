# Better rocks (`--rocks`)

An option, off by default, that puts solid, craggy stones in the world map's rock fields. A
prototype for 2.0: "Better rocks" on the launcher's Prototypes page, which also turns it on and off over a
running game (decision 0057). `--weather` brings it too, and `--no-rocks` leaves it out
(on a handheld as well since 2026-12-26, asked for by Endymion).
Switched on in sight of a field, the stones came after 0.6 s, all at once, and the longest picture took 52 ms (Mac, 2026-12-26, 5fbbedf7).

A rock field is three kinds of object, measured on the Mac on 2026-12-22 at (1745, 40, 1746):

| | Object and task | On the console |
| --- | --- | --- |
| Boulders | `fldGansyo`, `shimmer_mesh_actor_task` | solids of 18 corners and 32 triangles, 26 to 69 units in radius, drifting a little each tick |
| Small rocks | `fldAster`, `map_cell_follower_task` | flat cards of 6 or 7 corners that turn to face the camera |
| Pebbles | `fldAsterWall`, `fld_aster_wall_task` | two tall sheets a cell, about 500 by 400 units, with pebbles painted on |

## The stones the GPU draws (2026-12-25)

Endymion found the solid pebbles below still too low in detail, and suggested another effect in place of a
copy of the small rocks. Three were mocked up; the finer stone they share is what is drawn now, and
`gpu=0` goes back to the stones described under it.

- `rock_shapes.cpp` makes 8 shapes from noise, each at 20,480, 5,120, 1,280 and 320 triangles with one outline, and a
  cube of grain. Nothing in them is from the disc. It takes some 0.8 s on the shader thread; until then the game's own rocks are drawn.
- `rock_shader.inc` lays the grain on in the stone's own space, so no picture is stretched and there is no seam, and
  lights each pixel by the scene's sun, with the game's fog.
- `rocks.c` says where they stand. A boulder is one stone as large as the game's box of corners has it that tick, so it
  drifts as before. A small rock is one stone as wide as its card. A pebble sheet is `stones` of them (400), `least` to `most`
  units in radius (1.2 to 18), mostly small, and `grit` of them (900) up to twice `least`, strewn over it and up to `strewn` units to either side. None of a sheet's runs into another.
- **Round the ship the sheet is thicker.** `thick` more stones (4,000 a sheet, 2 to 6 units, within half of `strewn`) are
  there only near the ship: whole within 260 units and grown in from 460, so that it has something to break through
  without the far field costing more. With `hole=0` there are none. The first flight had few stones on the ship's way, and the burst did not read.
- **The stones stay while the ship is among them.** The game fades every sheet out in ten ticks once the ground under the
  ship is of kind 5 or 7, then stops drawing it (`fld_aster_wall_task`), and the stones vanished with it at once.
- **The rocks that fly past the ship** in a field are flat pictures (`footprint_quad_task`, surface kinds 4 and 5); each is drawn as a
  turning stone (`skies_rocks_flying`), which grows and shrinks where the picture fades,
  and shrinks away just before it passes the camera.
  The game draws these after the clouds' pass, which greys and darkens what it finds in a storm, so they stood out bright orange in the
  dark field (Odin 3, 2026-12-27, 35ff7af5). `stormy` in `rock_shader.inc` does to them what `in_weather` (`real_clouds.cpp`) does to the rest,
  with the scene's fog colour, from the clouds, for the sky's (the GPU's is black when these are drawn, and halved their brightness: Mac, f0b00f1a); without a storm or Valua's darkness the shader leaves them as they were.
- **The ship parts them** (Endymion's idea, `rock_wake.hpp`). A sheet's stones hold until the ship is nearly on them, then are flung out of a way `hole` units (50) to
  each side of the ship, turning as they go and throwing off chips, and drift back until it is closed `heal` seconds (5) later. Where a stone is
  follows from the ship's trail alone, so nothing is saved for one and a picture between ticks has it in its place. It is only in
  the picture: the pebbles never stopped the ship. Boulders and small rocks stay put. A wall of pebbles only lets a ship through that the story has made able to cross it. `hole=0` turns it off;
  `tools/scene/rocks_wake_test.cpp` checks it.
- **What isn't brown rock.** The boulders' and the small rocks' kinds of object are used for other things too.
  The icebergs round Glacia became brown boulders (seen on the Mac at tick 2900 of the way in, 2026-12-26), and two lights on the
  dark city's roofs near (600, 4900) stones. A flight over the whole map in 12 rows told them apart by how much blue their pictures and materials have for their red
  (`is_rock`, `rocks.c`): the usual rocks at most 0.56, one field's grey rocks 1, the lights 0.82 and the icebergs 1.10 to 1.12. The lights are left to the game.
  The grey field, round x 5,800 to 6,400 at z -1,800 and -3,600, has grey stones (`SkiesFineRock::grey`), as light as the game's (125 of 255 on average at
  tick 2880 for 136). Its pebble sheets have a colour in each vertex (chunk 0x2A), which `read_model` didn't take, so
  they had stayed flat pictures, and large ones close up, since `skies_rocks_stay` kept them where the game fades them out. A
  sheet is kept there now only when it has stones. `tools/scene/rocks_test.py` checks one of each colour.
- **The icebergs are ice** (Endymion, 2026-12-26: the game's would stand out beside the stones). There are 15 on the map, one of each, all near Glacia. `rock_shapes.cpp` has 5 more shapes, with hard
  flats and worn edges, each filling a box: a spike, a peak with a shoulder, one wide on top, a broad one and a lump. `fine_ice` (`rocks.c`) puts one, upright, in the
  box of each joined piece of the game's iceberg, chosen by how wide a level cut of it is near the top, in the middle and near the bottom. The shader (`ice` in `rock_shader.inc`) sees into them: cracks and clouds of bubbles at three depths along the bent
  ray, deeper blue where one looks straight in, frost on the edges, snow on top, a glint and the sky at a slant, and blue green light with the sun behind.
- `fine_rocks.cpp` draws each group where the game would have drawn the model: 64 bytes a stone, and no part of aurora's
  vertex budget but those. A picture between ticks draws them again there.

- **A handheld draws the far stones coarser** (`skies_handheld`): 5,120 triangles only down to 0.12 of half the screen's height (0.06
  on a desktop) and 1,280 down to 0.06 (0.02). In a storm on an Odin 3 (`--weather=storm`, 1920x1080, clouds and god rays on) that is 3.3 million
  triangles a picture for 5.7, 16.4 ms for 18.4 in the densest field, and 60.0 pictures a second for 55 to 56 on two long flights each
  (2026-12-26, on 88faceea). The nearest stones are as on a desktop; coarsening them too showed. Fewer stones (`thick=2000`, `grit=450`) saved less than 1 ms.
  With `--weather`'s far land behind them the rocks alone still took 6 to 7 ms of GPU a picture (63ff30d6), so a handheld now has 20,480 triangles only from
  0.24 up and a fifth level of 80 under 0.025, some 14 pixels of 1,080: most of a field's stones are grit that small, and each had 320. The storm route then
  held 60.0 and 59.9 pictures a second (377a8c23 on 63ff30d6), where it had fallen to 35 and 43 in the densest leg, and plain `--weather` 59.8. The GPU had nothing to spare there (97 to 100% busy;
  its timed passes miss a good part, so go by how busy it is), and the clouds had to ease to 100 lines. So the levels now end at 0.14, 0.08 and 0.035 (0.12, 0.06 and 0.025 in those flights): one flight on 28465818 held 59.9 and 60.0 pictures a second in the two dense stretches in a storm, with the GPU busy 98% and 91% of the time, and 58.9 and 59.3 in plain `--weather` (100% and 96%), where there is no room left.
- **A change of level slides.** The first clip on a Mac with these limits showed bumps and outline sharpen in one picture, 24 times in 6
  seconds. Each corner now also has the middle of the edge it splits (`RockVertex::from`): a level begins with its own corners there,
  which is the coarser level's surface, and has them out once the stone is 1.3 times as large. `tools/scene/rocks_levels_test.cpp` checks the corners.
- **Past 1,200 units a handheld leaves the smallest out**, each grown in as it nears, since `--weather` draws the fields from
  2,350. With both, the storm took 14.9 and 15.3 ms in the densest field and never left 60 a second on two long flights.
- **A stone out of sight costs nothing by itself** (2026-12-26). `SkiesFineSheet` says where a sheet's stones stand, so `submit` passes over a whole sheet that
  is out of sight or past the far plane; the stones that are there only round the ship come last in the list and are left off for a sheet the ship is
  not near; and only stones in the wake's box are looked at for a push. The game thread had gone through all of a sheet's stones for every picture: with the
  rocks it had 8 ms more work a tick on an Odin 3 (63ff30d6, in a storm). The stones drawn are the same to the bit where the far plane cuts none (300 pictures of 60 made-up sheets, a ship flying through; a PC took
  1.0 ms a picture for 2.3). On the Odin 3 `submit` was 8.1 ms of the 21 (simpleperf). The pictures replayed from a tick draw the stones the tick's own look found (`Found`), which goes 4% and 20 units past the edges for them; a sheet the ship is parting, a photo and a quick turn are looked at again. Of 5.6 million stones in replayed pictures 0.06% were missing, the ones looked at all specks at the edge of being drawn, and a tick's three looks took 2.7 ms for 6.9. Boulders and small rocks keep their stone instead of making it again at each draw, and `draw` has the near levels first, so that what they hide is not shaded.
- **Only the loose stones are looked at again for a picture** (2026-12-29). In a dense field no sheet's found stones were ever used again: one stone round the
  ship, or one it pushes, had its whole sheet gone through for each picture (Odin 3: 0 of about 400 sheets in 50 ticks), and a sheet without a stone in sight was
  too. `Found` now has the numbers of the loose ones as well, and only those are looked at. The stones of a sheet are also put in the order of cells of up to 48
  (`skies_fine_rocks_cells`), and a cell out of sight, too far from the ship or too small to be drawn is passed over whole. And a loose stone that
  can't be in the picture however far it is pushed is left before the push is worked out: at (1290, 1210), with 74 stones in sight, 13,300 were pushed in every
  look. 300 ticks of 60 made-up sheets have the same stones as before, in place; three looks take 2.3 ms for 3.4 on a PC, and 1.3 for 3.1 with the camera
  turned from the way ahead. On the Odins f646a2f1, still without that last step, took 1.2 to 2.3 ms for 1.7 to 3.2 (Odin 3) and 2.5 to 4.3 for 3.1 to 5.3
  (Odin 2).
- **A sixth level of 20 triangles** for the grit (2026-12-29). In the dense field the rocks' triangles were 55 to 80% of what they cost an Odin (3.2 to 7.0 ms of
  its scene pass; the same at 480 lines took 2.2 to 4.5), and a stone some 10 pixels wide had 80. A handheld gives one under 0.016 the 20, and a computer
  has 80 under 0.006, where it had 320: some 40% fewer triangles in the made-up field.
  At (1510, 1520) that is 1.41 million for 2.22 in two pictures, and 3.3 ms of the scene pass for 4.0 on an Odin 3 and 6.0 for 7.0 on an Odin 2; at (1400, 1365)
  nothing, for its stones are mid-sized. The grit covers 46.0% of the picture for 47.1%, and shows no other change at its size. A computer gains
  no GPU time that shows (Mac, 1920x1080: 9.3 million triangles for 10.0 and 12.3 for 12.1; its large stones have most of them), and 11 to 28% of the looks' CPU time
  (1.09 ms a tick for 1.22, 0.97 for 1.34, and 1.67 for 2.22 at the edge of the field).
- What they cost an Odin 2 in a storm (0ca8d1bb, held at (1400, 1365), 1.2 million triangles): 7.7 of the scene pass's 10.3 ms. 5.7 of it is their shading (one flat colour leaves 4.6 ms in all), 2.0 drawing
  the triangles. Coarser ends for every level (0.30, 0.18, 0.10, 0.05, 0.022) are 0.78 million triangles and 1.4 ms less, but the large stones lose pits, so they stay as they are.
- Of the shading, the grain's three samples are 2.8 ms (the finest alone 1.8) and the sums round them 2.9 (Odin 2, (1400, 1365)). A pixel that ends up as rock was shaded 1.75 times there and 1.48 at (1510, 1520), and
  no order tried makes that cheaper. Depth first for each sheet costs 1.1 to 1.5 ms. The nearest sheets first, those with nothing of the game's between them as one draw (a677301b, taken out again), leaves 1.73 and 1.49
  and saves nothing on either Odin: a large sheet reaches 735 units round its middle, so its middle says little of which stones are in front. The largest levels of all sheets first is 1.78 and 1.50, and every stone by its
  distance 1.53 and 1.41, which drawn one by one took longer.
- **Rock and ice are two shaders** (`make_module`, 2026-12-30). They were one that asked its group which it is, and a rock paid for the ice's code, which it never ran: likely the
  registers a chip sets aside for the longer way through, so fewer pixels at once. A picture in a storm with every look on, ms, the branch taken out of the rocks' shader (6b4d2589, `SKIES_ROCK_TRIAL=1`):

  | | Odin 2: (1510, 1520) | (1400, 1365) | flown | Odin 3: (1510, 1520) | (1400, 1365) | flown |
  |---|---|---|---|---|---|---|
  | one shader | 26.98 | 27.04 | 25.26 | 9.18 | 9.93 | 8.62 |
  | without the ice | 25.73 | 24.96 | 23.92 | 7.60 | 7.95 | 7.20 |

  At (1400, 1365) the scene pass went from 8.73 to 6.59 and 4.65 to 2.66. No pixel changes. Tried on top and left out, for they gained nothing: fewer values from corner to pixel, the storm's fixed
  numbers worked out at the corners and one `normalize` less (0.1 ms slower), and that in half floats (`shader-f16`, on both chips: 0.1 ms less of the scene pass and up to 0.35 more of the next).
- What they cost a Steam Deck (OLED, 1280x800, db9e8fd9, a storm with every look on): a picture's passes take 6.45 ms at (1510, 1520), 6.54 at (1400, 1365) and 6.63 flown, for 5.47, 5.19 and 5.32
  with `--no-rocks`. A minute with the governor on held 59.9 pictures a second, 59.2 in the worst second.
- A handheld takes the grain from the nearest of its levels and doesn't blend two: 0.4 to 1.4 ms less of the scene pass on an Odin 2 in a storm and 0.2 on an Odin 3, with 0.16% of a still's pixels more than 2 of 255 away.
  In 40 pictures in a row of a slow approach and 40 of a slow turn no line travels over a stone where the level changes (33b9f9a6, Odin 2).

The first run (2026-12-25, `05fbf141`) drew them right at once, but dark, and with 22 to a sheet the field was nearly empty
(three in view at tick 2560). With 60 it was still too open for a barrier; 400 made a wall of it again, and the grit fills what is between. To do: time it, light it at photo mode's hour, and the effect itself (thick dust, large stones, or streams of gravel).

## The stones made for the game's drawers (`gpu=0`)

`src/features/graphics/rocks.c` makes a finer stone from each boulder and card the first time its
task draws it, and the CPU drawers draw that in its place. The model's own data is never written:
the game reads what it always did, the boulders drift as before, and what the ship runs into stays
where it was. The game's random chain is not drawn from.

- **A boulder** keeps its own triangles, each split into rows. The grid is rounded toward the curve
  the corners' normals describe, cut by random planes, then roughened by noise. Each step moves a
  point by its place alone, so triangles that share an edge still meet. It is never larger than the
  original. The picture's coordinates are carried along: it is clamped and its joins show.
- **A small rock** has no shape to start from. Its stone is an icosahedron as wide as the card with
  the card's picture wrapped over its front half and, mirrored, its back: a point as far from the
  picture's middle as its angle is from the card's front. Its group is drawn as before, only `ninja_tree_draw_staged` leaves
  out the turn to the camera for a model that is now a stone (`skies_rock_solid`).
- **A pebble sheet** becomes the pebbles painted on it. The first time it is drawn, its pictures are
  read from the game's memory (`picture_of`) and each painted pebble found (`find_patches`): a patch
  of texels that show, parted from one it touches where the neck between them is shallow, with its
  outline (`side`, `rim`). Wherever the sheet shows that pebble, however often the picture repeats,
  stands one of its own, with its picture, up to 54 units off the sheet, so the cloud has depth. The
  painted strips are then not drawn.
  The three pictures are 256 by 256 with 304, 322 and 182 pebbles, nearly all apart, and repeat up to
  7.2 times along a sheet, so a sheet has 1,900 to 4,500 pebbles, half of them under 5 units wide, and
  a view up to 20,400 (measured on the Mac, 2026-12-23). So a sheet is drawn in cells, four for each
  copy of a picture, about 100 units square, each with the detail its own distance calls for, and
  those out of sight left out (`piece_of`, `assemble`). A far cell, whose pebbles are a few pixels
  wide, keeps its piece of the painted sheet. `painted=1`, or a picture that can't be read, keeps the
  whole sheet, with 120 plain solid pebbles strewn over its area and to either side.
- **A pebble near the camera** is a solid of 80 or 320 faces (`make_round`), as wide and long as the
  painted one, chipped by seven planes and roughened. The painted picture is laid round it from the
  front and, mirrored, from the back. Each takes the sheet's normal, so that the sun lights it as it does
  the painted ones, whose picture has its own light and dark side; a little more is in its corners' colours.
- **One further off** is a card (`make_card`): the painted pebble cut out along eight straight edges, or
  four, and turned to the camera at each draw about the sheet's own up (`turn_cards`). It takes 6 to 11
  corners of what may be sent, fewer than the plain solids of 8 faces that stood there before.
- **The sheets' pictures** have some 14 texels to a pebble. Each is made again at four times the size
  (`finer_row`): its own colours and outlines drawn smoothly, with chipped flats, dark edges between
  them and grain, and smaller levels that keep as much stone showing. It takes 24 rows a tick,
  about 130 ticks for all three, and `skies_rocks_bind` then binds it in place of the game's. `fine=0` leaves it out.
- The clear box around each boulder, and any model of another kind, is drawn as it was.

`--rocks=<word>=<value>,...` changes the look: `detail` (rows a boulder's triangle is split into, 9,
at most 12), `small` (the same for a small rock, 4; 0 keeps the cards), `painted` (1 keeps the painted pebbles), `pebbles`
(solid ones strewn round a sheet that is kept, 120, at most 200), `strewn` (how far to either side of the
sheet, 90 units), `round` (0 to 1), `chips`
(planes, 16), `depth` (how deep they cut, 0.38) and `rough` (the noise, 0.055).

A boulder at `detail=9` is 2,592 triangles. Its lists take about 80 kB and are kept, up to 64 MB in all.

A field shows up to 37 boulders at once. aurora held 5 MB of vertices for a picture and stops the
game past that, which the first run did (2026-12-22): every stone was at full detail. So:

- Stones have three levels of detail: 9 rows within 5 of their own radii of the camera, 5 rows within
  10, and 3 beyond (2,592, 800 and 288 triangles for a boulder). A pebble cell has four, changing at 130, 320, 620 and 1,100 units, past which
  it is painted. What stands for a pebble goes by its size and its cell's level (`form_at`). Each tick those distances
  are drawn in until the last one's cells would fit the limit below, all by one number (`plan.fit`), the finest
  level's the most and the third's the least: when the nearest cells were served first, they took it all and those
  just behind them were plain. They go out again by 4% a tick. The 1,100 stays. What a cell comes to at each level is
  counted before its stones are made. Room is also kept for the plainest solids of every other cell in reach, those of
  the sheets still to come as they were last tick, so none is painted for want of room while solid ones stand
  beside it. Eight cells' stones are made a tick; until then a cell is a coarser one, or painted. One sheet has
  64,000 vertices at most, which fits its cells in the same way: a corner's number is 16 bits, and
  strips_direct_normal_stream_uv_colour_28 reads it as unsigned for this, where the other drawers and retail have it signed.
- The fork's aurora holds 8 MB (decision 0019). A tick sends at most 160,000 stone vertices, and a photo's tick, which draws the field twice, 90,000 each time. Past that each further
  stone is drawn as a far one, and one that would pass it by 30,000 as the game's own; small rocks are few vertices and always
  drawn. With more rows and a limit of 200,000 the most seen was 3.9 MB in play and 7.2 in a photo
  (2026-12-23).

The second run (2026-12-23) replaced the sheets with 700 small stones each, but only over the first of a
sheet's pictures, and the field lost its look; the sheets are kept since. The first pictures the same day showed smooth, flat brown boulders and black pebbles. The picture's
coordinates in a strip stay big-endian, and rocks.c had read and written them as the host's; and the
pebbles' own material chunk had zero blend bits, which is "zero times the stone plus zero times what is
behind it". The development notes have both. The third had the field's dense look back and craggy boulders, but
the small rocks out of their places (their whole group was turned to the camera) and the solid pebbles
at half their brightness: the combiner doubles them, but the sheet's ambient light is a half. The
fourth had every rock in its place and at most 2.4 MB in play and 5.6 in a photo; up close the small
rocks' picture, laid on straight from the front, ran into stripes along their sides, and the pebbles
shone like glazed buns.

`tools/scene/rocks_test.py` checks the stones without the game or a disc: closed, wound one way,
inside the original's size, lit from outside, and a solid pebble for each in a made-up picture. `--picture` draws the original and the stone.

The fifth (2026-12-23, `76c60de4`) had a solid pebble for each painted one, in cells of 200 units. The strain on
the distances climbed to 4 and stuck there, since it only eased far below the limit, so a stone
beside the ship was a plain brown diamond of 8 faces, all turned one way; and far off the 4-faced ones, no wider
than their pictures, covered so little that the field looked thin. The smaller cells, sizes and solids above answer that.

The sixth (2026-12-23, `5168b43a`) looked clearly better than the painted sheets at three places of four. At the
fourth, tick 2600, 12 of the nearest cells took nearly all a tick may send (some 11,000 corners each), and
44 cells nearer than 600 units were left painted among the solid ones. The room kept above answers that, and
the finest level's smallest pebbles have 8 faces.

The seventh (`2b9dfdea`) had none painted there, but 49 of the 62 cells were at the plainest level, and stones 100
pixels wide beside the ship looked like folded paper: 7 cells at the finest cost as much as lifting all
of those by one. The shared fit answers that, with flat faces for the larger stones at every level, a sheet's
32,000 vertices made 64,000 and the limit, 140,000 until then, raised since the most seen was 4.6 MB of 8.

The eighth (`1906dd3e`) looked clearly better than the painted sheets at all four places. At tick 2600 the fit
was 0.41, with 1, 14, 27 and 24 cells at the four levels and none painted nearer than 600 units; those are left
only for the four ticks after the field comes into sight, while its first stones are made. The most sent was 175,021 (tick 2583) and aurora's
vertices peaked at 5.7 MB in play and 5.5 in a photo. It took 0.19 ms a tick, 10 at most, in the tick
that reads the pictures. Two runs of 2,920 frames were clean under AddressSanitizer, the random stream was the same as
without, and at 120 fps the stones kept their shape and moved in even steps.

The ninth (2026-12-25, `3b345ebd`, the eighth's code) was looked at beside the original again: the boulders were
better, but the pebbles, each facet one flat colour, looked like folded card, and seen along a sheet they hid
the boulders. Solids and cards with the painted picture answer that. The tenth (`b421fdd7`) had them, and
lumpy stones in the original's colours where they drew properly, but about half by the ship were hatched
(the development notes, "A strip's picture coordinates must stay where they are").

To do: time it (a handheld may want less detail), the thin seam across the biggest boulder and
its stretched picture, and an entry in the launcher.
