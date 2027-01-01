# Bloom (`--bloom`)

An option, off by default, that lets the brightest, most colourful parts of the 3D scene
spill a soft glow over their surroundings: spells, Moon Stones and save crystals, lamps
and fire, the sun on the water. The console never had it. `--bloom` (or `--bloom=subtle`)
keeps the glow to those things; `--bloom=dreamy` lowers the threshold and widens the
glow, for a soft-focus look. Menus, text boxes, the battle HUD, the compass and the
minimap never glow. With the option off nothing runs and every frame is byte for byte
the same as without the code.

The code is `src/features/graphics/bloom.cpp`; it runs from the same hook as the cel-shading
outlines (`src/features/graphics/cel_shade.cpp`, [cel-shading.md](cel-shading.md)).

## How the game fakes glow already

Before adding a glow, the survey (`SKIES_BLOOM_SURVEY=1`, which counts the 3D scene's
switches to an additive blend, `GXSetBlendMode` with destination factor `GX_BL_ONE`)
looked at what the game does itself. It draws its glows as additive sprites:

- a spell in battle switches to an additive blend about 60 times a frame (Pyri, Wevli);
- the Nasrad Inn's save crystal, 36 to 48 times a frame (its sparkle and halo);
- the world map, once or twice a frame.

There is no bloom or blur pass: the glow is painted on. Bloom stacks on those sprites,
which is why a spell glows well and an unlit scene barely changes. A later step could
bloom only what draws additively (an "emissive-only" mask, from a flag on those draws),
which would glow the sprites without touching anything else; see "Next" below.

## The pass

1. **The scene.** `aurora::gfx::resolve_pass` copies the depth, unless an earlier pass's copy still
   holds. The colour is read where it was drawn, inside the encoder task (`aurora::gfx::scene_color_view`):
   no copy.
2. **Local brightness.** Two passes make a 1/8 then a 1/64 size map of the scene's luma.
3. **Prefilter** (half size): a 13-tap downsample (Jimenez's, as in Call of Duty's bloom)
   whose five boxes are each weighted by `1 / (1 + brightness)` (Karis's average), so a
   single bright pixel, a sparkle or one texel of a moving model, can't flare up for a
   frame. Each pixel keeps what is brighter than its threshold, through a soft knee so
   nothing pops in at the threshold. The threshold rises:
   - for pale colours, by `white x (1 - saturation)`: white sails, bright cloud and sky
     are near the top of the range but have little colour;
   - with the surroundings' brightness, by `adapt x max(local - pivot, 0)` (the luma map,
     tent sampled): Skies' skies are saturated blue at 0.9 to 1, as bright and as
     colourful as a spell, but a spell is bright against a darker scene.

   Then the light fades with view distance, to `sky` of it between `near` and `far`
   (fractions of the far plane, from depth: aurora stores `d = 1 - m22 - m23 / z`,
   reversed when `uses_reversed_z`, the same as the outlines read). A tap below the threshold
   doesn't look its distance up.

   A handheld makes a quarter-size level in its place (`first=4`): sixteen taps under a tent two of
   its pixels wide.
4. **Blur.** Down a chain of ever smaller RGBA16F targets (13-tap each), then back up
   (a tent filter), each level mixed into the next larger one by `scatter` (the blend
   constant). In a chain that starts at a quarter the largest level is mixed by `scatter` squared, so
   that every wider level keeps the share it has with a half-size one, and only that one's share moves.
5. **Composite.** A full-screen custom draw adds the result, as HDR light under the
   `1 - e^-x` tone curve the god rays use: scene `s` and bloom `b` give
   `1 - (1 - s) e^-(intensity b)` (a screen blend), so the glow never clips to white and
   a bright pixel brightens less than a dark one.

### When it runs

Where the outlines are inked: after the 3D scene, before the 2D overlay, never in an
offscreen pass (the battle-intro swirl's capture). The hook is the frame's first switch
from the perspective to the orthographic projection (`GXSetProjection`'s adapter), or
`GXCopyDisp` for a frame with no 2D. It waits for the frame's first 3D draw, not only for a perspective projection: a
frame starts in the one the last frame ended with, and until 2026-12-30 a switch to 2D before anything was drawn
bloomed the empty frame, which the scene then covered. Flying over the world map had no bloom at all, in fair weather (a Mac, tick 2740: the picture of `--bloom` was the one without) as in a storm (an Odin 2, ticks
2742 to 2984, aurora's `AURORA_PASS_LOG`), and paid for it. Bloom runs before the ink, so the outlines stay
crisp, and after the real clouds and the god rays ([real-clouds.md](real-clouds.md),
[god-rays.md](god-rays.md)).

The field needed one more rule. Its display-list pass `fn_801D1714`
([functions/graphics.md](functions/graphics.md#fn_801d1714-replay-the-fields-recorded-display-lists))
copies the frame's red channel, loads the 2D projection, replays the display lists
recorded by `fn_801D184C` and composites the copy back; only then are the field's
effects drawn in perspective (the save crystals, sparkles), and the HUD last. Blooming at the first 2D load missed
the save crystals entirely. So with bloom on, the hook counts whole-frame colour copies
(`skies_cel_shade_before_copy`), and while one has been made and the pass still has
lists to draw (`lbl_80347274`, its count, which it zeroes when done) a 2D load
doesn't bloom; the HUD's 2D load after the effects does.

## Presets and tunables

| Tunable | What it does | subtle | dreamy |
|---|---|---|---|
| `threshold` | brightness (the largest of r, g, b) from which a pixel blooms | 0.62 | 0.45 |
| `knee` | the soft knee's half width round the threshold | 0.18 | 0.3 |
| `white` | how much higher the threshold is for a colourless pixel | 0.25 | 0.2 |
| `adapt` | how much higher per unit of the surroundings' luma above `pivot` | 1.2 | 1.2 |
| `pivot` | the surroundings' luma from which the threshold rises | 0.4 | 0.4 |
| `intensity` | the bloom's scale before the tone curve | 3.5 | 4.0 |
| `scatter` | how much each wider level counts against the one above it | 0.65 | 0.8 |
| `levels` | blur levels below the half-size one | 5 | 5 |
| `first` | the largest level's size: 2 for half, 4 for a quarter of the picture's (a handheld's) | 2 | 2 |
| `near`, `far` | view distance (fraction of the far plane) over which light fades | 0.003, 0.009 | 0.003, 0.009 |
| `sky` | the far scene's (sky, sea, distant islands) share of the light | 0.25 | 0.4 |

Override any of them for a run with `SKIES_BLOOM="name=value,..."`, e.g.
`SKIES_BLOOM="intensity=5,threshold=0.55"`; the log line `bloom subtle: ...` (module
`skies::bloom`) prints the settings in use. Debug views (`SKIES_BLOOM_DEBUG`): 1 shows
the bloom alone, 2 what passes the threshold (half size, unblurred), 3 the view distance
(log scale, black at 1e-4 of the far plane).

## Testing

Mac, 2026-11-06, `tools/run/run.py`, captures against the same frames with the flag off.
"Added light" is the mean and 99th percentile of the per-pixel increase, in 8-bit levels.

| Scene | subtle (mean / p99) | dreamy (mean / p99) |
|---|---|---|
| Battle, an enemy's Wevli (the columns) | 5.1 / 47 | 20.8 / 104 |
| Battle, Vyse's Pyri | 2.3 / 37 | |
| Open sky at Crescent Isle | 0.1 / 0.7 | 8 to 12 (mean) |
| The telescope's view | 3.5 (mean) | 18.9 (mean) |

- **Off is identical.** Without `--bloom` the world map (frames 2150, 2240, 2352, 2840)
  and the Lower City Inn (2400) are byte for byte main's, and so is `--cel-shade` alone.
- **The overlay never glows.** Debug view 1 shows the HUD, the compass, text boxes, the
  spells' name plates, the minimap and the telescope's vignette drawn over the bloom.
- **Dolphin.** The world map at 2240 and 2840 matches Dolphin with the flag off; subtle
  makes no visible change there, dreamy adds a slight haze.
- **No flicker.** Per frame, the change in added light is always far below the scene's
  own change: in battle (frames 4200 to 4420) at most 3.2 levels against 19.9 for subtle,
  13.4 against 19.9 for dreamy (the full-screen Pyri explosion), about 0 on still frames;
  turning on the world map 2.1 against 37; 60 frames standing in the Lower City 0.03
  (subtle) and 0.09 (dreamy).

## Known limits

- The telescope's sky is close, so its glow is not faded by distance (3.5 levels added
  under subtle).
- Effect sprites write no depth, so a spell's glow is faded by the distance of what is
  behind it: one drawn against open sky or a far wall glows less than one against the
  deck.
- The Nasrad Inn's save crystal barely blooms under subtle (its colours are pale); it
  glows under dreamy.
- 3D drawn after the frame's first switch to 2D (outside the field's display-list rule)
  does not bloom.

## Cost

At most a depth snapshot, and about a dozen small passes, the largest at half size: well under a
millisecond at 1080p on an M-series Mac.

A handheld is another matter. In a storm among the rocks the bloom took 2.4 ms of an Odin 2's picture and 1.3
of an Odin 3's, for a glow that changed at most 99 pixels there, and no list of GPU times had it: its passes had no
timestamps (2026-12-30, 5ad4e57a, the rocks' flight, 1920x1080, clouds at 100 lines). They are in `AURORA_GPU_TIMES`' list now,
as Bloom luma, prefilter, down and up. Milliseconds a tick of two pictures by the clock:

| | bloom as it was | the colour in place, no needless depth | from a quarter of the size too | without bloom |
|---|---|---|---|---|
| Odin 2, standing at (1400, 1365) | 43.5 | 42.5 | 41.2 | 38.7 |
| Odin 2, flown | 40.5 | 39.5 | 38.3 | 35.7 |
| Odin 3, standing | 16.05 | 15.17 | 14.98 | 13.37 |
| Odin 3, flown | 14.65 | 14.63 | 14.24 | 12.14 |

The first step changes no pixel. The second moves 24,000 to 37,000 pixels in flight with lightning, 9 to 77 of them by more than 2 of 255 and none by more than
5; by a bright attack in battle 2.5% of them by more than 2 and 22 at most, at the attack's edges, with the same mean brightness and no more
change from picture to picture than before (Odin 3, ticks 15805 to 15807). A computer keeps the half-size level.

The quarter-size level still took 0.55 ms of an Odin 2's picture, 0.33 of an Odin 3's and 0.29 of a Deck's (6d55ea95), with sixteen looks at the picture for each of its
pixels, nearly all of which come to nothing. The first map of the surroundings' brightness looks at the same 2x2 blocks, so it now
keeps, for each of its 8x8 cells, the most any of them has over what paleness adds to the threshold, and a pixel whose four cells stay below the knee is black
without a look (`cells=0` in `SKIES_BLOOM` looks everywhere). Made-up pictures, dark and bright, under both presets came out the same to the bit in
SwiftShader; only where the picture's size is a multiple of 8, and not at its rim, where the outer looks are of the last pixels alone. In the game (f5aa1bfa, every look, a storm) the level went from 0.55 ms of an Odin 2's picture to 0.12 to 0.17.

## Next

- **Emissive-only glow.** Mark the game's additive draws (the survey's blend switches) in
  an attachment, as aurora's cutout hints mark alpha-tested draws, and bloom only those:
  spells, crystals and the sun would glow without any threshold, and nothing else would.
