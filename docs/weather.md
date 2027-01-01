# Weather (`--weather`)

A prototype for 2.0: storms with lightning in the real clouds, and rain. Off by default; with the
flag off the port is unchanged. The code is
[src/features/worldmap/weather.cpp](../src/features/worldmap/weather.cpp), and the storms' own
cloud is in [src/features/graphics/real_clouds.cpp](../src/features/graphics/real_clouds.cpp).

```
build/macos-release/skies-eternal --disc <disc> --weather[=drift|storm|rain|snow]
```

**Looks only.** No wind moves the ship: the pushing would bring random battles the player didn't
sail into (Endymion, 2026-12-25). Nothing is drawn from the game's random chain, and the game reads
nothing of it.

**Not in the intro.** From a new game's start until the way off Alfonso's ship there is no weather in any mode, so a new player first
sees the game's own look (Endymion, 2026-12-30; [real-clouds.md](real-clouds.md) has the rule).

**Not in battles.** A battle on foot is drawn as without `--weather` (2.3.0, and again from 2.4; `skies_weather_here`): on the Delphinus's deck the
storm's sky came out pale, with a dark block of the painted sky before it (Windows, 2027-01-01, f4485688). The storm is whole again on the first
picture of the field after.

| Mode | What there is |
| --- | --- |
| `drift` (the default) | Three storms drift slowly over the world map. Seen from afar each is a dark tower with lightning in it and curtains of rain below; sail under one and it rains on the ship. On foot under an open sky, showers come and go. How often is `--storms`. |
| `storm` | A thunderstorm everywhere. |
| `rain` | Steady rain under a grey sky, no lightning. |
| `snow` | Steady snow under a pale grey sky. Seen by Glacia on the Mac (2026-12-29, 44a05319). |

It turns `--real-clouds` on, and works with `--god-rays`, whose shafts fade under a storm. It also turns
`--rocks` on ([rocks.md](rocks.md)); `--no-rocks` leaves the game's own rocks. So a recording made with
`--weather` before 2026-12-26 differs in a rock field from one made since: compare with `--no-rocks`, or with `--rocks` in both.

## How it works

1. **How often, and how hard** (`storm_schedule.h`, from the port's clock alone, so a recording has the same weather each time).
   On foot a shower takes nine minutes with its dry sky, and with `--storms sometimes` or `rarely` the same shower
   comes every 18 or 36. On the world map the three storms are always there with `often`; otherwise each stays 15 minutes of every
   30 or 60, by turns. Each shower and storm has a force of its own (Endymion, 2027-01-01: the rain could be less heavy
   sometimes): 45% are light, 35% steady rain and 20% downpours. It goes into the storm's strength, which the sky, the cloud, the rain and the
   wet ground all follow, so a light shower also has a lighter sky, and no lightning. Before, every one was a downpour and it rained 58% of the time on foot;
   now it is 52%, 26% or 13%, 53% of it light (`storm_schedule_tests`). Asked for in issue 7.
2. **Where the storms are** (`skies_weather_sky`, once a tick): each has a centre, a radius and a
   strength, by the port's own clock. The clouds' uniforms carry them, and `storm_at` in their shader
   says how much storm stands over a point. The world map's wrap is taken into account.
3. **The cloud.** Under a storm the cumulus layer grows down to 480 and up to 3,600, thicker, with a
   ragged underside; the sun hardly reaches into it. For 2,200 units beyond a storm's edge the fair clouds build
   up to it, thicker, lower and greyer, and they darken sooner than they grow, so no white cloud borders on it. The cloud sea below darkens. It is so thick that
   one step of the march is all of it, which showed as rings, so the ray goes back to where it entered and
   on in short steps. Rain seen from afar
   is a second, short march between the two layers. The scene loses colour and light by how deep in
   the storm the camera is.
4. **Lightning.** Two channels take turns of their own lengths, and each turn a strike may come: a
   flash, one more at most a moment later, and a short glow. It lights the cloud from the inside, the
   rain, and what in the scene faces it (aurora's normals). About half the strikes also send a bolt
   down to the cloud sea, drawn as ribbons behind the scenery and behind the clouds in front of it.
5. **The sun breaking through** (by itself for some of every five minutes, but on a handheld; `SKIES_WEATHER="sun=1"` always, `sun=0` never). Not at night, in Valua's darkness, nor in the sky over it or anywhere past it as one looks toward it (`sun_may` and `sun_toward` in the shader, also with `sun=1`), by the Dark Rift, over the
   tornadoes or in the snow. Holes in the storm's cloud lean along
   the sun's direction, so the light that comes in at the top falls out below as golden beams (`sunbeams`), lights the
   holes' rims, and lies in pools on the cloud sea. One ragged gap low toward the sun shows the sun itself (`sun_gap`),
   with teal sky round it and cream and pink cloud, as on the cover of the Eternal Arcadia soundtrack; the beams
   aren't on it. On the world map only. Seen in the game (stills, Mac, 2026-12-25,
   f7ee9209): strong shafts through the rain, but the cloud round the sun ended in edges like cut paper, because the storm's
   cloud is so thick that a fiftieth of it still hides all. Its thickness now falls by powers toward a hole; seen in the test scene. Asked for by Endymion
   (2026-12-25).
6. **Rain.** Streaks in three boxes round the camera. A drop has its place in the world, so rain has
   depth and slants as the ship sails into it. Where the ground faces up it shines with the sky and
   drops splash on it.
7. **Snow** (asked for around Glacia by Endymion, 2026-12-25; a first look in the test scene). The rain's drops become
   soft white flakes that sway as they fall, slower, thicker in the air and blown about more; the nearest are large
   and faint. What faces up is dusted white (roofs, decks, the tops of the islands), and far scenery fades into the
   snowfall. The pictures are the port's own: the game's snow effects are untouched. `snow_x`, `snow_z` and `snow_r` put it round one place
   on the world map; Glacia's way in, (2883, -4967), is the default, and `snow_r` 0 is everywhere.
   With storms adrift it snows round there by itself (`GlaciaSnow`: hard within 1,300, none beyond 2,600). In the game (Mac,
   2026-12-26, 6ea7d62f) it comes on evenly over the flight in, but Valua's storm stood black behind the ice, 4,600 off over the map's edge, and a storm's
   rain turned to thick snow within ten ticks. The rain gives over before the snow begins now, with no
   step in the light (e23434e3). Valua's storm faded with the snow there, too late: it filled the sky on the way in. It fades from 3,400 to 2,600 now, before the
   snow, but for a ship that comes straight from Valua, whose nearest corner is 2,900 off (567ceff9: gone by
   2,700, the first flakes at 2,240, no jump in 600 pictures, and even from Valua too). Before all that, in the game
   (Mac, 2026-12-26, 3c59f40e) no snow falls at Glacia, on the world map or inside. Ours turned the white ice outside a dull grey: the
   dusting was painted over it in the dark sky's own light. It is laid on in `in_weather` now, which knows the scene's colour, and never
   makes anything darker. None of the weather reaches the inside, which lies under the ice (0 pixels differ in me123c, 1a49cafa).

   What the falling snow lays over far land goes under the clouds on the world map (`snow_before`, in the composite's `in_weather`). As a pass of its own over the finished
   picture it knew nothing of the clouds: land that the Dark Rift's black hid stood out as flat grey shapes (45, 47, 53 before 8, 6, 10; Mac, 2026-12-27,
   1af96b30). The clouds alone (`SKIES_REAL_CLOUDS_DEBUG=3`) showed the shapes too, for that pass is drawn over the debug views as well.
   Gone by the rift (8, 7, 11 before 8, 7, 10; Mac, 1f083c50). From inside the pale wall that stops the ship at (2880, -2597) the ice still shows faintly through the cloud, as it did before: no snow falls there, so that is
   something else. Giving land the colour behind it where cloud hides nearly all of it (ebf29ec1) did not help and drew a hill out paler, so it is out again.
8. **Valua's darkness** (on with the weather, `SKIES_WEATHER="valua=0"` for none; asked for by Endymion, 2026-12-26). A storm that never
   lifts stands over Valua (`valua_x`, `valua_z`, `valua_r`), in the last storm's place. Its light is its own, the same
   by day and by night (`dark_at`, `storm_sky_in`), a furnace glow comes up under the cloud over the middle, and it lives
   by its lightning more than by rain. Its middle is that of Valua's land (objects 190 to 194: x -1,216 to 1,228, z 4,626 to 7,050), and it
   ends short of Sailors' Island (670, 2800), which has a clear sky in the game. The first run in the game (Mac, 2026-12-26, 3d6668ed) had it
   too wide, too dark near the land, whose gold and grey the game darkens itself (`in_weather` now leaves it be), and with a white band where
   the day showed at its far side. In the second (3c59f40e) the land had its colour, but the storm still hung over the island: `valua_r` came down to 2,200, and to 2,000 after the third.
   Seen from outside, the sea of cloud beyond the darkness lay in full daylight, a pale sheet under the black cloud (1a49cafa, from 2,500
   away); what a ray meets behind that darkness is dark now too (`dark_across`).
   The sky low behind it stayed light (17351cd3), a pale band between the far cloud's straight edge and the sea; it is dark there now as well
   (7a02a247, from Sailors' Island and from (-800, 3100)).
   The game makes Valua's sky with a flat dark roof and floor over the whole continent, twelve objects of the world map
   (`valua_sky_sheet`, src/game/field/map_cells.c), which among real clouds showed as slabs with straight edges. They are left out while
   this storm stands there; with real clouds alone they stay, as nothing else makes it dark (`skies_sky_sheet`). In the game with the storm
   in their place (Mac, 2026-12-26, f0d27f48) Valua is near black with a dull red glow, the land keeps its gold and grey, and nothing pops
   on the way there. The far rain beside it ended in an upright line, black against pale: its colour was taken at the middle of all the rain
   along a ray, which jumped out of the darkness where another storm stood far behind. Each part of the rain brings its own now, and the line is gone
   in the game (82bccdd1). Over the land a ray looks into the noise 339 times on average, against 321 in the middle of an ordinary
   storm and 133 in fair weather (test scene, 640x360), so it should cost about what a storm costs. It does: 14.0 and 14.4 ms
   a picture on the Mac at 1920x1080 (88faceea, ship held still, alone, two rounds), Sailors' Island 13.0 and 13.4, and the land with `valua=0` 8.5, near the screen's
   limit of 8.3. The storm overhead was 12.6 to 13.2 (243e47ef).
   Land in the fog is marched twice with weather, for what lies behind it. In a light fog, where little of that shows, the second march takes
   fewer steps now, down to under half, and below a twenty-fifth of fog there is none (`share_of_steps`): a tenth to a fifth fewer look-ups in views with land over
   a third of the picture, at most 11 of 255 levels different and under 5 nearly everywhere (test scene).
   On the Odin 3 that took 1.0 to 1.5 ms off a storm over the dense rocks (18.5 and 19.4 ms without it, 17.0 and 18.3 with it, 88faceea), where the whole second
   march costs 3.4. The other order, with the far march
   behind the stones at the same time as the sky's and the short one up to them after it, was tried (fa8ad8df), as a GPU marches neighbours in step. The pictures were the same to
   the bit and it was slower: on the Odin 3 a storm took 17.9 to 18.2 and 18.9 to 19.2 ms there and 1.4 ms more over the whole route, and on the Mac Valua's land
   13.6 and 14.6 ms against 12.6. Why is unknown. It is back as it was.
   The island's lighthouse beams are soft light under it (docs/real-clouds.md, "Beams of light").
9. **The Dark Rift from outside** (on with the weather but for a handheld, `SKIES_WEATHER="rift=0"` or `rift=1` to choose; asked for by Endymion, 2026-12-26): a wall of black, violet cloud
   that runs along the map, from the cloud sea up into a storm that stands over all of it. The first go was a round column over the
   ring where the ways in are, and Endymion said what was wrong with it: the rift is a wall, not a tornado. The disc's cell files agree. 32 of the 75
   cloud walls (900 to 931) have dark sheets and a barrier of their own type (3). One chain of them comes down from the north edge along the western lands
   to the ring and bends off to the southern land, about 18,000 units; another leaves the ring and goes round the world. The two swirls stand in the ring's sides.
   - The game loads the walls of the nine cells round the ship and hides them past 1,200 units. A wall of darkness should stand on the horizon, so its
     course is a line drawn by hand after a map of the walls, to 50 units (`DarkLine`, cloud_walls.cpp), made into a picture of distances for the whole world
     (`rift_line`). Up close the middle of the game's own sheets counts (`wall_away`), so the ship is stopped where the cloud is.
   - Where ships fly it is as thin as the pale walls. It leans out above and spreads below (`rift_spread`), and is thicker from afar, where the march's steps are
     long. From higher than 170 units up it ends below the ship (`rift_top`), for those who may fly over it. Its light is `rift_wall`'s billows and a violet glow deep inside, now here, now there (`rift_glow`).
   - Round each of the two swirls, the ways in, the wall opens as a funnel (`eye_*`, `eye2_*`: objects 935 and 933). `swirl` draws them in the march, in five
     sheets one behind the other, turning as the game's do, since the clouds behind the game's own covered them (Mac, 2026-12-26, eefda33c). The northern is white, the other dark blue. The funnel
     must end: as an endless cone it cut the wall away 5,000 units further north.
   - No rain falls from it, and the drifting storms give way to it. Inside (route 122) the game is left as it is.
   - Seen in the game (Mac, 2026-12-26, 5c2fb875): it stands from one edge of the picture to the other, and the ship is stopped where the cloud is. Faults found there and mended
     since in the test scene only: a flat black patch beside the eastern swirl (the ring's even black air hid the wall beyond a gap; now it drifts like smoke); a level line at the horizon
     (the rain's `behind` was cut off there); dots and teeth on far edges (now smoothed); a pale bank cut off upright half way to a dark wall (one map of distances for both kinds; now each has its own);
     dark clouds over a dark sea without a wall between them, 8,000 units off (it shows as far as its shade, `RiftSeen`); no shape from close by (billows lit by their slopes, spray at the foot).
     At a066c5b1 the wall stood whole behind the sea of cloud from (600, 3800), but a pale bank before it was still cut off upright (the top of whichever wall was nearest, one of them with its end
     sloped down: tops blend now, `make_map`) and grew out of nothing (it comes evenly now), and the level line was still there (the hundredth of light the march leaves, let through from the bright sea; at 71fb3f21 it still was, and the sun's glow is the rest: it begins at the horizon in one step, `with_sun`).
   - On the desktop (the Mac at 1920x1080, two rounds, with `drift` and its storms) it takes 16.1 and 17.9 ms a picture from afar and 15.1 and 15.9 along the wall (243e47ef); 23.6 to 25.2 at 9c41d770.
     2.0 and 2.8 ms of that were a search for the rain of the rift's own storm, which never showed: gone since, with no pixel changed in the test scene.
   - What it costs: on the Odin 3 it took 31.1 ms a picture with the storms far off, 13.9 without the rift (2b93b7f2), with the black band across the view and the game's pale walls before it as banks too, which `rift` turns on. No light is marched toward the sun in it any more, how
     dark a place is gets looked up only where there is cloud, and a handheld takes longer steps in the wall. It then took 25.4 and 24.9 (e4961785): still too much for a handheld. From where neither is in sight it is not timed.
   - Test pictures: `tools/scene/clouds/jobs/rift.json`. Looking down on two walls one behind the other, a thin pale line runs between them.
   In the snow round Glacia it isn't there until the ship is within 900 units of its line, all of it from 500 (`hidden` in weather.cpp), and then the snow hides what is farther than some
   700 to 2,000 units (`snowed_in`): it passes 900 units behind Glacia, whose sky and sea were near black by day on a computer and grey on a handheld, which has no rift (Mac, 2026-12-26, 28465818).
   With `snowed_in` alone the march there took 47 ms, 39 before and 15.5 without a rift (Mac, 2560x1440, 600 lines). Where it fades it is
   marched as thick as ever and its finished picture fades (`black_part`): made of thinner cloud it let each ray run to its end, 78 ms (17b7fac5). It goes over the first 700 units of the snow, some 4 s of flight
   (in 1.4 s it looked as if a light were turned up: fc8893d9). In the game 10 to 90 percent of the change of light takes 2.8 s on the way in from the north-east and 3.7 s from Glacia's ice toward the rift,
   with no step in either (Mac, 1af96b30 and 36bb65d0).
10. **Heat round Nasr** (`heat`, `heat_x`, `heat_z`, `heat_r`; asked for by Endymion, 2026-12-26). Far land and the sea of cloud waver low over the
   horizon as if seen through hot air, and gold dust hangs in it (`shimmer`, `hot_air`, real_clouds.cpp). The composite looks its scene up a few pixels to
   the side; the waves hang on the direction one looks in, so they rise and don't slide as the camera turns. Nothing nearer than 160 units moves, and a near thing's edge is not
   dragged into the air round it. None under a closed sky. Seen in the game (e2714016) it was only a warm haze under a grey sky, so (not yet seen there): the shimmer is stronger, flat sand
   far off shows the sky in pools as a mirage does, all of the picture is a little warmer, the sky has few clouds, and the storms that drift thin out before they
   reach the desert. In the game (526f477e) the pools read as water and the far cliffs ripple, but the sky was still heavy: that was the storm over the Dark Rift, which
   builds up for 2,600 units to either side. Over the desert it keeps to the wall now (`storm_at`), and the pools end farther from the ship. The sky was no clearer (382e2858), as the wall itself
   fills it to the west; the gold dust stands higher before it now, and the wall keeps behind the cliffs (not yet seen). The haze that swells and goes there is the game's own: it is there without
   weather and without real clouds (Mac, 2026-12-26). With no heat the pictures are the same to the byte (test scene). The place, (-2600, 2800), is
   between Nasrad (-3264, 3652) and Maramba (-1777, 1953).
11. **Leaves on the wind round Ixa'taka** (`leaves=1`, off: Endymion set them aside, 2026-12-26; `leaves`, `leaves_x`, `leaves_z`, `leaves_r`; asked for by Endymion, 2026-12-26). The rain's boxes with few, large
   things in them: green, yellow and red-brown leaves that ride the wind in loops, tumble and catch the sky's light. Rain beats them down. World map only. Drawn in the test scene; not yet
   seen in the game. The game itself has none (five places round Ixa'taka looked at, Mac, 2026-12-26).
12. **The tornadoes on the way to Ixa'taka** (`twisters`, 0 for the game's own; asked for by Endymion, 2026-12-26). The game has ten, blue funnels from -150 to 150 with a flat lid:
   `fldGeneral` objects 5100 to 5109 of the files of cells 2,2 and 2,3 in some versions of the map, with skirts (5110 to 5119) and wisps (5120 to 5128) round them. With the weather
   on those are left out (`skies_weather_twister`) and pipes of cloud stand in their places, read from the loaded cells (`skies_far_land_twisters`): from the sea of cloud up into a
   storm of their own (`ceiling`), bent and swaying, narrow at the waist, with bands that wind up round them and a white foot (`march_twisters`, real_clouds.cpp). They have a
   touch of the game's blue in the storm's grey. The first version, seen in the game (f9c09c8d), stood like twisted cloth: one flat blue, hard edges and a thin splash for a foot. So
   the skin is torn into shreds that thin out toward the edge, and the foot spreads. Its collisions are as they were. They need the far land; without it the game's own stay. Without a tornado
   near, no picture changes (test scene). The torn ones were seen in the game (fbaada1a) and Endymion likes them; the finer threads close by came after.

**Land from far off.** The game hides the world map's land in fog from 420 to 1,280 units and draws none beyond 1,200, ten seconds of
flying. Under clouds that are seen for tens of thousands, every island came out of nothing close by. With the weather on, two things change:

- What the map's tasks draw at a far plane of 1,200 is drawn as far as the land is there, and the fog stretches with it (`skies_weather_far`,
  `skies_weather_sight`). The game always has the ship's cell and its eight neighbours, so that is 2,400 units (`sight`, times the game's 1,200).
  A ship on a route, which the game holds still beyond 1,200, is drawn where it waits; it still does not move, sound or start a script sooner.
- `src/features/worldmap/far_land.c` loads the 16 cells round those and draws their islands (`fldIsland`, `fldbaseIsland`) by the same calls as
  the game's own tasks, out to `land` (4,700; 3,600 on a handheld) units. Nothing of the game's is spawned for them, so nothing there moves, sounds, collides or draws a
  random number. The ring loads behind the map's fade, then a file at a time as the ship crosses a cell; the copy of a cell
  the game is loading stays until the game draws its own. It gives way when the texture cache (1,024 places) or the heap is short, and the
  sight then stays at the game's own cells.

- The texture cache knows a picture by its name, and 26 of the cell files' 793 names stand for pictures of different sizes in different cells.
  The first one loaded was drawn everywhere, so the ground by the ship was blurred by a far cell's (Mac, 2026-12-26). A name that is taken by a smaller picture
  is changed, and a smaller picture takes the name of a larger one that is there (cell 44's own ground is the small one of its name), as its file is loaded, while there are far cells (`name_apart`, texture_cache.c).

- Near Glacia, once the snow had put the Dark Rift out (its strength is 0 there), three tornadoes that stood behind a pale cloud wall jumped in front of it
  within two ticks (3018 to 3020 of a flight in along the ice; seen by Endymion in the trailer, 2026-12-27, 9655390a). The banks were then marched after the tornadoes and so
  lay behind whatever these had drawn. They are marched first there too now, as beside the rift, and a tornado ends at the bank. In the test scene (three
  tornadoes behind a bank, no rift) the funnels stood whole before it, and now show over its top as they do with a rift; every other job there is the same to the pixel.
- Land the fog had all but hidden stood in the tornadoes' storm as a flat shape with a hard edge, 6 % darker than the sky (Mac, 2026-12-26, 6db4a296: 88, 100, 116 before 96, 107, 125). In a storm
  land is held to 0.94 of what lies behind it, so that a coast tells from the fog; that held up to the last of the fog, where land goes to the sky's own colour at once. It now ends as the fog
  and the rain and cloud before the land close, from 0.55 to 0.86 of all they hide (`most` in the composite). By the fog alone the shapes were still there (381f5081); now they are gone, at four times the contrast too (Mac, 17b7fac5).
- That limit let go between 0.45 and 0.12 of fog, and under a storm's cloud between 0.11 and 0.06. Before the Dark Rift's black an island so went from a dark outline
  to a lit rock in 4 seconds of flying, though its fog thinned evenly (0.35 to 0.06 in 150 ticks), and Endymion took it for pop-in (the weather trailer's cloud wall shot,
  Mac, 2026-12-27, 9655390a, ticks 2670 to 2820). It lets go from 0.85 to 0.10 now, and under a storm's cloud from 0.45 to 0.06 but for what is more than 3,000 to 4,200 units off. Not yet seen in the game.
- Land in the fog stood as pale flat shapes near the horizon in a storm (Mac, 2026-12-26). It wasn't the fog's colour (a frame has one) nor how much fog the
  normals tell (it agrees with the distance; `SKIES_REAL_CLOUDS_DEBUG=8`). Two things made it. The land was lit as by the sky at the ship, and the rain before it is left out of a look that ends at a wall
  of the Dark Rift. So what is seen of land in the fog is no brighter than a shade under all there is along the same look (`composed`), which cured the big land. Glacia's white
  ice, about 4,800 units off, has only a tenth of fog, but the storm's rain covers most of it: the same goes for what a storm covers mostly, however light the fog (not yet seen in the game).

On a handheld a storm over the ship brings that down to 1,800 (`storm_land`), with the fog. On the Odin 3 under `--weather=storm`, the leg from (1510, 1520) to
(1290, 1210) through the dense rocks fell to 34 pictures a second, every tick 2 to 6 ms late, and stayed at 60 with `land=0` (d9c79465): 430 to 840 more draws a tick.
At 2,400 the first half of that leg held 58 to 59, but not the second (41, with 240 draws more than without far land: 9fcd6de0). `land=0` is no way out: the game's own cells end 2,400 units
from the ship, which at the sides of a wide picture is a depth of only 1,700, where the fog hides only half and land would come out of nothing. At 1,800 the fog hides five sixths of it there.
  With 1,800 and the rocks' thinner small stones (377a8c23) it holds: 60.1 and 59.9 pictures a second in the first half (ticks 3100 to 3160), 59.5 and 59.0 in the second (4660 to 4780), the clouds
  eased to 120 lines. The GPU is busy 97 to 99 % of the time there, so there is no room for anything more on it.
  The game's fog is solid at 1,280 units and its land ends at 1,200, so on the way out of the storm the cut showed as a jagged edge, 4 levels of 255 darker than the fog (Mac, 2026-12-26,
  63ff30d6, tick 3097). Under a storm the fog now is solid at the cut itself, and the edge is gone (Mac, 381f5081).

Rock fields, fish, ships and discoveries of the far cells are not drawn. `SKIES_WEATHER=land=0` leaves the far cells out, `sight=1` is the game's range.
Not yet seen in the game.

With `--fps`, every picture between ticks has its own moment of the rain; lightning holds its
brightness for a whole tick.

## What it costs

On the Odin 3 (the rocks' flight over the world map, 1920x1080, `--fps 60`, clouds, god rays and rocks on; 2026-12-26,
1a49cafa) a picture took 15.2 ms without weather, 36.6 with `storm` and 39.5 with `drift`, though no storm stood over the
ship: about 18 ms were the taller slab every ray marched wherever the storms were, about 3 the curtains of rain far off, and
1 the rain itself. Since then a ray that passes far from every storm marches the fair clouds' own slab and looks for no
curtains (`storm_near`), a cloud no sun reaches asks for none, and a handheld strides further inside a storm (`brisk`). On the
desktop the picture stays as it was. The Odin 3 then took 14.4 without weather, 27.6 with
`storm` and 31.8 with `drift` (f4b9ead6). Counted in the test scene, a ray of the handheld's march still made 175 look-ups of the noise in a sky with one far storm, against 67
without weather: the rags of a storm's underside were looked up in clear air too, where they change nothing, and the empty part of the tall slab was looked up at every step. Now
it is 75, a storm near by 140 (206 before) and one overhead 149 (183), with every pixel the same on the desktop. A handheld takes the curtains in 16 steps, not 26. Longer steps
in the cloud, or fewer halvings where a ray enters it, would save another tenth, but showed as ripples. Timed on the Odin 3 (fa0f72e7): 18.0 ms with the storms far off (`level=0`; 30.0 before), 26.1 with
`drift`, and 29.5 with `storm` at 240 lines, 25.2 at 200, 22.1 at 180, which looks the same but for a little softness at twice the size. Along the whole flight (e4961785) that was not enough:

| Lines | `storm`: ms, pictures a second, time at 30 | `drift`: the same |
|---|---|---|
| 180 | 17.2, 40, 64% | 17.7, 34, 87% |
| 160 | 16.3, 51, 27% | 16.0, 44, 51% |
| 140 | 15.2, 55, 15% | 15.2, 53, 22% |

At normal size the stills look the same, so with weather a handheld marches 140. What is left are stretches where storms stand all along the
horizon: 18.6 to 18.8 ms at 140 lines, of which the storms' cloud is 5.4 to 7.3 and their curtains 0.5 (Odin 3, e4961785). More than half of
that cloud's look-ups were its way to the sun, each step of which looked up the rags of the underside again; now a light ray takes the rags
where it starts (on the desktop too, 0.14% of full scale off on average), and a handheld's short steps past the edge of a storm more than 3,500 away are half as
long again. In the test scene a ray toward far storms makes 100 look-ups, 135 before, against 77 in a fair sky. Timed on 5f924843: `drift` shows
60 pictures a second along the whole flight in two flights of two, 12.3 ms on average and 14.4 and 16.3 in those stretches; `storm`, overhead all the way, 55 to
58 with two or three drops, at 13.1 to 13.7, the worst of them in the dense rock field, which is dearest in fair weather too. `level` does nothing with `drift`: `--weather=storm`
with `level=0` is the march without a storm.

The tornadoes' storm brought that down again: in view of it, from (1348, 1270), a held ship showed 49 pictures a second with the governor off, 60 with `twisters=0`
(f8a8adc1); a forced picture took 20.9 ms, 17.2 without the storm and 15.0 without the far land too. In the test scene a ray made 125 look-ups there against 70 in a fair sky, and 144
between the tornadoes. Now it is 105 and 117: a look that misses the storm marches past it for less (nothing builds up round it), a handheld takes longer steps in the pipes and
two steps to the sun, not four, inside a storm's cloud, and their fine heaps are looked up only where they show. Longer strides through the cloud would save a tenth more and showed ripples again. On a handheld the far
land ends at 3,600 units, not 4,700. The flight past the tornadoes then held 60 (ce7029d3; 43 before), and the two dearest places known, both with the storm in view
over the dense rocks, took 19.4 and 21.8 ms: (1348, 1270) and (1469, 1482). A handheld's march without the code of what it never shows (`Lean`,
[real-clouds.md](real-clouds.md)) took 1 ms off both (0a503133). Where that isn't enough, the march gives up lines before a picture is dropped (`ease_clouds`, [fps.md](fps.md)):
each line is some 0.08 ms, and 100 lines look like 140 at normal size but for the thinnest wisps. With that, and the coarser far stones ([rocks.md](rocks.md)), 4aaff45b holds 60 in both places
and on the moving flight past them, where it was 31 and 44 before:

| Odin 3, 1920x1080, `--fps 60`, `drift`, clouds, god rays, rocks | Pictures a second | Late |
|---|---|---|
| Held a minute at (1348, 1270) | 58.8 | 3 of 3,532 |
| Held a minute at (1469, 1482) | 59.5 | 7 of 3,572 |
| The flight, a minute, twice | 59.5, 59.8 | 16 of 3,611, 9 of 3,632 |
| Past the tornadoes | 60.1 | none |

No picture a tick was dropped. The held places went between 140 lines and 120, seven times in the minute and later each time; the flight touched 100. In a recording the
changes don't show. A forced picture takes 17.8 and 17.9 ms at 140 lines, 15.3 and 15.2 at 100.

On the desktop (the Mac at 1920x1080, ship still, two rounds, 243e47ef): `storm` 13.2 and 12.6 ms, `rain` 16.8 and 15.2, `snow` 15.8 and 15.1, against about 8.3 without
weather, which is the screen's own limit. Snow and rain are dearer than a full storm for their half-closed clouds, in which a ray goes on much further (22.3 and 20.4
before the light rays kept their rags; the flakes and the dusting cost under 1 ms each).

The wet, the lightning and the rain are drawn with a shader each (`Sort`, 2026-12-30, 593ce5af). One drew them all, with the snow and the leaves, and a wet pixel or a drop paid for the rest of its code. Snow and
leaves keep it, and it draws everything until the others are built. The bolts' pieces are drawn only while there is a bolt. With the sun shafts' own ([god-rays.md](god-rays.md)) that took a picture on foot in the
rain from 17.53 to 16.55 ms on an Odin 2 and from 7.17 to 7.00 on an Odin 3.

## Flashing light

A strike flashes twice at most, 0.16 to 0.30 s apart, and strikes are seconds apart, though two can
overlap. The launcher's row says there are flashes. `SKIES_WEATHER="flash=0"` turns lightning's light off.

## Tuning

`SKIES_WEATHER="name=value,..."` overrides any tunable (the table in the source). The useful ones:
`level` (the storm everywhere, 0 to 1), `at_x`, `at_z`, `radius` (one storm, at that place on the world
map), `every` (seconds between strikes), `bolts` (the share that leave the cloud), `flash`, `rain`,
`drops`, `box` and `box_foot` (the rain's scale on the world map and on foot), `alpha`, `splash`, `wet`, `sun` (the sun breaking through),
`snow` (how hard it snows, 0 to 1), `valua` and `rift` (0 to 1).
For a filmed shot on the world map, `go_x` and `go_z` move that one storm (map units a second, from when the map
came up), and `bolt_at`, `bolt_x`, `bolt_z` send one bolt down at a chosen moment and place, with `every=0` for no
others. These seconds are the weather's, which last two of the player's. A storm over the Little Jack in nine seconds,
then a bolt close behind it (Mac, 2026-12-25, 5c44acd3, a save beside it): `--weather=drift` with
`level=0,radius=4000,at_x=18970,at_z=-2735,go_x=-1489.9,go_z=371.7,every=0,bolt_at=9.7,bolt_x=3268,bolt_z=1182`.
`SKIES_WEATHER_TRACE=1` logs every tick's storm and strikes.
A second of these settings is 60 of the game's pictures (`skies_vi_frames`), which is two seconds where the game draws 30 of them. All looks were chosen at that speed, so it stays.

## Where it stands

- The shaders were first tried over a made-up frame (a browser's WebGPU on a software GPU). With no
  weather in the uniforms the clouds' two test pictures were the same pixels before and after the change.
- On the Mac (2026-12-25, 548f003f with 148e55be) it built with no change and ran: a storm, a bolt
  and rain on the world map, and rain at the right scale against people on foot. With the flag off six
  world-map pictures were within one level of 255 of the build before it.
- Its first pictures showed faults that the made-up frame could be made to show too, from the same
  camera and a low sun, and which are fixed there but not yet looked at in the game: a low sun lit the
  storm's underside in white scraps (its light ray left the slab at once, so nothing shaded it); the
  underside had flat plates and a cut-off base (its unevenness was clamped, and hung below the slab);
  bolts ended in a blunt stub with ticks at their joints; a dim scene went black.
- It rained in rooms with a sky in their windows: 185 of the disc's 254 scenes rain with `storm`, and some twenty of those are indoors, most aboard the
  Delphinus (Mac, 2026-12-30, edb41120). No one model tells such a scene from a deck, so whole scenes are listed (`indoor_scenes`,
  real_clouds.cpp), and cabins of cutscenes that go outside as well by a model that holds the camera (`rooms`). In both the room is left as
  the game draws it, and the storm keeps the sky (`weather.y` 2): made calm with the room, the windows showed a flat grey one (6f174819).
  The Albatross right after the intro (me032a) was missed until 2.2: it has no deck, and its cabin, hold and bridge are now the same to 1 of 255
  as without weather, but for the windows (Mac, 2026-12-31, 54c889ca).
  Its round looked at each scene where it opens. The later Little Jack (me033a: its bridge and the room below) and the bridges of me247a, before and
  after the Draco (Vigoro's, Belleza's, the Delphinus's), share a scene with open decks and have a row each in `rooms`, traced on every tick:
  the switch falls on the cut, and the open shots are the same to the pixel as before (Mac, 2026-12-31, on 5c389d05). So has
  Gregorio's bridge in the flashback of me242a (f8149ebb). The houses of
  towns share a scene with their streets, and there the camera mostly stays out in the street: the game takes the front wall away once somebody is in.
  It knows when: a front (map objects of kind `house`) and a doorway (`housein1`, `housein2`) each rest in one state while the player is in the
  house, so all of them are dry by that (`skies_player_indoors`), from a tick after the wall has gone. Horteka's houses and the lodge
  on Crescent Isle have only the doorway. Rooms with neither have a row: Sailors' Island's lighthouse, the cabins on Crescent Isle, the tank in
  Esperanza, the bedroom of Lower Valua's inn in the night's scene, the Delphinus's corridor below deck (me034b, me034e, me035b), Gordo's
  cabin (me216a). In nine maps all 663 pictures inside are dry and all 1,151 outside as before; in the other towns every house
  the explorer entered was (Mac, 2026-12-31, on 96b6cf99). What shows of the street past a missing wall is dry too, and so is the ledge outside
  Horteka's upper room, which the game counts as the house.
- It rained in the sewers under Lower Valua (me106a; a player's report, itsendymion/skies-eternal#7). The tunnel is one model of radius
  3,224.9, and it passed for the sky once the camera was within half of that of its middle: dry at its default entrance (2,922.6 away), rain
  on the way in from the Catacombs' room (884.9 away at tick 1200; Mac, 2.3.0, 2027-01-01). Both scenes have a row in `indoor_scenes`; me106b, the
  Coliseum, is open.
- It rained in the roofed station of Lower Valua (me005b). Nothing of it is drawn there alone, and the camera hangs back outside its door at times, so it
  goes by where the player stands (`places`), and for the way out also by the camera (`rooms`). There the storm goes and comes over 20 ticks
  (`shelter`): at once, the picture jumped between bright and dark on a walk through the door (Mac, 2027-01-01).
- The far bank behind Upper Valua's square (me107a, radius 3,114.8) went in a storm on the way into the square: within half its radius of its middle it passed for the
  sky, whose see-through parts are left out. It and the rock face behind the houses (3,214.9) are in `halls` (Mac, 2027-01-01). Its lower edge, which the game hides in black,
  was a hard line before the pale clouds. Its lowest vertices now have no alpha while the clouds are drawn, as its top row has in the game, so it fades
  into them (`skies_real_clouds_fade_foot`).
- A battle on a ship's deck stayed dry: its stage has a backdrop the clouds don't take for a sky (`sky draws 0`),
  and the rain waited for one. A battle now rains when the field or world map it began on showed its sky, and
  keeps the weather it began in; its own backdrop stays, darkened. Seen
  raining on the Delphinus's deck; an indoor battle stayed dry (Mac, 2026-12-25, 383254af).
- A spell in such a battle can fade the stage away and put its own surroundings there, and it rained in those, with the storm's sky over their upper
  edge (Sacri Crystal, tick 3454 of a test that jumped into the Rokwyrm fight from the world map, in 2.2.0 and c456e53e on the Mac and the Odin 3, 2026-12-31). The stage's models say
  each tick whether they are wholly faded (`skies_battle_stage`, look_hooks.h); while all are, the weather and the clouds keep out as indoors. That alone stopped the rain on the right ticks
  but left three faults, for a model of the surroundings (radius 1,210.7, round the camera) counted as a sky: the storm's sky over their edge, all over the picture for the black tick after
  them, and the hall far darker than before the spell (mean 13.3 for 36.6 forty ticks on), most likely from a sky's colour measured in the dark surroundings. No model is a sky while the stage is away. Then the spell
  looks as with Weather off, but for the edge of its name plate (0.18% of the picture, at most 20 of 255), and the hall as before it (Odin 3, 831f85ac and the same with that). At 60 fps the first
  picture back in the hall, half way between ticks, has less gloom than those round it. A battle that begins in a room with a sky in its windows no longer counts as begun under it (read from the code, not seen in a run).
- In such a battle the clouds painted over what stands before the open sky without writing depth: Alpha Storm's flames, a flame swing, a potion's light
  (Windows and Mac, 2026-12-31, d08f1503; 2.3.0 has no weather in battles for that). The 2.0 scene now keeps those items back in a battle under an open sky and
  draws them after the clouds (`skies_effects_wait`; `draws_over_clouds` and `skies_scene_draw_late` in scene.c), and so do the sorted lists that write
  no depth (`skies_list_over_clouds`). Told by what the game asks for: no depth writes, by the draw's own flags or the depth mode it is drawn under. The other lists are played before
  the clouds: with the clouds before them all, hair, blades and gratings stayed as bright as by day, and a sheet of the painted sky stood in the storm (Mac, 2026-12-31, e6e6efd8,
  the Tenkou fight). What the game draws before its sky stays under it: a potion's rings in the tick its spell begins (tick 2520). Order of draws read at five ticks of that fight.
  With `SKIES_SCENE=0` nothing is kept back, and the flames are lost as before.
- The world map's mist strips (`fld_sfilter_task`) are drawn on the screen after the clouds' pass, so a storm
  left them white; a kind 0 one is the white of a bank the ship is in (average colour (150, 156, 165) with it,
  (92, 103, 119) without). `skies_mist_shade` (look_hooks.h) darkens every kind as it is drawn: (100, 105, 114) (Mac,
  2026-12-25, 577355da). The bank's puffs (`footprint_quad_task`) stayed white and made the picture's brightness jump
  by up to 44 of 255; the same shade darkens them, and the largest jump is 9.6 (8.0 with the weather off; ce2dcb06).
- The lit tops of the cloud sea under a storm showed rows of dots (c42366c0), the march's jitter, and thin cloud before the
  sun blocky steps: few steps fall in either. With weather the march's samples are now smoothed as a handheld's always are (`SmoothShader`), but
  for the banks of the cloud walls and the rift, which would lose their billows. Seen in the test scene only.
- The opening's chest room (route 101) was 7% brighter in a storm, and the battle in it up to 5% (Mac, 2026-12-26, 7a02a247), though no sky shows there
  and the clouds are not drawn. The weather still counted as overhead, which the god rays and the mist ask about. A scene that draws no sky
  now counts as indoors: no pixel differs in four pictures of it (Mac, fa0f72e7).
- In the trailer's shot past Sailors' Island a flat grey slab with an upright edge stood before the cloud sea under the storm (c18d2da8 to 5c2fb875). It is the rock behind the island
  (object 421, 900 units off, found by leaving out the objects ahead one at a time). The game draws it well, 0.8 to 0.9 of it lost in the fog, and the composite put the clouds
  behind it in the fog's place, under the rain before it. With `shafts=0` the slab was gone. The curtains of rain are laid over a ray as a whole and hazed by its mean distance: before a rock near by they
  stay dark, and before the far sea they turn pale. So a ray cut in two at the rock was darker (95) than the one beside it (156). In weather the fog now gives way to the whole ray as it is without the scenery, not to the part
  behind it. The rain was also marched too far: the rock is drawn under a far plane of 1,200, and its depth read 3,450 units under the 60,000 the clouds use. With the clouds drawn,
  the world map has one far plane for all it draws (`skies_depth_far`). That gets rid of the slab in the game (Mac, 2026-12-26, 21987750), but what the old far plane cut off is drawn
  then, all fog: it stopped a bolt short in the air and left pale shapes of its own fog colour. So on the world map what the fog hides wholly counts as open sky (`distance_seen`, `lost_in`). The same outline showed round a far island in the test scene, and is gone there; not seen in the game yet. (Suspected before that, wrongly: Valua's land, and `shape_in_fog`, which is off on the
  world map since.)
- The village's high white streaks (me002a) were a painted layer of its backdrop (radius 2,472) in the list of
  see-through draws, which also comes after the pass. With `--weather`, on foot, a backdrop's see-through layers
  are left out (`skies_real_clouds_hides`): the real clouds take their place. Seen without them at 577355da.
- The opening (route 201) stayed clear: its scenes' sky is drawn by `chunk_cpu_draw_model_lit_bank1`, which
  never asked whether a model was a backdrop. With `--weather` it does. Its first battle's sky is drawn by
  `chunk_cpu_draw_model_effect`; the battle rains because the scene before it showed a sky, under its own sky, dimmed. Seen at 577355da.
  The moon stood in front of the storm, and some 80 small painted clouds behind Fina's ship stayed pale
  (`chunk_cpu_draw_model_effect`): they don't hold the camera, so the sky test passed them by, and neither distance nor
  size tells them from the ships. `painted_on_sky` in real_clouds.cpp lists them by route and radius. The moon then
  went behind the storm (Mac, 2026-12-25, e3db2eb9), but the painted clouds became flat dark blue patches (21, 21, 61)
  cut into it: they are see-through, so they are drawn after the storm, and at the far plane they most likely take
  the fog's whole colour. They are now left out while there is weather, and gone at frame 5000 (Mac, 2026-12-25, 5c44acd3).
- Vyse's introduction in the opening turned yellow-green in a storm. `fullscreen_quad_effect_task` adds a warm glow over the
  whole picture, corners (50, 50, 30), black, (150, 150, 100) and black, after the clouds' pass; with it hidden the storm
  went from (119, 124, 118) to (38, 43, 51) (Mac, 2026-12-25). `skies_weather_glow` dims such a glow by the storm: an
  untextured quad that is black at some corners and light at others, so flashes and fades stay. The scene is bluish again (Mac, 2026-12-25, 5c44acd3).
- Facing away from a lone storm, its rain hung in fair sky with no cloud over it (Mac, 2026-12-25, 63789fa5): the cloud of
  the storm's image round the world was faded out by distance, its rain was not. `storm_seen` now fades cloud, rain and
  shadow alike, and rain hides more of the fair clouds far behind it, which stood as a pale strip under the storm. Both
  gone in the game (Mac, 2026-12-25, 2e7a9fd3).
- Around frames 4400 and 7300 of the opening a storm showed only through ragged holes in a blue sky. That sky is a ring
  of pieces of radius 1,697, 3,394 and 3,693, and the ones that don't hold the camera counted as scenery; the first fix
  took only the two large sizes, and the piece in the way was a 1,697 one. In route 201 anything of radius 1,500 or more
  now counts as sky. Both moments were storm all over with that (Mac, 2026-12-25, on 63789fa5), and no ship was missing in 23
  pictures.
- It rained inside the bridge of Alfonso's ship, and the storm darkened it (39 against 55 on average at frame 3520; Mac,
  2026-12-25, 416d92c3): the scene draws its sky behind the walls. A model that is drawn only there now marks the room
  (`rooms` in real_clouds.cpp), which stops the rain and the gloom but leaves the sky outside stormy: dry in 28 pictures, and at 3520 as bright as with
  weather off (ee393b91).
- Known and left for now: Fina's ship crosses the moon at 2400 to 2560 above the storm's underside, seen from straight below,
  so the cloud hides it; in the opening the storm's clouds cover the searchlights of Alfonso's ship, which are light added
  to the sky before the clouds are drawn; and flat patches of the game's own sky show for a second at 7774 to 7800, in a
  fade from white.
- Round frames 2820, 2840 and 7440 to 7500 of the opening the cloud sea stood on its side and the rain fell sideways: a
  camera that looks straight up or down has its up along a horizontal axis, and 30 such frames turned the world's up
  (`update_sun` in god_rays.cpp; the log's "world up -z" from 1483 to 2841 and 7345 to 7501; Mac, 2026-12-25, 416d92c3).
  The opening is now Y-up by its route, and elsewhere a view along a known up is no sign of another: level at all those
  frames (6918dcd1). The turn had also measured the clouds' height anew, by luck, at a cut to a set near 4,950 up; without
  it the storm at 2400 to 2860 was one flat grey. A cut in the opening that changes the camera's height by 2,500 or more
  now does that: the storm is back in every outdoor shot from 2400 to 7140 (f7ee9209). Its sets stand at about -2,990 (the
  bridge), 0 and 4,950, and a camera stays within 420 of its set.
- At frame 3200 of the opening a flat blue-grey block with straight edges stood where Alfonso's ship hangs. The ship's hull
  (radius 1,037) counted as a sky backdrop while the camera, 504 units from its centre, was well inside its sphere, so it went
  to the far plane and the clouds covered it (found by hiding one set of pieces after another, Mac, 2026-12-25, 2e7a9fd3). A
  backdrop is now 1,200 or more, up from 1,000. With weather off no pixel of frames 3190 to 3210 changes (416d92c3 against 2e7a9fd3): the hull was only lost in a storm.
- The ship was faint in the frames after that, though it is 284 to 1,092 units away: the scene's fog (exponential, start -1,641.5,
  end 7,924.4, colour 10,10,50) covers about two thirds of it, and the clouds' fog fill put pale storm cloud in that
  share where the game had dark navy. In a storm, near scenery now keeps up to 65% of a fog colour darker than the clouds
  (`shape_in_fog`). At 3200 to 3300 the hull is now a dark shape at half the cloud's brightness, its windows lit
  (Mac, 2026-12-25, 89bdce23: hull 22,25,51 beside cloud 43,51,62; 36,42,56 before).
- A lone storm looked dropped into the fair sky: white clouds met it with no grey between, and one showed as a
  white patch on it; from under it, the fair clouds beyond stayed white with cut edges. The build-up round a storm
  (`BuildUp`, `storm_at`) and a veil over what lies beyond it are the answer to that, in the game the white patch went grey and no hard edge is left (Mac, 2026-12-25, ae4646aa). The
  storm's own cloud is unchanged: Endymion likes it as it is (2026-12-25). With no weather in the uniforms the test scene's two pictures stay the same pixels.
- That build showed pale blue specks in a lone storm's towers: the sky, through cloud the ray never reached. Its steps
  are short in a storm, the build-up made more of its way stormy, and it had only 95 of them. It now has three times as many to
  reach the end of its slab with, and a storm's second image, which the world's wrap puts 14,400 or 16,800 units on, is left out.
  The towers are solid at 5c44acd3 (Mac, 2026-12-25); zoomed in, the storm's lower edge still has a fine dotted fringe.
- With the flag off, 47 of 50 pictures of the world map, the village, a deck battle and the opening were the same at
  577355da as at ff3e7232, and three differed by one or two pixels.
