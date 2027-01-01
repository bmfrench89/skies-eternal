# Real clouds (`--real-clouds`)

A prototype: raymarched volumetric clouds in place of the game's painted sky, on the
world map and in the fields. Off by default; with the flag off the port is unchanged.
The code is [src/features/graphics/real_clouds.cpp](../src/features/graphics/real_clouds.cpp);
how the game draws its sky is in [docs/game/skies.md](game/skies.md). Built on branch
a development branch (2026-11-06 to 11-12) and brought to main on 2026-11-24,
when it also went into the launcher's Prototypes section as **Real clouds**.

```
build/macos-release/skies-eternal --disc <disc> --real-clouds
```

It works with `--god-rays` ([god-rays.md](god-rays.md)), whose sun it shares; the clouds
draw first, and the rays shine through the gaps in them ([god-rays.md](god-rays.md), "Through
the real clouds"; `real_clouds.hpp` is what they share).

At the post pass ([cel-shading.md](cel-shading.md)) the order is clouds, the night's stars
(`--day-night`), god rays, bloom, ink: the clouds paint over open sky, so the stars go
over them. With `--fps` the clouds march again in every picture drawn between ticks, over
that picture's scene, from a camera blended between the last two ticks' as the scenery's
is (`place_camera`); drawn from the tick's camera alone they held still between ticks and
jumped at each one. Their own drift and
the storms' (the clouds' clock, the storms' places and strength) go the same part of the way
(`place_sky`), in stretched time (`SKIES_STRETCH`) too: with the tick's, a storm on the move stepped at 30 while the scenery moved at 60
(Mac, 2026-12-25: the sky changed by 1.12 levels into a tick and 0.14 between ticks, and 0.62 and 0.61
with it). That is
probably also why they stepped at 30 in a slow settle of the camera (Mac, 2026-11-24). In photo mode they march
from the photo camera, through its lens, in the hour's sunlight (`look_from_picture`).

With `--day-night`, and at photo mode's hour, the clouds' sun is the clock's: light 0's heading (the world map's own, god-rays.md),
at the height the god rays' sun has then, its light on the clouds orange near the horizon and
fading with the sun to 0.3 at night, when it comes from 25 degrees up as moonlight. The clock
turns the game's blue sky to dusk by multiplying it with orange, which leaves it brown, so with
the sun low the gradient behind the clouds is a deep blue of the same brightness overhead, and
the sun's colour along the horizon. Still to do: stars that show between real clouds (the stars' mask takes the clouds'
sky gradient for cloud), step 3 of
the development notes.

## How it works

1. **Find the sky.** The game's sky is a few big models round the camera, drawn through
   chunk_cpu_draw_model_plain ([docs/game/skies.md](game/skies.md)), which tells the clouds when
   such a model draws and passes its bounding sphere; a model whose sphere holds the
   camera well inside, and is at least 1,200 units in radius, is a backdrop (an interior's
   walls hold the camera too, and are a few hundred units at most). Its draws, and the 2D quad each frame starts with,
   are loaded at the far plane by narrowing the game's viewport's depth range
   (the GXSetViewport adapters). After the 3D scene, a pixel at the far plane is open sky.
2. **March.** At half the frame's size, and 600 lines at most (`lines`), a compute pass marches each pixel's ray through
   two slabs: a deck (the sea of clouds) and a cumulus layer above, fixed in the world
   and stopping at the scene's depth. The game draws one frame with cameras that differ only in
   how far they see (1,200 to 60,000 on the world map), so the depth is read back with the
   farthest-seeing one that wrote any, not the last one loaded: that was the 1,200 one for six
   pictures at a time, and the swirl low in the clouds showed as a flat grey sheet (2026-12-23).
   Density is the Nubis recipe (Perlin-Worley shape,
   coverage map, height profile, Worley erosion); light is Beer's law toward the god
   rays' sun, a two-lobe phase function, three octaves of multiple scattering and ambient
   from the sky's colour. Far cloud fades to the colour the gradient has behind it, all of it
   by the march's end (`reach`); faded to the sky's average instead, it left a flat band with
   hard edges along the horizon (2026-12-23).
3. **Composite.** A full-screen pass upsamples the clouds with depth weights. Over open sky
   it draws a clean gradient in the sky's average colour behind them, so the game's
   painted layers go; over scenery it blends the clouds in front.
4. **The fog fill** (`fog_fill`, on). The game fogs far scenery toward its fog colour,
   which is its own sky's (420 to 1,280 units on the world map), and that sky is gone. So
   where a pixel's draw was fogged (aurora writes each pixel's fog into its normal target:
   the vector's length is 1 - fog), the march goes on past the scenery to the end of its
   reach, and the composite moves the pixel from the fog colour toward those clouds over
   the gradient, by the same fog: `scene + fog * (behind - fog colour)`. The fog colour is
   the one most of the frame's fogged draws set (the GXSetFog adapter tallies them). A
   far island melts into the clouds as it melted into the game's sky.
   Rooms are left out (`indoor_scenes`, `rooms`): on the Delphinus's bridge at night, whose fog is the game's own dimness, the
   walls faded into the sky outside (`me035e` 152 of 255 bright for 42, Mac, 2026-12-30).
   So is Lower Valua (`dark_scenes`, me005a and me005b): its fog is the dark under the upper city, and the fill turned the rock walls pale blue (Mac, 2027-01-01).
5. **The sun itself** (`disc`, on by default since 2026-12-26; asked for by Endymion, 2026-12-25). The composite draws it at the frame's own size
   (`with_sun`): a white-hot disc, a glare with faint rays, and a wide warm glow. Low in the sky it is larger, golden, a
   little flat, and its glow lies along the horizon. Cloud near it is seen against the light: its thick parts go bluer and
   darker, its thin edges light up, which is what makes the sun look bright. How much of it shows (`sun_seen`, 13 of the
   march's samples round it) dims the glare as cloud or scenery passes in front. By the clock it sets behind the horizon,
   where the clouds' light turns into the moon's (`disc_dir`, SkiesSkyFrame). The god rays then leave out their own small
   flat disc and halo. There is none in a storm or over the game's own sky (the Dark Rift).

## Tuning

`SKIES_REAL_CLOUDS="name=value,..."` overrides any tunable (the table in the source):
the slabs (`deck_base`, `deck_top`, `cu_base`, `cu_top`, with `_cover` and `_density`),
noise periods (`shape`, `detail`, `weather`), `wind`, march `steps` and `light_steps`,
`reach`, `haze`, `sun`, `ambient`, `res` (the march's fraction of the frame), `lines` (the most
lines it has), `unit` (on
foot, world units per scene unit), `erode`, `keep_sky`, `tint_r`/`tint_g`/`tint_b`, `smooth` (1 averages the
march's samples with their neighbours), `share` (how many pictures take turns at the samples: 1, 2 or 4), `grain` (how much the marched
samples have to agree before the others move with them; -1: never),
`soft` and `opacity` (see Areas), and `fog_fill` (0 leaves fogged scenery in the
game's fog colour, as before 2026-12-07), `disc` (0 leaves out the sun itself), `beams` (0 leaves lamps' beams the game's) `split` (0: the open sky in one draw with the rest), `cards` (0: a handheld's one march with
the tornadoes' code) and `walls` (1 stands banks of cloud in place of the game's cloud walls). The debug variables are listed at the top of
the source.

## The cloud walls (`walls=1`, off as yet)

Asked for by Endymion (2026-12-26). The world map's cloud walls (`fldStorm1`, [world-map.md](game/world-map.md)) are
see-through sheets, and with the clouds on the one over Mid Ocean (859) could not be seen at all, at 1000, 500 or 150
units: the ship was stopped by nothing (Mac, 2026-12-26, 09ead066). So `fld_storm1_wall_task` hands each wall's model to
`skies_cloud_wall` (cloud_walls.cpp) in place of drawing it. The walls handed over become a map of 416 by 416
points round the ship, 30 units apart: how far the middle of the nearest wall is (half way between its front sheets and its back ones,
which stand about 170 to either side), and its foot and top. It is made again only when the walls change.
The march (`march_walls`) grows a bank of cloud 45 units to either side of that middle, whose billows are its own surface pushed in and out;
fine ones show from close by, for a ship is a dozen units wide. Within 190 units of the camera a bank thins, so the ship shows when it
noses into one, and no hollow goes through to the other side, so no open sky shows where the ship is stopped (a mist put there instead showed from outside as a flat grey slab, twice; Mac, 2026-12-26, 3d6668ed and 3c59f40e); and from 1,100 it goes into the haze and from 1,500 to 2,350 it fades, where the loaded map cells end (from 2,200 and 3,000 to 4,700 with the weather's far land, below). What stops the ship is the game's own
collision, which is not touched.

In the weather trailer a bank's next part grew out of the air at the far end of the one before, and Endymion saw it at once (cloud wall shot, Mac,
2026-12-27, 9655390a, from tick 2820). So the weather's far land (`show_walls`, far_land.c) hands over the walls of the 16 cells round the game's as well, by
the same call, and with it the banks stand as far as the land is seen (`walls_end`; round Glacia, whose snow hides what is far off, as near as before).
Farther than 1,000 a wall trades its small billows for ones twice as large (all of it at 2,400): by Sailors' Island a bank 2,000 off that now showed was an even white mottle,
like cotton wool, under a black storm (Mac, 2026-12-28, d0cea981). And where the camera is in a storm, the haze before a far wall is the storm's and thicker (test scene: `far-walls.json`).
A bank's foot melts into the cloud sea between 200 and 500 under its sheet's own: cut off at 330, it hung over the sea in round lumps, which far walls seen from above made plain
(from (606, 3613) toward the Dark Rift: Mac, 2026-12-28, cce4c0e3). Melting from 60 to 350, no deeper than before, it let a strip of the dark storm show between itself and the sea (e8e7ff12). Test scene: `wall-foot.json`.
A pale wall hides the sun's beams behind it, and the sun's glare: they were laid over it, and for one whom it stops they were pale streaks across the grey, with far land cut out of them
(the bigger world's flights, Mac, 2026-12-28, 9d104c9a; test scene: `wall-beams.json`).
Toward the sun a cloud passes on about nine times the light it gives back away from it. On a bank that was past white over a whole flank where the sun stood straight behind it
(the patrol's stop by Sailors' Island, ticks 3028 to 3400: Mac, 2026-12-28, 00acc940), so a bank's sunlight over 0.85 of the sun's bends over toward 1.25. The other clouds keep their bright rims.
Test scene: `wall-sun.json`.
In a dark fog, and anywhere on Valua whatever the fog is where the camera is, land before a wall does not take the wall's light (`kept_dark`): it sinks into the dark, and only from a fog of 0.62 to 0.90 does what is left of it go over into the wall.
Half as bright as a wall in the sun, Valua's far end from (0, 2300) looked like glass (Mac, 2026-12-28, 2e16965a). Darker walls all round Valua were tried first (a73427f9): that took a quarter of the light from the glass
and put a hard border into the wall one flies along by Sailors' Island. Test scene: `valua-bank.json`.
A wall stays for 20 frames after it was last handed over, so none is missing while a cell goes from the game to the far land or back. The larger
map is made on a thread of its own, and the one before serves until it is there (with `--fast` the game waits, for the same pictures each time).
Seen in the test scene (`wallsend` in a job); not yet run in the game.

First run in the game (Mac, 2026-12-26, db0a8895): a bank stands in front of the ship at 859, too tall, too white and
blurred up close; and it stood round the sheets, so it reached 155 units in front of them and swallowed an island and a rock beside
the wall. The fine billows, the lower top, the darker hollows and the bank round the middle came after it: at 1632a6a4 the bank
stands where the painted sheet did and the island is clear again. There the bank had thinned out just where the ship is
stopped, and a line lay across it from the inside, for one haze was reckoned for the bank and the far clouds behind it together; each has its own now. A wall that no other goes on from slopes down to the cloud sea at its end (`slope_ends`), where the game's sheets stop upright; that and the closed hollows are seen in the test scene only. The ship is stopped 40 to 55 short of the middle, with or without the clouds (859, flown into by the stick).
While the ship is in a wall the game also lays a painted cloud over the whole picture (`fld_sfilter_task`, kinds 0 to 3), which
showed as blocky patches over the bank (Mac, 2026-12-26, eefda33c); it is left out with `walls=1`.
A handheld grows no banks, and until 2026-12-30 it drew the game's sheets. The clouds paint over them wherever the sky is behind, so no wall was to be
seen, but over near rocks the sheets stayed as grey glass with the ink's outline, and in a storm the painted cloud, which takes the storm's
dark, left the ship half see-through in what looked like clear air (Steam Deck, 2.0.3 and 2.1.0; the Mac with `SKIES_HANDHELD=1`, 92c2dc95). The plain game
veils the ship as strongly there, in a white wall. Now the sheets are left out there too, and the painted cloud is drawn at
two fifths (`mist=0.4`; `mist=1` is the game's, sheets and all). Until 2027-01-01 the 0.4 was set for the Dark Rift alone, so over the world map the painted cloud was left out as well (2.2.0 and 2.3.0)
and nothing showed that the ship was in a wall: flown through the one at (1733, 2238) at 3 units a tick it is there for 85 to 90 ticks, fading in and out
over 10 to 15, and costs an Odin 2 0.1 ms a picture (both Odins, d5ce3975). A computer with the clouds and no weather has no banks either, and shows it too.
The game's mist puffs (`footprint_quad_task`) flew at the camera and passed it in one step, each a pale flash over the whole picture
for a few pictures, with real clouds or without (nine in a flight through 859; none with the puffs left out: Mac, 2026-12-26, c42366c0).
With real clouds on, those of open sky now fade out between 90 and 20 units from the camera, and those of a wall are left out with `walls=1`. The same flights at 7a02a247 had none.
In the trailer's storm shot one of open sky stood over the ship as a pale patch with stepped edges, its small picture drawn a thousand pixels wide (2026-12-26):
they now fade out as they grow from 300 to 700 pixels across (at 1080 lines). Not yet run in the game.

The clouds paint over open sky, and with it over whatever stands before the sky without writing depth. On the world map the
game's sorted lists are drawn before the clouds, so the plumes behind the player's engines and the streaks off its wing tips
were gone by Valua (Mac, 2026-12-26, c06586a7). Such lists, when less than 300 units off, wait now and are drawn right after
the clouds (`skies_late_lists_draw`, src/engine/graphics/deferred.c). The game's cloud walls are drawn without depth too, and come within
that distance; after the clouds they stood round the ship as grey slabs (Sailors' Island, Mac, 2026-12-26, 9b5943e3), so they don't wait.
The pillar of blue light over the volcano after the Draco (me247a) went the same way. It is drawn at once, after everything else in
3D, so there the clouds are drawn before its first model instead (`skies_real_clouds_before`; Mac, 2026-12-31, on 96b6cf99).
As the Blackbeard sails off burning (me033a), its smoke was gone and its fire showed only before the hull. Half of their strips are drawn at
once and half filed by depth, with sheets of painted sky filed too, so clouds drawn before the first strip came out pale under
those. On that map such strips wait as on the world map, from 100 units off: nearer smoke, behind Baltor's close-up, darkened him
when it waited (`skies_strip_waits`; Mac, 2026-12-31, on 9a69c89e). The burning ship of the fleet after the Draco (me247a, tick 71380)
lost its fire, its smoke and the swirls of wind round it the same way, in 2.2.0 too; its strips wait as well, and
so do its quads drawn at once, as in a battle (`skies_effects_wait`; docs/weather.md): with the strips alone the picture was as before
(Mac and Windows, 2026-12-31, e6e6efd8). They are drawn before the last sorted lists (9), each of which comes after a quad that writes depth over the whole
picture. The other lists don't wait there, as they do in a battle: those of lit models end in a draw without depth, and after the clouds they left the
sky dark round white shapes (c25f5049, ticks 6500 to 6860). A painted cloud drawn over the whole screen writes depth there too, so it is kept back
with them (tick 8150: before it, the fire showed only through its holes). The sheets of mist round the camera, 630 to 2,180 across at 290 to 730, are not
kept back, and with weather they are left out when they come after the clouds, as most do: they lay pale over a storm and hid its rain (tick 6180;
`skies_mist_round_camera`, `skies_mist_left_out`). Bluheim's glow is as wide for its distance, but 2,280 and more away.
The puffs round Bluheim (ticks 8020 to 8072) are drawn after the clouds too, and were nearly white in a storm; some crossed that limit as they grew, and blinked. So only the mist's own set, of 20
pictures, is left out, and a grey picture added to the scene is darkened by `skies_mist_shade` (`effect_quad_draw_input`): near-white went from 7.5 to 0.4 percent of the picture at
tick 8056. The fire and the glows there are coloured or blended by alpha, and stay as they were (Mac, 2027-01-01).

In a field the clouds are laid at the tick's first switch to 2D, which comes with the shadow volumes, before the sorted see-through lists.
A scene without a shadow has no such switch, so there they came last. On the Little Jack's bridge (me033a, ticks 28,132 to 30,389 of a first
visit) the glass of the windows had written its depth by then, and in a storm they showed the plain blue sky, its painted clouds left
out. In a room the clouds are now laid before those lists either way (`skies_real_clouds_before_sorted`; found on Windows, 2026-12-31,
e2bdf81c).
Under the open sky they still come last in such a tick, since those lists hold sheets of painted sky too, but what writes no depth is played after them
(`skies_lists_wait_for_clouds`), whole lists of it and none with a piece of sky: Upper Valua's gantry and railings were painted over in first person
whenever no shadow was in view, a third of a walk through me107a (Mac, 2027-01-01).
Some places draw a layer of their sky from a task that runs after the lists (me002c, radius 2,472), and it came over clouds laid before it. There, by the tick
before, nothing waits and the clouds come last as they did.

Valua's land ends in clear air, its underside at -103 to -177 where the sea of cloud lies at -420. The game hid that in haze as dark as its fog;
before the pale sea it was a hard grey edge (Mac, 2026-12-26, 39b0c5e0). On the world map land partly lost in a fog that dark
now goes into the clouds behind it from -20 down to -150, the more the further it is into the fog (`misted`). Close by its foot is as sharp as any rock's.

Valua's black sky is a flat dark roof and floor in the game, twelve objects of the world map at +149 and -149 (`valua_sky_sheet`,
src/game/field/map_cells.c). Among the clouds they were two slabs with straight edges (Mac, 2026-12-26, a151a954). They don't
write depth with the clouds on, so the clouds go over them and keep only their darkness, in the sky's colour; left out, Valua turned pale grey.

The swirl low in the clouds (objects 5000 and 5001, `cued_scripted_actor_task`) is left out with the clouds on: a flat turning
disc at -250, it lay over the sea of cloud as a bluish sheet with a sharp corner (hidden and shown again, Mac, 2026-12-26).

`tools/scene/clouds/render.js` renders the clouds' and the weather's shaders over a made-up frame, without the game or a
disc; `jobs/` holds the views used so far.

What a change to the march costs or saves shows only on a real graphics chip, and two runs of the game never meet the same load.
So `tools/scene/clouds/trials.py` writes marches to files (one part of the weather left out in each, or the march of another
version of the source), and `SKIES_REAL_CLOUDS_TRIALS=-:<file>:<file>...` has them take turns in the running game, a picture
each; with `AURORA_GPU_TIMES=<pictures>` the log gives each its own time. Look at nothing in such a run: its pictures flicker.

## Areas

Each area can have its own tunables (`tune_for` in the source); `SKIES_REAL_CLOUDS` still
applies over them. Besides the default (the world map's), there is one so far:

- **Ship battles** (routes 500 and up): none, and no weather. Their sky is sheets of painted cloud some 16,000 off, drawn lit, which
  without `--weather` are not taken for a sky; the clouds were marched before them and hid the ships in grey (Draco's, 530).
- **The intro with `--weather`** (routes 201, 200 and 101: me201a, me200a, me101b and me101c, battles included): none, and no weather, so that a new
  player first sees the game's own look. The weather comes in with the scene after
  Alfonso's escape (me032a), all indoors: a storm shows in the bridge's windows first, then on the first flight. Nothing of it is saved: a save,
  an automatic save or a save state goes by the map it is on, and New Game+ plays the intro the same way. With `--real-clouds` alone
  nothing changed there.
- **Glacia from inside** (route 123): none either, for it lies under the ice: a pale blue haze above the city, and in me123c the
  blinding white that Fina can't see through (Mac, 2026-12-26, 3c59f40e with snow). No weather comes with them there.
- **The Great Silver Shrine** (route 28): none, and no weather. It is above the planet. In me028a the planet is two models of radius 21,722 that pass
  for the sky, before a shell of swirling cloud (10,861, blended, 2,970 away) that doesn't: the clouds went over the swirl and darkened it, 72 of 255 a
  pixel off, and a storm rained there. With `opacity` 0 all 38 pictures are the plain game's. Outside the windows of me028b is
  the same green, which the clouds had replaced (Mac, 8115b4b1, 2027-01-01).
- **Deep Sky** (route 127, me127a and me127b): none, and no weather. It has dark, swirling cloud of its own. Ours were white sheets with holes in the
  vortex and lay over the fading ship, and both clouds and rain came into the ship's room; over the mud there was a pale haze, and storm sky
  in its place with `--weather`. With `opacity` 0, 41 of 42 pictures (ticks 340 to 780) are the plain game's and one is a single step off, in
  a storm too (Mac, dae3bd5c, 2027-01-01).
- **The Dark Rift from inside** (route 122): no real clouds, since 2026-12-26 (`opacity` 0). The inside is tunnels and
  curtains of painted cloud on every side, and the level sea of cloud stood in them up to the ship's masts: at the way in and in
  the grey tunnel the ship was gone (Mac, 3d6668ed). `SKIES_REAL_CLOUDS="opacity=0.75,soft=1"` brings back what there was:
  the game's own dark, swirling sky stays (`keep_sky`), and
  far cloud thins into it instead of fading to the sky's colour. A darker, lumpier deck
  tinted purple (`tint_r`, `tint_g`, `tint_b`) lies under the ship. The Rift's fog
  sprites and blended field models write depth over their whole quads, so `soft` holds
  their depth writes off and the clouds show behind them. The clouds' cover is scaled
  by `opacity` (0.75), so the painted vortex walls on the Rift's backdrops still show
  through them.
  Known costs, from a fly-through of Endymion's save (frames 2800-5600, the game against
  the flag): where the game wraps the ship in its own purple haze (those same fog
  sprites), the clouds draw over the haze, so the view opens up onto the deck and the
  swirling sky; the painted vortex walls are part of the backdrops, so the deck shows
  faintly through them; inside the vortex tunnel (frame 4800 on) nothing changes.

## Frame-time budget

The budget is 2 ms of GPU time a frame at 1440p. On an M5 Pro at 2560x1920 (the march at
half size, 56 steps a slab), 4,400 frames of the world map under `--fast` took 37.96 s
with the flag and 37.34 s without, about 0.3 ms a frame in all; no frame went over a
field (16.7 ms) either way. This is wall time under `--fast`, not a GPU timer, so it is an
estimate; a GPU timestamp query is the next step if the march grows.

A handheld is another matter: an AYN Thor owner reported 5 frames a second with the clouds and
the god rays on (2026-12-23). So the march was made cheaper that day:

- Most of the air in a slab is empty by its height profile and coverage alone. `density` now stops
  there, after one look-up of the noise instead of three; the picture is the same.
- The phase functions belong to the ray and are worked out once, not at every lit step.
- The march is 600 lines at most. Its cost goes by its pixels, so a 1920-line frame marches 600
  lines where it marched 960.

Timed with the shaders themselves on a software GPU (Mesa's llvmpipe) over a made-up frame of
the world map, so only the ratios mean anything: 215 to 222 ms before, 180 to 193 ms after at
1280x960; 780 ms before, 299 ms after at 2560x1920. Not timed on a real GPU yet. Tried and
left out: double steps through empty air (no faster there, and thin cloud changed), and
fewer light steps deep in a cloud (visible).

The Odin 3 has a GPU timer (the rocks' flight over the world map, ticks 2470 to 2710, 1920x1080, `--fps 60`,
2026-12-25): 6.9 ms a picture without the clouds, 27.7 with them, and 31 pictures a second; the god rays add 2.6. With 270
lines, 40 steps and 4 light steps it was 13.0 ms and a steady 60, but thin cloud showed the march's jitter as a
cross-hatch. Three things came of it:

- **The march without weather is a pipeline of its own** (`Stormy`, a constant in front of the shader). The storms' code
  was only skipped before. The picture is the same to the bit. On the Odin 3 the short march was
  the slower one at first (34.7 ms a picture against 27.0, flown in turns; why is unknown), and for a day Android had one march with the storms'
  code always. At fa0f72e7 it is the quicker one there too: 13.8 ms against 15.6 with god rays and rocks, 11.3 against 14.2 without, and 60 a second on the long
  route. Time both again on it whenever the march changes.
- **A handheld's march with weather is another** (`Lean`, 2026-12-26): it leaves out the code of the Dark Rift, the cloud walls and
  the sun breaking through a storm, none of which a handheld shows. The picture is the same to the bit in the test scene.
  Its parts are written out, call by call, and it has none of the tornadoes' code: code that never runs can change what an Odin draws. In time a
  storm takes 20.8 ms for 2.0.1's 27.0 on an Odin 2 and 7.1 for 8.9 on an Odin 3, Pirate Isle in rain 19.1 for 24.7 and 7.1 for 8.9, an open sky 16.9 for 23.6 and
  7.4 for 8.9, with the same look (0.35 of 255 on average, 27 at most; 2026-12-29, 8dfcd57b). As played both show as many pictures as before, with a cooler chip.
- **When a tornado can be in the picture** (`tornado_in_view`) a handheld draws the tornadoes first (2026-12-30). A small march finds them along each sample's ray, hazed, with how much
  passes them and how far they are (`CardShader`, `real_clouds_tornado.hpp`). Then the ordinary handheld's march lays them among its clouds: when a ray comes to where they are, the clouds so far are put by, the
  tornado covers what follows, and each part is hazed by its own distance as before. That march is `MarchShader` with the lines that begin with `//@card` (`carded_march`); in the other marches they are comments,
  so a computer's text is what it was. One march with all the tornadoes' code (`SKIES_REAL_CLOUDS=cards=0`) took an Odin 2 twice what the ordinary one takes at the same place, 7.24 ms for 3.48, wherever a tornado was
  in view. The march in ms (bb1a9e53, 100 lines, every look on):

  | | (1400, 1365) | (1510, 1520) | flown | tornado near | to the left | far | low |
  |---|---|---|---|---|---|---|---|
  | Odin 2, one march | 7.49 | 7.98 | 7.53 | 7.60 | 6.43 | 8.26 | 5.30 |
  | tornadoes first | 4.40 | 4.61 | 4.36 | 4.74 | 4.10 | 4.68 | 3.23 |
  | Odin 3, one march | 1.32 | 1.42 | 1.35 | 1.44 | 1.13 | 1.55 | 1.11 |
  | tornadoes first | 1.11 | 1.18 | 1.09 | 1.20 | 0.93 | 1.12 | 0.86 |

  By the clock a tick of two pictures went from 38.2 to 32.0 ms flown and from 41.3 to 35.1 standing on the Odin 2, and on the Odin 3 from 15.1 to 14.7 standing, with nothing to see flown (14.3). The pictures are 0.06 to 0.22 of 255 from the one march's on
  average on both chips; the largest differences (51) are single patches of cloud in gaps between rocks. All the tornadoes along a ray are one card at their mean distance, as they were for the haze before, and one that
  scenery cuts through is before it or behind it as a whole.
- **The one march it had until then** is 2.0.1's, from a copy (`real_clouds_tornado.hpp`, 2026-12-29), and is still there for `cards=0`. None of the quicker ones drew the tornadoes' clouds right on both Odins, though the test scene had every pixel right:

  | March | Odin 2 | Odin 3 |
  |---|---|---|
  | Both sides of a tornado in one loop (61c4d86f) | right | a dark patch of the cloud sea gone, dots (70 of 255 at most) |
  | Every call written out (8c206a69) | other clouds (4.1 on average, 93 at most) | right (0.21, 18) |

  Written out with the tornadoes' code in it, the Odin 2 drew other storm clouds even where there was no tornado (8b2ebfc5). Why is not known; the chips' shader
  compilers are the suspects. So look at the pictures on an Odin 2 and an Odin 3, with a tornado too, whenever a handheld's marches change, and make
  a change of the look in the copy as well. The copy is built after the others: on a first start the clouds are
  there after 4.8 s for 2.0.1's 7.7 on an Odin 2 and after 3.0 for 4.6 on an Odin 3, a tornado's 5.0 and 3.1 s later.
  **That copy has two parts twice, for two kinds of chip** (`tornado_march`, 2026-12-30): `march_layer` called from six places and `march_span` from two, or both from loops. The march in ms, a storm with every look on, tornadoes 2,100
  to 3,500 off:

  | March | Odin 3: (1510, 1520) | (1400, 1365) | flown | Odin 2: (1510, 1520) | (1400, 1365) | flown |
  |---|---|---|---|---|---|---|
  | as it was (8352412d) | 3.47 | 2.99 | 3.21 | 12.91 | 11.14 | 11.90 |
  | and the storm once a funnel, no angles in its noise (a819634a) | 3.37 | 2.91 | 3.12 | 12.65 | 10.91 | 11.69 |
  | and both in loops | 2.13 | 1.96 | 2.04 | 19.21 | 16.48 | 18.34 |
  | only `march_span` in a loop | 7.26 | 6.00 | 6.78 | 17.14 | 14.61 | 15.96 |
  | only the layers in a loop | 2.55 | 2.34 | 2.43 | 14.42 | 12.34 | 13.40 |

  So an Adreno 8xx has the loops and every other chip the calls written out (`quick_at_loops`). A Steam Deck takes 1.62, 1.38 and 1.62 ms written out and 1.69, 1.51 and 1.73 in loops, with the same pixels (db9e8fd9). The test scene draws every pixel the same with either. On an Odin 3 the written out one lays faint
  soft patches before far land in the fog (tick 2674, 14 of 255 at most), which neither an Odin 2 nor the loops do. A funnel's own steps are not the cost: leaving out the clouds before a funnel saves 2.8 to 3.4 ms on an
  Odin 2, and longer steps in far funnels only 0.2.
  The cloud walls' code, which a handheld never runs in this march, is left out by a constant in the written out part alone (a32a684a): 0.1 to 0.35 ms less by the
  tornadoes on an Odin 2, nothing among the rocks, and built in 4.0 s for 5.4. The loops with the constant took 0.2 to 0.3 ms more on an Odin 3.
  **Two marches for one picture are slower than the dear one for all of it** (7895fdcf, tried and not kept): this march for the samples whose rays can meet a
  tornado and `march_lean`'s text for the rest, each sample leaving the other's dispatch at once. The picture was right on both chips, and the march in ms, the
  one way and the two:

  | | (1510, 1520) | (1400, 1365) | flown | tornadoes near | to the left | far | low |
  |---|---|---|---|---|---|---|---|
  | Odin 2, one march | 12.56 | 10.84 | 11.59 | 12.36 | 9.92 | 13.16 | 8.77 |
  | two | 15.19 | 12.80 | 13.97 | 14.68 | 12.77 | 16.41 | 9.95 |
  | Odin 3, one march | 2.14 | 1.98 | 2.06 | 2.26 | 1.77 | 2.37 | 1.93 |
  | two | 3.00 | 2.57 | 2.72 | 2.79 | 2.55 | 2.93 | 2.36 |

  Those clouds are the overhead layer's; the deck's there cost nothing to measure. On an Odin 2, at the two places and flown, against 28487ead (2026-12-30, tried and not kept):

  | Clouds before a funnel | (1510, 1520) | (1400, 1365) | flown |
  |---|---|---|---|
  | as they are | 12.69 | 11.00 | 11.72 |
  | in 0.6 of the steps | 12.03 | 10.34 | 11.03 |
  | without the deck | 12.75 | 10.96 | 11.80 |
  | without the overhead layer | 9.45 | 8.33 | 8.81 |

  0.6 of the steps moves up to 0.3% of the pixels by more than 8 of 255 (50 at most), in soft patches where a funnel meets the storm, for 3% of the picture's time; whether they shimmer in motion was not looked at.
- **It looks at smaller copies of the noise** (`noise_lod`, `rough_lod`, 2026-12-29). Most of what a handheld's march cost was fetching the noise (128 texels
  each way, four bytes each) from memory: every look-up done a second time at a place far off, so that the chip had to fetch that too, added 79 to 110% to the march on an Odin 3 and 52 to 75% on an
  Odin 2, where the look done twice at one place had added 33% (`trials.py rest` and `twice`, 84b3be9e). With 140 lines two samples are 0.006 of the distance
  apart, more than a texel of the finest noise from 1,500 units on, so no two shared one. The noise has its halved sizes now (`HalveShader`), and a look takes the one whose
  texels are as far apart as the samples there. The noise that says where clouds are and their rough shape has no cell under eight texels, and is taken one size smaller
  still, near by too. And a tower's edge is found with two halvings, not four. In ms with weather, the march alone:

  | March (19e56f94) | Odin 3: storm | Pirate Isle | Odin 2: storm | Pirate Isle | open sky |
  |---|---|---|---|---|---|
  | as it was | 4.24 | 4.59 | 11.17 | 12.31 | 12.60 |
  | sizes by distance | 2.91 | 3.05 | 9.19 | 10.23 | 10.30 |
  | and the rough shapes a size smaller | 1.53 | 2.17 | 6.03 | 8.52 | 8.08 |
  | and two halvings: as it is | 1.41 | 1.83 | 5.71 | 7.73 | 7.03 |

  On a Steam Deck (1280x800, every look on, 2.0.3 against 4c2143e4) the march went from 2.67 ms to 1.12 in the storm, 2.37 to 1.11 at Pirate Isle, 2.72 to 1.06 by the wall, 2.94 to 1.23 under the
  open sky and 3.50 to 2.37 at the tornadoes, and all of a picture from 5.6 to 3.6, 6.0 to 4.4, 6.8 to 5.3, 6.4 to 4.8 and 6.7 to 5.4.

  Pictures differ from the old march's by 0.5 to 1.2 of 255 on average (34 at most), the same on both chips, keep 94 to 100% of the fine detail in the sky, and flicker no more in
  flight. Everything four times as small from nearer by was quicker still (1.31), but took the thin wisps and the ragged undersides. The march a handheld has for a picture that can
  have a tornado in it takes the sizes in its funnels and its rain too (da7c9c71). That smoothed the dark knots and bright shreds of the near funnels away, so their look-ups
  are a size finer than the rest (9b4a0dcb): at six views of them the march takes 2.9 to 3.9 ms on an Odin 3, where main's took 6.0 to 7.7, and 11.0 to 15.5 for 16.7 to 21.9 on an Odin 2,
  and their pictures are 1.0 to 1.4 of 255 from main's on average (40 at most).

  **A computer's march has the noise whole.** Its samples lie closer together than the texels almost everywhere, so with the sizes it took only 3 to 9% less (Mac, 1920x1080, ms whole and with sizes:
  storm 10.76 and 9.84, a pale wall from 300 units 5.32 and 5.14 and from 1,100 8.12 and 7.62, tornadoes 9.66 and 9.11, the Dark Rift 5.18 and 4.96). And the same picture marched 1,500 times on the
  Mac's chip had 5,500 to 11,000 samples that differ from what most marches agree on, mostly in blocks of 4 by 4, where 12626cb0 had 80 to 112 and 4c2143e4 and 59cf370d none
  (`jobs/again.json`, 1669143d). Leaving the sizes out of `march_walls` alone, or of `rain_shafts` alone, ended it, so it looks like Metal's compiler and not the arithmetic: any change to a
  march wants those counts on that chip in its final text.
- **The smoothing** (`smooth`). Each sample becomes the mean of the nine round it that lie as far. The jitter spreads any nine
  neighbours evenly along a step, so the mean is as good as nine times the steps, and the cross-hatch goes.
  It holds only while everything a sample is shaded with belongs to the sample's own place: the storm layer's ray goes back to where it
  entered a tower, and kept the strength of the storm from the long step beyond it, so the dark towers showed a mesh of bands and dots
  (Mid Ocean, 2026-12-28; `jobs/tower-mesh.json`). It starts the step afresh there now.
  The cloud walls are not smoothed at a desktop's steps, and showed the jitter as a fine cross-hatch on their sunny rims. A ray that has
  gone through a wall's skin goes back to about where it did (`march_walls`; `jobs/wall-hatch.json`), so all of them are lit from there.
  Landing most of a step past the skin instead saved 7% along a wall and left fine slanted streaks on it (Mac, 2026-12-28, ac2f289d,
  taken back). What saves as much without them: a step too thin to show is shown with the next one, so nothing is lit for it, and where
  an eighth of the ray is left the light of the step before does (from a quarter on, a soft shadow in a bright bank had a hard edge:
  Mac, 2026-12-29, 5fd00595).
  In a storm at few lines (180, as the governor leaves on a slow PC) a faint ripple of dots stood in a cloud bank 200 to 430 units from the camera
  (world map flight, tick 2694, Mac; at the dots' size the picture varied by 0.45 of 255, and by 0.14 since), with every line marched too (`share=1`). It was the march's jitter: a ray in a bank was left unsmoothed (`fine`) however near
  the bank was, and so near a sample covers little of the cloud, so its neighbours only show the grain. Trials found it: with the jitter off or everything smoothed it was gone, and what the picture
  before hands on had no part in it. A bank is smoothed now where two samples lie less than about 2.2 units apart on it (`apart`), and from 3.2 on it keeps its fine edges (8cfb57d3).
- **With weather** (2026-12-29) the desktop's march takes 34 to 43% less time than in 2.0.1. In the game on an M5 Pro, 1920x1080, the marches of
  2.0.1 and of 50c2c621 taking turns in one run: a drifting storm 49.5 ms and now 32.5, Pirate Isle in rain 28.2 and 17.9, the wall by Sailors' Island 34.9
  and 22.8, an open sky 28.4 and 16.8. What did it, the most first:
  - Four in five steps of a ray under an open sky were in the air over and under the fair clouds, for the tall slab of the storms. They are longer there.
  - How much of a storm stands over a point, its shadow and the rift's darkness come from a map of 512 by 512 points round the ship, made once
    a picture (`map_storms`, `storms_over`); each of the 50 million looks worked them out before.
  - A wall's whole shape is asked for half as often before a ray meets it, and its light needs no rift where none is near.
  - Each part of the march has one call in the shader, in a loop. The compiler had put a copy of the storms' code at each of up to twelve.
    Not for a handheld's march (`Lean`): on an Odin 3 the loops doubled its time, and the map cost some too, so it has neither (2026-12-29).
    Nor for the two spans of a ray, to the scenery and behind it: with one call in a loop for both a Mac's chip got a block of 32 samples wrong
    in about one picture in a hundred (5fd00595 to 8dfcd57b, in no release; the development notes).
  Pictures differ by 13 of 255 at most in seven places, and along a wall's edge the grain falls a little differently, which shows at twice the size only.
  To find what to work on, `trials.py twice` writes marches that work out one function twice: the time that adds is what the function costs. Leaving a part
  out, the first try, says less, as the rays then go on into something else.
- **Pictures take turns** (`share`, 2026-12-29): each marches one in four of its samples, and has the rest from the pictures before it
  (`ResolveShader`). A sample's place in the picture before follows from the camera's move and from how far its cloud is, as the marched
  samples round it have it; what comes from there is held within what those show, so that nothing that has moved or lit up since leaves a
  trail. It also moves with them (`grain`): by as much as the marched samples round it have changed since, less the less they agree.
  Without that it lagged behind in brightness in fast flight, and with few lines stood out as a grid of dots, with steps along a bank's edge (a Windows PC at
  1280x720 with 180 lines, in a storm). With the whole of the mean change (b73b9e89) bright edges flickered. `jobs/turns-fast.json` shows it.
  A handheld goes without (`grain=-1`): its smoothing takes the dots. `share=2` is half of the samples, `share=1` all, which is the picture as it was to the bit.
  On an M5 Pro (1920x1080, 9788dc39) a picture's time with weather went from 32.6 ms to 11.4 in a drifting storm, 22.8 to 9.1 at Pirate Isle, 21.3
  to 8.3 by a wall, 19.8 to 9.2 under an open sky and 28.1 to 10.6 at the tornadoes, with every line marched. Before, the governor had held 60 pictures a
  second there by taking up to half of the lines. In flight each picture differs from the whole march's by 0.5 to 0.6 of 255 on average (3 at the 99th
  percentile), and changes from one to the next no more than that does.
  A handheld marches half (`lighten`): with a quarter of its few lines the cloud sea flickered in flight, twice as much from picture to picture as with all of
  them, and with half a little less than with all. On an Odin 3 a picture went from 9.9 ms to 6.9 in a storm and from 14.1 to 10.2 at the tornadoes, on an
  Odin 2 from 29.4 to 18.9 and from 43.2 to 29.8 (weather, dbbbbf64; a quarter: 5.5 and 8.2, 15.1 and 23.1).
  The flicker went once what comes from the picture before was held within the nine marched samples round it (0548a31e; it was the two to four next to
  it), but with 140 lines a quarter still lost small bright clouds far off, one of them wholly (world map flight, tick 2579, on both Odins). Half keeps them.
  The test scene flies too: `seq` and `share` in a job (`jobs/turns.json`). What to look at after a change: a thin mast's tip and the
  rigging (a sample none of whose marched neighbours is as far), the edge of a bank, and lightning's first picture.
  On a computer the march through the clouds overhead was then half of it, and nearly every step of that was in empty air: cut off at a bank or at the
  Dark Rift's wall, a ray still took its hundred steps, of a few units each. They are now as long as an uncut ray's, and never under half of the
  longest a storm allows; and no rain is marched where a bank hides all behind it. Main 80757bde and that taking turns in one run (M5 Pro, 1920x1080):
  22% less by the tornadoes and at the jump spot, 21% at the wall by Sailors' Island, 13 to 18% at three places in a drifting storm. The pictures differ
  by 32 of 255 at most, fewer than 1 pixel in 1,000 by more than 8. A handheld's are the same to the pixel. Of the rest, by leaving each out: the tornadoes
  11 to 23%, the banks' and the rift's march 11 to 20%, the rain 9 to 17%, the light in the clouds 1 to 5% (2026-12-30).
  Under a storm's cloud, `density` has just looked up how low the longest rag hangs there (`under_by`). A computer's steps grow with how far the ray is below
  that, up to five times: 8% less in a storm, at Pirate Isle and by the wall, 5% by the tornadoes, 3% at a lone storm (M5 Pro), 16 of 255 off at most.
  On an Odin 2 the same took 13 to 18% less and still pictures were right, but flown past the tornadoes with the handheld look small patches of cloud blinked: against
  a flight in steps a third as long, 206 blinks of more than 6 of 255 in 531 ticks, for 35 before. A thin rag is met or missed by where the steps fall. So a
  handheld passes over those of its next steps that lie too far below the rags to find anything, and the others stay where they were: about half its cloud steps in a
  full storm, 14 to 16% less time on an Odin 2 (4.9 to 4.2 ms in a storm, 8.1 to 7.0 by the tornadoes) and 9 to 13% on an Odin 3, with no pixel off by more than 1
  of 255, on either or in the flight. For a computer that gained nothing (2.5% more in a storm to 4% less at a lone one) (2026-12-30, 41a2ac9a).
- **A handheld** (`skies_handheld`) marches 240 lines (140 with weather) with 28 steps and 4 light steps, smoothed (`lighten`).
  Until 2026-12-29 it had 360 when no other look was on: an Odin 3 held 60 pictures a second with them, but an Odin 2 took 27 ms for the clouds alone and soon kept
  154, with 14 of 650 pictures late; with 240 it takes 15 ms, keeps 171 and has 3 late. Only the smallest wisps are weaker. When pictures come late it gives up lines, a seventh at a time, down to
  three sevenths (`skies_real_clouds_ease`, 2026-12-27); before, only the clouds with weather did.

**What the clouds cost besides the march** (2026-12-29). Lettering the passes showed that laying them over the scene (`EFB B`) took an Odin 2
5.2 ms in a storm, where the whole scene took 1.3.

- The clouds, the god rays, the beams, the rain and the stars each read the scene's depth and normals, and each had its own copy made, with a break in the pass. While only
  draws that change nothing but the colour have come since the last copy (`colorOnly`, which such a pipeline says of itself), `resolve_pass` hands out
  that one again (aurora 3125e18). A pipeline that writes depth or normals must not say so: the next look would then read the scene as it was before it. The picture is the same to the bit.
- The composite has a shader without the code of the debug views, of the snow and of the desert's heat (`Plain`), for all pictures that show none of them. The four samples' distances come in one gather, open sky takes one filtered sample
  for four, and the sky's colour is in a uniform buffer.

In the game at 1920x1080, ms a picture before and after the composite's change (0223dd61 and eeba920f, `EFB B` with the rain and stars in it, then the whole picture):

| Place | Odin 2, weather | whole | Odin 2, clouds alone | whole | Odin 3, weather | whole | Odin 3, clouds alone | whole |
|---|---|---|---|---|---|---|---|---|
| Storm | 5.28, 2.88 | 18.7, 16.1 | 4.28, 1.99 | 21.0, 18.7 | 1.60, 1.01 | 6.8, 6.2 | 1.26, 0.66 | 7.3, 6.8 |
| Pirate Isle, rain | 5.26, 2.74 | 17.1, 14.6 | 4.30, 2.01 | 18.5, 16.1 | 1.50, 0.89 | 6.6, 6.0 | 1.27, 0.66 | 7.1, 6.5 |
| Cloud wall | 4.86, 2.44 | 17.9, 15.5 | 4.33, 1.99 | 21.1, 18.7 | 1.42, 0.76 | 7.1, 6.4 | 1.23, 0.63 | 7.5, 6.9 |
| Open sky | 5.90, 3.17 | 19.6, 16.7 | 4.67, 2.36 | 19.5, 17.1 | 1.71, 1.00 | 7.8, 7.1 | 1.39, 0.76 | 7.5, 6.9 |
| Tornadoes | 5.80, 3.46 | 29.3, 26.9 | 4.26, 2.02 | 21.0, 18.8 | 1.78, 1.22 | 10.1, 9.6 | 1.27, 0.67 | 7.4, 6.9 |

On an M5 Pro with every look on it is the shared copy that counts (243b1f33 and eeba920f): 8.3 ms a picture for 9.9 in a storm at 1920x1080 and 10.2 for 13.2 at 2560x1440,
at night 7.5 for 9.0 and 9.5 for 12.1. No pixel of 120 pictures changed with it. The march is 88 percent of the storm's picture there now.

**It works out once what is the same all over a picture** (2026-12-31): the sky's two colours, the darkness here and what a storm takes from white come from the corners (`sky_lit`,
`in_weather`), scenery with no storm over it goes past the storm's tint, and what lies behind cloud that lets less than half a step of 255 through is not worked out. `EFB B` and the
whole picture on an Odin 2, before and after (2c1e36aa and 35abf0a5 with `abs(cl.a)`), every look on, no ship traffic: by Sailors' Island 2.41, 2.09 of 14.3, 13.9; over land 3.20, 2.81
of 16.2, 15.8; at a storm's rim 3.10, 2.81 of 16.4, 16.1; by the tornadoes 2.76, 2.51 of 14.2, 14.0; with the clouds alone 0 to 0.15 less. On an Odin 3 0.07 to 0.15 ms less in most places. No
pixel of the pictures at the ticks differs by more than 1 of 255. A cloud's share of what lies behind can come out below 0, so the test is for its size: without that there were bright dots in clear skies.

**The open sky is drawn apart from what stands before it** (`Open`, 2026-12-31): two draws in place of one, each at the depth from which on all counts as sky (`sky_edge`), and the depth
test gives each pixel to one of them. The sky's has no code of the scenery, its fog or the storm's tint, and reads no depth; the other's text is what one draw had. Scenery wholly lost in the fog stays with
the other, by its depth. One draw as before with MSAA (an edge's pixel would be drawn by both), for a picture with heat, snow or a debug view, until both are built, and with `SKIES_REAL_CLOUDS=split=0`.
`tools/scene/clouds` draws both ways (a job's `whole`: one draw): 14 pictures of fair skies, storms, the sun breaking through and islands with their edges came out the same to the pixel.
In one app on both Odins (831f85ac, no ship traffic, `split=0` and 1 in turn, three runs each), `EFB B` and the whole picture in ms:

| | Odin 2, one draw | two | Odin 3, one draw | two |
|---|---|---|---|---|
| By Sailors' Island | 2.09 of 13.96 | 1.59 of 13.45 | 0.68 of 5.10 | 0.65 of 5.08 |
| Far from the storms | 1.90 of 11.41 | 1.39 of 10.91 | 0.63 of 4.32 | 0.60 of 4.29 |
| At the map's edge | 3.08 of 16.59 | 2.06 of 15.64 | 0.83 of 5.79 | 0.77 of 5.81 |
| Over land | 2.81 of 15.82 | 2.16 of 15.15 | 0.84 of 5.95 | 0.81 of 5.91 |
| Under a storm | 2.47 of 14.89 | 2.15 of 14.57 | 1.11 of 5.71 | 0.98 of 5.57 |
| At a storm's rim | 2.81 of 16.12 | 2.22 of 15.54 | 1.01 of 7.05 | 0.98 of 7.03 |
| By the tornadoes | 2.51 of 13.97 | 2.14 of 13.63 | 0.94 of 5.26 | 0.89 of 5.23 |
| The clouds alone, by Sailors' Island | 1.78 of 8.81 | 1.31 of 8.35 | 0.61 of 3.77 | 0.58 of 3.71 |

All 62 pictures are the same on the Odin 2 and within 1 of 255 on the Odin 3. The four shaders took 0.15 to 0.29 s each to build on a first start.
On the Mac 33 pairs of place and look (the world map in fair weather, storm and drift, a cloud wall, the tornadoes, snow, heat, a room with a window, a town, a battle; handheld, cel shading, bloom and
rays, 120 fps) are the same to the pixel by day, and within 1 of 255 at night (63ffb514, 2027-01-01).

**Near stones have a shader of their own on a handheld** (`Near`, `Beyond`, 2027-01-01). In the rock field the composite was the dearest it is anywhere: 4.3 ms of an Odin 2's picture with the storms
adrift, at (1400, 1365), where 72% of the picture is stone. Leaving parts of it out told why: without the fog's code 1.4 ms less, though 97.5% of that scenery has no fog on it, and without the
search round a pixel 1.1. Code that hardly any pixel runs cost them all, as with the ice in the rocks' shader ([rocks.md](rocks.md)). So what stands nearer than three quarters of where the tick's nearest
fog begins (1,110 units there, `GXSetFog`) is drawn with a text that has no fog in it, and the rest with the full one, which throws away the sky's pixels it meets. The viewport's depth range gives both draws
their depth. Only in a field of stones (`ManyStones`): by Sailors' Island, mostly open sky, the draw more cost 0.3 ms. Three things more no longer run where they change nothing: the sun's glare on near scenery while no sun shows, the place and the way a pixel faces while no lightning burns, and of the 36 samples
looked at round a pixel the four that were already known not to match, and the corners' when a side has a nearer one. And `split` was 0 over the world map until then: it had been written into the Dark Rift's settings
alone, so the open sky's own shader (above) was timed with the switch and never drew in a game. The same had happened to `mist`, the veil in a cloud wall (above).

| Odin 2, drift, ms a picture | composite (`EFB B`) | whole |
|---|---|---|
| before (995eef02) | 4.27 | 19.99 |
| what no longer runs | 3.44 | 19.17 |
| and the open sky apart | 2.79 | 18.50 |
| and near stones apart | 1.82 | 17.54 |

What ships (5e89be9a against 995eef02), one run each after a warm one, so a tenth or two is noise:

| ms a picture | Odin 2 before | after | Odin 3 before | after |
|---|---|---|---|---|
| Rocks, drift | 19.73 | 17.21 | 6.75 | 6.62 |
| Rocks, storm | 16.26 | 15.35 | 6.23 | 6.03 |
| Sailors' Island, drift | 19.13 | 18.54 | 6.69 | 6.80 |
| Open water, drift | 15.25 | 14.69 | 5.07 | 5.36 |
| Tornadoes, drift | 13.32 | 13.08 | 4.79 | 4.89 |

So on the Odin 3 the draws apart pay only among the stones, and cost up to 0.3 ms elsewhere, which it has to spare (a tick is two pictures in 33.3). At open water near stones had their own draw as well: 1,000 are in sight there.
Of 15 pictures a place on each, no more than 51 pixels of 2 million differ, by 1 of 255.

**A handheld's march has Valua's darkness once a ray** (`nightfall`, 2027-01-01). By Sailors' Island with the storms adrift an Odin 2 still took 37 ms of graphics work a tick, of the 33.3 there are, 15 of
them the march. Leaving parts of it out told why again: without the code of the darkness 1.5 to 2.3 ms a picture less, far from Valua, where it changes nothing. The world comes round, so some ray of
nearly every picture (94% of random ones) could meet it, and a march without that code can't be chosen by the picture. What was tried, on the Odin 2, ms a picture for the march by Sailors' Island, over open water
and with Valua 5,000 ahead:

| | Sailors' | open water | Valua ahead |
|---|---|---|---|
| as it was | 7.68 | 6.22 | 8.86 |
| two marches over one picture, one without that code and lightning's for the rays that need neither (78506777) | 7.70 | 7.51 | 10.27 |
| one march, the code passed over by rays that don't come near (cd24e710) | 8.36 | 6.53 | 9.40 |
| what of it is the ray's worked out once, the rest at each step | 7.57 | 6.12 | 8.27 |
| **all of it once a ray, after the march, by the middle of what the ray met** | 5.35 | 4.05 | 6.15 |
| and lightning's glow in the same way (1d03a16a) | 5.29 | 4.41 | 6.43 |

(The march by Sailors' Island is `march_carded`, which has the tornadoes' code and which the two marches did not touch: see which pipeline a place takes before changing one.) The last but one is what ships, and lightning
stays in the march. `nightfall` takes the strike's light out before it dims the clouds and puts it back, or a strike over Valua hardly lit them. A ray that lies half in the dark and half beyond it has a middle that is in neither,
and there a pale line lay along the far edge of the dark on the cloud sea: seen from outside, what lies beyond is dimmed first. Test scene: `valua-handheld.json`.

| 2e4e91d4 against 9c88ce2e, drift | Odin 2, march | a tick | Odin 3, march |
|---|---|---|---|
| Sailors' Island | 7.69, 5.29 | 37.6, 32.8 | 2.10, 2.13 |
| Open water | 6.36, 4.20 | 29.3, 25.0 | 1.57, 1.46 |
| Valua 5,000 ahead | 8.84, 6.20 | 34.8, 29.5 | 1.90, 1.83 |
| The rocks | 5.54, 3.88 | 34.9, 31.6 | 1.41, 1.43 |
| The tornadoes | 7.46, 5.40 | 26.4, 22.3 | 2.26, 2.22 |
| Inside the darkness | 4.22, 2.39 | 17.9, 14.3 | |

Far from Valua no picture differs by more than 8 of 255. With it ahead 1.1% of the pixels do, by 29 at most, along the edge of the dark patch and the rim of the dark clouds; side by side they look the same, and over eight ticks
toward it nothing flickers. A computer's march is as it was.

**In a storm the composite has no code of the sun and the lightning either** (`Sunless`, 2026-12-30): a third text, for a picture with weather in which no sun is to be seen and no strike burns. It came with
two more of the kind, the rain's and the wet's ([weather.md](weather.md)) and the sun shafts' over real clouds ([god-rays.md](god-rays.md)). All of a picture in ms, every look on:

| | Odin 2 before (580f471c) | the composite's (38bcf442) | all three (9002a736) | Odin 3 before | all three |
|---|---|---|---|---|---|
| Storm over the dense rocks, (1400, 1365) | 24.78 | 23.62 | 23.36 | 7.95 | 7.80 |
| The same field flown through | 23.93 | 22.65 | 22.54 | 7.20 | 7.08 |
| Storm, `--no-rocks` | 10.03 | 9.66 | 9.35 | 3.39 | 3.27 |
| Pirate Isle on foot, rain | 18.31 | 17.53 | 16.55 | 7.26 | 6.99 |
| By Pirate Isle, sun and shafts | 10.97 | | 10.27 | 4.43 | 4.25 |

Of 93 pictures on each, 80 of them in a row through two strikes, all are the same to the pixel but one by Glacia with 80 and 98 pixels off by 1.

In a field of rocks (`--rocks`) with a storm on it laying them over the scene is 6 to 8 ms on an Odin 2 (a3b8f9bd), where the storm alone takes 2.9: a stone smaller than the march's samples
has none that lies as far, and each of its pixels looked at the 36 samples round it, a load each. It takes them four at a time now, in nine gathers (1255a050):
0.7 to 1.8 ms less on the Odin 2 and 0.1 to 0.2 on an Odin 3, at the same march lines, with no pixel of seven pictures on either changed, nor of 20 on the Mac. What that search still costs is 0.5 to 1.0 ms, though
fewer than 1 pixel in 100 needs it. In the storm without the rocks the Odin 2 keeps 60 pictures a second on a flight where it showed 35; with them it stays near 30, at 23 to 26 ms a picture.
Of the 4 to 5 ms left there the rain is 0.6 to 1.1: its drops 0.2 to 0.4, and its full-screen piece, the wet ground, 0.4 to 0.8, though on the world map only the ship is near enough to look wet.
Having that piece leave a far pixel before it reads the normals saved nothing on either Odin, nor in a battle on a wet deck (97e3d9cf, taken out again): the cost is in drawing it at all.
So the depth test does it (2027-01-01): the wet is drawn at the depth where it ends, 11 boxes of rain off, and only what is nearer runs its shader at all; a drop is drawn at its own depth, and reads neither depth nor normals
any more. Snow, leaves and lightning stay as they were. Three places by two sizes of box came out the same to the pixel in the test scene, a ship's wet deck among them (`unsorted` is the shader that looks for itself).

No pixel of 30 pairs of pictures on either chip differs by more than 1 of 255. Snow and the desert's heat keep the longer shader and were not timed.

The march without weather has grown slower since: 13.6 ms at 360 lines on the Odin 3 where 4fa9e1c3 took 11.9 (2026-12-27, flown back to
back, clouds alone). Why is unknown.

On a software GPU (SwiftShader, a made-up frame of the world map at 1920x1080) the march took 5,070 ms before, 1,640 with
the first, and 440 as a handheld marches it, with 40 more for the smoothing. The mean difference from the desktop's
picture is 0.3 levels of 255.

On the Odin 3 the same flight (2026-12-26, 4fa9e1c3, nothing set) shows 60.0 pictures a second with the clouds alone (11.9 ms
each). With the god rays and the rocks too it was 15.1 ms at 270 lines, but 18.4 to 19.1 in a turn, which only just fits: two
flights showed 59.6, and three with the weather's next parts (15.2 ms) showed 30, as one slow turn made `--fps` drop to 30
for 300 ticks. So it is 240 lines there now, and `--fps` tries again sooner after a count that had held (docs/fps.md). On a
route of 2,838 ticks in 16 legs (eb932714) that made 14.3 ms and no drop in two flights, where 270 lines made 15.0 and dropped
three times; the pictures differ by 0.3 levels of 255. 58 a second were shown, as 67 ticks took twice their
time. That was the test's doing: under `--fast --pace-from` each map cell read moved the paced clock on, and with
`--retail-disc-polls` none does (Mac and Odin 3, d576e951). Played as anyone would, without `--fast`, every look but the weather on, one
flight showed 59.2 a second, with one drop to 30 for 60 ticks at tick 4637, so that stretch is at the limit. At 360 lines the
three made 30. A thunderstorm everywhere (`--weather=storm`) took 32.6 ms and shows 30; at d576e951 28.2. The
cross-hatch is gone, and thin cloud shimmers some 40% less than at the desktop's setting. The game's own GPU timer missed
the march then, so these are from the pictures shown.

`AURORA_GPU_TIMES=100` logs each pass's GPU time and the draws every 100 pictures (`GPU over 100 frames`, gpu_prof.cpp). Since
2026-12-26 it counts the clouds' and the god rays' marches (`Clouds march`, `God rays march`), which are compute passes that nothing
timed before. For the cost of a look, hold the ship still with the limit and the governor off (`--fast`, `SKIES_FPS=fixed=1,govern=0`).
The scene's own pass is `EFB`; what is drawn after a break in it, for a look that reads the scene so far, is `EFB B`, `EFB C` and on (2026-12-29).
At the tornadoes, 2560x1440 with every look on, the timer said 6 ms without the march and 31.1 with it, 26.3 of them the
march (M5 Pro, b7057429, two other games running).

## Beams of light

The world map's lamps are cones of additive strips (source alpha, one) that write depth: the two beams of Sailors'
Island's lighthouse (77 units long, half angle 8 degrees, in the see-through lists, which play before the clouds' pass)
and the lamp of one kind of ship in the sky traffic (3.2 units, 17 degrees, drawn with the solid parts in pass 1). The clouds
took each for scenery and left the plain sky behind it, so a beam ended in a flat, hard edge (Mac, 2026-12-26). Without the
depth write the clouds cover them whole.

With `beams` (1) such a model isn't drawn (`skies_light_beam`, asked by the chunk model drawers): it is known by its strips,
all additive, and by its shape, a cone twice as long as it is wide or more. `src/features/graphics/light_beams.cpp` draws its light
after the clouds and before the shafts and the rain: the light a ray of sight gathers in the cone, 1.9 times as far as the game's
went, thinning out to nothing, cut by the scenery it falls on, brighter when it points at the camera, with a glow round the
lamp. Its colour is the material's times its little picture's (pale yellow for the lighthouse), and the game's fog fades it as
it does the tower. What cuts it is read back through the projection the lamp's own model was drawn under: ships have a nearer far plane
than the frame's, and read with the frame's a hull 113 units off seemed 125, so a bow lamp shone through the stern. The cloud and haze before it are what the march found on the tower beside the lamp. Where no clouds are drawn the
game's own cones stay, a white lamp stays white (so do the opening's searchlights, whose palette is a pale yellow; a strong colour in a palette
counts, as the red of the Delphinus's alarm lamps), and a floodlight looked into from near by stays the game's. In a battle no
cone is taken for a beam: a blast's column of light is one, and was missing from a deck fight in a storm (tick 3480, 2ebe3593). `SKIES_BEAMS="name=value,..."`
sets `strength`, `reach`, `width`, `lamp` and `white`; `SKIES_BEAMS_TRACE` logs each beam model once. The test scene draws
them too (`beams` in a job of `tools/scene/clouds/render.js`).

Twelve beams are drawn in a picture. When a tick has more, those that look largest and brightest stay (length times width times
strength over distance squared). The nearest did before, and over Valua twelve ships' lamps, 2 units long, took the places of the
gate's four searchlights, 184 long, each time they blinked on: 0.13 s in ordinary play, most of the time with every ship
drawn (Mac, 2026-12-27, 9655390a).

## Where it stands

- The sun itself (`disc`) in the game (stills, Mac, 2026-12-25, f7ee9209): best in the late afternoon, right at a low sun and at
  sunset, and at night and indoors no pixel differs. Two things were changed after that and seen in the test scene only: at sunset
  the glow ended in a level line where the cloud sea begins, and cloud in front of a hidden sun went too dark. It became the standard one after a third look (3d6668ed, 2026-12-26), at sunset by the place of
  objects 5000 and 5001, whose bluish sheet no longer lies over the sea of cloud. In a village
  it hardly shows, and the god rays there still look like a tent. In the test scene before: 22, 10, 6 and 3 degrees up. With
  it off that scene's two pictures are the same pixels as before it.
- World map: cumulus overhead and a white sea of clouds below, in the sky's blue. The sea
  is brighter and flatter than the game's; it needs shading, and the deck's top probably
  wants to sit lower.
- Crescent Isle: a sea of clouds with cumulus, and the game's dark horizon band is gone.
  The slab heights are in route units relative to the route's first camera height and
  have not been tuned per area.
- Telescope cutscene: the ship stays in front; clouds behind.
- Indoors (the Nasr inn, the Lower City, the Delphinus's bridge): unchanged; no backdrop
  draws there. Before 2026-12-07 the bridge's walls and floor (pieces of radius 46 to 256
  that hold the camera) were taken for sky: clouds showed where they stood and Vyse ran
  on the sea of cloud (session 31, ticks 42100 to 44850; the development notes).
  Its windows still show the clouds and the shafts outside.
- World map, ships of the traffic coming and going: through the same fill, by a fog of the ship's own (`skies_real_clouds_veil`). Blended as the game does it,
  they stood before a storm as flat cut-outs in the painted sky's blue (2.0.0, Mac, 2026-12-28). Their lamps
  fade with them. The fill is what lies behind in the sky, not land, so a nearly gone ship cut a cloud-coloured notch into the
  rock it stood before (ticks 3400 to 3420 by Sailors' Island, 2ad21959). So from 0.6 down it leaves out more and more of its pixels, by a fixed
  pattern (`skies_scene_dissolve`, aurora's GXSetDissolve), and what is behind shows in the gaps, whatever it is. From the start of the
  fade the pattern stood out before pale sky. The composite looks further afield for a cloud sample as far off as a pixel that none
  of its four met: with the sky's laid over them, a boat lost strips (tick 2725, 02512862).
- World map, far scenery: fades into the clouds (the fog fill). Before it, with
  `--day-night` at dusk, Yafutoma's wall gate came in as a flat terracotta cut-out
  against the clouds whose pieces blinked as the far plane culled them, and the god rays
  shone over it (2026-12-07, Endymion's landing clip; see
  the development notes). The march past fogged
  scenery and the normal target cost about 1.25 ms a picture there (6.2 to 7.4 ms
  average, Mac, world-map ticks 2400 to 3000 of that clip).
- World map, known: at frame 2300 of the "Mid Ocean" save (camera swung left) a flat
  blue-grey wedge with straight edges covers the deck at the lower left, where without
  the flag the game's own lower cloud layer is; some draw's depth hides the deck there.
  Not traced yet.
- Not yet checked: motion through a world-map turn, climb and dive frame by frame against
  fixed scenery, and a side-by-side with Dolphin. The clouds are fixed in the world by
  construction (the camera comes from the same view matrix as the god rays' sun), but
  this has not been measured.
- Known risks: per-area art direction (each field may want its own slabs and colours),
  and the cloud-sea ceiling (the ship must never see under the deck).
