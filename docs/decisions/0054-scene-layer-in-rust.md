# 0054: 2.0 draws from a retained scene, recorded at the engine's draw functions, in Rust

Status: accepted for the prototype (2026-12-21); the scene path stays on a branch and off by
default until the world map's pictures drawn from it equal today's. On by default on the branch
since 2026-12-25 (decision 0059).

Endymion chose the direction for Skies Eternal 2.0 on 2026-12-21, from the design document
"Skies Eternal 2.0: a port free of frame rate" (the research thread's survey and plan).

**Decision.**

1. **The game keeps its tick.** The simulation stays on its fixed, deterministic 30 Hz tick in
   C: saves, pad recordings, the replay suite and Dolphin comparisons keep their full
   strength. 2.0 changes how a tick is drawn, not how it is played.
2. **A retained scene, recorded at the engine boundary.** No game function sends graphics
   commands itself; game code draws through about 82 engine functions. The scene is
   recorded there, one item per call: what drew it (task, call site, model), the view it was
   drawn under, and the engine state it read. No task callback is split by hand.
3. **The scene layer and its renderer are Rust.** `src/scene` is a Rust static library built
   by cargo (`cmake/SkiesRust.cmake`) behind a plain C header
   (`src/scene/include/skies_scene.h`), so C game code and the Rust scene meet without either
   knowing the other's language. There is no C or C++ fallback; a build without cargo
   (`-DSKIES_SCENE_RUST=OFF`) has no scene path.
4. **Frame rate and language change separately.** The game code stays C through 2.0; it moves
   to Rust module by module afterwards, each proven by a harness that compares the C and Rust
   versions call by call. A change of language and a change of what is drawn never share a
   commit, so the replay suite can say which one made a difference.
5. **The Vita is not a 2.0 platform.** Rust's Vita target is tier 3; the Vita stays on the
   1.x code.

**Phase 1 (this prototype, the development notes).** The world map: the three engine
functions that draw every model and effect strip of a world map tick
(`model_draw_with_staged_command`, `model_draw_with_motions`, `effect_draw_textured_strip`)
hand their calls to the scene under `SKIES_SCENE`, and the scene draws them back from what
each item carries. The proof is the replay suite: unchanged with the option off, and the
world map's draw lists equal to today's with it on. The measurements (items and bytes a
tick, what each item had to carry) decide phase 2.

**Consequences.**

- cargo is a build requirement on every 2.0 platform (macOS, Windows, Linux, Android). The
  Mac has cargo (Homebrew's) and rustup with the macOS and Android targets; aurora's own
  Rust (nod) comes prebuilt, so cargo was not a requirement before.
- nod is a Rust static library too, with its own copy of Rust's standard library, so linking
  both clashes (duplicate `rust_eh_personality`). On macOS and Linux it is
  prelinked into one object whose only global symbols are the functions the game calls
  (`cmake/SkiesRust.cmake`), together with the launcher (decision 0055), as one library.
  Android is prelinked the same way; on Windows nod is a DLL, so nothing clashes.
- The engine's draw functions each gain a hook (one load and a branch not taken when off),
  marked as a port change in their comments.
