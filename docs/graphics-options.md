# Graphics options

Ten options in the launcher's Graphics deck (2026-12-20) that change how the picture is
drawn, never what the game does: none of them touches the game's state or its random
numbers, so a replay draws the same frames with each, and the replay suite
(`tools/regress/regress.py record --extra-args=...`) compares them side by side.

The list came from a survey of the other Skies port, ogdanimal's
SkiesOfArcadiaLegends-Recomp (GPL-3), which has most of these. Only its ideas came over:
the code here is written for this port and aurora, and the recomp's notes on where the
attract intro's letterbox is drawn were the one finding taken from it (credited below).

| Option | Flag | Where |
| --- | --- | --- |
| Anisotropic filtering: Off, 2x, 4x, 8x, 16x | `--anisotropy <n>` | aurora `aurora_set_texture_filtering` |
| Texture filtering: As the game sets it, Sharp, Smooth | `--texture-filter sharp\|smooth` | the same |
| Anti-aliasing (MSAA): Off, 4x | `--msaa 4` | aurora `aurora_set_msaa` |
| GameCube softening | `--soften` | `src/features/graphics/soften.cpp` |
| Resolution: Match the window, 1x to 4x | `--resolution <n>` | `VISetFrameBufferScale`, area resampler |
| Smooth motion: Match the display | `--fps display` | `src/features/graphics/frame_rate.c` |
| Cutscene letterbox: Shown, Hidden | `--no-letterbox` (with `--widescreen`) | `src/features/graphics/widescreen.c` |
| Renderer (not on the Mac) | `--renderer <name>` | `src/features/graphics/render_options.cpp`, `src/app/main.c` |
| V-Sync | `--vsync`, `--no-vsync` | `src/app/main.c` |
| Sync to display | `--no-display-sync` | `src/host/vi.c`, `src/host/display_clock.c` |
| Show FPS | `--show-fps` | `src/features/graphics/render_options.cpp` |

The game-side code is in `src/features/graphics/render_options.cpp`; the renderer changes
are on the itsendymion/aurora fork's `skies/toon-lighting` branch.

## Texture filtering and anisotropic filtering

The GameCube samples each texture the way the game's texture object says: nearest or
linear, with or without mipmaps. aurora turns that into a WebGPU sampler for each draw
(`lib/gx/gx.cpp`). `aurora_set_texture_filtering(filter, anisotropy)` rewrites that
sampler, for **perspective draws only**: the 2D menus, text, the HUD and full-screen
effects are orthographic and keep the game's own filtering, so text never goes soft and
pixel-art icons never blur.

- **Sharp** sets every filter nearest (the mip filter too, where the texture has mips): a
  crisp, pixelated look.
- **Smooth** sets every filter linear, for the handful of world textures the game samples
  nearest.
- **Anisotropic** sets WebGPU's `maxAnisotropy`. WebGPU allows it only when the
  magnification, minification and mip filters are all linear, so a texture that is linear
  at all gets all three linear; a texture the game samples nearest both ways is left alone
  (it was meant to look blocky), and so is one whose mip levels are drawn by hand
  (arbitrary mips, which a linear mip filter would blend). With Sharp on there is nothing
  left to filter, so the launcher greys Anisotropic filtering while Sharp is chosen.

The PlayStation look ([psx.md](psx.md)) sets its own nearest sampling after these, so under
it both options do nothing, and the launcher greys them.

## Anti-aliasing (MSAA)

`aurora_set_msaa(samples)` sets aurora's sample count after the window is open: it waits
for the GPU, clears the cached copy textures and pipelines, and rebuilds the swapchain's
render targets. WebGPU guarantees only 1 and 4 samples, so the option offers 4x.

Two fixes came with it, in aurora:

- **Centroid interpolation.** With MSAA a pixel on a triangle's edge is shaded once, at
  its centre, even when the centre is outside the triangle, so a texture coordinate can
  run past the edge of an atlas tile and pick up its neighbour. aurora's vertex outputs
  get `@interpolate(perspective, centroid)` (or `linear, centroid`) when the pipeline is
  multisampled; with MSAA off the shader text is unchanged, so the pipeline cache keys
  and every 1x picture stay as they were.
- **A refusal.** aurora's normal buffer (the second render target that holds each
  pixel's facing, `enable_normal_buffer`) is single-sampled. `aurora_set_msaa` refuses
  more than one sample while it is in use, and asking for the normal buffer under MSAA
  refuses too.

That normal buffer is what cel shading's ink, Valkyria (painterly), sun shafts and real
clouds read the scene's shape from. So those four can't be on with MSAA: the launcher
greys them (cel shading's Bands only, which needs no outlines, stays available) and greys
MSAA while one of them is on, whichever was turned on first winning. If both arrive on
the command line anyway, the game keeps the effect and logs that MSAA is off
(`skies_render_options_apply`). Making MSAA work with them, by resolving a multisampled
normal buffer, is future work.

## Looks that can't be combined

The launcher greys these pairs (`clashes` in `src/launcher/src/options.rs`, [launcher.md](launcher.md)).
Each was found by running the pair through the replay suite on the Mac (2026-12-20, 36
runs: every look alone, then in pairs) and looking at the frames:

| Pair | Why |
| --- | --- |
| MSAA with cel shading's Storybook or Ink only, Valkyria, Sun shafts, Real clouds | They read aurora's single-sampled normal buffer, which MSAA can't keep; given together on the command line, the game leaves MSAA off and says so, and the picture is the effect's alone |
| PlayStation look with cel shading's Storybook or Ink only, or Valkyria | The ink is drawn from the full picture's normals over the 240-line look: it breaks into stair-stepped dashes on models and a scatter of dots across the sky's cloud layers. Not refused on the command line |
| Sharp texture filtering with Anisotropic filtering | Sharp leaves nothing linear to filter |
| PlayStation look over Texture filtering and Anisotropic filtering (one way) | The PlayStation look samples nearest after the player's filtering, so the pictures are identical with or without them |

Everything else in the pass works together: MSAA with the PlayStation look, bloom,
relief and cel shading's Bands only; the PlayStation look with bloom and relief;
Valkyria with cel shading (Valkyria's look with cel shading's bands, the same ink);
resolution 1x with cel shading, bloom and the PlayStation look (the ink is 1 pixel of the
640x480 picture, so bolder on screen, not broken); resolution 3x with cel shading (the
same ink width as the default), Valkyria, real clouds, sun shafts and the PlayStation look.
No pair logged anything main's runs don't.

## A look's own shaders are built ahead

Cel shading's ink, bloom, god rays and real clouds draw with shaders of their own, which the starter
list of the game's shaders can't hold. Built where they first drew, they held the first 3D scene of a
first start for 4.5 seconds. `src/features/graphics/look_pipelines.cpp` builds them on a thread of its own:
from the game's first frame for the looks that are on, and from the next frame for one switched on in the
options. It asks for each look's draw in the render layout of the scene as it is now, so cel shading's or
MSAA's change of layout has its shader built too. In the opening they are all there by about frame 100, and the first 3D
scene comes at frame 389.

**A look that isn't ready is left out, and the game doesn't wait.** Each appears at
once when it is, bloom and the ink first, then god rays, then the clouds. Real clouds also change how the game's own sky, depth and fog are drawn, so
none of that changes until their shaders are there (`skies_real_clouds_frame_begin`). `--fast` waits for
the shaders, so captures and replays are as if they had always been there.

**A short wait stays where the game's own draws change shaders.** A look switched on in the options changes the
shader of everything in the scene (the normals that the looks read, cel shading's light), and aurora
leaves out a draw whose shader isn't built: from an empty cache the scene was black for 1.3 s. So for
three ticks after the options close, and after the clouds come in, a tick waits for the shaders its draws need, at
most 3 s in all (`skies_vi_settle`, `src/host/vi.c`).

To add a look: give a `LookPipelines` its two functions, one for what every picture uses and one for the
draw in a layout. They run on the building thread, so they may create modules, layouts and pipelines, and nothing that
goes through the queue. `SKIES_LOOKS_LATE=<seconds>` makes each shader that much later, to see a look come in.

Measured on 2.0 on the Mac on 2026-12-25 from an empty cache, the longest frame of the opening's first 3D
scene, three runs each: all looks 4,461 to 4,606 ms before and 180 to 185 ms after, the same as a second start; bloom
1,444 to 1,586 ms, god rays 1,689 to 1,758 and real clouds 1,622 to 1,935, each 177 to 185 after; the ink 395 to 458,
and 179 to 186 after. Through the launcher: 4,637 to 4,848 before, 180 to 183 after. Switching four looks on
in the options from an empty cache: 1.6 s before and 1.8 s after at the title, 3.0 and 2.7 to 3.0 s on the world map.

And on 1.x on the Mac on 2026-12-26 (main `eabc498f` before, `58bcc630` after), each run in real time from an empty shader
cache, three runs a row unless it says one. The longest time between two pictures:

| First start | Before | After |
|---|---|---|
| The opening, looks on | 3,394 to 3,976 ms | 489 to 493 ms |
| The opening, looks on, `--fps 60` | 3,554 to 4,078 ms | 491 to 494 ms |
| A sail, looks on | 2,866 to 3,434 ms | 470 to 493 ms |
| A sail, looks on, `--fps 60` (one run) | 3,731 ms | 489 ms |

A second start has 460 to 495 ms. The black at the start of a sail with the looks off (2.1 to 2.5 s, 2.2 to 2.9 s
with `--fps 60`) is gone too; that is the shader list ([decision 0052](decisions/0052-starter-shader-cache.md)). It was not
measured on a slow PC. On a very busy Mac, whose shaders took about 2.5 times as long, there was no long stop, but
99 of 620 ticks still lacked a shader (233 before).

## GameCube softening

The console never shows a frame as it was drawn. `GXCopyDisp`, which takes it to the
screen, blends each line with its neighbours to calm an interlaced television's flicker.
The game's render mode sets the weights 8, 8, 10, 12, 10, 8, 8 (of 64): the first two fall
on the line above, the middle three on the line itself, the last two on the line below, so a
line shown is half itself and a quarter each neighbour. aurora's `GXSetCopyFilter` is empty,
so the port's picture has always been sharper than the console's. `--soften` puts the filter
back, on the finished picture with its menus and text, before captures and the port's own
overlays (`src/features/graphics/soften.cpp`). It is off by default: many players prefer the
sharper picture, and it is a choice of look (Endymion, 2026-12-23).

Above 480 lines, blending three single lines a console line apart leaves faint double edges,
as Dolphin's does at 4x. So the weights become a tent that falls to nothing two console lines
away, sampled at every pixel; at 480 lines that is exactly the quarter, half and quarter.

A frame drawn only to be replayed (`--fps`) is not softened, since reading it back would
make aurora draw it; the pictures shown are. So a comparison of the hidden tick with its
pictures (the replay suite's `--fps` check) fails with `--soften`.

## Resolution

The port normally draws at the window's size. `--resolution n` draws the 3D picture at n
times the GameCube's 480 lines (at the window's shape) through
`VISetFrameBufferScale`, then fits it to the window with aurora's area resampler, a box
filter that averages every source pixel under each window pixel, so 2x to 4x act as
supersampling. 1x is the console's own 480 lines, cheap on a handheld. Bloom, sun shafts
and the other post effects size themselves from the frame buffer, so they follow the
scale.

## Smooth motion: Match the display

`--fps display` asks SDL for the display's refresh rate once the window is open
(`skies_frame_rate_fit_display`) and draws that many pictures a second, in whole
multiples of the game's 29.97: ⌊refresh × 1.05 / 29.97⌋ pictures a tick, from 2 to 16
(60 Hz gives 2, 144 Hz 5, 165 Hz 5, 240 Hz 8). The 5% lets a display that reports 59.94
or 143.9 Hz still round up. On Android it asks for the panel's fastest mode first, as
the numbered choices do. [fps.md](fps.md) has the frame replay itself.

## Cutscene letterbox

The attract intro (the cutscene that plays when the title screen sits idle) letterboxes
its shots with two black bars over the top and bottom 48 lines, drawn as two full-screen
quad effects (`fullscreen_quad_effect_task`, `src/game/field/particles.c`), which the
effect's widening already stretches across a wide screen. `--no-letterbox` skips drawing a
quad that is plainly one of those bars: untextured, near-black (no channel above 24),
spanning the whole width, no more than 60 lines tall, and touching the top or bottom edge
(`skies_widescreen_letterbox_bar`). Fades and flashes are coloured or textured, so they
still draw. It needs Widescreen: at 4:3 there is nothing for the picture to fill.

The recomp's development notes found where the attract intro's bars come from; this
port's test of the quad's shape is its own.

## Renderer

aurora picks its graphics API (its "backend") when it opens the window, so the choice is
read before the launcher appears: `main` reads `--renderer` or the launcher's saved
`renderer`, and a change made in the launcher restarts the game with it (on Android it
takes effect at the next start). Windows offers Direct3D 12, Direct3D 11 and Vulkan,
Linux Vulkan and OpenGL, Android Vulkan and OpenGL ES; the Mac has only Metal, so the
option is hidden there (`--renderer metal` still works on the command line).

A renderer that crashes the driver as it starts would otherwise crash every start. So
`skies_renderer_choose` writes `renderer_starting.txt` in the port's folder before aurora
opens the window, and `skies_renderer_started` removes it once 30 frames have been shown.
If the file is still there at the next start, the last choice never got that far: the game
starts on Automatic and sets the launcher back to Automatic.

## V-Sync

On the Mac presentation waits for the display's refresh by default, since without it a
fast pan tore in full screen; off there is `--no-vsync`. Elsewhere aurora presents in
mailbox mode and the VI layer paces the frames, which doesn't tear where the driver
supports mailbox, so V-Sync is off by default and `--vsync` turns it on. `--fast` (the
scripted runs) never waits.

## Sync to display

On by default. Where the system times its display's refreshes (Android, the Mac, Windows) and a
whole number of them fits one of the game's ticks within 0.5%, the game ticks on them
instead of the GameCube's 59.94 fields a second: 0.17% faster on a 60 Hz screen, the sound
with it, and no picture held a refresh longer every ten seconds. Off (`--no-display-sync`)
keeps the console's clock. [display-sync.md](display-sync.md) has the details.

## Show FPS

`--show-fps` draws a small "60 FPS" counter in the top-left corner with ImGui, from
aurora's own count of presented frames, refreshed twice a second. Background runs never
draw it.

## Evidence

Mac (M5 Pro, 120 Hz display), macos-release, 2026-12-20:

- **Game state.** The replay suite's s37 and opening sessions with each of
  `--anisotropy 16`, `--texture-filter sharp`, `--texture-filter smooth`, `--msaa 4`,
  `--resolution 1` and `--resolution 3` match main's run: the same random draws, battles
  and card files (the two resolutions differ from it only in the captures' size). Each
  logs one `skies::render` line naming what it set, and no warning main's runs don't have.
- **Texture filtering.** Sharp turns floors, walls and hulls to crisp texels (15% of the
  cabin floor's pixels change in the opening) and leaves the HUD and the text alone. Smooth
  changes 0.1 to 1.4% of the pixels, on the ships' hulls: most of the game's textures are
  linear already.
- **Anisotropic filtering.** 16x changes 0.4 to 1.9% of the pixels at the default
  resolution (2560x1920 on that window), hard to see even in a 4x crop of the slanted
  cabin floor: at that size a texture is rarely shrunk. At `--resolution 1` it changes 17%
  of the cabin floor's pixels (opening 33500), and the far planks go from aliased grain to
  smooth boards. The textures have mips to work with: of the 1,255 the opening's 3D drawing
  used, 989 have full mip chains (8 levels at 128x128, 9 at 256x256), all set by the game as
  `GX_LIN_MIP_NEAR` (a throwaway logging build; it logged `GX_NEAR_MIP_LIN`, because aurora
  read the two the wrong way round until 2026-12-23). So the launcher says it shows most at
  1x or 2x. The percentages here and under Texture filtering were taken with that fault in,
  which drew mipmapped textures nearest, so part of what they measure is the fault; they have
  not been measured again.
- **GameCube softening** (2026-12-23). Against Dolphin with the console's filter on, the mean
  difference falls from 4.3-5.5 to 1.1-1.3 levels on six menu frames with text at 640x480,
  from 2.2-3.3 to 1.1-1.5 on two saves, and from 2.8-4.1 to 1.7-2.1 on the same saves at
  2560x1920. At 640x480 every pixel is within one level of the filter's own arithmetic. With
  `--fps 120` all of a tick's pictures are equally soft; with MSAA, the PlayStation look, cel
  shading, Valkyria and widescreen each is within half a level of the expected blur; photo
  mode's pictures have it and the FPS counter stays sharp. GPU time at 2560x1920 is the same
  within the counter's noise (1.92 ms off, 1.87 on), which says little about a handheld.
- **MSAA.** At 8x zoom the spar's stair-steps come out blended; no seams or grey dots on
  the decks, floor seams, rigging or the battle's ghosting.
- **Resolution.** 1x captures at 640x480 and looks it; 3x at 1920x1440 looks like the
  default. Post effects (the battle's ghost blur at opening 28600) and the HUD stay in
  place. Wall time is the same as without it (two 9,000-frame runs, 38 s each).
- **Letterbox.** The attract intro at 1280x720 with `--widescreen`: frames 7700 to 8600
  have 144-row bars top and bottom in the 2560x1440 capture, and none with
  `--no-letterbox`, where the scenery fills the frame.
- **Show FPS and Match the display.** A windowed run with `--show-fps --fps display`
  logs "the display refreshes 120 times a second: 4 pictures a tick (120 a second)"; the
  counter read 90 to 125 through the opening.
- **Renderer.** `--renderer metal` logs "renderer: metal" and removes
  `renderer_starting.txt` once frames are shown.
