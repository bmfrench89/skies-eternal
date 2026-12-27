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
draw first, so the rays still go over them. Replacing the god rays' own cloud layer, so
the rays break through real clouds, is not done yet.

At the post pass ([cel-shading.md](cel-shading.md)) the order is clouds, the night's stars
(`--day-night`), god rays, bloom, ink: the clouds paint over open sky, so the stars go
over them. With `--fps` the clouds march again in every picture drawn between ticks, over
that picture's scene, from a camera blended between the last two ticks' as the scenery's
is (`place_camera`); drawn from the tick's camera alone they held still between ticks and
jumped at each one. In a slow settle of the camera they still step at 30 (the pictures
between ticks change a tenth as much as the scenery's); not traced yet.

With `--day-night` the clouds' sun is day and night's: light 0's heading, which the clock
turns, so by day the sun and its shafts stand where the clock puts them. The sunlight on
the clouds fades with the sun (`skies_day_night_daylight`) to a moonlit 0.3 at night. The clock's sun direction and colour,
and stars that show between real clouds (the stars' mask takes the clouds' sky gradient for
cloud), are step 3 of the development notes.

## How it works

1. **Find the sky.** The game's sky is a few big models round the camera, drawn through
   chunk_cpu_draw_model_plain ([docs/game/skies.md](game/skies.md)), which tells the clouds when
   such a model draws and passes its bounding sphere; a model whose sphere holds the
   camera well inside, and is at least 1,000 units in radius, is a backdrop (an interior's
   walls hold the camera too, and are a few hundred units at most). Its draws, and the 2D quad each frame starts with,
   are loaded at the far plane by narrowing the game's viewport's depth range
   (the GXSetViewport adapters). After the 3D scene, a pixel at the far plane is open sky.
   Only a draw with a depth range or mode of its own loads one, and the game's is put back after it and at both ends of a
   display list being recorded (`skies_real_clouds_recording`); Valua's flat dark sky, twelve sheets that write depth in
   the game, writes none (`skies_sky_sheet`).
   On the world map the game's sorted lists come before the clouds, which paint over open sky and what stood before
   it without depth: the ship's engine plumes and wing-tip streaks. Near lists recorded without depth writes wait, and
   are played right after the clouds (`skies_late_lists_draw`).
2. **March.** At half the frame's size, a compute pass marches each pixel's ray through
   two slabs: a deck (the sea of clouds) and a cumulus layer above, fixed in the world
   and stopping at the scene's depth. The game draws one frame with cameras that differ only in
   how far they see (1,200 to 60,000 on the world map), so the depth is read back with the
   farthest-seeing one that wrote any, not the last one loaded: that was the 1,200 one for six
   pictures at a time, and the swirl low in the clouds showed as a flat grey sheet (2026-12-23).
   Density is the Nubis recipe (Perlin-Worley shape,
   coverage map, height profile, Worley erosion); light is Beer's law toward the god
   rays' sun, a two-lobe phase function, three octaves of multiple scattering and ambient
   from the sky's colour. Far cloud fades to the sky's colour.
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

## Tuning

`SKIES_REAL_CLOUDS="name=value,..."` overrides any tunable (the table in the source):
the slabs (`deck_base`, `deck_top`, `cu_base`, `cu_top`, with `_cover` and `_density`),
noise periods (`shape`, `detail`, `weather`), `wind`, march `steps` and `light_steps`,
`reach`, `haze`, `sun`, `ambient`, `res` (the march's fraction of the frame), `unit` (on
foot, world units per scene unit), `erode`, `keep_sky`, `tint_r`/`tint_g`/`tint_b`,
`soft` and `opacity` (see Areas), and `fog_fill` (0 leaves fogged scenery in the
game's fog colour, as before 2026-12-07). The debug variables are listed at the top of
the source.

## Areas

Each area can have its own tunables (`tune_for` in the source); `SKIES_REAL_CLOUDS` still
applies over them. Besides the default (the world map's), there is one so far:

- **The Dark Rift** (route 122): the game's own dark, swirling sky stays (`keep_sky`), and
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

## Where it stands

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
- The Dark Rift: a dark purple sea of cloud under the ship, below the game's own sky.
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
