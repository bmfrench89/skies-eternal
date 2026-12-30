# Texture packs

`--textures <dir>` replaces the game's textures with images from a folder on your own
machine. The port ships no textures, original or replaced; a pack is something you make or
download yourself, and it stays out of this repository.

```
skies-eternal --disc <image> --textures ~/skies-textures/hd
```

## Format

A pack is a folder of PNG or DDS images, in any subfolders, named as Dolphin names its
custom textures:

```
tex1_{w}x{h}[_m]_{texture hash}[_{palette hash}]_{format}.png
```

- `{w}x{h}` is the original texture's size, not the image's. The image may be any size;
  4x the original is the usual choice.
- `{texture hash}` is XXH64 (seed 0) of the texture's base level as the game binds it, in
  GX's own tiled layout, as 16 hex digits.
- `{palette hash}` is present only for paletted formats (8, 9, 10). It hashes the palette
  entries the texture uses. `$` matches any palette.
- `{format}` is the GX texture format in decimal: 0 I4, 1 I8, 2 IA4, 3 IA8, 4 RGB565,
  5 RGB5A3, 6 RGBA8, 8 CI4, 9 CI8, 10 CI14X2, 14 CMPR.
- `_m` is accepted and ignored. Mip levels may be supplied as sidecars,
  `{stem}_mip1.png`, `{stem}_mip2.png` and so on, or inside a DDS.
- `$` in place of the texture hash matches every texture of that size and format.
- `_arb` at the end (Dolphin's mark for mip levels drawn by hand) is accepted and ignored.
- A paletted name without a palette hash matches when its hash is of the palette (16 or 256
  entries) followed by the texels, cut at the texels' size. That is how Shoopkid's pack
  names most of its paletted textures (below). A name with the right hashes goes first.

These are Dolphin's names, so a Dolphin pack for Skies of Arcadia Legends (USA) should load
as it is. aurora does the loading (`aurora::texture::load_replacement_directory`): images
are indexed at startup and decoded on a worker thread the first time the game binds a
texture they match. Alpha comes from the image, so keep the original's cutout.

A PNG without mip sidecars gets its mip chain built as it loads (each level the 2x2
average of the one above, on the loading thread), and replacements are sampled with
linear mip filtering, so a texture painted at 4x and drawn small or at a glancing angle
shows its average colour instead of a shimmer of single texels. With the play pack
(hd-pack-play-3) it shows on fine painted patterns such as Soltis's pillars and slanted
panels, which alias less and look slightly softer. It does not touch the glinting specks on
Soltis's walls: those are the game's own effect, the same in Dolphin with and without it.
It costs a third more texture memory. `--no-texture-mips` turns it off for comparison.
This is the aurora fork's `set_generate_replacement_mipmaps` (off by default there).

The Dreamcast's own textures load beside a pack, from a folder of the same format with a
flag of its own ([restorations.md](restorations.md)).

## Shoopkid's HD pack

[Skies of Arcadia Legends HD](https://skiesofarcadiahd.xyz/) (Shoopkid, continuing Bighead
and frozenwings' pack; BC7 DDS, made for Dolphin) loads as it is: unpack its ten archives
into one place and give `--textures`, or the launcher's Texture pack row, the `GEA` folder.
Its licence is CC BY-NC-ND 4.0, so the port links to it and never ships it, whole or changed.

v0.3.1 (31,437 images) against the US disc's 28,504 different textures (every `GVRT` image in
its model files and archives, hashed as the game binds it, 2026-12-29):

| | Disc textures with a replacement |
|---|---|
| Names that hash the texels, as Dolphin does | 24,886 (87%) |
| With the palette-first names and `_arb` with a palette hash | 27,966 (98%) |

5,097 of its C4 images are named with the hash of the palette and texels together and no
palette hash: the archive image was hashed from the start of its built-in palette, 32
bytes before the texels. 452 more carry `_m`, a palette hash and `_arb` at once, one part
more than aurora's parser took; all but 17 are second copies of an image the pack also has
without `_arb`. In play (the Pirate Isle hideout, me002e, 2026-12-29) seven textures had no
replacement before and one after; the treasure's net is the plainest of the six. Most of what these add is smoke, water, fire, plants and netting.

## Compressed packs

`tools/textures/compress.py` makes a second copy of a PNG pack as DDS files of ASTC
blocks, the format the GPU samples directly, with every mip level built in. Load it as
any pack: `--textures <compressed folder>`, or point the launcher's Texture pack option at
it (on Android, copy it into the port's `textures/` folder in place of the PNGs). The PNG
pack stays the source; rebuild the compressed copy after the PNGs change.

```
pip install astc-encoder-py pillow numpy
python3 tools/textures/compress.py build build/texture-pack/hd-pack-play-3 \
    -o build/texture-pack/hd-pack-play-3-astc --format astc4x4
python3 tools/textures/compress.py compare build/texture-pack/hd-pack-play-3 \
    build/texture-pack/hd-pack-play-3-astc --sample 1000
```

A rerun converts only the PNGs that changed since the last one with the same settings
(`compressed.json` in the output records each file). `--format`:

- `astc4x4` (default): 8 bits per texel. Looks like the PNGs.
- `auto`: `astc8x8` (2 bits per texel) for each texture that comes back from it within
  `--min-psnr` (40 dB) of its PNG, which is about half of them (flat colour, soft
  gradients), and `astc4x4` for the rest. Its worst texture is no worse than 4x4's.
- `astc8x8`: everything at 8x8. A quarter of 4x4's size, and visibly softer on fine detail.

The mip levels are built the way the loader builds a PNG's (each level the 2x2 average of
the one above) except that colour is averaged by alpha, so transparent texels don't
darken a cut-out's edge. A PNG whose size isn't a whole number of blocks is copied as it
is (none in hd-pack-play-3).

ASTC needs the GPU's `TextureCompressionASTC` feature: aurora enables it on Apple
silicon Macs and on the Odin 2's Adreno 740 (both also have BC). A GPU without it logs
"unsupported format" for each DDS and shows the game's own textures; most Windows and
Linux desktop GPUs are like that, and would need a BC7 pack, which the tool doesn't make
yet (the BC7 encoder tried, etcpak, rounds opaque alpha to 254).

hd-pack-play-3 (15,487 RGBA PNGs, 6.6 billion texels), measured on the Mac (M5 Pro,
2026-11-23):

| | PNG | astc4x4 | auto |
|---|---|---|---|
| Size on disk | 10.1 GB | 8.8 GB | 5.8 GB (7,420 at 8x8) |
| Build time (18 jobs) | | 10 min | 11 min |
| PSNR vs PNG, median / 10th percentile / worst (1,000 textures) | | 49.5 / 42.3 / 33.7 dB | 44.4 / 40.4 / 33.7 dB |
| Loading thread, per texture (mean) | 4.6 ms (decode and mips) | 0.09 ms | 0.05 ms |
| Handed to the GPU per texel | 5.3 bytes | 1.33 bytes | 0.86 bytes |
| Pop-in in four scenes, median | 17-57 ms | 3-7 ms | 3-9 ms |

The size on disk shrinks less than the rest: the PNGs already average 1.5 bytes per
texel, against 4x4's 1.33 with its mips. What shrinks is the loading work, the memory and
the time a texture takes to appear. In game, four scenes (Esparanza's inn, Soltis, inside
Glacia, the Delphinus over Yafutoma) captured with each pack match the PNG frame to
45-53 dB, and at 2x the three can't be told apart except for slightly softer shading on
the innkeeper's face with `auto`. With a DDS pack aurora also loads a small thumbnail (up
to 64 texels, from the mip tail) of every file as the pack registers, under a second
before the title for this pack.

## Wide art

A full-screen picture may be replaced by a wider image under the same name, for
`--widescreen`: the original picture in the middle at the pack's scale, new art either
side, the same height. The port knows which pictures can be wide and how many texels
each adds on the left and right (`wide_art` in src/features/graphics/widescreen.c:
the opening's emblem, 192 on the left; the attract sequence's five story pans,
152 each side). It checks the image's size when the pack loads, logs each one it takes,
and draws that picture wider at the same scale, so the middle lands where the original
was. An image of the original's shape is an ordinary replacement. See
[widescreen.md](widescreen.md).

## Finding names

- `--dump-textures <dir>` writes every texture the game binds to `<dir>/texture_dumps`
  under the name a replacement needs. Play or replay a route to collect an area.
- `tools/textures/pack.py index <extracted disc>` works out the names from the disc's
  model files without running the game. Every `.mld` ends in a texture archive of GVR
  images whose payload is the GX data the game binds (`src/formats/texture_data.c`), so
  the hash of each archive entry is its name. It writes a JSON list of model file,
  texture name, size, format and lookup name. Paletted textures get `$` for the palette.
  `pack.py check --index ... --dumps <dir>/texture_dumps` reports how many dumped names
  the index predicts.

## Building a pack

`tools/textures/pack.py build --index index.json --source <folder> -o <pack>` copies
replacement images into a pack under their lookup names, one subfolder per model file,
with a `manifest.json` of where each came from. It finds images keyed by model file and
texture name in two layouts:

- `<model stem>/<texture>.png`, for example `field/a013b/tt13b120.png`;
- repaint batch folders, with `candidates/<stem>__<texture>__<anything>.png` and a
  `contexts/<stem>__<texture>__*.json` beside it naming `"source_archive"`.

When several images name the same texture, the highest `-vN` wins, then the newest.

## Repainting without drift

Freehand AI repaints move things: on `field/a013b.mld` `tt13b120` one changed rosette
petals, redrew a centre polygon and redesigned column ornaments. `tools/textures/repaint.py`
repaints model-file textures at 4x with the layout held fixed:

1. Real-ESRGAN `realesr-animevideov3` 4x (`realesrgan-ncnn-vulkan`), colour and alpha
   upscaled separately from padded copies. An edge that continues into another texture of
   the same model file is padded with that texture, so the two halves of a panorama upscale
   to matching edges; an edge that tiles with the texture's far edge is wrapped, so tiling
   textures keep clean seams; any other edge is mirrored. This is the layout reference.
2. A Codex repaint (`codex exec` with image generation) that traces the upscale, with the
   original texels as the content reference. Noisy or dithered regions stay noise; no
   ornament is added, moved or redrawn.
3. A drift check at native size, masked by the original's alpha: SSIM, edge overlap, the
   worst 32x32 tile, tile shift and mean colour difference. A failed repaint is retried
   once, then the upscale is used instead. Textures of 32 texels or less keep the upscale.
   A repaint that passes is blended into the upscale over the last 8 texels toward any edge
   it shares with another texture: Codex redraws an edge without seeing what lies beyond it.

```
python3 tools/textures/repaint.py run --dir <work dir> --esrgan <realesrgan-ncnn-vulkan>
```

Two textures continue each other when their facing edges differ by at most three times
the smoother texture's typical change from one row or column to the next (plus 2 levels)
and by at most half what either texture's own opposite edges differ by, and rise and fall
together along their length (correlation 0.9 or more). Every test is the same from either
side, so both halves of a join are padded or neither is: neither edge may be flat (its middle
half of values spanning less than 4 levels: a border, black under a cut-out), and the two
cut-outs must agree (a mean alpha difference along the edge of 8 or less). A texture used by
more than 100 model files is never joined: that is a party member's atlas, drawn in every scene
they walk in. Each of these rules removed a false or one-sided join found on 2026-11-23: an
atlas piece ending in opaque black matched another atlas's empty cut-out (`field/a013eq24.mld`
tm001004, the atlas of `bchara/ma001.mld` in 234 files, over tc910808, and over a texture of two other
files); Vyse's own atlas tm000007 (243 files) matched an NPC's cloth in `field/a013bf24.mld`;
and `field/a017ej10.mld` tt34a274 was padded with tt34a272, whose bottom edge is flat, but not
the reverse, so its seam got wider. The scan of `hd-pack-play-3` went from 718 textures in 476
joined pairs to 703 in 459. The title screen's skies are
pictures of two halves: each is two 256x256 textures side by side (`title/title0.mld` ts900113 and
ts900114 for the day, ts900111/112, ts900109/110 and ts900141/142 for the rest of the cycle).
Packs made before this padding have a light or dark line down each join. `repaint.py seams
--pack <pack> --index index.json` finds such textures in a pack and redoes their shared edges
in place (writing new files, so run folders and other packs that share the hard links keep
theirs); `--dry-run --report found.json` only lists them. Run it again after `merge`
rebuilds a pack.

`<work dir>/selection.json` lists the textures (`lookup`, `file`, `texture`, optional
`area`); results go to `<work dir>/out/<lookup>`, ready to drop into a pack. The run is
resumable (`state.json`), stops at a share of Codex's weekly quota (`--quota-stop`, and
`--after-reset-stop` once the quota drops back after a reset) or when the disk runs low
(`--disk-min`), keeps a summary in `<work dir>/status.txt`, and deletes Codex's per-run
session logs and images (about 20 MB each). Codex also keeps a copy of every run in its
own history database (`~/.codex/thread_history_1.sqlite`, about 7 MB a texture). With
`--delete-threads` the run deletes each of its own threads there too (`codex delete`); SQLite
only gives the space back to the disk after a `VACUUM`, which needs every Codex process closed.

When Codex makes no image, the texture's record keeps Codex's explanation. Six such runs
in a row (`--no-image-limit`) usually mean an outage, so the workers wait 30 minutes
(`--backoff`) and the textures are retried on the next run. A texture refused by the image
tool's safety filter (a false positive, such as a pink atlas read as sexual content) is not
retried: it keeps the upscale, recorded as `upscale (filtered)`. Textures listed in
`<work dir>/skip.txt` (one texture name or lookup per line) or passed with `--skip` keep the
upscale too.

To redo textures with another model, put them in a new work folder's `selection.json`, run it with
`--model`, and build the pack with `repaint.py merge --out <pack> <first run> <redo run>`: it hard-links one
result per texture, and a later run's result replaces an earlier one only when it is a repaint that passed the
drift check. In an eight-texture comparison GPT-6.1 Sol (low) passed the check more often than GPT-6 Astra
(medium or low), 6 of 8 against 4 and 6, at 143 s per texture against 195 and 192.
New work uses GPT-6.2 Sol (Endymion, 2026-11-26), now the default of `repaint.py` and `mouths.py`
(`--model gpt-6.2-sol --effort low`); it has not yet been through the drift, face or lettering checks,
so run a small comparison before a sweep.

Faces need a stricter rule. GPT-6 Astra redrew nearly every open eye it repainted: pure-white
whites, black ink outlines and cartoon pupils where the original has a soft, glassy gradient.
The grey-level checks pass these (a005 `tc020610` scored SSIM 0.958). With `--face-rule`, selection
entries marked `"face": true` get a prompt rule (keep the eyes, hair, brows, nose and mouth as painted;
only smooth the texel blocks) and a stricter check: SSIM at least 0.92, at least 0.85 on every
detailed 16x16 tile, and a `contrast_gain` of at most 110. That is how much more local contrast the
repaint has than a soft upscale of the original, averaged over its three worst tiles; added whites
and ink lines raise it. Astra's face repaints had a median of 119, and `tc020610` scored 150. With
`--keep-rejects`, each rejected face attempt is saved under `<work dir>/rejects/` for review. `--face-gain-limit` sets the contrast-gain limit for a run; Endymion chose 120 after reviewing the near misses of a 307-face redo, in which 249 faces passed at 110 and 24 more passed at 120. In a
20-face test (2026-11-15), GPT-6.1 Sol (low) with the rule passed 7 faces, and those kept their glassy
eyes; the other 13 kept the upscale.

Before it starts and while it waits for a reset (every `--quota-check` minutes, default 60),
the run asks Codex's app server for the account's quota (`account/rateLimits/read`, which costs no quota),
so it doesn't start work past the limit and picks up OpenAI's early resets on its own. To stop a run without losing the Codex runs in progress, send it SIGTERM
(`kill <pid>`): it schedules nothing more and exits once they finish. In a trial on nine
Horteka textures it scored a mean SSIM of 0.94 against the original, against 0.82 for a
freehand repaint, at about 100 seconds of Codex per texture.

## Redrawing lettering

Lettering baked into a texture (the boot prologue page, the attract captions, the title
menu words, battle command words, the staff roll, menu labels) upscales badly through
Real-ESRGAN or a repaint: letters thicken, serifs melt, a Codex repaint changes words.
`tools/textures/text_redraw.py` finds those textures and redraws them at 4x with the layout
held. It needs `numpy`, `scipy`, `opencv-python-headless`, `scikit-image`, `fonttools`, `potracer` and,
for text recognition, `pyobjc-framework-Vision` (macOS); `build/venv` has them.

```
text_redraw.py survey --run attract=<run dir> ... --index index.json --pack <pack> -o <work>
text_redraw.py sheet --survey <work>/survey.json -o <work>/sheets --only-2d
text_redraw.py trace <texture> -o <out.png> [--fit | --strata S | --esrgan <realesrgan-ncnn-vulkan>] [--mask M] [--box B] [--layers L]
                      [--fill-reference PREFIX] [--fill-image PNG[@x0,y0,x1,y1]]...
text_redraw.py typeset <texture> -o <out.png> --font <font file[#index]> ... [--text lines.txt] [--per-word]
text_redraw.py compare <texture> --current <pack image> --redraw a=<png> --redraw b=<png> --zoom B -o <sheet.png>
```

- **survey** takes runs made with `--dump-textures <dir> --trace-2d <dir>/trace2d.tsv`,
  leaves out field and character model textures never drawn in 2D, and records for each
  texture where it was drawn, its largest on-screen size in 640x480 units (magnification
  1.0 is 3x at 1440p) and whether the pack replaces it. `sheet` draws numbered contact
  sheets for picking the lettered ones by eye.
- **trace** keeps the original's own letter shapes: the coverage is upscaled 4x with
  Real-ESRGAN and its edge sharpened with a smoothstep around half coverage. It works for
  any lettering, including calligraphy, invented display faces and digits.
- **typeset** sets each line again in a real font: the text comes from `--text` or macOS
  text recognition (check it: recognition misreads calligraphy and small words), and
  size, width, tracking, position and stroke weight are fitted so the 1x downsample
  matches the original, then each glyph may move up to 3/4 texel (never closing on its
  neighbours) to follow the original spacing. With several `--font`s it ranks them on
  the longest line and fits the best `--top` in full. Fonts: macOS's own, or free ones
  (SIL OFL) from github.com/google/fonts; never commit a font.
- **mask** picks what counts as letters: `alpha` (letters on transparency), `dark` or
  `light` (on an opaque ground), `bright:T` (luminance above T: the fill inside an
  outline), `dark:T` (luminance below T: dark letters on a textured ground). `--box x0,y0,x1,y1` limits the redraw to one region of an atlas; everything
  outside it is the plain bicubic upscale.
- **colour**: the fill takes the original's colour inside its letters nearby, so a
  gradient survives. Without `--layers` the halo around the letters is copied band by
  band at the same distance from the new edge (glows, soft shadows). With `--layers` the
  outlines are rebuilt crisp: `R` is a ring out to R texels, `R@DX,DY` a ring moved by
  DX,DY (a drop shadow or extrusion), innermost first, each coloured from the original's
  matching ring. The title menu words take `1.25;1.75@1.5,2.5;1.75@3,4;1.75@4,5.5`
  with `--mask bright:0.72` (navy outline, light-blue extrusion, lavender shadow).

**Smooth outlines (`--fit`, `--strata`).** The plain trace keeps every step the texel grid
left in the letters' edges, so at 4x diagonals wobble and curves come out blocky; Endymion
found it blockier than the bilinear original (2026-11-23). `--fit` cuts the coverage at
half, upscaled only 2x (bicubic), and fits outlines to it with potrace (`pip install
potracer`): runs of steps within its tolerance become straight lines or Bezier curves,
which are filled at 4x with 4x4 supersampling. At 2x a texel's stair is two pixels and
falls within the tolerance; fitted at 4x it is four pixels and survives as a lump. The cut
level is searched so the letters keep the original's ink (their 1x average coverage);
a crisp edge still reads a little bolder than a blurred one at the same weight.
`--fit-scale 3` keeps small counters open where 2x closes them. Outlined lettering takes
`--strata`, its colour layers innermost first, each one or more `RRGGBB` joined by `+`
(a gradient is its ends): every texel is split between its two nearest layers by colour,
each layer together with everything inside it is fitted as one nested shape (pinholes under
two square texels dropped), and the layers are painted outermost first in the colour the
original has in that layer nearby. Fitting each layer's own texels leaves gaps where
the original's outline is a texel wide and makes a lumpy shadow (Endymion, 2026-11-23), so
`--grow` fits only the fill and builds each outer layer from the one inside it, grown by a
radius and swept along an offset (`R,DX,DY` in texels, `;` between layers; bare `--grow`
fits them by the overlap of each layer's ring with the original's): outlines come out
whole and shadows are clean copies of the shape. The title words: `--box 16,268,160,345
--strata "f6f7d5+f8f829;353774;4fa6fb+3f57c1;8d8ec5" --grow "1.5,0,0.75;0.75,3,3;0,1,2"`
(white-to-yellow fill, navy outline, blue rim and extrusion, lavender shadow; the fit
gives 2,0,1;0.25,4,3.5;0,1,2.5, which leaves the blue rim off the top); the prologue page
`--mask alpha --fit`; the battle commands `--mask alpha --fit`.

**A clean fill drawn elsewhere (`--fill-image`).** Letters about 25 texels tall (the title
words) or 20 (the battle commands) leave shapes the texels cannot settle, and no tracing
setting recovers them: the right side of New Game's w wavers, the t's crossbar in Continue
runs into the i, and the u's bowl in Guard, Run and Focus merges with its stem (Endymion,
2026-11-24). `--fill-reference PREFIX` writes the fitted fill as black on white at 8x
(`PREFIX-fill.png`) and the original nearest-neighbour at 8x (`PREFIX-original.png`,
light letters on a dark ground); an image model (the codex-image skill) given both
redraws the letters clean, and `--fill-image PNG[@x0,y0,x1,y1]` (one per word or line,
over that box, default `--box`) puts the drawing in the trace's place. The drawing may be
at any scale and black on white or alpha. It is laid over the traced fill by a scale and
offset fitted by least squares (from the inks' boxes and from the image's frame, keeping
the better), its strokes are thinned or thickened evenly, up to half a texel, to the
weight that matches the original best (the model draws a little bold), each word (ink
split by a gap over a quarter of its height) is moved by up to a texel to where the
original has it, and potrace fits its outlines at the image's own resolution. With
`--strata --grow` the outer layers are grown from it as from a traced fill.
`--fill-as-drawn` skips the weight and word moves. `--fill-ink K` evens the strokes to K times the original's total ink instead of its best match: a crisp edge reads heavier than the original's blurred one at the same ink (0.9 or 0.8; Endymion found the matched tags too thick, 2026-11-25). Each image's line reports the drift of
the traced and the drawn fill from the original's fill at 1x: soft IoU, coverage PSNR, and
the worst letter-sized tile (ink height by 0.6 of it, with its x range in texels), which
is where to look first.

The 2026-11-24 trial (Codex `gpt-6.1-sol`, prompt: trace the first image, same typeface,
shapes, spacing and stroke weight, smooth curves and straight edges, plus the fix for the
word, black on white): the drawn fills drift 0.5 to 2 dB further from the original than
the trace (title words 22.6 to 23.4 dB against 23.6 to 24.5; battle lines 20.6 to 24.1
against 22.1 to 23.6; prologue lines 18.5 to 21.3 against 22.4 to 23.5), because the
trace copies the original's ambiguities and the drawing settles them, and the worst tile
falls where it does (Continue's ti, Run's u). The w's edge comes out straight, the t and
i separate, the u's get a stem. One try in four drifted far (ItemFocus drawn bolder and
taller, 18.5 dB); a second try fixed it. The prologue's plain sans at 12 texels gains
little over the trace, and the drawing's letters drift by a fraction of a texel inside a
long line. PRESS START's white top rim is the fill's colour, so `--strata` takes it into
the fill and the trace draws a bar over the words; the drawing, given a cleaned
reference, leaves it out (its drift is low only because the target holds the rim). A
real font fitted with `typeset` gets the u right by construction, but the closest
(Barlow Condensed for the battle commands, 14 dB; Gill Sans Light for the prologue, 20 dB)
change the other letters' shapes more than the drawing does.

### A whole pack's lettering

```
text_redraw.py batch <recipes.json> -o <out> [--only NAME]... [--jobs N] [--no-record]
text_redraw.py pack  <recipes.json> --redraws <out> --base <pack> -o <new pack>
```

`batch` redraws every texture a recipe file lists. The file names the folder of 1x
originals (`originals`, beside it) and the pack (`pack`), and for each texture its lookup
name, its sprites' UV rectangles (`rects`, from `trace2d.tsv`), the mask, a `base` and its
`parts`. The base is what the parts are laid into: `bilinear`, the original's bilinear
upscale, for a texture the pack doesn't have (what the game showed before: the 1x original,
filtered bilinearly); `pack`, the pack's own image for the texture (a portrait the pack
already upscaled keeps its art, and only the name under it is redrawn); or `bicubic`. Use
`bilinear` rather than `bicubic` for an atlas: a sprite whose UV rectangle reaches into a
transparent gap and is drawn stretched fades over that texel at 1x, and a bicubic base steps
half a texel later. The field menu's panel ground (UV 978.9,103.9 to 1004.5,111.1, opaque
from 980 and 105, drawn 320x72 from 25.6x7.2 texels) lost a 6x6-pixel corner to it on the
results screen (2026-11-24). Each part is a box in texels and the
`trace` arguments for it (`args`, `fill_images` as `PNG@x0,y0,x1,y1`), run on a crop of
the texture 24 texels wider than the box, so a big atlas costs what its words cost. A part
may also have:

- `cells`: the 4x pixels of each sprite rectangle in the box keep only ink whose nearest
  original ink is in that rectangle, so an outline grown round a digit stops at its cell
  instead of reaching into the next digit's;
- `shift [dx, dy]`: the redraw moved by that many texels, for a word whose grown outline
  pokes out of its rectangle (Continue's top rim, 2.75 texels down);
- `pixels`: the original's texels at 4x, nearest: for square pixel art (the level
  screen's `#`, one-texel stems), which a trace rounds into a blob.

Each texture's record goes back into the recipe file under `result`: the coverage
scores, each drawing's registration and drift, and `spill`, ink crossing a sprite edge
that the original keeps inside it (in the row or column just outside the rectangle, next
to ink inside it): `bleed` where it lands in another sprite's rectangle (shows in game as
a fleck on the neighbour), `cut` where it lands outside all of them (the game cuts it
flat). `pack` makes a pack of hard links to a base pack (no space; the base is never
written, since a redraw goes in as a new file renamed over its link) with the redraws
under their lookup names and a `manifest.json`. `tools/textures/compress.py build` from
it into a hard-linked copy of the base's compressed pack then converts only the redraws,
since every other file keeps its size and mtime.

Give that build `--single-level <redrawn pack>/manifest.json`: it writes the listed
textures with their top level alone (`--single-level` also takes a file of names, one a
line). The game draws its HUD lettering at about one texel of the 4x texture a pixel at
1920x1440, and the pack is sampled with linear mip filtering, so with a mip chain about
40% of each pixel comes from mip 1 and the letters look soft in game though their crops
are sharp (the Attack command, 2026-11-24). A texture moved onto or off the list is
converted again on the next run.

The mask `dark:T` takes texels darker than T (luminance) as letters: the field menu's
labels on parchment, where `dark` (by percentile) took the parchment's specks and the
panel borders as letters. `--fill-as-drawn` with `--layers 0.1` suits a high-contrast
serif (the spirit menu's italic): matching the stroke weight thins every stroke evenly and
the half-texel hairlines vanish, and the halo copy brings the original's hairlines back as
grey ghosts beside the drawn ones; one thin ring instead of the halo leaves only the
letters on a transparent ground.

The 2026-11-24 run (`build/hd-text/full/redraws.json` in the worktree that made it;
drawings and their prompts under `ai/`) redrew 37 textures: 26 with Codex drawings
(the title words, battle commands, names, HUD and damage digits, MISS and LOST, the
portrait name tags, ship names, the ship HUD and the field menu's labels and digits:
83 drawings, 102 placements), 11 with the fit alone (the boot prologue page, the credits'
"presented by" page and the 8 staff roll pages, plain sans at 12 texels where a drawing adds
little, and the ship HUD's Japanese labels with `--fit-scale 4 --alphamax 0.3`, square
corners). Coverage PSNR 22 to 29 dB,
except where the base is the pack's own art (the name tags, 12 dB, against the original's
portrait) and the damage digits (15 dB: their grown outline is thicker than the
original's one-texel edge). What went wrong on the way, each fixed:

- Codex drew a wrong letter in 3 of 83: an e as c (SpiritTime, Money), a p as a Greek rho
  (Hp); a fourth (Anguila) drew a blobby A at 8 image pixels per texel. Naming the letter's
  shape in the prompt fixed each on the second try. Look at every drawing at full size
  before using it: the drift numbers don't catch a c for an e.
- A part's box takes everything in it: the Japanese box of the menu and ship HUD
  digits reached the end of the cross's vertical line and broke it, and the element
  initials' box cut the bar beside Si. Keep boxes to the letters.
- Enrique's tag wraps the e: its first texels end row 1. The drawing of "Enriqu" left
  them out; a fit part over those 5 columns puts them back.
- The field menu's labels on `--fit` wobbled and blobbed (the parchment's blur); drawings
  fixed them. LEVEL UP!!, RANK UP!! and CHANGE stay on the original: navy block letters
  with a drop shadow, which the fit smeared into the letters.
- The level screen's `#` is one-texel pixel art: `pixels`.

The compass (letters painted into the dial), the legal lines under the title (redrawn
heavier than the original, so left), the epilogue pages, the discovery parchment, the
menu emblem, the logos, the attract captions and `FontData.US` (below) were not redrawn.

In game (1920x1440, the opening and ship-battle replay sessions, `--single-level` astc4x4
pack against the current one): the boot prologue page, PRESS START and New Game, the command
ring, the status boxes' names and digits, the turn digits, damage numbers, the name tags,
the results screen and the ship-battle HUD all came out sharper. Two things were found at
100% and one fixed: the results screen's element panels lost a corner to the bicubic base
(now `bilinear`, above), and their top bead row, which the panel's sprite cuts at v 138.2, is
about a screen pixel thinner than the 1x atlas draws it (left). The save screen, the ship
names in the status box and the cannon list are unchanged: their lettering is the font's. Built with `--format auto`, 5 of
the 37 redraws pass astc8x8's PSNR bar and go to 8x8; the play pack is astc4x4.

`compare` scores each redraw's coverage, averaged back to 1x, against the original's (PSNR,
SSIM) and draws original nearest-neighbour | current pack | redraws, with a 100% crop.
On the 2026-11-23 samples the trace scored 25 to 30 dB coverage PSNR (SSIM 0.97 to 0.99)
and kept every letterform; typesetting scored 11 to 17 dB because no free font matches the
game's faces, though it is the crisper of the two for the prologue's plain sans. Text drawn
into a picture (the epilogue's handwritten pages, the discovery parchment, the menu emblem)
is a picture: upscale it with the rest of the pack.

### The font

```
font.py index FontData.US -o font.json [--dumps <texture_dumps>]
font.py sheet FontData.US -o sheet.png [--table N]
font.py strip FontData.US --chars TEXT -o strip.png [--glyphs T:I,...]
font.py split strip-4x.png --map strip.json -o <dir>
font.py codes --disc <extracted disc> [--font FontData.US] -o codes.json
```

The dialogue, menu, item and ship-name text is not baked in: it comes from `FontData.US`
(`src/formats/font_data.c`). The file (`AFNT`) holds tables of glyphs, each a 24x24 I4
bitmap of 0x120 bytes, stored plain or as (value, count) runs. To draw a character,
text_draw_queued_character copies or expands its glyph into one of 512 ring slots and binds
that slot as a 24x24 I4 texture, so each glyph has one fixed pack name, the XXH64 of its
0x120 bytes (`tex1_24x24_<hash>_0`), which `index` works out from the file without running
the game. Table 0 holds ASCII 0x20 to 0x7F two to a texture: text_find_glyph takes glyph
(code - 0x20) / 2, and text_place_character_quad draws the texture's left 12x24 half for an
even code and the right half for an odd one, at 1:1 in 640x480, and moves the pen 12. The
Western text is monospaced in 12-pixel cells: a redrawn letter has to stay inside its half,
and nothing per glyph sets its spacing. Table 1 holds the double-byte codes, one 24x24 glyph
each, drawn whole: Shift-JIS 0x8140 to 0x81AB (punctuation and symbols) map to glyphs 0 to
107, 0x824F to 0x82F1 and 0x8340 to 0x83AA to the full-width letters and kana, 0x8754 to
0x875D to the Roman numerals at 481 to 490 (the range table lbl_802F6758), and fifteen
single codes to glyphs from 579 (lbl_802F6778): the US font puts the card suits and `St.`
there, and repurposes some symbol slots (0x8185 to 0x818A draw a heart, a note, the male
and female signs). Bracket pairs are drawn as two glyphs, each half hard against the cell
edge it shares with the other. The US file has 48 table-0 textures
and 640 table-1 glyphs (330 distinct, 307 of them blank, which share one name): 378 names.
All 49 24x24 I4 names in the earlier `--dump-textures` runs are among them (41 table 0, and
table 1's blank).

`strip` lays the table-0 textures a text needs (each with its pair partner) side by side
as one RGBA image with `I` in all four channels, as the game expands I4, and writes
`strip.json` beside it with each 24-texel slot's pack name and its 12x24 cells; it
redraws like any atlas (`batch`, `base: bilinear`, `mask: alpha`, every cell in `rects`, the
parts `cells: true`), and `split` cuts the 4x strip back into one 96x96 image per texture,
coverage in all four channels. Put them in the pack on the `--single-level` list: the text
is drawn at 3x at 1920x1440, so mips only blur it.

The 2026-11-24 sample (28 of the 48 table-0 textures, the opening's Alfonso line and the
ship battle's status box) was drawn both ways, the trace (`--mask alpha --fit --fit-scale 3
--layers 0.1`) and AI fill (Codex drawings of four 14-character lines on the monospace grid,
each registered and weight-matched to its cells). Both kept every letter in its cells
(no spill), the trace 5% and AI fill 10% heavier than the original (total coverage). The
trace scores the higher (coverage PSNR 22.4 against 19.5 dB); AI fill has the smoother
curves.
The middle strokes of M, W and w stay partly translucent in both, as the original's are
(dim texels at 1x); redrawing the strip opaque, white on black with `--mask light`, made
them smudgier, not solid. In game (1920x1440, `--single-level` astc4x4) both read cleanly at 100%
in the dialogue box, the item text on parchment and the ship's name in the ship-battle
status box, and every letter stayed in its cell. They lose the original's thin dark fringe:
the game draws the texture with I in colour and alpha, so the 1x glyph's bilinear edges
blend darker than the background, and at 4x the edge band is a quarter as wide. The
speaker brackets round a name in dialogue are table-1 glyphs, so a full set needs the
table-1 symbols the US text reaches as well as the 48 table-0 textures. In the ship-battle status box only the ship's name is the font:
`Hp` and its digits, like the character's name, `Lv` and `Mp` in the party's boxes, are textures the
lettering pack already redraws.

`codes` lists the double-byte codes the English text uses and the glyph each draws: it
unpacks every file on the disc that can hold text (the field scripts, `main.dol` and the
rest, AKLZ unpacked), keeps runs of text bytes that read as English (or a field-script
message: a `\h(` speaker, or `\e` or `\c` at the end; the scripts keep the developers'
Japanese test messages too, which it leaves out), and looks each code up as
text_find_glyph does, through the two tables read from `main.dol`. On the US disc it finds
《 》 round speakers' names (24,000 times), … (11,000), ＊ (`You received ****!`), ・
between two names, 【 】 round a discovery's name, and ’ ” in item text. It misses a
symbol a menu draws on its own: the shop's quantity × (glyph 62) is a string of its own in
`main.dol`, which a `--dump-textures` run of the shop session showed. So the full font
(2026-11-25) redraws all 48 table-0 textures and 91 table-1 glyphs: every glyph with ink in
the symbol block (77), the Roman numerals (10) and the suits and `St.` (4), leaving the
full-width letters, kana and kanji, which the English text does not reach. Drawn both ways
again (16 more Codex lines: three of table 0, thirteen of seven symbols each, with
`prompt-sym`'s rule that a bracket's halves stay against their shared edge); no spill in
either, registration rms 0.02 to 0.12 texel and stroke drift within 0.07 texel per line.
AI fill draws the font's curly quote marks (‘ ’ “) as straight ticks; the trace keeps
them curly. Over the whole font the trace is 5 to 6% heavier than the original and AI
fill 6 to 12%. In game (the shop session: Erinn's line under 《Erinn the Item Merchant》,
the sell list's ×, the item description; the opening's Alfonso; the Black Moon Stone's
text) both packs draw every character sharp and in its cell. Each style goes into a
hard-linked copy of the lettering packs with its own `manifest.json` listing the glyphs,
the 139 glyph textures single level.

Endymion chose AI fill for play (2026-11-25), so `hd-pack-play-3-text-font-ai-astc` is the
font pack, with the traced ‘ ’ “ ” swapped in for the drawings' straight ticks. A
second pass then took the symbols and lettering the lettering pack and the font still left
at 1x, from the lettering survey's 2D textures (above) and every model file's textures
(`pack.py index`):

- The enemy name tags: each enemy's battle model (`bchara/*.mld`) carries a 64x64 RGB5A3
  texture `ts…` with its portrait in the top-left 32x32 and its name in row 32 to 48,
  which battle draws as a 64x16 quad beside the hit-point bar. A name longer than 64
  texels goes on in the left half of row 48 to 64 (Shock Tr | oop), drawn as a second
  quad after the first. There are 163 such textures (177 uses: a few models share
  one); the lettering pack had 9, ESRGAN-upscaled and still pixel-stepped. All 163 are
  redrawn: three on their own (Antonio, Guard, Soldier), the other 160 stacked into one
  sheet texture of 96x16 name strips (the name row and its continuation side by side) and
  drawn by Codex six names to a drawing (27 drawings, every name spelled right; three came
  in a narrower face, which registration fitted to the original's widths), as a batch
  recipe with each name's two halves as cells. Coverage PSNR 24.1 dB over the sheet. The
  sheet is cut back into each texture's name rows; the portrait stays as it was, from the
  lettering pack where it has the texture, else the original's bilinear upscale. One
  tag is an untranslated leftover in katakana (ベルバウンド); it gets the fit alone.
- The command ring's pointers (`battle/command.mld`, 32x32, four 16x16 triangles): the
  fit, one cell each. At 1.7x on screen the old ones blur into a glow; the new are crisp.
- The full-width digits and capitals (table 1, glyphs 207 to 216 and 224 to 249): the
  survey caught one, Ｘ, drawn off-screen; redrawn both ways like the rest of the font, in
  case the text reaches others.

Left: the C! ship-battle icon and the ship-wheel icons (pictures, not lettering), the
compass letters painted into the dial, and the epilogue pages (handwriting in a picture;
upscale them with the rest of the pack). In game (1920x1440) the opening's Soldier and
Guard tags and the command ring's pointers are sharp, and so are the new tags met in random
battles (Cerosik, Shrilp and Sentry, soaks of sessions 39 and 40 with the pack).

### Letters that touch

```
letter_gaps.py tags   --orig <dir> --redraws <dir> --names names.json [-o report.json] [--sheet flagged.png]
letter_gaps.py recipe <recipes.json> --redraws <out>
letter_gaps.py font   <strip.json> --strip-image strip.png --redraws <glyph dir> [--pairs]
```

`tools/textures/letter_gaps.py` finds letters a redraw runs together where the original keeps
them apart: an enemy tag's name strip (row 32 to 48 and its continuation), a recipe's redrawn
boxes in the recipe's mask, or the font's glyph cells (and with `--pairs` every two characters
side by side). The original's letters are its pieces of solid ink (texels at least 0.7 covered,
joined edge to edge: two letters meeting at a corner or through a half-covered texel read apart
once filtered); each 4x pixel belongs to the nearest piece, except that a piece of the redraw's
ink covering one of the original's is wholly that letter, so a letter drawn a pixel or two off its
place is not split by the midline to its neighbour. It flags `touching` (one piece of
the redraw covers two of the original's, or a faint bridge over a quarter coverage joins them),
`close` (letters a texel or more apart in the original whose redrawn ink comes within `--gap`
texels, default 1: the game draws the 4x tag at about 3.3 pixels a texel at 1920x1440, so a
one-texel gap is three pixels and reads shut), `broken` (a letter drawn in two pieces),
`notch` (a speck or bite clear of ink that closing the redraw by half a texel fills, where the
original is solid; not a counter drawn a little larger than the original's, a sliver a pixel or
two thick along open space, or the tip of an acute corner such as an M's crotch, which a lighter
redraw of a bold original leaves) and, with the text known, `count` (fewer pieces than the text gives, i and j
two). Letters the original joins by design are one piece there and are left alone, except
by the count: Scorfly's r and f touch in the 1x original too.

On the tags of the first AI fill (2026-11-25), Endymion found Guard's a and r, Sentry's r and y
(joined by the r's arm), Zivilyn Bane's B and a (with a dark bite where they meet) and Scorfly's
r and f running together. The check finds the first three (`touching`, `touching`, `close` at a
one-texel gap) and Scorfly by its count. It flags 97 of the 163 tags, nearly all `close`: the
set was drawn too heavy, which is what closed the gaps.

### The square-ended redo

Endymion then found the first AI fill too thick and its ends round where the original's are cut
square, and picked a trial of square ends at 90% ink (2026-11-25). Everything the first AI fill
drew in that heavy, rounded look was redrawn that way: the 163 enemy tags (with the four party
tags among them), the two ship tags (Anguila, Delphinus), the battle command words (both
command textures), the party names, the stats menu's labels, the results screen's MAXHP,
MAXMP, Spirit, Rank and Next, the spirit menu's Limit and the field menu's atlas labels
(Exp., Magic Exp., Gold, Items, the colour initials, the stat names). LEVEL UP, NEW RECORD and
the spirit menu's italics stay as they were. The settings:

- The trace: `--mask alpha --fit --alphamax 0.6 --fill-ink 0.9` (the atlas labels keep their
  `--mask dark:0.3 --fit-scale 3`). `--alphamax 0.6` keeps potrace's corners, so a stem's foot
  and top stay square; `--fill-ink 0.9` evens the strokes to nine tenths of the original's ink.
- The Codex prompt (gpt-6.1-sol, high) asks for a light grotesque with every stroke end cut
  flat and square (stem feet, tops, the r's arm, the t's bar, the terminals of e, a, s and c,
  the y's tail, the G's spur), stems about a sixth of the x-height, a clear gap at least half a
  stem wide between every two letters (naming r and y, r and f, a and r, a and B, f and l, and
  narrower letters rather than touching ones), descenders that end no lower than the
  original's, and S-move's dash as the original's short, dot-like dash. The tags go six names to
  a drawing as before; each other word or line is a drawing of its own. Seven tag drawings came
  back drifted from the layout (a drawn line 13 to 18 dB) and were drawn again.
- After the trace, each tag's name strip is settled on the sheet before it is cut back:
  descenders that run past the 16-row cell are squashed up into it below the baseline (the
  game draws the tag as a 64x16 quad, so ink below the cell is lost: Scorfly's and Zivilyn's
  y), and where the original keeps two letters a texel or more apart but the redraw leaves 4
  pixels or less, everything from the right letter on moves right until 5 pixels are clear
  (each pixel of ink goes with the original's letter it covers; a name that runs out of room,
  Shock Troop, is narrowed evenly to fit). Where a letter crosses the 64-texel seam between
  the name row and its continuation, the trace leaves a slit (the e of Arclooper, Mad Chef
  and Durel Beetle); a 3x3 closing of the alpha a few pixels either side of the seam shuts it.
  The ship tags take the same pipeline (their own two-name sheet), as does the spacing of the
  results screen's Spirit.

`letter_gaps.py` then flags 7 of the 163 tags, all `broken`: Azbeth, Barta, Delvax,
Executioner, Langry, Polraxis and Scorfly, letters the 1x original runs together (Scorfly's r
and f among them) that the redraw keeps apart, which is wanted. On the other textures it
flags, by eye all right: letters the original joins (MAX in the condensed capitals, the stats
fragments, the cut-off "non" of the second command texture), the stats menu's % (whose rings
the redraw joins to the slash), notches that are counters of bold letters the 1x original
fills (Ag, Qu, MAXSpirit), Gold's and MAXSpirit's gaps kept at the original's one texel, and
the old parts (LEVEL UP and NEW RECORD, the spirit menu's italics) as before. The pack keeps
the ESRGAN portraits; the replaced images are kept under `build/hd-text/sq/pack-before/` of
the worktree that made them. In game (1920x1440) Guard and Attack lose the rounded, swollen
look: square ends, lighter stems, a clear gap between every two letters.

The tags' portraits (the top-left 32x32 of each texture, drawn in the frame beside the name)
were left at the original's bilinear upscale by that pass, or the lettering pack's ESRGAN for 9.
All 163 now take the Real-ESRGAN 4x upscale of their own texels, colour and alpha apart as
`repaint.py` does (no repaint: the upscale is the original's pixel art smoothed, every enemy
as drawn), written single level into the AI font pack (2026-11-25). In game at 1920x1440 the
Guard and Sentry portraits lose their texel steps and keep their colours and shapes.


### Ruled lines under the labels

Endymion found the field menu's ruled lines "way too squiggly" in the square-ended redo
(2026-11-26): the divider between the label rows, the column lines beside Gr, Rd, Pu, Ag, Sp
and Po, and the green underline under Exp., Magic Exp. and Gold wobbled and broke beside the
letters, where the 1x original has thin straight lines. The HD pack was not the cause (the field
atlas is new to it; its base is the original's bilinear upscale, whose lines are straight). The
redraw's ground was: without `--layers`, `transfer_colour` gives each pixel near the new
letters the colour the original has at the same distance from its old letters, so a line a
texel or two beside a letter goes wherever the new letter's edge is that far away, and follows
its outline. The `dark:0.3` mask also takes the lines (luminance about 0.36 on 0.59 parchment)
for faint letter ink, so their texels near the letters count as letter edge.

A recipe texture with `ruled_lines` now gets its ground from `tools/textures/ruled_lines.py`
instead (the batch passes it to each part's trace as `--ground`, and it is the base too, so a
line runs on unchanged past its part's box):

```
"ruled_lines": {"regions": [[x0, y0, x1, y1], ...],
                "lines": [["h", row, x0, x1], ["v", column, y0, y1], ...]}
```

- Each line is given by its core texel row (or column) and its span, as the 1x original has
  them; `ruled_lines.py find <texture> --region ... -o overlay.png` lists candidates (thin runs
  darker than the ground two and three texels either side, running on past letters beside them),
  but also letters' edges and panel frames, so the list is curated by eye. The field atlas has
  31: Exp.'s three (34, the faint 46, the green 58), the Items panel's four, the empty panel's
  one, the element panels' divider and five columns, and the stat panels' dividers and columns,
  including the faint ones at x 636 and 640 at their right edges.
- `measure` takes each line's profile from its core row and the row either side, where letters
  leave it clear: its colour (the core's median), its width (the rows' coverage of that colour
  over the ground beside them, summed: 1.0 to 1.7 texels), its centre, and its strength along
  the span, evened over a few texels so the grain doesn't make it uneven but kept as measured in
  the two texels at each end (the fade where most lines stop short of their panel's edge).
- `clean` fills the line's three rows at 1x from the ground beside them, blended across the
  band, with the grain of the texels the same distance outside it (from one side where a letter
  is on the other); then the old letters' texels in the parts' boxes and inside the regions are
  inpainted (a box may run into other art: MAXHP's reaches the portraits). The result is
  upscaled bilinearly, as the base is, and `paint` draws each line on it as a band of its
  width about its centre, anti-aliased by exact pixel coverage, at its strength.
- The new letters are laid on that ground unchanged: their dark pixels match the earlier redraw's
  (IoU 0.987 to 0.999 by label; only the edges' blend differs). The 1x box average of the painted
  lines keeps the original's ink.

The field atlas was redrawn this way from the square-ended redo's recipe and drawings
(the batch rebuilt the earlier image byte for byte without `ruled_lines` first), written into the AI
font pack and its astc4x4 copy (`--single-level`). In game (session 35's status screen, frame
12745, 1920x1440) the Exp. bar's underline and the element panels' dividers and columns are
straight and unbroken. The other lettering redraws are letters on transparency and have no
ground to rule.
