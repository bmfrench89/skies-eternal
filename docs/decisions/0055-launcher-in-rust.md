# 0055: The 2.0 launcher is Rust, drawn with the game's own Dear ImGui

Status: ported (2026-12-22), and the 2.0 build's launcher since 2026-12-23, when it had been tried on
a Mac, a Windows PC, a Steam Deck and an Odin 2. The C++ one and the programs that compared the two
were then deleted from the 2.0 branch. Endymion wants the launcher in Rust with 2.0
(2026-12-22). How it is done, below, is Claude's plan, which a redesign can still follow.

**Decision.**

1. **The same launcher.** The move changes the language, not the look or the behaviour, so every
   step can be checked against the C++ launcher. A new look, if one is wanted, comes after.
2. **Dear ImGui stays** (decision 0030), called from Rust through a small C layer over aurora's
   copy (`src/launcher/c/imgui_layer.cpp`). A second one (`c/host_layer.cpp`) is all it calls of
   SDL, aurora, Android and the port. The dear-imgui-sys crate is on another ImGui
   version (1.92.8, aurora's is 1.91.9b), and egui would mean a second UI library in the game and
   no picture to compare with.
3. **Both exist until the Rust one is whole.** 1.x keeps the C++ launcher. `tools/launcher/
   compare.py` runs in the checks and fails when an option is added to one and not the other.
4. **The proof of each part.** Options and settings: equal answers to generated cases, for every
   system. The screen: made-up players use both, and every frame must be drawn from the same
   vertices (`tools/launcher/compare_screen.py`). The window loop, dialogs, controls and imports: by
   hand on each platform.
5. **aurora, the in-game overlays, the touch layout editor and the disc converters stay C and
   C++.** They are the game's too, or programs the launcher only starts.

**Consequences.**

- Setting values, arguments and mod names are bytes in Rust, because a path on Linux need not be
  UTF-8.
- What was decided by `#ifdef` (the renderers offered, V-Sync's default) is decided by a
  `Platform` value, so one machine can check every system's launcher.
- Two Rust static libraries in one program clash, so the scene layer (decision 0054) and the
  launcher go into one, `src/rust`, which `cmake/SkiesRust.cmake` builds and prelinks.
- dcaudio is started with Rust's own `std::process`; `src/host/child_process.cpp` goes with the C++
  launcher.
- nod, aurora's own Rust, clashes less widely than 0054 feared (checked 2026-12-22). On Windows it
  is a DLL (docs/windows.md), so it shares no symbols with a static library. For Android the
  Linux prelink works: the scene crate built for aarch64-linux-android, joined with `ld.lld -r`
  and cut with `llvm-objcopy --keep-global-symbols`, exports the `skies_scene_*` functions and
  nothing else. The arm64 Android game links with it (2026-12-22, NDK 30, both parts on) and its
  launcher runs on the Odin 2 Portal. The Windows
  and Steam Deck downloads link too (2026-12-22, the development notes).
