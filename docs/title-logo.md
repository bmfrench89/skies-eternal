# The Eternal title logo

The title screen shows the Skies of Arcadia Eternal logo in place of the Legends
logo. `--legacy-title-logo` brings back the Legends logo.

## How the game draws its logo

The title states (`fn_80228C50`, `fn_80228E00`, `fn_80229124`, `fn_802293E0`) share
one opening that draws the 3D sky (`fn_802297C4`) and then three sprite lists of the
title screen object `lbl_802F8A78` through `fn_801D5DD8`. The logo is entry 0 of the
first list (`+0x138`): one 618x263 sprite from texture record 0 of the title atlas
(`/title/ts900000.mld`, entry ts900024, texels 4,6 to 622,271), at 8,30 to 626,293 on
the 640x480 screen. The other atlas pieces are separate sprites: the menu text,
"Press Start", the copyright line and the "Licensed by Nintendo" line.

The logo's only effect is a fade. The list is drawn with slot 0's alpha
(`slots_128[0].value_34`), which a tween takes from 0 to 1 over about 60 frames as the
title appears. In a `--fast` run from boot that is frames 4360 to 4420. There is no
shine, sweep or second pass. The day, sunset and night colours that cycle behind it
are the 3D sky; the logo isn't tinted by them.

## The line the port leaves out

Each of the three lists holds one sprite. The second (`+0x228`, texture record 3) is
"© OVERWORKS/SEGA, 2000,2003", 294x28 at 334,416. The third (`+0x4F8`, texture record
12) is "Licensed by Nintendo", 211x28 just above it at 419,396. The port doesn't draw
the third list: on a fan port the line reads as a claim that Nintendo approved this
build, which it did not (Endymion, 2026-12-10). The four title states leave out the call
(`src/game/menus/title_front.c`), so it is gone whichever logo, texture pack or aspect is
in use. The copyright line stays where the game draws it.

Confirmed by before and after captures of frame 4620 from boot, with "Press Start"
showing, at 4:3 and at `--widescreen` 16:9 (2026-12-10): the only pixels
that differ are in the removed line's box (437,398 to 609,422), and from y 424 down,
where the copyright line is, the two are identical. The New Game and Continue menu was
also captured without it (frame 4740, Start pressed at 4640).

## How the port replaces it

`fn_801D5DD8` (override) sets `skies_sprite_title_logo` while it draws that one
sprite. `fn_80005D98` (override) then gives the sprite the whole texture (coordinates 0
to 1) and, after binding the atlas, loads the Eternal logo into texture map 0
(`skies_title_logo_bind`, `src/features/logo/title_logo.cpp`). The game's depth,
colour and fade apply unchanged, so the new logo fades in on the same frames.

The logo is drawn at 75% of the Legends logo's frame, about the frame's centre (317,
161.5): about 464x197 at 85,63 to 549,260 on the 640x480 screen. At the frame's full
size it looked too large for the title (Endymion, 2026-11-16). `--title-logo-scale <f>`
sets another scale (0.25 to 1.5). The logo is centred art, so `--widescreen` keeps it
in the middle of the window.

The logo then moves left by 1.9% of its drawn width (about 8.7 of 640 pixels at 0.75),
so that the middle of "Eternal" sits over the middle of "Press Start" (Endymion,
2026-11-18: "Eternal" sat visibly right of "Press Start"). The art is centred on its
bounding box, and the box isn't centred on the word: the wing reaches further right
than the "S" does left, and the trim kept a faint glow that runs about 200 pixels
further out on the left than the art does. "Eternal" runs from x 970 to 1918 of the
2784-pixel texture (its glow, rows 1100 to 1120), so its middle is at 0.519 of the
width (`kEternalCentreU` in `title_logo.cpp`). "Press Start" is a game sprite centred
within a pixel of the logo frame's centre (x 317 of 640, measured in Endymion's
2548-pixel capture), so the shift is the word's distance from the texture's middle.
With it, the art's own middle sits about 1.3 pixels right of the screen's centre, the
wing's share. Confirmed by Mac captures of the title and its menu at
scales 1, 0.75 and 0.65, at 4:3 and 16:9: at 1 "Eternal" nearly touches "New Game"; at
0.75 a band of sky separates them (2026-11-16).

The logo is `assets/title/eternal-logo.png`, compiled into the port and decoded once
with libpng into an RGBA texture (`GX_TF_RGBA8_PC`) with a mip chain down to about 128
pixels, sampled trilinearly (`skies_rgba_texture`). It is padded to the frame's aspect,
so the art keeps its own proportions and fills the frame's height, and it is 2784
pixels wide: the frame's width in a 4K window, where the 4:3 picture is 2880 wide.
Smaller windows sample the mip levels.

Confirmed by captures through the fade and the sky cycle, with and without
`--legacy-title-logo` (2026-11-14).

## The intro

The boot intro ends on the logo too (the a299a02 event scene, frames about 1019–1260
of a `--fast` run from boot), and builds it with an effect the title screen doesn't
have:

1. **Fly-in (1019–1056).** Each of the 13 letters S K I E S of A R C A D I A is a chunk
   model of its glyph's outline (`ei090001`–`ei090010`, `ei090024`–`ei090026`, drawn by
   `fn_80287C14`), not a sprite. Each is drawn several times a frame under different
   matrices (the ghost copies), and a new letter starts every 2 frames. Behind each
   flies a light trail (`ei090101`–`ei090110`, `ei090124`–`ei090126`): the glyph's
   outline lofted towards the camera, the near end about 1.8 times larger. It is drawn
   additively (source alpha, one), texture times the material's diffuse. The scene
   adds an offset to that diffuse (bit 0x20 of `lbl_80347EEC`, `lbl_80345818` in
   `fn_8029D698`, as A, R, G, B): its alpha fades the trails in and out, and its red
   part (−0.61) tints them cyan. As each letter lands it flashes white: an untextured
   model just in front of the glyph, with exactly its extent.
2. **Banner (1059–1092).** The LEGENDS banner wipes in left to right: a new
   `ei090011` model every 2 frames, each reaching further right, with a sparkle.
3. **Burst and flash (1094–1110).** A trail of the whole logo's outline (`ei090111`)
   bursts towards the camera. A white silhouette of the logo (`ei090505`, a 128x128
   effect quad drawn by `fn_800A1BA4`, 13 px larger than the logo quad) fades in over
   8 frames, and the flat logo (`ei090504`, 512x512) takes over under it from 1103.
   The flash holds and fades out over 24 frames.
4. **Hold and cut (to about 1244).** The flat logo holds until the scene cuts away.

### How the port replaces it

`src/features/logo/intro_logo.cpp` swaps the art and keeps the motion. It finds the intro's
textures by name in the game's list of loaded textures (`lbl_80347804`), reread once a
frame, and recognises a model by the texture its polygon list binds first.

- **Letters and banner.** `fn_80287C14` (override) asks `skies_intro_logo_model` for
  replacement lists. A letter model becomes one card: a quad cut from the Eternal logo
  (`assets/title/intro/pieces.png`), at that letter's place in our two-line layout. The
  card keeps the glyph's own material commands and is drawn under its matrix, so the
  motion, the ghost copies and the fades are the game's. The layout sits in the glyphs'
  model space, as wide as the glyph row, with its middle as high on
  the screen as the Legends logo's (`kLayoutRaise`, below). Each banner model
  draws "Eternal" with the wing, cut at the share of the width the banner model has
  reached. The cut is soft: the last 6% of the card's width before it fades out in 8
  steps (each its own strip, after a copy of the material command with the diffuse
  alpha scaled), so the wing doesn't appear behind a straight vertical edge.
- **Height.** The layout was level with the glyph S until 2026-12-22, when a player found
  the logo a bit low. The Legends logo is one line and a banner; ours is two lines and
  "Eternal", so with the S's level it reached further down. In the captures of frame 1089
  (Dolphin) and 1090 (port) the Legends logo spans 37.8% to 68.7% of the picture's height
  and ours spanned 38.3% to 76.5%: its middle was 4.2% of the height (20 of 480 lines)
  lower. `kLayoutRaise` raises the layout by that much, 0.104 of its own height. The
  cards, trails, flashes and the flat logo all follow the layout.
  Confirmed by captures at 4:3 and widescreen (2026-12-22): at 1090 both middles are at
  53.1%; in the final hold (1160) ours is at 53.6% against 52.8% (58.0% before), the rest
  being the flat logo's drop shadow. The letters, trails and flash stay in line.
- **Letters in flight.** A piece runs on past its cut into its neighbours' art (see the
  cutting below), which put together makes the logo. But ARCADIA's glyphs share one blue
  backing and touch, so every cut runs through blue and white strokes, and a card flying
  in alone showed it as a torn edge carrying scraps of the next letter: the letters
  looked torn as they tumbled in, 1023 to 1056, in the tick pictures as in the
  in-betweens (Endymion, 2026-12-07). Retail's glyphs fly in clean. So a letter flies in
  with the flight art (`flight.png`: the piece alone, fading out inside its cuts over
  about 2% of the logo's height) and every afterimage draws with it too. The letter
  shows its piece from the frame it is 0.9 units short of rest, where it already lines
  up with its neighbours. Every landed letter is drawn under the glyph S's matrix, and
  the scene draws the letters last to first with the S last, so at the S's draw
  `note_letter` marks each letter within 8 units of the S's matrix (its last steps are
  13.7, 5.7, 0.9 and 0) for the next frame. The S shows its piece once the first letter
  after it does. Switching at rest instead left each letter's seams with its landed
  neighbour as gaps for a frame. Measured on `--fps 60` pictures of ticks 1015-1112
  (`SKIES_FPS=fixed=1`) at 16:9 and 4:3 against d4c4de6a: the pictures differ from 1023
  to 1064 only, while letters and their afterimages fly; 1015-1022 and 1065-1112 are
  identical, and a landed letter looks as before.
- **The banner until the flat logo.** The scene keeps drawing its last banner model to
  the flat logo at 1103, but it draws it after three other models that follow the
  letters (the light rays, which rise from about 1095), and from 1096 the banner drawn
  after them no longer shows: "Eternal" and the wing vanished for those frames, before
  the flash had risen to cover the change, while the letters stayed. Once a banner model
  has drawn the whole banner, the port draws it itself, right after the glyph S's card
  (`draw_banner`), before those models: its own lists, under the banner's matrix as last
  seen relative to the S's, then the depth walk below. The scene's banner models then
  draw nothing. So the banner lasts exactly as long as the letters do. The scene's 13
  banner models step about 0.0755 of the letters' width apart and the last stops at
  0.983 of it, so a share from 0.95 on (`kWholeShare`) counts as the whole banner, with
  no cut and no soft front. (A trace of every model drawn per frame, 1094 to 1097, showed
  the same models in the same order each frame.)
- **With `--fps`.** The pictures between ticks pair each draw with the previous tick's
  by its shape (vertex format, primitive, vertex count) and blend the pair
  (the development notes). Every card was a 4-vertex
  quad, so a card that appears (a new banner model every 2 ticks, a wipe slice, the
  banner moving to after the glyph S at about 1084) paired with another card's quad and
  was drawn half way between them: "Eternal" doubled ("EternalEtern") and the wing
  smeared into streaks for one picture in four, which read as "Eternal" shifting
  around at 0:03 to 0:04 of the 60 fps landing clip (Endymion, 2026-12-07). Each letter,
  white flash and banner strip now repeats its last corner a number of times no other
  card's strip uses (empty triangles), so it pairs only with itself in the tick before
  and a new one is drawn where it is. The same held for the flat logo and its flash, two
  4-vertex strips with the same texture coordinates and centre: the flat logo, new at
  1103, paired with the flash quad of 1102 and was drawn half way to the flash's size,
  so its dark outline showed past the flash's soft edge for one picture. The flat logo
  now draws as a 5-vertex strip (`skies_intro_logo_flat_quad`, `sprite_draw_polygon`).
  Measured on `--fps 60` pictures of ticks 1015-1112 with `SKIES_FPS=fixed=1`, at 16:9
  and 4:3: the tick pictures are unchanged; the in-between pictures lost "EternalEtern"
  and the smeared wing (1068-1084), the dark wing strokes and outline at the flash
  (1103-1105), and many ghost letters in the fly-in (1035-1063).
  The last glitch was a solid "A" right of ARCADIA in the in-between pictures 1063_1
  and 1065_1. The scene draws each letter several times a frame with one model: the
  letter itself, then its afterimages (`putmodel_ex_draw_afterimages`, newest first),
  each fixed at a point of the flight and fading. A trace of the last A's draws
  (1057-1064) showed the letter and up to four afterimages a frame, the oldest freed
  every 2 frames (1058, 1060, 1062, 1064). All the copies share one polygon list, so one
  vertex count: aurora pairs them by their order among the draws of that shape, and the
  copies reach it sorted by depth. When the oldest ran out the rest shifted by one, and
  the landed A paired with the copy that had gone and was drawn half way to it. Now
  `putmodel_ex_draw_afterimages` names each node while it draws it
  (`skies_intro_logo_afterimage`: its address, pose and frame, which stay put while it
  lasts), and `copy_polys` gives each afterimage a list of its own (a variant: the same
  strips with vertex counts no other strip uses), the same one each frame while it lasts.
  A new afterimage takes a variant that none drawn in this frame or the one before has,
  so it pairs with nothing and is drawn where it is; the letter itself keeps the model's
  own list. The same shift had happened all through the fly-in, each time an afterimage
  appeared (every 2 ticks): the incoming letter paired with another copy and was drawn
  near its next tick's place, so the odd in-between pictures from 1025 to 1053 showed it
  jump. They now show it half way between the two ticks. Measured on `--fps 60` pictures
  of ticks 1015-1112 (`SKIES_FPS=fixed=1`), 16:9 and 4:3, against cd315e83: the tick
  pictures are identical; the solid A is gone from 1063_1 and 1065_1; the odd in-betweens
  1025-1053 draw the incoming letter half way; the even ones differ only in the faded
  afterimages' brightness (at most 32 of 255, now blended between the right copies).
- **Trails.** Each trail becomes 24 slices of its card's outline strokes (`edges.png`),
  lofted like the glyph's trail. The whole-logo trail is lofted the same way from our
  full outline (`outline.png`). The strokes are a dim pale sapphire (`TRAIL_RGB` in
  `prepare_intro.py`, near #CFE4FF). While a trail draws, the scene's diffuse offset
  keeps its alpha (the fade) but not its colour, so the trails take their colour from
  their art; `skies_intro_logo_drawn` puts the offset back once the model is drawn.
  Where the slices overlap they add about 1.6 times the stroke colour.
- **Depth.** The game draws the letters as translucent strips into the depth-sorted
  lists (pass 4 of `fn_80287C14`, layers 3 and 4) with depth writes off: the scene's
  muted flag 0x4000 makes `scene_render_layered_pass` set depth updates off around the
  recorded draw. The cloud sea's planes sort after the letters and draw over whatever
  of a letter lies below the horizon. The Legends glyphs sit in one line just above it, so retail
  hides little (the S tail is misted). Our second line, ARCADIA, sits in the cloud sea, where the planes
  covered about two thirds of it, and the fly-in letters A R C A D I A were all but
  invisible. So `skies_intro_logo_drawn` walks each letter card again into the depth
  buffer alone. Colour and alpha updates are off, and depth is LEQUAL with writes on. The alpha test
  (through the translucent slot's globals that `tev_setup_textured` reads) passes only
  alpha 230 and above, compared before the depth write. The planes then stay behind the art.
  They still mist over the card's soft glow, and the ghost copies (faded below 230)
  write nothing. The walk goes over both layers 3 and 4. The strip drawers pick a
  strip's cull mode by the layer (`lbl_80300898`, `lbl_803008C0`), so a card's faces draw in
  only one of them. A first version walked only layer 4, the layer the walker was left on.
  It culled every face and changed no pixel, even with colour on.
- **White flashes.** Each white flash is drawn with its glyph's material and the card's
  white silhouette (`silhouettes.png`), because its own material leaves texturing off.
- **Flat logo and flash quads.** `fn_800A1BA4` (override) moves the corners onto the
  cards' layout as last projected and picks our art. `fn_8000610C` (override) loads
  that art just before drawing, because `fn_801CCD90` binds the game's texture after
  the corners are chosen. The flash draws `mask.png`. The quad is 2D and keeps its 4:3
  shape in the middle of the frame, but the cards were projected through the game's
  perspective, which `--widescreen` widens k times. So the corners spread the cards' x
  by k about the centre (`skies_widescreen_factor`). Without that, the flat logo drew k
  times narrower than the cards it takes over from at 1103.

The art is decoded on a thread of its own, started just before the game boots
(`skies_intro_logo_prepare`): the PNGs, the cut into pieces and the mip chains. The logo's
first frame only makes the texture objects. Decoded there instead, as before 2026-12-17,
the screen stopped for about 480 ms when the logo began on a Snapdragon 8 Gen 2 handheld
(the Odin 2 Portal; reported on an AYN Thor Pro, itsendymion/skies-eternal#1). The thread
takes about 0.56 s there and finishes some 36 s before the logo; if it hasn't, the logo
waits for it and the log says how long.

`tools/title/prepare_intro.py` makes the six textures and `src/features/logo/intro_logo_pieces.h`
from `eternal-logo.png`:

- It splits the logo among the 14 pieces (13 letters, then "Eternal" with the wing),
  with the cuts following the glyphs. Each piece has seed boxes inside its glyph. The glyphs'
  black rims (alpha above 128, R+G+B below 90) go to the piece whose seeds reach them first
  through the art: a flood at half resolution, cheap through bright art and dear through
  dark. Every other pixel goes to the piece of its nearest rim, so the cuts run along the
  gaps between letters and never across a glyph. (Nearest seed box, before 2026-12-07,
  cut ARCADIA's dark faces and left straight edges right of ARCADIA and above the wing.)
  "Eternal" has seeds on its "a" and "l" too: without them the second I's seeds reached
  the top of the "l" first, and the I card carried it, a stray mark under "IA" from the
  I's landing until the flash.
- A piece keeps its own region, plus the neighbours' up to a short feather, times the
  art's halo: the bright and blue parts of the art (opaque), and a soft glow just round
  them. The gaps between letters stay transparent rather than becoming boxes, and the enlarged
  ghost copies show no cut lines.
- The flight art (`flight.png`, grey: only an alpha, in the pieces' cells) is a piece's
  own region alone, times the same halo, fading to nothing at its cuts: a smoothstep of
  two box blurs of the region (`FLIGHT_FADE`, 0.02 of the logo's height).
- The outline strokes are the logo's own white strokes, with wide white areas kept to
  their rims.
- The silhouettes and the flash mask come from the art's bright parts (luminance above
  90), not its alpha. The logo's soft dark glow would turn them into blobs.

`--legacy-title-logo` keeps the Legends logo here too.

Confirmed by before and after captures of frames 1020–1260 (2026-11-14). The
hand-off from the cards to the flat logo at 1103 shows no jump. The trails were
yellow-green until a second fix the same day (see the lessons entry on material
colours): they now read blue-white over the sky and the cloud floor. The depth walk, the
glyph-following cuts and the widescreen quad were confirmed on 2026-12-07. Before and
after captures of frames 1025–1160 and the title fade at 4360–4420 were taken at 4:3 and
at `--widescreen --window-size 960x540`, and compared with Dolphin at 1089 and 1102. ARCADIA
is opaque over the cloud sea, as the Legends glyphs are in retail. The fly-in letters show as
retail's do, and the title screen's logo is unchanged.

The banner's soft wipe front, the banner kept to the flat logo and the I without the "l"
were confirmed on 2026-12-07 by before and after captures at `--widescreen --window-size
960x540`, frames 1030–1160 with every frame from 1092 to 1103: the banner stays and whitens
with the letters up to the flash, Eternal and the wing fade in at the wipe front, nothing
shows under "IA", and frames 1030–1040, 1110 and 1160 are unchanged pixel for pixel.

## The 4K logo

The master is 1875x839, so a 4K window stretches it 1.5 times. `assets/title/eternal-logo-4k.png`
(3750x1678) is the master at twice the size, made by `tools/title/upscale_logo.py`.
Real-ESRGAN alone smoothed away the paper grain, and Codex asked for the whole logo
larger returned it at the same size with the feathers changed. So the master was cut
into six overlapping tiles. Codex's image model redrew each at exactly 2x. The script
lines each redraw up with a 2x upscale of the master (shifts of 0 to 2 pixels). It checks
that the redraw still matches the master (correlation 0.955 to 0.982 at the master's
size; under 0.9 is rejected). It then adds only the redraw's fine detail (the redraw
less its blur), inside the opaque art, feathered across the overlaps. Shapes, colours,
the glow and the edges all stay the master's. Scaled back down, the result differs
from the master only along edges. The outlines are crisper and the grain finer.
(2026-11-14)
