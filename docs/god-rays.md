# God rays (`--god-rays`)

A prototype: light shafts the console never had, from a low sun behind the clouds. Off by
default; with the flag off the port is unchanged. The code is
[src/features/graphics/god_rays.cpp](../src/features/graphics/god_rays.cpp). Built on
a development branch (2026-11-05 to 11-06) and brought to main on
2026-11-24, when it also went into the launcher's Prototypes section as **Sun shafts**
(Off, Sunlit, Stormy).

```
build/macos-release/skies-eternal --disc <disc> --god-rays[=sun|storm|light]
```

| Mode | Look |
| --- | --- |
| `sun` (the default) | A sun about 14 degrees up at the scene light's heading, mostly hidden by a cloud layer round it; shafts fan out through the gaps, mostly downward, and fade before the screen's edges. The sky stays blue. |
| `storm` | More cloud, a darker frame away from the sun, harder shafts. |
| `light` | The first prototype: faint shafts from the scene's own light 0, which often stands high and behind the camera. |

## How it works

- **The sun.** The game has no sun object, only light 0 of the scene's light bank.
  `light_bank1_to_view_space` (src/engine/render/light.c) hands light 0's matrix and world
  and view positions to the feature, and the GXLoadLightObjImm adapter matches each load
  of the light to its matrix. The scene's copy is the one loaded under the view's own
  rotation (the matrix stack's base, `matrix_stack_base`), and its matrix is the view's;
  only when no load has it does the most frequent copy stand in. (Counting alone, a model
  drawn under a turned matrix could outnumber the scene: Ixa'taka's islands load the
  light turned 180 degrees, and the sun leapt behind the camera and back.) The sun is a
  fixed direction in the world (its elevation above world up, at the light's heading),
  turned into view space each frame,
  so it turns with the sky as the camera turns and does not move as the ship climbs or
  dives. World up is latched from the view and changes only after 30 level frames agree.
- **On the world map** the heading is one for the whole world (since 2026-12-27): `fld_lightch_task` blends seven regions'
  lights by the ship's distance, all near overhead, so the blend's heading hangs on small sideways parts that partly cancel.
  Along Glacia's ice it went round by 55 degrees in 160 ticks, and by some 113 from the start of that flight; a white cloud wall
  turned to its shaded side while the ship passed it. `skies_world_sun` takes the seven directions' plain sum instead, which
  keeps the clock's sun path and the moon's pull (they are written into every record) but not the ship's place. Two of the seven regions shine from about the
  other side; there the clouds' sun is no longer where the models' light is.
- **The shafts.** A screen-space radial blur, at about 240 lines and scaled up: every pixel marches toward the sun's spot
  on screen, summing what the sky lets through (open sky by depth and colour; dark cloud,
  scenery and models block), lit by a glow round the sun. The sum is tone mapped
  (`1 - e^-x`) over the scene.
- **Scenery in the fog** (`fog`, on). Scenery counts as sky by as much as its fog hides
  it, read per pixel from aurora's normal target (its vector's length is 1 - fog), and
  the shafts' share over far scenery (up to 60%, the air in front of it) goes with that
  fog, not with its distance. So an island coming out of the haze blocks the shafts as
  it shows. Before (to 2026-12-07) far scenery past a fixed distance took the shafts
  whatever its fog, and blocked them all at once when it came nearer.
- **Through the real clouds** (with `--real-clouds`). The clouds draw first and keep a
  half-size picture of how much light they let through, which the shafts read in place of
  their own cloud layer: the sun's disc and glow show through the real gaps, and each shaft
  runs through the clouds that stand on its line to the sun. The sky is then known, not
  guessed: the clouds put every backdrop at the far plane, so nothing nearer counts as sky,
  and fogged scenery lets through what the clouds behind it do.
- **The clock's sun** (`--day-night`, and photo mode's hour with or without it). The sun
  climbs from `low` (4 degrees) on the horizon to `noon` (30; 24 for `storm`) and goes on
  down behind the horizon as the daylight goes; near the horizon the shafts turn from gold to
  orange, and farther toward it from white. Noon's is lower than a real sun's, so the shafts
  still show. Without a clock the sun keeps the preset's `elevation`.
- **Fading.** The strength the shafts are drawn at moves toward the sun's by at most a
  fifteenth a frame (half a second from none to full), so a jump in what it is made from
  (a camera cut, the sun leaving the frame) fades rather than pops; fading out, the shafts
  come from where the sun was last.
- **Where it runs.** At the post pass ([cel-shading.md](cel-shading.md)), after the real
  clouds and the night's stars, before the bloom and the ink. With `--fps` the shafts are
  drawn again in every picture between ticks, over that picture's scene but with the
  tick's sun, so in a fast turn they can trail the sky by up to a tick (33 ms). A picture with
  its own camera (photo mode) places the sun again by that camera and lens, and at photo mode's
  hour where that hour's sun stands, in its colour and daylight.

## What it costs

Until 2026-12-23 one full-size pass did everything, and every pixel worked out the same two
answers for itself: where the sky's band lies, and how much of the sun shows. With the real
clouds on, that made the shafts four times as dear as the clouds. Now four passes share it:

1. **Once** (`OnceShader`): those two answers, for the whole picture, into a small buffer.
2. **The source** (`SourceShader`): what each spot sends out toward the shafts, at about 480 lines.
3. **The march** (`MarchShader`): the shafts, at about 240 lines, skipping what lies past the
   distance where they have faded out.
4. **The composite** (`CompositeShader`): at full size, the march scaled up and laid over
   the scene by each pixel's own depth and fog, so edges stay sharp.

Timed with the shaders themselves on a software GPU (Mesa's llvmpipe) over a made-up frame of
the world map, so only the ratios mean anything: with the real clouds 898 to 77 ms at 1280x960
and 3646 to 231 ms at 2560x1920; alone 706 to 73 and 2932 to 220. The picture changes by
0.06 of 255 levels on average and 10 at most (the `light` preset by 0.45 and 16). The first step
alone halved it with the picture unchanged. Not timed on a real GPU yet.

Turning the shafts off saved the Odin 3 2.4 ms a picture where a storm hides the sun and none show, and halving `samples` nothing (2026-12-26). The composite looked up
everything for every pixel, shafts or not; now it leaves out what adds nothing: the gaps where the march's sum is 0, the disc, halo and
rims where the real clouds draw the sun and `rim` is 0. The picture is the same to the pixel in
four views toward the sun (Mac), and takes 0.9 ms less there on the Odin 3 (17.6 to 16.7 ms, 24d0d2c4).

Over real clouds that have drawn the sun the draw has a text of its own (`Clouded`, 2026-12-30), without the debug views, the made-up cloud layer, the disc and the lit edges. None of it ran
there, and it cost all the same: with the sun out by Pirate Isle a picture took 10.27 ms for 10.97 on an Odin 2 and 4.25 for 4.43 on an Odin 3 (9002a736), the same to the pixel.

## Tuning and debugging

`SKIES_GOD_RAYS="name=value,..."` overrides any tunable (the table in the source:
`exposure`, `decay`, `samples`, `glow`, `core`, `elevation`, `low`, `noon`, `azimuth`, `clouds`,
`cover`, `fade` and the rest). `SKIES_GOD_RAYS_DEBUG=1` to `7` shows the source, the sky
and the sun, the distance, what the sky lets through, the cloud layer, the added light and
the normal frame with a red cross at the sun; `8` shows each pixel's fog (white: hidden). `SKIES_GOD_RAYS_SUN_TRACE=1` logs every
frame's candidates and the sun placed; `SKIES_GOD_RAYS_TRACE=<frame>` logs that frame's
loads of light 0 with their callers.

## Where it stands

- World map: shafts through the cloud layer round a sun that stays put as the camera
  turns (checked by tracking the sky round the sun, not by phase correlation; see
  the development notes).
- Fields with open sky (Crescent Isle, the telescope cutscene): the same sun; a canyon or
  a room without sky gets no shafts.
- With `--day-night` the shafts fade with the sun (`skies_day_night_daylight`): none at
  night.
- Through the real clouds, by the clock's sun: the shafts fan out of the real gaps (Mac,
  2026-12-23, day to dusk). The clouds do not shade the ship or the islands.
