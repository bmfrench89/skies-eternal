# 0052: The starter shader cache is committed and ships in every APK

Status: accepted (2026-12-17)

Aurora skips a draw whose pipeline is still compiling, and a new install has none compiled,
so the first time each scene plays things appear late (docs/android.md, "The starter shader
cache"). A seed of pipeline configs fixes that, but until now it came only from the Mac's own
cache into a local build: the release APK, built on GitHub's runners, had none, and the
first Android release drew the pop-in on an AYN Thor (issue 1).

**What the seed is.** Each row is one aurora pipeline config, a fixed 2,772-byte record of
GX state: which TEV inputs and operations each stage uses, blend, depth and alpha-test modes,
vertex attribute formats, and the port's own flags (cel shading, bump mapping). It names no
file, holds no texture, model, text, sound or compiled shader, and no string at all (checked
on the 2026-12-17 seed: 5,745 rows, no printable run of six or more bytes in any config). It
is derived from running the game: the configs are what the game's code and its models'
materials asked the GPU for. The file's only other contents are aurora's schema number and,
per row, a hash of the config and the frame it was first used at, which `refresh` replaces
with its rank, so the file says nothing about when or for how long anyone played.

**Decision.**

1. **Committed**, as `platforms/android/starter_pipeline_cache.db`, made by
   `tools/android/pipeline_seed.py refresh` from the Mac's cache. Unlike a texture hash
   (decision [0051](0051-dreamcast-textures.md)), a config identifies no asset on the disc
   and can't be used to find, rebuild or recognise one; it is the same kind of information
   the decomp's source already publishes about how the game draws.
2. **Every APK carries it**: the Release and Build workflows run `pipeline_seed.py install`
   before Gradle packages the APK.
3. **It must match aurora**: `pipeline_seed.py check` (in `tools/checks.sh` and inside
   `install`) fails when its rows are of another config version, so an aurora change that
   would empty it stops the next push and the next release until it is refreshed.

Costs: 23 MB in the tree for a file that compresses to under 0.5 MB (git and the APK both
store it compressed). A refresh adds about that much to the history each time aurora changes
a config version. A config the Mac never drew isn't in it, so a scene only reached on another
platform's settings can still pop in once.

## Amended 2026-12-24: every platform ships it

A desktop install has the same first time. Measured on the Mac on 2.0 in real time at 60 pictures a
second, from an empty cache; "own" pictures are the game's 30 a second, the others the in-between ones:

| Pictures that lacked a shader | No list | With this list in its first order, still building | Once it has built |
|---|---|---|---|
| A sail, no look options (1,790 ticks) | 242 own, 278 between, black about 2.6 s | 6 and 42, never black | 0 |
| A ship battle, no look options (4,600 ticks) | 189 and 220 | 4 and 20 | not run |
| The opening with the look options (2,572 ticks) | 115 and 153 | 169 and 204 | 0 |

1. **One file for all.** It moved to `assets/starter_pipeline_cache.db`. The configs are the same on
   every GPU, so the desktops need no list of their own, and a merged `refresh` keeps the rows
   Android's settings added.
2. **Where it goes.** Beside the game on Windows and Linux (the flatpak too), in
   `Contents/Resources` in the Mac's app: SDL's base path, where aurora looks. A desktop build gets
   a copy beside it (the `skies_starter_list` target), so a developer's build behaves as the
   download does.
3. **Refreshed for 2.0** from the committed list and runs of 2.0 with the scene path on and off,
   and with the look options on and off: 222 configs more, none dropped,
   6,354 rows. Nearly all of the 222 are the look options' (without them 2.0 lacked 6).

What it does to a player who has a cache: aurora merges the list into it at every start, adding the
rows it lacks. Nothing in it is removed or replaced; a row in both keeps the earlier of its two
frame numbers. That takes about 0.07 s the first time and 0.013 s after.

Costs: 25 MB on disk and about 0.55 MB in a download (and in git, each refresh). The first start
builds the list in the background on one thread, a whole core of the Mac for 151 s; with cel shading
on every config is built for two render layouts, 12,658 in 393 s. A shader the game asks for goes ahead of the
list. The build cost no frame: over 6,000 ticks the frame times were a second start's, whose shaders
were ready in 1.1 s. It was not measured on a slow PC.

**Order matters more than size.** The list builds about 40 configs a second, so what a player meets in the
first two minutes has to be in front. With the look options the opening first did no better with the
list than without it, for two reasons, and curing one alone hardly helped:

- The list was in the order of a cache played for weeks, with the opening's configs up to place 2,400.
  `pipeline_seed.py refresh --first` now puts what runs of the opening, a sail and a first battle used in
  front, in the order they used it.
- Cel shading adds a normal buffer, a new render layout, just after the start. The new layout's
  pipelines were queued behind the whole list for the old one. aurora now drops what still waits and queues the
  list again, each config for the scene and then for the offscreen layout.

The opening with the look options, each run from an empty cache:

| | Pictures that lacked a shader (own / between) |
|---|---|
| No list | 115 / 153, 99 / 132, 114 / 152 |
| The list in its first order, the old queue | 169 / 204, 138 / 165, 149 / 185 |
| The new order alone | 165 / 196, 168 / 200, 142 / 173 |
| The new queue alone | 79 / 113, 124 / 161, 87 / 124 |
| Both | 0 / 0, three times |

`journal` with the look options, which the front of the list was not made from: 146 / 162 with no list, 184 / 195
with the first order and the old queue, 0 / 0
with both, twice. The sail (twice) and the ship battle above (once) are 0 / 0 with both as well.

Two build threads were tried and gave nothing more there, so there is one. What is met before its turn, and
what the list lacks, still comes late once; meanwhile the in-between pictures are held back
([fps.md](../fps.md), "Some ticks are shown at 30").

**A bad or stuck entry.** Any WebGPU error is fatal in aurora, so a list entry that a player's driver refuses would
have closed the game at every start, though nothing was drawn with it: an invalid shader put at place 5 did. aurora now
builds the list's entries inside an error scope, logs a failure and leaves that shader out (2026-12-26). An entry that never finishes
keeps everything behind it waiting. The in-between pictures are held back for at most 10 s then, and the
wait as real clouds come in is at most 3 s in all (`skies_vi_settle`; it was 3 s for each of four ticks). A
shader a draw asks for that isn't in the list is fatal when it is invalid, as before.
