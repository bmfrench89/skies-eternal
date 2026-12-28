# 0019: Carry the port's aurora changes on the itsendymion/aurora fork

Status: accepted (2026-10-22)

Until now the port pinned aurora upstream (encounter/aurora) and changed nothing in it:
everything the game needed differently went in adapters (src/bridge) or used aurora's
public extension points (custom draws, encoder tasks, `resolve_pass`).

Cel shading needs one change those points cannot reach. Its light bands are lighting
math, and lighting lives in aurora's WGSL shader generator (`lib/gx/shader.cpp`), which
lights per vertex as the console does. Banding per vertex smears the bands across each
triangle, so the change also has to light per pixel. Neither can be done from outside.

**Decision (Endymion, 2026-10-22):** the submodule points at the fork
[itsendymion/aurora](https://github.com/itsendymion/aurora), on the branch named in
`.gitmodules` (`skies/toon-lighting` to start). The fork carries the port's changes as
ordinary commits on top of the upstream commit the port last pinned.

The options weighed:

- **Fork** (taken): changes are reviewable commits, an aurora bump is a rebase, and other
  enhancements on the wishlist (widescreen, 120 fps) are likely to need aurora changes too.
- **Patch files applied at configure time:** no new repository, but the patches have to
  be rebased by hand on every bump, and the source a build compiles is not the source in
  the tree.
- **Outlines only:** no aurora change, and no light bands.

## Rules

- Every fork change is off by default: with it off, aurora behaves exactly as upstream.
  For toon lighting this was checked by generating shaders for 16 lit configurations from
  the fork and from upstream and comparing them byte for byte.
- A change that is generic (useful to any aurora game) is offered upstream as a pull
  request. Toon lighting's runtime per-pixel switch is the candidate.
- Bumping aurora means rebasing the fork's branch on the new upstream commit, pushing it,
  and pinning the result, in its own commit with the regenerated `docs/inventory/`
  (CLAUDE.md, "Bump a submodule pin in its own commit").

## The fork's changes

| Change | Port option | Where |
| --- | --- | --- |
| `aurora::gfx::set_toon_lighting`: per-pixel lighting with the diffuse term in three bands (0, 0.5, 0.8) and hard-edged specular highlights | `--cel-shade` | `lib/gx/shader.cpp`, `lib/gx/gx.hpp`, `include/aurora/gfx.hpp` |
| `aurora::gfx::set_cutout_hints`: alpha-tested draws write normal alpha 1/3, so a post pass can tell cut-out texture edges from geometry | `--cel-shade` (outlines) | `lib/gx/shader.cpp`, `lib/gx/gx.hpp`, `include/aurora/gfx.hpp` |
| `GXSetBackdropHint(u8)` (`GX_AURORA_SET_BACKDROP_HINT`, a FIFO command, so display lists keep it): the draws after it write normal alpha 2/3 until it is cleared, marking the scene's backdrop (sky and cloud layers) for a post pass. Pipeline state; nothing changes until a game calls it | `--cel-shade` (outlines) | `include/dolphin/gx/GXAurora.h`, `lib/dolphin/gx/GXAurora.cpp`, `lib/gx/command_processor.cpp`, `lib/gx/dl.cpp`, `lib/gx/gx.cpp`, `lib/gx/gx.hpp`, `lib/gx/shader.cpp` |
| `aurora::gfx::set_bump_mapping`: opaque, depth-writing perspective draws get relief from their base texture's luminance, shaded per pixel against a fixed view-space light (the projection type is pipeline state while it is on) | `--bump-map` | `lib/gx/shader.cpp`, `lib/gx/gx.cpp`, `lib/gx/gx.hpp`, `lib/gx/regs.cpp`, `include/aurora/gfx.hpp` |
| `texture::end_frame` sweeps the texture object caches every 64 frames (not every frame) and shrinks a map under a quarter full; no option, since what is drawn does not change (RNG trace and captures identical). A generic fix, an upstream candidate | none | `lib/gx/texture.cpp`, `lib/gx/texture.hpp` |
| Android: a shared-cache domain that leaves out a core the thread may use is not applied (phones whose clusters share no cache kept every thread on one cluster). A generic fix, an upstream candidate | none | `lib/thread.cpp` |
| Android: startup waits for the window's surface and holds it until the swapchain is configured, and a surface Android has destroyed is replaced, not configured or drawn to (it crashed, or fell back to OpenGL ES, when started as the screen woke). A generic fix, an upstream candidate | none | `lib/window.cpp`, `lib/webgpu/gpu.cpp`, `lib/aurora.cpp` |
| `aurora_replay_name`: what the draws after it are a piece of, by a name the game gives, for see-through draws the game sorts by depth; the replay pairs them, and the matrix sets they are drawn with, with the same thing's in the last tick. `AURORA_REPLAY_PART_ANY_DEPTH` in the part holds the name for draws that write depth too. Written only while a tick is kept | `--fps` | `lib/gx/replay.cpp`, `lib/gx/replay.hpp`, `lib/gx/command_processor.cpp`, `include/aurora/gfx.h`, `include/dolphin/gx/GXAurora.h` |
| `GXTexObj_::min_filter` reads `GX_LIN_MIP_NEAR` and `GX_NEAR_MIP_LIN` back as they were written (its table had the two swapped, so mipmapped scenery was sampled nearest). A generic fix, an upstream candidate | none | `lib/gfx/texture.hpp` |
| `aurora_fifo_thread_id`: the FIFO processor's thread as the system numbers it, for a caller that chooses cores | `SKIES_FAST_CORES` | `lib/gx/fifo.cpp`, `include/aurora/gfx.h` |
| The frame's vertex buffer is 8 MiB, not 5: a rock field of finer stones drawn twice in a photo's tick passes 5, and aurora stops at a full buffer. No option, since what is drawn does not change; about 3 MB more for each staging buffer | `--rocks` | `lib/gfx/resources.hpp` |
| `AURORA_TRACE_DRAW_LIST`, `_FRAMES` and `_PARTS`: a hash of every draw by itself, with `--trace-gx` (tools/regress/draw_list.py) | none | `lib/gfx/recording.cpp`, `lib/gx/trace_hash.cpp`, `lib/gx/command_processor.cpp`, `lib/gx/shader_info.cpp` |
| `note_glow_stack`: additive, depth-writing, less-or-equal perspective draws in an unbroken run are each brought a few depth steps nearer than the one before (up to the fourth), so glows stacked in one plane all pass, as in the console's coarser depth. No option: of 223 frames compared, only the opening's searchlight changes beyond a few pixels. A generic fix, an upstream candidate | none | `lib/gx/command_processor.cpp`, `lib/gx/gx.cpp`, `lib/gx/gx.hpp` |
