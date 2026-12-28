# The Steam Deck and the Linux download

The port ships for Linux as one download that runs on a Steam Deck and on a desktop
Linux PC: a tarball holding the game, a desktop entry and its icons, and a README for the
player (`platforms/linux/README.txt`, which is the player's guide; this page is the
maintainer's). The player adds it to Steam as a non-Steam game and brings their own disc
and font. Decision [0034](decisions/0034-steam-deck.md). The same binary also ships as a
Flatpak ([flatpak.md](flatpak.md)).

Status (2026-12-24): built, packed and installed on an OLED Deck, and it runs in Game Mode. 2.0's
save states were tested there (the development notes, "Results").

## Building it

The download is built on Ubuntu 22.04, so it runs on any system whose C library is at
least as new (2.35): every SteamOS 3 and every current desktop distribution.
`platforms/linux/setup-ubuntu-22.04.sh` installs the toolchain (clang 18, GCC 13's C++
library, CMake from pip) and SDL's build dependencies.

**In CI:** Actions > Build > Run workflow, with "Also build the Steam Deck and Linux
download" ticked. The `linux-x64-steamdeck` job uploads `skies-eternal-linux-x86_64`
(the tarball) and `skies-eternal-linux-x86_64-debug` (the debug information for its
crash reports). Only Endymion starts the workflow.

**On a Deck,** in Desktop Mode, inside a distrobox container (SteamOS ships distrobox and
podman; the container's packages never touch the read-only system):

```sh
distrobox create --name skies-build --image ubuntu:22.04
distrobox enter skies-build -- platforms/linux/setup-ubuntu-22.04.sh
distrobox enter skies-build -- /usr/local/bin/cmake --preset linux-x64-steamdeck
distrobox enter skies-build -- /usr/local/bin/cmake --build --preset linux-x64-steamdeck
distrobox enter skies-build -- platforms/linux/package.sh build/linux-x64-steamdeck dist
```

The container shares the home folder, so the checkout and `build/` are the Deck's own
and the game it builds runs outside the container. Over SSH, start the long build with
`setsid nohup distrobox enter -T skies-build -- bash -lc '...' > ~/skies-build.log 2>&1 &`:
a plain `nohup distrobox enter` dies when the SSH session closes (2026-11-24). Run the
game itself under `systemd-run --user`; a `setsid nohup` game is killed too. In Game
Mode gamescope does not show a game started over SSH until its window's `STEAM_GAME`
property is set to the first app id in the root's `GAMESCOPECTRL_BASELAYER_APPID`
(`~/fps90/go.sh` on the Deck does it); Steam's own screen comes
back when the game quits (2026-11-25).

A container made before 2.0 has no Rust: run the last part of `setup-ubuntu-22.04.sh` in it (about
600 MB, in the container only). 2.0 then builds in about 5 minutes with 6 jobs (2026-12-24).

From the Mac, the source goes across without its `.git` (the submodules' `.git` files
point into the Mac's checkout): `rsync -a --delete --exclude build/ --exclude .git
<checkout>/ deck@steamdeck.local:skies-eternal/`; give `package.sh` the version, since it
can't ask git.

**Elsewhere:** any Linux with clang 18+, CMake 3.25+ and SDL's dependencies builds
`linux-x64-release` (plain x86-64, the system's C++ library) or `linux-x64-steamdeck`.

## The preset

`linux-x64-steamdeck` is `linux-x64-release` (RelWithDebInfo) with:

- `SKIES_CPU=x86-64-v3`: every target is built with `-march=x86-64-v3` (AVX2, FMA,
  BMI2). The Deck's Zen 2 has them, as has any x86-64 PC from 2013 on. FMA is the point:
  the sources retail built with multiply-add fusing (decision 0013) fuse as on the Gekko
  and as on arm64, where a plain x86-64 build rounds them twice. The game's other sources
  keep `-ffp-contract=off`, so nothing else fuses.
- `SKIES_STATIC_CXX_RUNTIME=ON`: libstdc++ and libgcc are linked in, so the game needs
  only the C library and zlib (libpng's build takes the system's; every Linux has it). SDL, Dawn and nod are already linked in statically on Linux; SDL
  opens X11 or Wayland, PipeWire or PulseAudio and the controllers at run time, and Dawn
  opens Vulkan.

aurora's prebuilt Dawn was compiled against glibc 2.38 or newer and calls C23's
`__isoc23_strtol` family, which 22.04's C library lacks; `src/host/glibc_compat.c`
forwards them to `strtol` and the rest when the build's glibc is older than 2.38 (found
building on the Deck, 2026-11-24).

`platforms/linux/package.sh` strips the game (its debug information goes beside the
tarball, linked by `.gnu_debuglink`), stops if it needs a shared library past the C
library and zlib, prints the newest C library symbol it needs, warns if a macOS home-folder path
is in it, and gathers the licences of what is built in (the launcher's typefaces,
aurora, Lua, the licence files of what the build fetched into `_deps`, and
`platforms/linux/licenses` for Dawn, its SPIRV-Tools and nod, which come prebuilt without
theirs). It also packs `dcaudio`, the Dreamcast music importer the launcher runs, held to
the same libraries, with its GPLv3 licence and `dcaudio-source.tar.gz`, and the starter shader list,
`initial_pipeline_cache.db` (decision [0052](decisions/0052-starter-shader-cache.md)). The first package on the Deck (2026-11-24): 23 MB, a 40 MB game, needing
`libz`, `libm`, `libc` and nothing newer than GLIBC_2.35.

## On the Deck

`skies_handheld()` (src/host/handheld.c) is true on Android and on a Steam Deck: Steam
sets `SteamDeck=1` for what it starts on a Deck, and the firmware names the board
`Jupiter` (LCD) or `Galileo` (OLED) under `Valve`, which covers a start from Desktop Mode.
`SKIES_HANDHELD=1` or `0` decides it instead (the Deck's layout on a desktop, or the
desktop's on a docked Deck). A handheld:

| What | Why |
| --- | --- |
| Starts full screen (`startFullscreen`) | Game Mode's gamescope would otherwise scale the 1280x720 window into the 1280x800 screen; full screen, the window is the screen and the widescreen picture follows its 16:10 shape. |
| Widescreen starts on | The screen is wide and is the whole window. |
| The launcher at 1.33x, compact | The Deck reports no display scale (1), but its 7-inch 1280x800 screen is held close; a handheld asks for at least 2, so the fit's cap decides: 1.33x, about the size the Odin 2's 2x is held at. `tools/launcher/preview.py --size 1280x800 --scale 1 "deck:deck=1,ui=1.3333,handheld=1"` draws it. |
| An 18-point scrollbar | The Deck has a touch screen; the launcher's touch handling (docs/android.md) is the same code. |
| The disc status says where to copy it (the font, optional, says it is built in) | The file picker is a desktop portal, which Game Mode may not show; Desktop Mode's works, and launcher.ini keeps the choice. |

On every Linux system the launcher also finds the disc beside the game (an unpacked
download) and, named with "arcadia", in EmuDeck's `~/Emulation/roms/gc` on the Deck or a
microSD card (`/run/media/...`), spelt `Emulation` or `emulation` (the OLED Deck's EmuDeck,
on its card, is lowercase, with `~/emulation` linking to it; 2026-12-08). The font search already covered Dolphin's Flatpak.

Holding a controller's Select (the Deck's View button) as the game starts opens the
launcher when "Open this launcher every time" is off, as Shift does on a keyboard: Game
Mode has no keyboard to hold.

A soft reset restarts the process through `/proc/self/exe` on Linux, so a start by a
desktop entry or by Steam, whose argv[0] may not be a path, restarts too.

The port's own folder is SDL's pref path, `~/.local/share/Skies Eternal/`: launcher.ini,
the memory card (`USA/Card A`, Dolphin's GCI files) and the scripts.

Smooth motion has a 90 for the OLED Deck's 90 Hz panel: three pictures a game tick
(`--fps 90`), each one refresh, as 60 is two on the LCD Deck's 60 Hz panel. Nothing in
the pictures' timing or blending assumes a power of two: a picture is due k/n of a tick in
and blended by k/n (src/host/vi.c), so 90 shows the tick before at a third and two
thirds. 90 on the LCD Deck runs as 60, because the port lowers the rate to the display's
refresh at startup (`skies_frame_rate_fit_display`, docs/fps.md). Game Mode's refresh
slider can run the OLED panel below 90; pick the Smooth motion that matches it.

Confirmed on the OLED Deck in Game Mode (2026-11-25, build c58a502, 3600 frames from boot,
`--frames 3600` under a systemd user unit): the panel ran at 89.89 Hz (xrandr; gamescope
says 90), the fit left `--fps 90` at 3 pictures a tick, and the boot showed about 1,800
pictures each 600 ticks at 0.4 to 5 ms a picture, none failed. One stretch of the boot
(about 6,200 draws a tick) cost up to 21 ms a picture; the governor dropped to 1 a tick
and climbed back to 3 after it, and `--fps 60` dropped just as far there. 3600 frames took
124.7 s without `--fps`, 125.4 s at 60, 126.4 s at 90 and at `--fps-lead 90`. At 90 three
refreshes (33.374 ms) and a tick (33.367 ms) all but coincide; 60 on this panel puts two
pictures in three refreshes, which cannot be spaced evenly, so 90 is the OLED's setting.

## Controls

Steam Input presents the Deck's controls to the game as an Xbox-style pad, which aurora
maps as on the desktop: A, B, X, Y by position, the triggers are L and R, R1 is Z, the
Menu button is Start. The Steam and Quick Access buttons stay Steam's.

## x86-64's 16-byte arrays

The first run on a Deck crashed in the field: x86-64 takes an `extern` array of 16 bytes
or more as 16-byte aligned, and copied a retail label that isn't with an aligned vector
move. `tools/port/aligncheck.py` (in tools/checks.sh) keeps every such declaration
without its first bound (the development notes, "Retail data and layouts"). Windows x64
had the same hazard.

## Still to check on a Deck

- First run (2026-11-24, an OLED Deck, SteamOS 3.7.19, Desktop Mode, over SSH): with the
  alignment fix, 1800 frames from boot ran to the end, full screen at 1280x800, Vulkan on
  RADV, sound through PipeWire. Still to play: Game Mode, a battle, a save.
- Vulkan through Dawn on RADV, and the shader pipelines' first build time.
- Frame pacing at 60 and 30 under gamescope, and Smooth motion at 60 (the LCD Deck's
  refresh) and 90 (the OLED's); whether gamescope reports a lowered refresh slider to
  the game, so that the startup fit lowers 90 to match.
- Steam Input's default layout for a non-Steam game, and Select held at start.
- The file picker in Game Mode and in Desktop Mode.
- Sound through PipeWire, and suspend and resume.
