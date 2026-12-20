# PlayStation look (`--psx`)

An option, off by default: Skies drawn as if it had been a 1999 PlayStation game.
`--psx` turns on both halves (Wobbly in the launcher); `--psx=steady` keeps the 240 lines,
the dithered colour and the nearest-sampled textures but leaves out the wobble (no vertex
snapping, no affine textures; Steady in the launcher); `--psx=geometry` and
`--psx=screen` turn on one half, for comparing. The launcher row is "PlayStation look"
(Off, Wobbly, Steady).

## Geometry (aurora)

`aurora::gfx::set_psx_mode`, on the itsendymion/aurora fork. Applies to draws under a
perspective projection only, so menus, text and the HUD are untouched. Two shader config
bits (`psxSnap`, `psxAffine`, in what was padding) and a sampler override:

- **Vertex snapping.** For draws that write depth and are not additive, the vertex shader rounds each vertex's screen position to a grid
  of 240 rows of square cells (the render height / 240 pixels each). The PlayStation's
  GTE produced whole-pixel screen coordinates with no sub-pixel precision, so models and
  scenery jitter as they or the camera move, and seams between triangles open hairline
  cracks. Effects (additive draws and draws that write no depth) are left alone: snapped, the stacked
  layers of an enemy's Noxus lost pieces of its outer ring to each other. Its rings write
  depth and blend like scenery, so in battle (`battle_running`, set each frame by
  `skies_psx_frame`) draws with at most two TEV stages also go
  unsnapped (`PsxMode::simpleDrawsUnsnapped`): that closes the rings and keeps the
  deck's wobble (0.03% of a frame changed), but in the field and on the world map it
  would catch most of the scenery. Alpha-tested draws count too: with them snapped,
  Driln's discs broke into wedges as it faded (frame 18300). Checked on the ship deck's
  battles only (Noxus, Driln); another stage is still to try.
- **Affine texture mapping.** Texture coordinates are interpolated with WGSL's
  `@interpolate(linear)`, linear in screen space, with no perspective divide. The
  PlayStation's rasteriser did the same, which is why its textures bend and swim on large
  triangles close to the camera (floors and walls most of all). Depth stays perspective
  correct, so draw order is unchanged.

  A GameCube floor is a few large triangles, some reaching behind the camera, where the
  console's games cut big polygons near the camera into small ones; pure affine mapping
  turned the Lower City Inn's floor black, Crescent Isle's foreground flat beige and the
  world map's rocks into streaks. So the perspective-correct coordinate is passed along
  too, and the affine one may stray from it by at most 0.05 of the texture
  (`AURORA_PSX_AFFINE_LIMIT`, in texture repeats). On the Mac (2026-12-11), 0.25 and 0.1
  still left black and streaked floor in the inn and bent planks on the battle deck;
  0 cleared them all (so the snap was not to blame); 0.05 keeps a visible swim with a
  small smear left on Crescent Isle's floor near frames 2310 and 2345. Projected coordinates
  (`GX_TG_MTX3x4`) and emboss offsets stay perspective correct.
- **Nearest sampling, no mipmaps.** The bound sampler of a perspective draw is forced to
  nearest filtering with the LOD clamped to 0. Distant textures shimmer as they did.

The projection type joins the pipeline state while the mode is on (`xf_load_projection`
marks the pipeline and the textures dirty when it changes). With the mode off, the
generated shaders and samplers are byte for byte as before.

## Screen (port)

`src/features/graphics/psx.cpp`, a full-screen pass run last at the cel-shading pass's
point (after the clouds, stars, rays, bloom and ink; before the 2D overlay; never in an
offscreen pass; in the field after the display-list pass, like the bloom). It waits for the
frame's first 3D draw: a frame starts in the projection the last one ended with, and a
switch to 2D before any 3D ran the pass over an empty frame (Crescent Isle went without it
on 42 of 121 frames).

- **240 lines.** Each cell of the same 240-row grid shows the scene colour at its centre,
  unfiltered: the picture the console would have drawn at that resolution with no
  anti-aliasing. `SKIES_PSX_LINES=<n>` changes the pass's rows (the snap grid stays 240).
- **15-bit colour with the console's dither.** Each channel gets the GPU's 4x4 ordered
  dither offset (-4 to +3 in 8-bit steps, by the cell's position) before its low three
  bits are dropped, leaving 5 bits a channel. `SKIES_PSX_DITHER=0` truncates without the
  dither.

Text and menus stay sharp: they are drawn after the pass.

## Not done

- The battle deck's thin railings break up at 240 lines (point sampling, as the console
  would have).
- The ship's wake is drawn after the pass and stays smooth.
- Not yet tried at 4:3, with `--fps`, with HD textures, or in ship battles.

- No ordering-table sorting or missing z-buffer: the GameCube's depth buffer stays, so
  there is none of the PlayStation's polygon pop-through.
- Textures keep their GameCube resolution; a texture pack's HD textures make little sense
  under this mode.
- No near-plane polygon culling or drawing-distance cut.
- With `--fps`, replays between ticks run the pass again (`aurora_replay_mark`), but the
  snap is per vertex of the replayed picture, so the jitter is at the replay rate.

## With the other looks

Run in pairs on the Mac (2026-12-20, [graphics-options.md](graphics-options.md#looks-that-cant-be-combined)):
cel shading's ink and Valkyria's lines are drawn at the full picture's size over the
240-line look and break into stair-stepped dashes and a scatter of dots across the sky's
clouds, so the launcher greys them while this is on (cel shading's Bands only is fine).
The player's texture filtering and anisotropic filtering do nothing under it (its nearest
sampling comes last) and are greyed too. Bloom, relief, MSAA and resolution work with it.

## Status

Prototype, 2026-12-10.
