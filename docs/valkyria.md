# Valkyria, the painterly mode (`--valkyria`)

An option, off by default, that repaints the 3D scene as a coloured sketch on paper, after
the look of Valkyria Chronicles (Sega, 2008) and its CANVAS engine, the game in which Vyse
and Aika turned up as hidden characters. A prototype; the launcher lists it as
"Valkyria" under Graphics, and the code calls it the painterly pass
(`src/features/graphics/painterly.cpp`).

## What the reference does

Studied from screenshots of Valkyria Chronicles Remastered (rpgfan's gallery and Sega's
five on the game's Steam page), and from caelk's "Imitating the Canvas Engine" series
(2014), which rebuilt the look step by step:

- **Paper border.** The picture sits on bare cream paper: an uneven, smudged margin, wide
  and soft at the sides, narrow at the top and bottom, with a fine crackle in it.
- **Pencil outlines.** Grey graphite, not black; grainy, darker in some places than
  others, faint on dark colours. They stay sharp where the background is softened, and
  they run on at full strength over the paper border where the colour stops (Rosie's
  legs continue as bare lines into the margin).
- **Sharp textures.** Bricks and cobbles keep their detail; the painting is in the
  colour and the border, not a blur.
- **Hatching.** Shadows on cloth and skin are filled with fine, light parallel diagonal
  strokes (on Welkin's dark sleeves they read as pinstripes), faint ones over mid tones,
  a second set at another angle in the darkest places; the strokes follow the screen,
  not the surface.
- **Watercolour.** Soft, slightly desaturated pastel colour; blacks lifted, highlights
  washed out towards the paper; the background loosely painted, almost out of focus.
- **Paper grain** over everything.

## What the pass does

`src/features/graphics/painterly.cpp`: one full-screen draw at the cel-shading pass's point
([cel-shading.md](cel-shading.md), "When the pass runs": after the 3D scene, before the 2D
overlay, never offscreen, before the field's display-list pass copies the frame, and again
on each `--fps` replay). It snapshots the scene colour, depth and normals and replaces the
scene colour with:

1. **Paint**: a light four-sector Kuwahara filter (4x4 filtered samples a sector, about a
   screen pixel apart at 1080p). It evens out texture noise and keeps edges. Bilinear
   samples, so a spacing over a screen pixel doesn't weave a blocky pattern into walls,
   and a fifth of the unpainted picture is kept, or faces at mid distance and a far ship
   lose their marks. `depth` widens it with view distance (off by default: Valkyria's
   background isn't smeared).
2. **Wash**: 25% of the colour taken out, darks lifted 12% towards the paper colour,
   brightness above 0.72 washed towards it (30% at white).
3. **Paper grain**: two octaves of value noise, stretched so the fibres run across.
4. **Hatching**: on solid surfaces (not the sky and cloud backdrops) darker than `shade`,
   strokes at about 66 degrees, 2.6 pixels apart at 480 lines, broken into lengths and
   pressed harder or lighter by noise, faint ones over mid tones up to 1.6 `shade`;
   under half `shade`, a second set at 140 degrees.
   It fades with distance (15% to 50% of the far plane) and fog, as the cel ink does.
5. **Pencil**: the cel-shading ink's edges (depth folds and normal creases, the same
   cutout and backdrop hints), sampled at a position that wanders by up to 0.8 pixels at
   480 lines, broken by the paper's tooth and lightened where noise "lifts the pencil",
   in graphite (0.20, 0.19, 0.22), at half strength on cutouts (hanging roots, railings,
   leaf cards clutter otherwise). It is drawn after the frame, so lines run on over the
   paper. It replaces `--cel-shade`'s ink; `--cel-shade=bands` still bands the light
   underneath.
6. **Frame**: bare paper over the edge of the picture, about 4.5% of the height at the top
   and bottom and 10% at the sides, its inner edge pushed in and out by noise and soft.

The HUD, menus and text are drawn after it and stay as they are.

## Tuning

`SKIES_VALKYRIA="name=value,..."` overrides the constants; the log line `painterly: ...`
(module `skies::paint`) prints the ones in use.

| Name | Default | What |
|---|---|---|
| `paint` | 0.75 | Kuwahara sample spacing, times 0.6 pixels at 480 lines (0 turns the paint off) |
| `depth` | 0 | how much wider the brush gets in the distance |
| `desat` | 0.25 | colour taken out |
| `wash` | 0.3 | paper showing through highlights |
| `lift` | 0.12 | darks lifted towards the paper |
| `grain` | 0.08 | paper grain |
| `hatch` | 0.25 | hatching darkness (0 off) |
| `shade` | 0.42 | brightness under which hatching starts |
| `lines` | 1.0 | pencil darkness (0 off) |
| `frame` | 0.045 | paper border width, fraction of the height (0 off) |
| `anchor` | 1 | how the paper follows the camera's turn (0: fixed on the screen) |

## Cost

One colour, depth and normal snapshot and one full-screen pass of about 90 texture loads a
pixel (64 for the paint filter). Measured on an M5 Pro at 1920x1080 with
`AURORA_GPU_TIMES=100` (the Delphinus held still, medians of 13 windows of 100 frames,
other GPU work running, so rough): the scene pass took 0.3 to 0.7 ms off and 2.3 to 2.5 ms
with `--valkyria`; `paint=0` saves only 0.5 ms, so most of the cost is the procedural
noise (grain, hatching, border). Baking it into a tiling texture is the first thing to try,
before handhelds. `--cel-shade=lines` is 0.7 ms on the same frame.

## Known limits

- The paper (its grain, the hatching and the pencil's texture) turns with the camera, as
  Valkyria's canvas does: each frame's change of heading, scaled by the cosine of the
  pitch, moves it across, and the horizon ahead's height moves it up and down, from the
  view the god rays track (`skies_sky_frame`) and the projection's focal length. With the
  paper fixed on the screen, the hatching slid 25 pixels a tick against the scene in the
  town and ship clips (1080p); turning, 3 to 4. Taking the whole heading change across
  (no cosine) raced the paper ahead of the deck while Noxus's camera circled looking
  steeply down (108 pixels a tick against the deck's 26). Walking and circling still slide
  it a little, by parallax, and so does a character moving on a still camera. With the
  cosine, the swoop's worst slide fell from 82 to 43 pixels a tick (the deck moves 26),
  and the whole battle clip's median from 26 to 13.5; the town's stayed at 3. The rest of
  the swoop is parallax round the point it circles, which no single offset can follow.
  A heading change over 20 degrees in a frame is a camera cut and adds nothing across;
  the paper's jump at a cut can't be seen anyway, as the whole picture changes with it. The border stays on the screen: it is the page's edge.
- Hatching follows brightness after the wash, not the light: a dark texture in full light
  (a black coat) is hatched as if it were in shadow.
- 3D drawn after the frame's first switch to 2D is not repainted (as for the cel ink).
- The top of the border is greyed at one world map frame (the Little Jack, frame 22300),
  probably by something drawn after the pass.
- Waterfall edges leave stray vertical pencil lines, and the Dark Rift's falling specks
  are each outlined.
  Nasrad's water and fountains are drawn after the pass, so they stay unpainted and
  cover the paper border.

## When it runs

As the real clouds and god rays do, the pass waits for the frame's first draw under a
perspective projection, not its first load of one: Nasrad's upper city and the Dark Rift
start their frames with a 2D quad before any 3D, and waiting on the load painted the
empty frame, which the scene then covered (a trace of Nasrad's frame 5200 showed it).
`--cel-shade`'s ink waits on the load, and misses the same frames.

It also skips a 2D load made for a screen-space part of the scene: near the world map's
cloud layers (a ship height within about 50 of +150 or -150), `fld_sfilter_task` draws a
mist strip across the screen after the 3D and before the HUD, and that was the frame's
first 2D load. The pass ran under the mist, which then lay unpainted over the picture and
covered the paper border, more of it the nearer the ship came to the layer, as players
saw while flying (reported as clouds z-fighting; a trace of the Delphinus hovering at
-141 by Yafutoma, tick 2800, 2026-12-13, found the strip). The strip draws with
`skies_scene_overlay` set (`src/game/include/look_hooks.h`), and the pass splits round
it: at the mist's load it draws the scene's half (paint, wash, hatching, pencil), so the
mist veils the pencil along with the ship, and at the next 2D load, the HUD's, the
paper's half (grain, the border, and the pencil where the border covers the picture, so
lines still run on into it). Run whole after the mist, the pencil lay at full darkness
over a ship half lost in it, an outlined ghost.

## Status

Prototype, 2026-12-10. WGSL validated with naga. Mac runs (replays of sessions 30, 35 and
23 and the Yafutoma save, `--widescreen`, 1920x1080): Nasrad's lower and upper city, the
Delphinus's deck battle, the Dark Rift, the world map with the Little Jack and the
Delphinus; no Dawn or WGSL validation errors. Compared side by side with Sega's Steam
screenshots, the second round's defaults (above) came from a tuning run against them.
