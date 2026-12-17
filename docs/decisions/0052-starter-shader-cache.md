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
