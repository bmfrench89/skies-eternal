# Widescreen

`--widescreen` fills a wide window (first step, 2026-11-15). Off by
default: without it the picture keeps the console's 4:3 shape, with black bars at the
sides of a wider window or full screen (aurora's `AURORA_VIEWPORT_FIT`, set by
`skies_widescreen_frame`). With it, the window opens at 16:9 and the picture follows its shape when it is resized
or made full screen. The code is `src/features/graphics/widescreen.c`.

```
skies-eternal --disc <image> --save-anywhere --widescreen
```

`--no-letterbox` (the launcher's "Cutscene letterbox: Hidden") also leaves out the black
bars the attract intro draws over the top and bottom of the picture
([graphics-options.md](graphics-options.md#cutscene-letterbox)).

## How it works

Aurora sizes its frame buffer to the window (`AURORA_VIEWPORT_STRETCH`), so the game's
640x480 viewport covers the whole wide frame. The width factor k is the frame's aspect
over 4:3 (4/3 at 16:9), read every frame; a frame narrower than 4:3 is drawn as 4:3
stretched.

- **3D shows more at the sides.** The game keeps the screen's edges in its frustum
  record (`lbl_80345850`, set to 0 and 639 by `fn_802970A0` and nowhere else), and both
  its projections and its view culling (`fn_80288C68`) take the frustum's sides from
  them. At each frame boundary the feature moves the left and right edges out by k
  about the centre and rebuilds the projection with the game's own setter
  (`fn_802993C8`). The vertical view is retail's (Hor+). Screen positions the game
  works out for 3D points stay in 640x480 space.
- **2D keeps its shape, centred.** The 2D projection (`lbl_803463C0`, the only
  orthographic one the game loads) has its x row divided by k when it is loaded
  (GXSetProjection's adapter), so the 640x480 layout sits in the middle at 4:3, lined
  up with the 3D.
- **What spans the screen spans the wide screen.** The port already holds each
  primitive's vertices until it closes (`src/sdk/gx_draw.c`). Under the 2D projection,
  each quad, triangle or line (or short strip or fan) whose screen x reaches within 4
  pixels of both edges is a fill, a fade, a backdrop or a copy of the frame drawn back,
  and its x is stretched by k about the centre. Positions are read through the matrices
  the game loaded (GXLoadPosMtxImm and GXSetCurrentMtx's adapters track them), and a
  primitive recorded into a display list under the 2D projection is stretched as it is
  recorded; indexed positions and rotated quads are left alone. A copy of the
  frame (`GXCopyTex` of the 640x480 screen) takes the whole wide frame, because aurora
  maps the copy rectangle over the frame as it does the viewport, so the stretched quad
  that draws it back lines up.
- **2D that is not stretched is cut to the 4:3 area.** Menu panels wait off screen,
  just past the 640 edge, before they slide in, and the wide frame would show them. So
  each 2D primitive that is not stretched is drawn with the game's scissor mapped onto
  the centred 4:3 area, and everything else (3D, fills, display lists, which may load
  their own projection) with the game's scissor over the whole frame. Both are set in
  render pixels (`GXSetScissorRender`): aurora skips a register write that repeats the
  cached value, so setting the game's scissor again would not undo the cut.
  GXSetScissor's adapter has the next draw set it again.
- **Parchment backdrops are stretched as one picture.** The parchment behind the menus,
  the save screen and the battle results is a grid of 64x64 paper tiles under border
  rows, corners and side borders, and no piece spans the screen. Each drawer tells the
  feature as it draws (`skies_widescreen_backdrop`): the shop's `fn_801ABA30`, the save
  screen's `fn_801A4B40`, the field menu's `fn_80195F9C` and the results' `fn_800EA244`.
  The paper layer stretches (the results' compass too: it takes the place of 16 tiles,
  and kept at its width it would leave gaps either side), as do pieces up to 32 high
  (border rows, corners, ruled lines); a taller piece at a side (a side border) moves
  to that side of the wide frame; the art over it stays centred.
- **The in-game HUD and the menus' side panels are pinned to the edges.** A HUD or menu
  drawer that sits at a screen edge sets a pin as it starts drawing and puts the earlier
  one back as it ends
  (`skies_widescreen_pin`, `src/game/include/widescreen_pin.h`; a call in the game's
  UI code, marked `skies:`). While a pin is set, each 2D primitive that is neither a
  fill nor a backdrop's moves (k - 1) x 320 to its side, size kept, and is drawn under
  the game's scissor instead of the 4:3 cut, so a panel that slides in or is parked
  off screen moves as a whole. The move is made in eye space and taken back through
  the position matrix, so a turned piece (the command wheel's ring) moves straight
  sideways. The pins:
  - a side, left or right;
  - a span (`skies_widescreen_pin_span`), for a gauge across the top: each vertex
    moves by an amount that runs from the left pin's to the right pin's across the
    bar's ends, so the orb goes left, the cap right, and the bar and its fill stretch
    between;
  - nearest (`SKIES_PIN_NEAREST`), for a drawer with boxes on both sides: each
    primitive goes to the side its centre is on if it reaches into that side's outer
    quarter (160 pixels), and stays centred otherwise;
  - stay (`SKIES_PIN_STAY`), for a piece that joins pinned art to a point that stays
    put: the drawer moves the pinned end itself (`skies_widescreen_pin_shift`) and the
    piece is drawn where it is, under the game's scissor;
  - a move (`skies_widescreen_pin_by`, or `skies_widescreen_pin_ride` for a point under
    the current span), for text and a cursor on a box drawn under a span: they move as
    the box does where they sit, size kept, so a message box along the bottom stretches
    and its text stays at its left end.

  Text is queued by its drawer and drawn later by the text task (`fn_801E1F3C`), so
  each record remembers, host side, the pin it was queued under (`fn_801E2800`,
  `fn_801E2944`) and is drawn under it. Pinned:
  - field battle: the spirit gauge (`fn_80027C04`, a span over 128..600; its action
    banner, "Attack", stays centred), the status box (`fn_8002356C`) and command
    wheel (`fn_80025624`) at the left, the target box and turn icons (`fn_8002A574`,
    nearest; its leader line keeps its other end on the actor; see "Windows over the
    actors" for the same task's other windows);
  - field: the minimap at the right, with its position marker, trail dots and
    destination dot (`fn_800E340C`, `fn_800E3058`, `fn_800E29CC`, `fn_800E23B0`);
  - world map, sailing: the altitude gauge at the left (`fn_8016B1E4`) and the compass
    with a pursuer's bearing at the right (`fn_8016BF54`);
  - ship battle: the spirit gauge (`fn_8012B47C`, a span over 120..600), the command
    wheel (`fn_8012CA4C`) and the ship panel (`fn_801331AC`) at the left, the command
    list (`fn_8012E640`) at the right, the captions along the bottom by column
    (`fn_8012F958`: slots 0-3 left, 4-7 right), and each ship's tag on its side
    (`fn_8015887C`: the player's ship at x 42 left, enemies at x 502 right);
  - the save and load screens (title Load, in-game Save, card mode and `--save-files`):
    the "Load"/"Save" title box (`fn_801A6344`), the slot and Yes/No boxes
    (`fn_801A5D08`, `fn_801A5FD8`) at the left; the progress bar between the memory card
    and the console (`fn_801A4FFC`) by a move that runs from the left pin's, where it waits
    off the side (x -330), to none where it stops, x 160 to 480, the middle of the screen
    (since 2026-12-30: pinned left all the way, it stopped left of the wide frame's
    middle); the file list's rows with their faces (`fn_801A54AC`)
    and its scroll arrows (`fn_801A1FBC`) at the right; the message box along the bottom
    a span over 64..576, its text and blinking cursor (`fn_801A5274`, `fn_801A66AC`)
    riding its left end;
  - the shop (Erinn's): the title box, gold window, Buy/Sell/Exit buttons, price panel
    and comparison panel (`fn_801B66F8`, `fn_801B6950`, `fn_801B6420`, `fn_801B2430`,
    `fn_801B277C`, whose shadow spans the 640 and goes with it by `skies_widescreen_pin_whole`
    since 2026-12-30: as a fill it stretched into a dark patch beside the panel) at the left; the Buy and Sell lists with their page markers
    (`fn_801B58E0`, `fn_801B1B3C`) and the selected item's tag (`fn_801B11EC`) at the
    right; the description box along the bottom a span over 64..576 (`fn_801B5FA8`), its
    text, and the exchange menus' cursor triangle on it (`fn_801B60E8`), riding it. The
    ship parts shop's panels take the sides the first trace gave them (`fn_801AFAA4`,
    `fn_801B02F4`, `fn_801B0F1C` left; `fn_801ACE70` right);
  - the battle results: the party's rows (`fn_800E9B04`) at the left, the result rows
    (exp, elements, stat gains, items: `fn_800E6554`, which draws `fn_800E88FC`,
    `fn_800E8C6C`, `fn_800E9044`, `fn_800E9424`) at the right, and each level-up marker
    (`fn_800E7D0C`) with the panel it sits on;
  - the title: its copyright line at the bottom right (the second panel of `fn_80228C50`,
    `fn_80228E00`, `fn_80229124`, `fn_802293E0`; the port leaves out the third,
    [title-logo.md](title-logo.md)).

  A box the save screen parks across the left edge (the titled box at x -240, under
  `skies_widescreen_offside`) keeps the offside rule instead of its pin, so its few
  visible pixels stay on the backdrop's torn edge; on the screen or sliding, the No box
  (x -8) is cut at the wide frame's left edge as Dolphin cuts it at 4:3's.

  The effects that play on a status window (its digits, popping, sweeping and pulsing
  icons, and their fading copies: `fn_8021F330`, `fn_80220074`, `fn_8021FC5C`,
  `fn_8021F8A8`, `fn_8021F0EC`) run as tasks of their own, after the window, so the
  window's draw (`fn_8021C62C`) remembers its pin, host side, and each effect takes it
  (`skies_widescreen_pin_remember`, `skies_widescreen_pin_recall`).

- **How far pins reach (`--hud-aspect`).** On a very wide frame the HUD and panels at
  the frame's edges would sit far from the middle. Pinned art moves by (h - 1) x 320,
  where h is the smaller of k and the limit `--hud-aspect` gives (an aspect as w:h or a
  number, at least 4:3, or `full` for none; 21:9 by default, so h is at most 1.75), and
  is cut to that centred area (`skies_widescreen_clip` mode 2) when the frame is wider. Spans,
  nearest, a move and `skies_widescreen_pin_shift` use the same h. The 3D view, fills
  and backdrops (their paper and side borders) still reach the frame's edges. At 16:9
  and 21:9 nothing changes; at 32:9 (`--window-size 1706x480`) the panels stop at the
  21:9 area's sides. The launcher has it in Graphics, beside Widescreen ("Gauges and
  panels reach": 21:9, 16:9, the whole screen).
- **Windows over the actors.** The field battle's status-window task (`fn_8002A574`)
  draws the target box at the top right (layout 2) and, for every other layout, a window
  with a name and HP gauge over an actor, placed where a point above the actor projects
  (`fn_80029B70`, battle_name_label_place). 3D screen positions stay in the 640x480
  space, so such a window already sits over its actor in the wide frame; it is drawn
  where it is, whole, under `SKIES_PIN_STAY`. The placer clamps a window to x 0..544 (or
  catches one just off a side) to keep it on the 4:3 screen; with the feature on each
  bound moves out by (k - 1) x 320, so a window follows its actor into the side areas.
  Until 2026-12-20 these windows were drawn under the task's nearest pin, which moved
  each piece in an outer quarter to the frame's side: a window part way out split, its
  name over the actor and its gauge (k - 1) x 320 away. A player saw it on a 16:9
  Android handheld (a deck battle: "Soldier" and its gauge apart, Aika's gauge off to
  the left). The trace table's "Left status window" row was this.
- **What stays centred.** The field menu and its screens: the party's rows at the left
  and their stats at the right read as one table row by row, on a parchment that fills
  the screen, so pulling the columns apart would leave each row's stats a screen-width
  from its name. The battle results' exp and gold bar at the top (`fn_800E9F28`, x 64 to
  584) and the panel that rises from the bottom (`fn_800E96C0`, x 152 to 512): centred
  at 4:3, nowhere near a side. The title's
  logo, PRESS START and New Game/Continue: centred art. The message window and its
  arrow (it spans the frame already), the discovery card (picture and text read as
  one card), dialogue portraits and the world map screen's text were left as they were
  (see "Deferred"). Shop windows no traced session opens (the label and icon windows,
  the option list, the discovery and wanted lists, the equipment detail window) stay
  centred until a trace shows where they sit.
- **Wide art.** A texture pack (`--textures`, [texture-packs.md](texture-packs.md)) may
  replace a full-screen picture with a wider image under the same name: the original's
  texels in the middle, new ones either side. The list of such pictures, with the texels
  each adds left and right, is kept in widescreen.c (`wide_art`): the opening's emblem
  (192 texels on the left) and three of the attract sequence's story pans (152 each
  side). When the pack is indexed, each name whose PNG has the original's height and
  the wider width at the same scale is taken as wide art (`skies_widescreen_art_scan`,
  logged). A 2D quad textured with one, at least 600 units wide, is then drawn as it
  was, its u remapped so the original texels keep their place, plus a quad at each
  side that grows, at the quad's units per texel, in its edge's corner colours
  (`widen_art` in gx_draw.c, `skies_widescreen_art`). The quads are drawn as triangles
  split along the game's own diagonal: the emblem's four corners have four colours,
  and splitting along the other diagonal changes the picture. With or without
  `--widescreen` the added sides start off screen at 4:3, so 4:3 looks as before (the
  emblem at frame 1500 matches the pack's 4:3 texture to within one level, apart from
  the line noted below); a wider frame shows them instead of a stretch. Without such a
  pack nothing changes. The texture is the one last loaded into GX_TEXMAP0 (the map the
  game's 2D pictures use), named as aurora names it (XXH64 of its GX data,
  `skies_texture_key`). The pack's emblem must keep the retail texture's last rows (its
  1-2 texel rim, then white, from texel row 476): the screen's last row samples across
  them, which gives the retail picture its thin light line along the bottom.
  aurora loads a replacement on a worker thread and binds the original until the image
  is published, so wide art is remapped only once its image is loaded (aurora's
  `replacement_loaded`, `skies_texture_replacement_loaded`); until then the quad is drawn
  as it would be without the pack. Each wide art the pack has starts loading when the
  pack is indexed (`prefetch_replacement`, `skies_texture_pack_prefetch`), so it is
  normally ready long before the attract or the opening first draws it.
- **Full-screen pictures keep their shape.** The boot intro's text, the attract's story
  pans and the opening's emblem are pictures over the whole screen, drawn by one
  function, `effect_quad_draw_fullscreen` (fn_800A1BA4, the quad of
  `fullscreen_quad_effect_task`'s effect). The spans-the-screen rule stretched them
  along with the screen. That function now draws a textured quad in picture mode
  (`skies_widescreen_picture`). In that mode a 2D quad at least 600 units wide, its
  texture at least 256 texels wide (`PICTURE_TEXELS`) and its u running along x, is
  drawn as at 4:3 and cut at the 4:3 edges. A quad at each side then repeats the texel
  column at that edge out to the wide frame's side (`skies_widescreen_picture_sides`,
  through `widen_art` in gx_draw.c, after wide art, which wins). The quad's
  two triangles are cut at those edges with their colours and texture coordinates taken
  there (`cut_picture`), so a picture with a fade across it (the emblem) is shaded as at
  4:3. On the intro's flat
  grey card and the pans' paper the sides match the edge. The emblem's quad runs on
  past the right edge into the texture's unused white, so the cut keeps that hidden as
  at 4:3. What that function draws with a smaller texture, or without one, still
  stretches: the grey behind the intro text (8x8), the smoke and haze (64, 128 C4), and
  the flashes. Its textures always come from a file's texture list, never a frame copy,
  so a copy of the screen is never taken for a picture. The scene path (2.0) draws a 2D quad
  after its drawer has returned when anything 3D waits, so the item keeps the mode
  (`TexturedArgs.picture`, scene.c) and sets it again as it is drawn. The rule cannot be general: a
  frame copy (the screen filter, the battle screenshot) is as wide as a picture, and
  the texture the port can see in map 0 is not always the one drawn (the screen filter
  samples map 2 while map 0 holds a stale 256x256 texture).
- **The battle transition covers the wide frame.** When a random battle starts, the
  field's last frame shatters: `effect_model_draw_pieces` (fn_80098DA4, run by
  `effect_transition_driver` from `encounter_transition_step`) draws the pieces of a 640x480 template sheet set at the
  projection's distance, textured with a capture of the frame. In the widened 3D view
  that sheet covered only the 4:3 centre, so the transition stayed 4:3 (a player report,
  2026-12-18). The capture already holds the whole wide frame (aurora maps the copy
  rectangle over it), so the drawer scales view-space x by the width factor before its
  first translate, and the pieces start where the wide frame was and fly out stretched
  with it. With the option off the factor is 1. Checked on the Mac (2026-12-18, s35 replay,
  frames 29,580 to 29,640, the boss on the world map): at 16:9 the pieces fill the frame
  from the first one (29,590) and line up with 29,588, no seam or squeeze; without
  `--widescreen` every capture, the RNG trace and the cards match main exactly.
- **A move's blur covers the wide frame** (2027-01-01). The battle commands "SCREEN BULLER" and
  "SCREENSHOT" copy the frame and draw the copy on a flat model before the camera, as wide as the
  4:3 view at the projection's distance (`battle_command_screen_effect`, fn_8003484C). The copy
  holds the whole wide frame, so it was squeezed into the 4:3 middle for as long as the effect
  ran: twice in Drachma's victory pose, whose picture jumped between 4:3 and 16:9 (a player's
  report, itsendymion/skies-eternal#7). On the Mac with 2.3.0 that was ticks 4,087 to 4,095 and 4,107 to
  4,120 of a won battle, 0.76 of the width. The drawer scales view-space x by the width
  factor first, as the battle transition does. Confirmed on the Mac (86f3b074): the pose is wide on every
  tick at 16:9, 21:9 and 60 fps, with the middle at the 4:3 run's scale; Enrique's Royal Blade
  ("SCREENSHOT") had the same squeeze and lost it.
- **A light's glare covers the wide frame** (2027-01-01). The lens effect "Eff_ShamLensFx" washes the
  whole screen with a light's glare: a 640x480 quad that `streak_quad_update` (fn_8011E72C) queues
  and `field_quads_sort_and_draw` (fn_8011D548) puts back into the 3D view. Drawn in 3D, it is never seen by the
  spans-the-screen rule, and it covered only the 4:3 middle (a player's report: the ladder outside
  Alfonso's ship). The wash is now widened by the width factor as it is queued (`queue_glare_wash`), and
  the effect's test for its light leaving the screen takes the wide frame's sides. Confirmed on the
  Mac (7b07200a against 9c88ce2e, `opening-antonio-battle.txt`, frames 24,942 to 25,108): at 24,950 the step in
  brightness at the 4:3 borders went from 19.8 and 25.4 levels to 0.2 or less, 21:9 is covered to
  both sides, the 4:3 middle is the same in 67 frames, and without `--widescreen` every pixel of
  15 frames is. The wider test for the light has not been seen to matter in a run yet.
- **Effects at the sides** (2027-01-01, a read of every drawer that fills the 640 width or tests
  a point against it, after the ladder's glare):
  - the battle command "SCREEN EFF" (`battle_draw_fullscreen_fade`, fn_80034690) draws a swaying copy of the
    frame over the screen, put back into the 3D view as the glare was: the quad is widened by the width factor
    (`battle_draw_screen_quad_at_depth`, fn_800331CC);
  - particles, smoke and flames (`effect_particle_draw`, `smoke2_child_particle_task`, `child_particle_task`,
    `child_particle_task_culled`) and the pieces of lightning and ribbons (`route_ribbon_draw`) were left out once
    their point was past the 640 width plus their size: the tests take the wide picture's sides
    (`skies_widescreen_margin`);
  - a light's trail (`light_locus_draw_trail`, fn_8011BD5C) is drawn in 2D and was cut at the 4:3 sides: a piece
    past them is drawn under `SKIES_PIN_STAY`, where it is, uncut;
  - a screen wipe that slides away (`fade_wipe_draw`) no longer spans the screen as it moves, so the frame it
    shows would have gone back to 4:3: it is stretched all the way (`skies_widescreen_backdrop`).

  Confirmed on the Mac (33acf9e against 8d16fb0, 16:9): Ramirez's entrance (event battle 53, the one battle file
  on the disc with "SCREEN EFF"), squeezed to 4:3 between white bars until about frame 2,737, fills the picture, at 21:9
  too; fire at the right of the Rains cutscene (frame 7000), sparkles, debris, a fireball and steam in the opening (2506,
  2907, 4426, 4462, 27902) and sparks round a rift in s35 (2212, 16018) are no longer missing. A particle that is drawn
  also steps its animation, so the random chain could have moved: the RNG traces, cards and battles match in all four
  replays. Without `--widescreen` the four replays draw the same; the shop, field menu, journal, save and crew menus do
  at 16:9. Not seen in a run: the sliding wipe (no wipe found in the map files slides) and the light's trail (set up in
  the Rains cutscene and ship battles 523 and 577, never drawn there; me115c has it too and was not run).

  A full-screen fade, flash, tint or frame copy drawn in 2D spans the screen and was wide already: the script
  fades, the rain zone's dark and thunder, the screen overlays, the haze filters, the battle swirl, the wave
  transitions and "Eff_ScreenFX1". `screen_transition_grid_draw`'s small tiles would stay 4:3, but nothing starts it.
- **The title's sky reaches the sides of any frame** (2026-12-20). The title's day cycle
  (`title_draw_cycle_scene`, fn_802297C4) draws one of four flat sky panels (ts900115,
  117, 119 and 121 in title/title0.mld) under a fixed camera, cross-fading to the next.
  In the widened view they reach the frame's sides only up to about 1.95:1 (k 1.46):
  at 2340x1080 they covered x 118 to 2226, and the sides showed the clear colour above
  and the cloud floor (ts900116, whose billboards reach further) below. An Android
  player on a 19.5:9 phone saw it in the day and sunset phases. When k is above 1.44
  (`TITLE_SKY_REACH`, a little under the panels' reach so they overlap the sides), the
  drawer scales view-space x by k / 1.44 before the panel's translate, so it stretches
  about the screen's centre. At 16:9 and below, and with the option off, nothing changes.
- **Cutscene shots past the set slide or zoom** (`--cutscene-bars`; 4:3 bars 2026-12-20,
  the zoom and the slide 2026-12-21). Some sets were only built as far as the 4:3 view
  reached, or keep something staged just past its edge: in the opening (me201a) the
  Valuan ship waits at the right of Fina's ship by the moon and as it heads for the
  horizon; on the Moon Stone night (me202a) Aika and Vyse are taken away just past the 4:3 right edge as
  they reach the lookout's ladder; in the throne room (me299a) cut 9's upper gallery rail
  ends in mid-air on the left.

  A listed shot says how far its set holds up on each side (`left`, `right`, in 4:3
  half-widths from the middle: 1 is the 4:3 edge, a frame of width factor k shows k each
  side). When the two together cover the frame, the view slides toward the side with more
  set, as little as it must, and keeps the game's scale: the 3D screen's centre moves (a
  lens shift, which for these small slides gives the picture a slight turn of the camera
  would). Only when they do not is it zoomed in, by just enough: the screen's distance is
  the game's times the zoom, so the picture stays wide and gives up a little at the top
  and bottom, and a zoomed shot can keep its bottom (or top) edge where 4:3 has it.
  `skies_widescreen_framed`, called by `view_set_projection_centre` (and through
  `skies_widescreen_field_of_view` by `view_set_field_of_view`), applies both; the game's
  own screen maths reads the same distance and centre. The zoom is the Skies recomp's
  technique (ogdanimal/SkiesOfArcadiaLegends-Recomp, `patches/game/cutscene.c`, its issue
  #10, the same player's report); the slide is the port's, after Endymion found the zoom
  cutting into the throne room's framing (2026-12-21).

  A shot starts at any of the script VM's ten camera commands (opcodes 0x21, 0x2D, 0x2E,
  0x2F, 0x32, 0x34, 0x79, 0x7D, 0x8B, 0x9F: `script_command_parse` calls
  `skies_widescreen_script_command` after each decoder) and is keyed by the script's name
  and an FNV-1a hash of the command's words, as the recomp keys it, so its keys carry over:
  the scripts are loaded with their words in host order, so the hash sees the values the
  recomp's did. It lasts until the next camera command, another script load, the player
  getting control back (`player_control_locked` 0) or a battle (main mode 7). The framing
  for a frame is decided at the frame boundary (`skies_widescreen_frame`), which puts it
  on the cut's first frame. Every camera command logs `shot <script> <key> (command XX, N
  words)`, with `: listed` when it matches. To add a shot: play to it, read its key, and
  measure each side on a wide `--cutscene-bars none` capture by the set's last piece on
  that side (a rail, deck or wall ending in mid-air counts, not only black voids), then
  try the reaches without a rebuild with
  `SKIES_SHOT_TEST="script:key:left/right[:bottom|top]"` (one number for both sides;
  comma-separated, up to four). `--cutscene-bars all` shows every scripted shot at 4:3
  with black side bars instead (an aurora custom draw, widescreen_bars.cpp, pushed just
  before the frame copy, a frame late so the bars change on the cut's first frame);
  `none` leaves every shot wide. The launcher's "Cutscene framing" sets it; the default
  is `listed`.

  Listed (widescreen.c `listed`, left / right), measured on the Mac (2026-12-21) on wide
  captures with reach lines, with a little margin:

  | Shot | Key | Left / right | 16:9 | 21:9 |
  | --- | --- | --- | --- | --- |
  | me201a heading for the horizon (hull at 1.34 right until ~3160) | f62be063 | 2.5 / 1.28 | slide 0.05 | slide 0.47 |
  | me201a by the moon (hull's nose at 1.156 right, 4513 to ~4630) | e6946063 | 2.5 / 1.13 | slide 0.20 | slide 0.62 |
  | me202a the lookout's ladder (Vyse and Aika vanish at 1.0 right; Fina waits at 1.92 left) | a5940371 | 1.88 / 1.0, top kept | slide 0.33 | zoom 1.22 |
  | me299a cut 9 (red rail ends at 1.134 left, 2242 to 2262) | aa7a9bcf, ad1c8d81 | 1.10 / 2.5 | slide 0.23 | slide 0.65 |
  | me230a throne room, Enrique by the gallery (void left; Alfonso cut off at 1.8 right) | 94418d86, 21392c00 | 1.0 / 1.8, top kept | slide 0.33 | zoom 1.25 |
  | me230a throne room, Belleza | 16e6016a | 1.26 / 2.5 | slide 0.07 | slide 0.49 |
  | me230a throne room, along the gallery | 4c4f6113, ca2b8ba8 | 1.12 / 2.5 | slide 0.21 | slide 0.63 |
  | me230a throne room, the gallery | 2dfedf5a | 1.06 / 2.5 | slide 0.27 | slide 0.69 |
  | me230a throne room, a turn by the gallery | 5ada57f3 | 1.16 / 2.5 | slide 0.17 | slide 0.59 |
  | me230a throne room, the gallery again | efa05458 | 1.21 / 2.5 | slide 0.12 | slide 0.54 |
  | me230a throne room, toward the throne (with the unkeyed path dfbb029f) | 412c1e92 | 1.07 / 1.07 | zoom 1.25 | zoom 1.64 |
  | me101c hangar deck over the cloud sea (from 1.13 right) | 30570369 | 2.5 / 1.1 | slide 0.23 | slide 0.65 |
  | me099i ship deck, Moegi by the deck house (from 1.04 left) | d312809c | 1.01 / 2.5 | slide 0.32 | slide 0.74 |
  | me017i Galcian before the army, a flashback, and the crossfade into it | 57f0e4b9, 879b1d50 | 1.2 / 1.05 | zoom 1.19 | zoom 1.56 |
  | me017e the Delphinus's bridge shutter, and the pan after it | cb7101ab, ddb701ad | 1.16 / 1.16 | zoom 1.15 | zoom 1.51 |
  | me250a history: burning island on a fire card (from 1.08 left, 1.17 right) | dc316efd | 1.07 / 1.11 | zoom 1.22 | zoom 1.61 |
  | me250a history: burning plain on a fire card (from 1.16 left, 1.13 right at the horizon) | 1f16a063 | 1.155 / 1.125 | zoom 1.17 | zoom 1.54 |
  | me249a Rains of Destruction: sky card (from 1.26 left, 1.26 right) | e7766063 | 1.23 / 1.23 | zoom 1.08 | zoom 1.42 |
  | me249a Rains of Destruction: tilted sky card over the dome (from 1.06 left, 1.08 right) | 825b6063 | 1.03 / 1.05 | zoom 1.28 | zoom 1.68 |
  | me249a Moonstone cannon on a blue sky card (from 1.23 left, 1.23 right) | 013ba733 | 1.2 / 1.2 | zoom 1.11 | zoom 1.46 |
  | me249a Moonstone cannon, its beam (sky card from 1.23 left, 1.65 right) | 20d77a55 | 1.22 / 1.62 | slide 0.11 | zoom 1.23 |
  | me250a history: palace hall on fire, right wall missing (from 1.0 right) | de9f7a00 | 2.5 / 1.0 | slide 0.33 | slide 0.75 |
  | me250a history: Valua lower city on a cliff card (from 1.1 right; the cliff ends past 2.05 left) | faeefe18 | 2.05 / 1.07 | slide 0.26 | zoom 1.12 |

  Slide against zoom, judged on captures at 16:9 and 21:9: sliding keeps each shot's
  framing (cut 9's left edge sits where 4:3's is, so Alfonso's gesture reads the same);
  zooming cut Gilder's head in cut 9 at 2186 and the moon's top at 21:9. Left off after a
  look at the captures (Endymion, 2026-12-21): the recomp's look up at the Valuan bridge
  (me201a 90763369), whose deck plate's pointed ends show at about 1.13 on both sides,
  which reads as the ship's shape at 16:9 (at 21:9 two loose deck plates float at the
  sides), and which cannot slide: its zoom (1.19 at 16:9, 1.56 at 21:9) crops the
  searchlights; and the throne room's cut 7 (me299a 46468716), a sliver of void on the
  right at 1.73, 21:9 only. Cut 8 (046b1a6c) holds past 2.2 on both sides.

  From me230a down, the table comes from a sweep of the cutscene scripts (2026-12-21): of
  6,141 shots in 242 scripts, 5,297 were seen, played or rendered in photo mode at the
  command's own camera; 44 were flagged, and Endymion chose to fix the 23 plainest and
  leave the rest until a player reports one. Every entry was then played on the Mac and its
  reaches corrected on the captures. Three of the 23 came off: me230a a3946295 and 2e9d9722
  show no void in the game (the renders were wider than the game's own view there), and
  me017i 08eb748f only showed the crossfade's picture of the shot before. Commands that
  carry on one view (Enrique's two, the gallery's pose and path, the crossfade into the
  army, the bridge shutter and its pan) share one framing, so the picture does not jump in
  the middle of a shot. `camera_end` (0x7D) only stops the camera's path, so the framing
  stays until the next camera command, the player's control or another script. A command
  over 0x100 bytes gets no key and plays with the framing of the shot before it (me230a
  dfbb029f, under 412c1e92).

  Checked on the Mac (2026-12-21, the opening at 1280x720 and 1680x720): the three me201a
  keys are logged at frames 3003, 3361 and 4512; the framing changes on the cut's first
  frame (3004, 3362, 4513) and the next shots (3485, 4998) are unframed from theirs, every
  frame before a switch equal to the `none` capture. Without `--widescreen` the opening
  replay matches main (regress compare PASS, same RNG and GX traces). The recomp's 1.10 /
  1.10 for the ladder zoomed the shot and still showed Aika as she vanished, so it was
  measured here (reached by a warp). Known gap: a ship battle does not change main mode, so
  in `all` mode a field shot can last into one (seen only on black frames in s35).

## Still to do

- **HUD the replay sessions do not reach.** A HUD piece no trace has met may still
  sit at the old 4:3 edge. `--trace-2d-callers` finds its drawer, and "Edge pinning:
  who draws what" below lists the ones found so far.
- **3D sets that end at the old edges.** Some scenes were built for the 4:3 view, and
  the wider view shows where they stop. A pass over the four replay sessions (opening,
  s35, s35-sail, shop) at 16:9 every 100 frames and at 21:9 every 200 frames found two:
  - the s35 replay's ship-battle cutscene (frame 29700, one shot of a few frames): the
    set ends in a straight vertical edge about 15 pixels (of 640) right of the old
    right edge, black beyond it, at 16:9 and 21:9;
  - the title's sky beyond about 1.95:1 (the opening and the shop, frames 800 to 1400):
    black at the sides, with the cloud floor in the lower corners. Fine at 16:9; fixed
    since (see "The title's sky reaches the sides of any frame").

  Black side areas in other scenes are 2D, not 3D: the red battle backdrop (fixed,
  below), the world map screen (s35 frame 38100: its map art is 4:3 with black around
  it), and a whitish veil over the opening at frame 25000, drawn only over the
  4:3 area (the ladder's glare, fixed since: see "A light's glare covers the wide frame"). The Noxus arena (s35-sail 15600 to 17600) has a black background in the
  set itself and looks right.

  Finding more: a capture is a candidate when a long vertical edge (one that spans at
  least 45% of the rows) stands in a side band away from the exact 4:3 edge, or when the
  side bands are much darker than the middle. Both tests also fire on dark scenes and on
  2D, so the candidates need a look; a 3D one is confirmed when the 4:3 capture of the
  frame shows the set reaching the screen edge. The fix is a shot on the
  `--cutscene-bars` list (above), keyed by its logged hash. The s35 ship-battle shot (script me524a, camera
  position -100,300,1100, frames 29,683 to about 29,750, one camera path from the
  monster's close-up to the Little Jack) is not listed yet; its key is in the log of a
  widescreen run.
- Hor+ shows objects at the sides that 4:3 left out (a polygon at the left of the
  opening's frame 9300, a plant in the s35-sail replay's 13500). Nothing has looked
  wrong yet; markers over 3D objects that test a screen position against the 640
  width may still hide early near the new side areas.
- **Menu screens no session reaches.** The ship parts shop's pins come from the first
  trace (2026-11-15) and have not been seen pinned (the s35 replay no longer reaches the
  shop at 65742); nor have the exchange menus' cursor triangle and the shop windows
  listed under "What stays centred".

## Deferred: revisit later

Decided not to do for now (Endymion, 2026-11-15); come back to these.

- **Pinning the remaining full screens to the edges.** The save and load screens, the
  shop, the battle results and the title's copyright line are pinned (2026-11-24,
  reversing the 2026-11-15 choice to pin the HUD only). These keep the centred 4:3
  layout, over the widened 3D or parchment:
  - the field menu and its sub-screens (see "What stays centred": its columns read
    across);
  - the message window and its arrow;
  - the discovery card (picture left, text right);
  - dialogue portraits;
  - the world map screen's text and route-camera markers.

  Pinning any of them means pinning a whole sliding panel in its drawer. The drawers
  are in "Edge pinning: who draws what". Dialogue portraits were not traced: no
  recorded session opens them.
- **3D sets that end at the old edges, beyond the throne room** (the s35 ship-battle
  shot at frame 29700). Left as it is; the `--cutscene-bars` list can take the ship-battle shot.
  (The title sky, listed here until 2026-12-20, is widened in its drawer.)
- **The emblem zoom stopgap** was dropped in favour of the wide art, which is done.
- **Stills and screens not traced yet:** the ts000700–723 sepia stills, the world map
  screen's 4:3 map art (s35 frame 38100), and the whitish veil over the opening's 4:3
  area at frame 25000. The credits (their staff portraits stay 4:3 over black), the
  warning screen and a Game Over were traced with `--trace-2d-stretched` (2026-11-23):
  none has a stretched picture.
- **A hang on exit** once, in a 21:9 run with the wide-art pack, inside aurora's
  texture-replacement shutdown (waiting on a worker, `texture_replacement.cpp:1706`).
  Seen once; not investigated.

### Fixed on the Mac (2026-11-15)

- **The Dark Rift's fog** (s35 replay, frames 1100 to 1600) stopped at the 4:3 edge:
  it is one 482-vertex triangle strip across the screen, longer than the 8 vertices
  the stretch took at once, so it was drawn unstretched. A strip or fan is now taken
  whole up to 1024 vertices (SKIES_WIDESCREEN_VERTICES).
- **Two dark bars at the save screen's old left edge** (s35 replay, frame 2100): the
  shadow of a titled box (fn_801A5D08) that waits off the screen's left side, x -240
  to 11. At 4:3 its 11 visible pixels fall on the backdrop's dark torn edge; with the
  side border pinned out they fell on paper. While that box draws, its art hanging off
  a side whose border was pinned, and reaching less than 16 pixels in, moves out with
  the border (skies_widescreen_offside). The header's and slot's left ends, also at
  x -8 to 8, belong to boxes on the screen and stay.
- **The red battle backdrop stayed 4:3** (s35 replay, battle from frame 52152, frame
  53000 shows it): a 2D sheet drawn from a display list that loads its own position
  matrix into slot 3 before its quads. Loads made while a list records were not
  tracked, so its quads were read through the slot's stale matrix, landed off the
  screen's span and were not stretched. A list's loads are now tracked while it
  records, and the tracked state goes back to the list's start when it ends
  (skies_widescreen_record), since the loads take effect only when the list is
  called.

### Fixed on the Mac (2026-11-23)

- **A sliver of the No box at the wide frame's left edge** whenever the save and load
  screens' Yes/No was up (title Load and in-game Save, card mode and `--save-files`,
  16:9 and 21:9; Endymion saw it on Android at 1920x1080 too). The Yes and No boxes
  (fn_801A5D08) rest at x 4 and -8, so at 4:3 the No box runs off the left edge and is
  cut there, as in Dolphin. The offside rule above moved its left end (x -8..8, and its
  shadow) out with the pinned border and drew it uncut: 8 units of box at the wide
  frame's edge and a notch at the old 4:3 edge. The box now turns the rule on only while
  it waits at x -240 (skies_widescreen_offside's caller decides); on the screen or
  sliding, it is cut at the 4:3 edge as at 4:3. The message box running off the bottom
  is retail (Dolphin at 4:3 shows it too).
- **The boot intro's text stretched** with the screen: it is a 512x512 C4 texture of
  rendered lines (not font glyphs) on a quad at x -32..672, so the spans-the-screen
  rule made the letters a third wider at 16:9, as Dolphin's widescreen hack does. It
  now keeps its 4:3 shape ("Full-screen pictures keep their shape" above), and so do
  the other pictures its drawer shows, the attract's story pans and the opening's
  emblem. 4:3 is pixel-identical (95 attract frames).
- **A light band on the opening's emblem with the wide-art pack**, on its first frames
  (from x 592 at 16:9; at 4:3 and 21:9 too). aurora loads a pack's image on a worker
  thread from the texture's first bind and draws the original until the image is
  published at the end of a frame, but the wide-art u remap was applied by name from the
  first frame, so the retail 1024x1024 texture was sampled with the wide image's
  coordinates: its picture shifted 192 texels left and its unused white past texel 640
  came onto the screen. Frame by frame over the opening route (frames 1462-1500, then
  every 12 to 1900), the band showed on 1463-1467 at 4:3 and 16:9 and 1463-1465 at 21:9,
  the frames before the log said the image was loaded (the 4x emblem is a 4864x4096 PNG
  with its mip chain built as it loads); the session that first saw it caught it at
  frame 1500, on a slower load. Wide art now waits for its image (aurora's
  `replacement_loaded`) and is drawn as without the pack until then, and the pack's wide
  art starts loading when the pack is indexed (`prefetch_replacement`), so the emblem
  is wide from its first frame (1462). Checked at 4:3, 16:9 and 21:9: no band; the
  frames once loaded are identical to before the fix (64 of 64 per ratio); with the
  prefetch switched off (the worst case: the load starts at the first bind) the waiting
  frames are identical to the run without the pack and there is no band either. Dolphin
  at 4:3 shows none over the same fade-in (frames 1440-1563, every 3). aurora
  keeps no texture cache on disk, so every start loads the pack cold (2026-11-23).
- **A sweep for other stretched pictures** with `--trace-2d-stretched` over the boot,
  the attract to frame 9500, the four replay sessions, the credits and a Game Over
  found none beyond that drawer's: the intro text (frames 495-955), the five story pans
  (attract 7800-12800, 512x512 CMPR at x -48..688) and the emblem (opening route
  1462-2242, 1024x1024 CMPR at x -32..1088). The emblem first showed a light bar at the
  right at 16:9 and 21:9: its quad runs past the 4:3 edge into the texture's unused
  white, so a picture is now cut at the 4:3 edges before its sides grow. What else the
  rule stretches is a fill (the 8x8 grey), smoke and haze (64 and 128 C4), a flash, a
  frame copy (the screen filter, the battle screenshot, `capture_draw_overlay`) or a
  backdrop pattern (the save screens' and battle results' parchment, `fld_sfilter`),
  and those stay stretched.

### Checked on the Mac (2026-11-15)

The first pass of runs on the Mac, against main and Dolphin:

- **Off by default, unchanged.** The replay suite on main and on
  this branch without `--widescreen` gives the same sessions (opening, s35, s35-sail,
  shop; GPU noise only). With `--widescreen` the RNG traces, the cards and the battles
  are the same as without: only the pictures change.
- **Dolphin.** At 4:3 the port matches Dolphin at the opening's frames 1500, 3000, 8950,
  9300, 15700 and 17200, and the centre of the 16:9 picture matches the 4:3 one.
- **Screens checked at 16:9:** the logos, the intro text, the title, the opening
  cutscene, the first battle and its swirl, the battle results, the field with HUD
  and dialogue (the dialogue bands span the frame), the field menu, the save screen,
  the shop, the world map, and the frame-copy ghost effect (opening 28600). 21:9
  through `--window-size 1680x720`. An ASan build ran the opening to the results with
  `--widescreen` with no reports.
- **Fixed on the way:** menu panels parked just off screen showed in the side areas
  (the shop, the save screen); the parchment of the shop, the save screen, the field
  menu and the battle results stayed 4:3.

The captures and contact sheets are under `build/ws/` on the Mac (not in git; they
show disc art): `build/ws/sheets/final.png` puts the screens above side by side at
4:3 and 16:9, from the replay records `build/regress/ws-off` (4:3) and
`build/regress/ws-on3` (`--widescreen`, captures kept), with the field menu, the save
screen, the results and the 21:9 title after them.

## Finding stretched pictures

`--trace-2d-stretched <file>` writes `--trace-2d-callers`'s table, but only for the
textured 2D primitives the spans-the-screen rule widens, with their rectangle before
the stretch. Grouped by texture and drawer, it lists every picture that rule could
distort. The rest are fills, gradients and frame copies, which may stretch.

## Edge pinning: who draws what

Which function draws each HUD and menu piece that sits at a screen edge, for the
edge-pinning plan. From `--trace-2d-callers` runs of the four replay sessions
(opening, s35, s35-sail, shop) at 16:9 with `--widescreen` (2026-11-15): each 2D
primitive within 96 pixels of a side, with the game functions on its stack at its
GXBegin, grouped by the drawer and the function the frame's task runner
(`fn_8022642C`, src/engine/task/task.c) or main loop (`fn_801DC288`) called, then
named from captures at those frames.

- **Drawer** is the first game function on the stack that is not a shared helper.
  Most window art goes through `fn_801C4308` and `fn_801C441C`
  (src/game/menus/menu_sprites.c), and backdrops through `fn_801C4074`,
  `fn_801C4B88` and `fn_801C4D00`. Pinning there would move every window, so the
  table names their callers.
- **Under** is that top-level function, where it is not the drawer itself.
- **Slides** means the drawer drew the same texture at x positions more than
  32 pixels apart: a panel that slides in, as the plan expects. A sliding panel has
  to move as a whole, from its start position to its end position, not piece by piece.
- Coordinates are the 640x480 2D space. The y axis points up (−240 is the bottom).
- Frames are the replay sessions' frames. The first range is given, with others
  where a screen comes back.

| Screen | Piece | Side | Drawer (source) | Under | Slides | Frames |
| --- | --- | --- | --- | --- | --- | --- |
| Title | Copyright line at the bottom right (the second panel; the first is the logo, and the port leaves out the third) | right | `fn_80228C50`, `fn_80228E00`, `fn_80229124`, `fn_802293E0`, one per title state (game/menus/title_front.c) | main loop | yes | opening 619–1415 |
| Message window | Frame, both ends (bottom) | both | `fn_8010CC74` (engine/text/message_window.c, its own task) | | no | opening 1607 (rumble prompt), 13010 ("You received"); s35 19977; shop 3447 |
| Message window | ▼ arrow at the right end | right | `fn_8010CC74` | | no | opening 1581; s35 1582 |
| Any window | Text near a side | left, right | `fn_801E1F3C` (engine/text/text.c, the text task). It draws every queued text record, so the window that owns a line is not on its stack. Text moves with its window. | | with its window | throughout |
| Battle | Top gauge: SP orb, and the bar's right end | left, right | `fn_80027C04` (game/battle/party_hud.c, gauge HUD task) | | no | opening 9048–9440; s35-sail 12114 |
| Battle | Party member status rows (name, Lv, HP, MP) | left | `fn_8002356C`, with `fn_80023D6C` (party_hud.c) | | a little (56 px) | opening 9049 |
| Battle | Command wheel, bottom left | left | `fn_80025624` (party_hud.c, wheel menu task), with `fn_80027484` | | turns in place | opening 9049 |
| Battle | Target box: enemy name and HP, top right | right | `fn_8002A574` (game/battle/status_window.c, status-window task), with `fn_8002B40C` (the pulsing box) | | yes (vertically) | opening 9092–9200 |
| Battle | Turn icons down the right edge | right | `fn_8002B584` (status_window.c) | `fn_8002A574` | no | opening 9092 |
| Battle | Name and HP window over an actor (left in these frames; drawn over its actor since 2026-12-20, "Windows over the actors") | over its actor | `fn_8002A574` | | follows 3D | opening 10570, 21756; s35-sail 16773 |
| Battle | Damage digits | where the target is | `fn_8021F330` (engine/draw2d/status_window.c, digit effect task); `fn_8021F0EC` for its fading copy | | follows 3D | opening 10571; s35 32592 |
| Battle results | Backdrop's side borders | left, right | `fn_800EA244` (game/field/level_up_panels.c) | `fn_80101828` (field mode state machine) | no; pinned already (backdrop) | opening 10937–11259, 19085, 23042, 29208; s35 33392, 54159 |
| Battle results | Party panels (portrait, name, Lv) | left | `fn_800E9B04` (level_up_panels.c) | `fn_80101828` | yes | as above |
| Battle results | Exp, elements and level-up stats panels | right | `fn_800E9424`, `fn_800E8C6C`, `fn_800E9044`, `fn_800E88FC` (level_up_panels.c) | `fn_80101828` | yes | opening 11002, 19112, 23048 |
| Battle results | Exp and gold bar | top only | `fn_800E9F28` (level_up_panels.c) | `fn_80101828` | yes (down from above) | as above |
| Battle results | Level-up gauge and queue | left, right | `fn_800E7934`, `fn_800E7D0C` (level_up_panels.c) | `fn_80101828` | yes | opening 19152, 23106 |
| Field | Minimap, bottom right | right | `fn_800E340C` (game/field/map_trail.c) | `fn_800E23B0` (game/field/route_markers.c, map task) | no | opening 13010–15540, 19584; s35 63315 |
| Field | Minimap position marker | right | `fn_800E3058` (map_trail.c) | `fn_800E23B0` | turns in place | opening 21061, 24698 |
| Field | Discovery card: picture at the left, text at the right | left, right | `fn_800C2D18` (game/field/field_archives.c) and `fn_800DDE98` (game/field/storm.c, a textured rectangle) | `fn_80101828` | yes | s35 9249–9545 (Black Moon Stone), 37408 (Guardian Walls), 57076 (Yafutoma) |
| World map (sailing) | Altitude gauge | left | `fn_8016B1E4` (game/field/altitude_panel.c) | `fn_8016B434` | a little (56 px) | opening 34318–34999; s35 842–1557; s35-sail 842 |
| World map (sailing) | Compass and pursuer bearing, bottom right | right | `fn_8016BF54` (game/worldmap/camera_angle_panel.c) | `fn_8016C204` | yes | as above |
| World map screen | Text objects on the map sheet and its right column | left, right | `fn_800F0860` (game/field/world_map_screen.c) | `fn_800EDFA8` (world map draw pass) | no (placed across the sheet) | s35 38078–38179 |
| World map screen | Route-camera marker grid | left | `fn_800F04C8` (world_map_screen.c) | `fn_800EDFA8` | no | s35 38078 |
| Ship battle | Top gauge: SP orb, value, bar end | left, right | `fn_8012B47C`, `fn_8012BAA8` (game/shipbattle/status_gauge.c) | `fn_8012B1D8` | no | s35 30665–31440, 40552–40709 |
| Ship battle | Command wheel, bottom left | left | `fn_8012CA4C` (game/shipbattle/command_wheel.c) | `fn_8012C7E8` | no | s35 30665 |
| Ship battle | Ship and crew panels and their numbers | left | `fn_80133900`, `fn_80133BE0` (game/shipbattle/ship_turns.c) | `fn_801331AC` (status_panels.c) | no | s35 30665 |
| Ship battle | Weapon list's right end | right | `fn_8012ECF8` (game/shipbattle/battle_list.c) | `fn_8012E640` | yes | s35 31291–31439 |
| Ship battle | Enemy ship tag (name, HP), on the enemy's side | right, or left | `fn_8015887C`, `fn_80159610` (game/shipbattle/sides.c) | | per side | s35 30665 (right), 41806 (left) |
| Ship battle | Captions at the bottom ("Awaiting Orders", the weapon and its damage) | left, right | `fn_8012FE2C`, `fn_8012FB10`, with `fn_80133BE0` | `fn_8012F958` (battle_list.c) | yes | s35 31511–31570, 41810 |
| Save and load | Backdrop's side borders | left, right | `fn_801A4B40` (game/menus/save_menu_display.c, tiled backdrop task), through `fn_801C4074` | | no; pinned already (backdrop) | s35 548–808 (load), 1974–2176, 15734–15988, 28747, 36060, 70400 (save) |
| Save and load | "Save"/"Load" title box and its shadow | left | `fn_801A5D08` (save_menu_display.c) | | yes; parked off the left side between uses | as above |
| Save and load | Message box at the bottom (both ends) | left, right | `fn_801A5274` (save_menu_display.c) | | yes | as above |
| Save and load | File list: rows, slot status, party faces | right | `fn_801A54AC`, `fn_801A58A0`, `fn_801A5600` (save_menu_display.c), `fn_801C3BFC` (panel_records.c) | `fn_801A54AC` | yes | s35 591–797 |
| Save and load | Yes/No and choice boxes | left | `fn_801A5FD8`, `fn_801A6344` (save_menu_display.c) | | yes | s35 557, 1979 |
| Save and load | Progress bar (memory card to console) | none at rest (centred); slides in from the left | `fn_801A4FFC`, with `fn_801C47E4` (save_menu_display.c) | | yes, eased out as it slides in | s35 580 |
| Shop | Backdrop's side borders | left, right | `fn_801ABA30` (game/menus/shop_panels.c), through `fn_801C4074` and `fn_801C4D00` | | no; pinned already (backdrop) | shop 3542–4699; s35 65742–66988 (ship parts) |
| Shop | Title box, gold window and the mode buttons (Buy, Sell, Exit) | left | `fn_801B66F8` (title box), `fn_801B6950` (gold), `fn_801B6420` (mode buttons), `fn_801AFAA4` (shop_panels.c) | | yes | shop 3542; s35 65752 |
| Shop | Gold and price panel | left | `fn_801B2430` (shop_panels.c) | | yes | s35 65836 |
| Shop | Item list window | right | `fn_801B58E0` (paged list), `fn_801B1B3C` (five-row panel), `fn_801B1EA0` (shop_panels.c) | | yes | shop 4006–4509; s35 65780 |
| Shop | Item detail panel (in Erinn's shop, the selected item's tag under the list) | right | `fn_801B11EC` (shop_panels.c) | | yes | shop 4085–4437 |
| Shop | Equipment comparison | right | `fn_801AD1D4` | `fn_801ACE70` | yes | s35 66039 |
| Shop | Stat comparison page and its markers | left | `fn_801B28D4`, `fn_801B46EC`, `fn_801B4CF0` | `fn_801B277C` | yes | s35 65782 |
| Shop | Ship part selection panels | left | `fn_801B02F4`, `fn_801B0F1C`, `fn_801AFD34`, `fn_801B0014` (shop_panels.c) | | yes | s35 65942 |
| Shop | Description box at the bottom (both ends) | left, right | `fn_801B5FA8` (shop_panels.c) | | yes | shop 3542; s35 65754 |

Not covered by the four sessions:
- **Field menu:** its main screen and sub-screens (status, items, equipment and the
  rest); the sessions only reach its save screen.
- **Dialogue portraits:** no line with a portrait is drawn.

Enemy names in field battles are in the target box. The debug text printer
(`fn_80290A60`) draws off the screen and is left out. Capture sheet:
`build/ws/sheets/edge-pieces.png` on the Mac (not in git).

# Widescreen planning: the 2D draw trace

Before building widescreen we needed to know which 2D pieces
fill the screen (and so need widening or new wide art) and which sit at an edge (and so
only need anchoring). `--trace-2d <file>` records that.

## The trace

```
tools/run/run.py --name t2d -- --disc <image> --fast --mute --frames 9000 \
    --trace-2d build/trace2d/idle/trace.tsv
```

Aurora writes the file (`aurora::gfx::set_trace_2d`, `lib/gx/trace_2d.cpp` on the
`skies/toon-lighting` branch of the fork). Each draw made under an orthographic
projection has its vertices decoded from the FIFO, taken through its position matrix,
the projection and the viewport into 640x480 space. One tab-separated line is written
per distinct texture, rectangle (rounded to 4 pixels) and texture region, the first
time it is drawn. A batch of quads is logged quad by quad: the game draws a whole menu
as one batch from one atlas, and the batch's bounding box would look like one
full-screen picture.

| Column | Meaning |
| --- | --- |
| `frame` | aurora's frame counter |
| `x0 y0 x1 y1`, `width` | the draw's bounding box, 640x480 space |
| `full_width` | `full` when it spans x 0 to 640 |
| `texture` | stage 0's texture as a texture pack names it (`tex1_...png`), `efb-copy` for a copy of the frame (`GXCopyTex`), `-` for none |
| `tex_size` | width x height / GX format |
| `vertices` | the draw's vertex count |
| `scissor`, `viewport` | when not the full 640x480 screen |
| `uv` | the texture region drawn, in texels (stage 0's first coordinate; texture matrices are not applied) |
| `prim` | the GX primitive |

Off by default; when off, each draw costs one branch. Perspective draws are not traced.

`tools/widescreen/trace_2d.py <trace.tsv>...` lists the full-width textures and counts
the rest by side. Its output names disc textures, so keep it under `build/`.

## What the first traces showed (2026-11-14)

Runs: the boot to the attract sequence with no input (9,000 frames); a save loaded,
the field menu and the save menu (`--save-anywhere`); and the opening route through
the first battles to the Antonio fight (`tools/routes/opening-antonio-battle.txt`).
They covered the publisher and developer logos, the intro text, the title, the load
and save screens, the field menu, the field HUD, dialogue, battle and the battle results.

- **No 2D draw sets a scissor or viewport.** Every ortho draw is a plain quad
  in 640x480 space, so widening is a matter of the projection and the quads.
- **Most 2D pieces sit at one edge.** About 120 textures are drawn only in the left or
  right half (window frames, portraits, the field minimap, the battle gauges). These
  need anchoring to their edge, not new art. Menu panels slide in from off screen, so
  anchoring has to move the whole slide, not clamp it.
- **Fills overscan on purpose.** Solid fills and some backdrops are drawn from x = -32
  to 672 (the console's overscan). On a 16:9 screen the same 480 lines are 853 wide, so
  these need to reach about -107 to 747.
- **Full-screen frame copies.** The game copies the frame (`GXCopyTex`, I8, RGB5A3 and
  RGB565 copies up to 640x480) and draws it back across the whole screen for
  transitions and effects. Widescreen needs the copy rectangle and the quad that
  draws it widened together, or the copy stretches.
- **Art that fills the screen.** Only a few textures fill the screen as one picture,
  each drawn as a single quad:
  - the attract sequence's story pans (512x512 stills drawn at -48 to 688);
  - the intro-text backdrop;
  - the opening's emblem backdrop (it pans);
  - the battle transition's overlay.

  Each needs wide art, or a decision to stretch it (gradients and fills) or zoom it
  (the pans already overflow vertically by 100 lines).
- **Backgrounds that look like art but are tiles.** The parchment behind the menus,
  the load and save screens and the battle results is a 64x64 paper tile from the menu
  atlas, stretched over the whole screen. The compass, book and rune lines on it are
  separate quads, and the border strips are a stretched 3x3 texel run. Widening the
  quads is enough; no wide art is needed. The title's sky is the 3D scene, not a 2D
  backdrop, so it widens with the projection.
- **Centred art needs no new pixels.** The logo screens and the title logo are centred
  on a fill, so only the fill widens.

## Wide art, if it is needed

(Done: see "Wide art" under How it works. The plan as first written follows.)

A texture pack replaces a texture by its lookup name, at any size. A wide version of a
full-screen picture would keep the name, with the 4:3 picture in its centre and new art
either side (853x480 of screen for 640x480). The pack alone can't show the extra width:
the game still draws a 640-wide quad with the texture's full coordinate range. The
widescreen code would draw that quad wider and map the wide art's centre to the
original coordinates. So wide art needs a list, kept with the widescreen code, of which
textures have a wide version.

Not covered yet: the ship-battle HUD, the discovery and story stills shown from the
menu (`ts0007%02d.mld`, named by `fn_801944D4`), and the ending credits.
