# Cel shading (`--cel-shade`)

An option, off by default, that gives the 3D scene a cartoon look the console never had:
ink outlines around models and along their creases, and light that falls in flat bands
instead of shading smoothly. `--cel-shade` turns on both; `--cel-shade=lines` and
`--cel-shade=bands` turn on one, for comparing.

How the game lights a model without it is in [game/lighting.md](game/lighting.md).

## Light bands (aurora)

The bands are in aurora's shader generator, on the itsendymion/aurora fork (decision
[0019](decisions/0019-aurora-fork.md)); the port turns them on with
`aurora::gfx::set_toon_lighting(true)` before aurora starts.

GX lights per vertex: the vertex shader adds up ambient plus each light's
`attenuation x diffuse x colour`, and the rasteriser interpolates the result across the
triangle. Banding that per vertex would only move the smooth gradient around, so with
toon lighting on, every lit colour channel is lit per pixel instead (aurora already had
the per-pixel path behind a compile-time switch, `UsePerPixelLighting`; the fork makes it
follow the toon bit too). Then, per light:

- a diffuse channel (`GX_DF_CLAMP`) has its `attenuation x diffuse` term put in one of
  three bands, 0, 0.5 and 0.8, with a narrow smooth step (thresholds 0.13 and 0.53) so
  the band edge does not shimmer. The top band was 1 at first; added to the ambient it
  nearly washed out lit skin (Hans's arm in the Ixa'taka village), so it stops at 0.8;
- a specular channel (`GX_AF_SPEC`) has its highlight cut at 0.46, so it becomes a crisp
  spot, the diffuse term only deciding whether the light faces the surface.

Ambient light, channels with lighting off (pre-lit and vertex-coloured models) and
`GX_DF_NONE` channels (flat "self-lit" presets) are unchanged, and so is everything the
TEV does after the channel. The toon bit is part of the shader config, so lit draws get
their own pipelines when it is on and the unlit ones share the usual ones. With it off the
generated shaders are byte for byte upstream's.

## Outlines (port)

`src/features/graphics/cel_shade.cpp`. Aurora keeps two buffers beside the scene colour that make
edges easy to find, and `aurora::gfx::resolve_pass` snapshots both:

- **depth**, for silhouettes. Aurora stores GX's depth `d = 1 - m22 - m23 / z` (reversed
  when `uses_reversed_z`), so the inverse view distance is affine in `d`, and `d` is affine
  across a flat triangle on screen: on a plane the inverse distance has no second
  derivative. A pixel nearer than the mean of its two neighbours, relative to its own
  inverse distance, is on a silhouette or a convex fold. Only the nearer side is inked,
  so a silhouette is one line wide, on the object.
- **view-space normals** (`ResolveDesc::normal`; aurora writes them for every
  depth-writing draw with normals), for creases: a normal that turns more than about 50
  degrees from its right or lower neighbour's is inked.

A full-screen custom draw blends a near-black ink over the scene colour at the found
edges, leaving alpha and the other attachments alone. Lines are a pixel at the console's
480 lines and scale with the render size, and fade out over the far half of the view
(the far plane is `m23 / m22` of the last perspective projection), so distant scenery
does not turn into noise.

They also fade with the fog, as the surface under them does. Aurora writes the normal
target's length as how much of the pixel the draw's fog left showing (1 - fog; a draw
without a normal writes `(1 - fog, 0, 0)` with alpha 0), and the ink multiplies its
strength by that length at the pixel it inks and normalises the normals it compares. The
fog has to come from the draw: the game sets it per draw, with far planes that change its
curve. Without it, islands deep in the world map's fog (420 to 1280, against a far plane
of 60000) kept near-black outlines that came and went as the ship turned
(the development notes). `SKIES_CEL_INK_FOG=0` inks without the
fog fade, for comparing.

They fade with the real clouds too. The clouds are laid over the scene before the ink, and the
ink read only the depth under them, so land wholly hidden by a storm left its outline hanging in
the cloud (triangles and coastlines among the tornadoes, 2026-12-26). The ink now multiplies its
strength by how much of the scenery the clouds before it leave to see, from the clouds' own
smaller picture. Only its samples about as far off as the pixel count, so a mast against thick
cloud keeps its line.

Over Nasr's desert the clouds' composite moves the scenery's colour a few pixels, as hot air does
(weather.md, item 9), and the ink, read from the depth, stayed straight: a strip of cliff showed
above its own line (Endymion, 2026-12-26). The ink now looks its pixel up at the same moved place,
with the same WGSL (`ShimmerShader`, real_clouds.cpp).

### When the pass runs

After the 3D scene, before the 2D overlay: menus, the battle HUD and text write no depth
and would otherwise be inked over the scene's edges. The game switches between the two
with `GXSetProjection` (the Ninja library's 3D presets `fn_8029C8A0`, `fn_8029C93C`,
`fn_8029CA58` and `fn_8029CB1C` load the perspective `lbl_80346400`; its 2D preset
`fn_8029CB74` loads the orthographic `lbl_803463C0`). So `GXSetProjection` and
`GXCopyDisp` are bridge adapters (config/bridge.json): the pass runs at the frame's first
switch from perspective to orthographic, or at `GXCopyDisp` for a frame with no 2D. The
presets load a projection only when it changes, so a frame starts in the projection the
last one ended with. Offscreen passes (the battle-intro swirl's capture) are never inked.

The pass waits for the frame's first draw under a perspective projection, as the real
clouds and god rays do, not just a perspective projection being loaded. Nasrad's upper
city starts a frame with a 2D quad before any 3D (the projection left over from the last
frame is perspective, so the frame "had 3D" from its first switch): the ink ran on the
empty frame at that switch, the scene was drawn over it, and those frames (5200 and 5480
of the session 30 replay) had no outlines at all. Found by the painterly prototype's
captures, which missed the same frames and the
Dark Rift's; a trace of frame 5200 showed the pass running before the scene.

A post pass that copies the frame and draws it back runs before its first switch to 2D,
so the pass also runs before a colour `GXCopyTex` of the whole frame (90% of the EFB
or more; `skies_cel_shade_before_copy`, called from GXCopyTex's adapter in
src/sdk/gx_copy.cpp). The field's `fn_801D1714` is one: it copies the scene's red
channel (`GX_CTF_R8`, in `fn_802AB608`) and only then loads the 2D projection, and
`fn_802AB460` composites the copy back over the frame, so without this the field's
outlines were inked only in green and blue and came out red.

Measured with the debug log (`skies::cel`, one line whenever a frame's counts change;
`SKIES_CEL_TRACE_FRAME=<frame>` logs each switch with its callers): a field frame
switches to perspective 3 times and to orthographic 2 to 4 times. The first 2D load
is the post pass's (`fn_802AB608`); the effect display lists (`fn_802A8AE4`, e.g. a save
point's sparkle) then draw in perspective, after the pass, and the HUD and text last.
Battle and world map frames ink in all three channels without the copy rule.

Bloom ([bloom.md](bloom.md)) runs from the same hook, just before the ink, but in the
field it waits for the HUD's 2D load: the effects drawn after `fn_801D1714` (the save
crystals) write no depth, so they don't matter to the outlines, but they are the
brightest things in the room.

### Known limits

- 3D drawn after the first switch to 2D in a frame is not outlined.
- Effects that do not write depth (particles, glows, water) are drawn before the pass, so
  an outline behind a translucent effect shows through it.
- Alpha-tested cut-outs (the jungle's leaf cards, railings) used to be outlined leaf by
  leaf, every leaf against the leaf behind it, which turned dense foliage into black
  scribbles near the camera. Aurora's cutout hints (`set_cutout_hints`, on with the
  outlines) now mark those draws in the normal buffer (alpha 1/3), and the pass draws no
  depth edge between two cutout pixels: a canopy keeps its outline against the scene and
  the sky, and a cutout gets no crease lines.
  A strand of a cutout with the scene showing through on both sides within about three
  pixels at 480 lines (a bar of a lattice or filigree, a twig, a hanging root), gets no
  silhouette either: with only the cutout rule, Nasrad's palace gate (session 30's replay,
  frame 5480) was inked round every gap of its filigree into a black tangle.
- The scene's backdrops (the sky and cloud layers a field draws round the camera, the
  world map's sky dome and sea of cloud) write depth like scenery, and a layer that
  covers only part of the view, or an alpha-tested cloud card on it, was inked against
  the clear depth beyond it: on Crescent Isle's walk to the cliff a big near-black box
  hung in the empty sky and cloud shapes were traced along the horizon, flickering as
  the camera moved. With the outlines on, `chunk_cpu_draw_model_plain` tracks backdrops
  as `--real-clouds` does (a model of radius 1,000 or more whose bounding sphere holds the
  camera; an interior's walls, smaller, keep their ink), and
  `skies_cel_shade_draw` marks each draw with aurora's `GXSetBackdropHint` (normal
  alpha 2/3; a FIFO command, so it travels with the field's recorded display lists).
  The pass draws nothing on a backdrop pixel and takes no crease from one; scenery in
  front of a backdrop keeps its silhouette, which is inked on the scenery's side.
  `SKIES_CEL_BACKDROP=0` leaves the hint off, for comparing.
- The swirl in the world map's low clouds (objects 5000 and 5001 of cell 2,2, two flat
  discs drawn by `cued_scripted_actor_task`) carries the same hint. It is scenery, lit and
  far from a sphere round the camera, so the backdrop test doesn't take it; with
  `--real-clouds` its rim stood against the open clouds and was inked, a thin black line
  across the foot of the picture. Its depth stays, so the new clouds still end at its rim:
  a hard edge, seen with the outlines off too.
- A ship battle's sky is flat sheets of cloud over and under the ships, each about 33,000 across, whose alpha-tested
  edges were traced along their texels as stair-stepped lines that crawled over the whole sky (Draco's battle, 530, and
  Gregorio's, 520: Mac, 2026-12-30, be9e1a64). They are lit, and the lit drawer asks for a backdrop only with
  `--weather`. `skies_cel_shade_model` now gives the hint to a model that is 14,000 or more in radius and holds the camera
  well inside, in a ship battle only (`ship_sky`). The sheets are 16,463 and 16,779 in the three battles looked at
  (500 too); the largest scenery there is 11,641, and Draco's wall (7,354), which holds the camera as well, keeps its ink.
- A battle on foot under an open sky has flat sheets of cloud inside a dome, drawn by `chunk_cpu_draw_model_effect`, which asked
  for no hint: the sheet's rim was a thin black line along the horizon (Yafutoma's terrace, stage 76: two sheets of radius 5,713
  and height 0 in a dome of 8,990). `skies_cel_shade_battle_model` gives the hint, in the battle mode only, to a model of 2,500
  or more in radius whose centre is within 0.7 of its radius from the middle of the place (`foot_sky`). Measured with one
  battle started on 24 stages (Mac, 2027-01-01): the skies of stages 1, 24, 28, 44, 52, 64, 72 and 76 and the plates under 84
  are 2,511 to 23,688 with the centre at 0.43 or less, and the painted curtain behind the terrace is 3,692 at 0.64. The shaft
  of stage 48 has walls of 3,009 to 7,030 at 0.78 and more, and rooms' pieces are 2,396 or less. One piece there, 7,899, is
  taken too: the dark ground far below loses its faint line against the cave behind it. The terrace's curtain shows as a dark
  grey block with a hard edge when the camera looks over it from above; it is the game's own, there without the outlines too.
- The bigger spells of a battle on foot are cast in an arena of their own: three lit models of radius 1,211, 623 and 619 round
  the middle of the place, the same three for every colour (Pyrum, Crystalum, Wevlum, Electrum and Riselem logged, Mac,
  2027-01-01). The rims of the haze (618.7, its centre 53 up) were thin black lines across the picture, plainest over Pyrum's
  white blast. `skies_cel_shade_model` gives that one model the hint (`spell_haze`); leaving the 623 one out removes
  the same line, leaving the 1,211 one out does nothing. Rain of Swords has another scene, small models drawn by
  `chunk_cpu_draw_model_effect` (the largest 21 in radius), and keeps a faint line round its floor.
- Without aurora's normal buffer (MSAA on, or a device without core features) only the
  depth edges are drawn. The first frame with the option on requests the buffer; it
  exists from the next frame.

## Cost

One snapshot of depth and normals per frame (two full-screen texture copies) and one
full-screen pass with nine texture loads per pixel: well under a millisecond at 1080p
on an M-series Mac. Per-pixel lighting moves the light loop from vertices to pixels for
lit draws only; the Ninja presets enable a single light (game/lighting.md).

On an Odin 2 the lines take 1.1 to 1.4 ms of a picture at 1920x1080, on an Odin 3 about half of that (2026-12-30, `--cel-shade` against
`--cel-shade=bands` in a storm among the rocks). Three rewrites of the shader changed no pixel and gained nothing on the Odin 2: the
desert's hot air in a shader of its own, a nearest sampler in place of clamped loads, and returning no ink in place of `discard` with the
search for thin cutouts in one loop (7c006303: 0.06 ms less on the Odin 3, up to 0.08 more on the Odin 2). The nine reads of depth and normals are what it costs. The rain's
`discard`s, taken out the same way, cost 0.02 to 0.04 more on both.

So now most pixels aren't asked (2027-01-01). A line is gone from half the far plane on, and in the fog, and its full-screen pass is drawn at the depth where it ends: the depth
test leaves out the sky and the far scenery before the shader runs, and a pixel near enough whose fog leaves nothing to see stops after two reads. Under the desert's hot air a
pixel can show a nearer place than its own, so nothing is left out by depth there, nor with MSAA.
With the rain's and the bloom's passes lightened beside it (f5aa1bfa; every look, a storm, 60 pictures a second, two runs a side) the GPU's time for a tick fell by 0.9 to
1.8 ms on an Odin 2, 0.2 to 1.0 on an Odin 3 and up to 0.8 on a Steam Deck. Of 15 places compared on the Mac, towns, a fight, a dungeon and a flight at 120 pictures a
second among them, all pictures were the same but three, by one pixel each (1, 1 and 6 levels of 255, with a handheld's settings).

## Status

The ink reads aurora's normal buffer, which is single-sampled, so it can't be used with
`--msaa` (the launcher greys Storybook and Ink only while MSAA is on, and the game leaves
MSAA off when both are given; Bands only works with it). [graphics-options.md](graphics-options.md)
has why.


Prototype. Built and run on the Mac (2026-10-22): no Dawn or WGSL validation errors.
Checked in the field (Lower City Inn, the Ixa'taka village with a conversation and a
shop menu), in the opening's first battle and on the world map, four ways (off, lines,
bands, both): outlines land on characters and scenery, and text boxes, menus, the
minimap, the battle HUD and the compass are not inked. Bands are subtle under the
Ninja presets' single light; they show most on skin and limbs facing the light.
