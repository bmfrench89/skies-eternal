# The Mac app and its download

The port ships for the Mac as a disk image holding `Skies Eternal.app`, for Apple silicon
on macOS 13 and later. The player drags it to Applications, opens it once past
Gatekeeper, and the launcher opens. `platforms/macos/README.txt` is the player's guide;
this page is the maintainer's. Decision [0036](decisions/0036-mac-app.md).

## Building it

```sh
cmake --preset macos-app
cmake --build --preset macos-app                 # the bare game, as every preset builds
cmake --build --preset macos-app --target app    # build/macos-app/Skies Eternal.app
platforms/macos/package.sh build/macos-app dist [version]
```

`package.sh` writes `dist/skies-eternal-<version>-macos-arm64.dmg`, the same app zipped
with `recomplauncher.json` beside it for game launchers
(`skies-eternal-<version>-macos-arm64.zip`, [launchers.md](launchers.md)) and the game's
and dcaudio's debug information (`-debug.dSYM.zip`), which match a crash report's UUIDs.
The version defaults to `git describe`.

## The preset

`macos-app` is `macos-release` (RelWithDebInfo, arm64) with:

- `CMAKE_OSX_DEPLOYMENT_TARGET=13.0`. Without it the build targets the Mac it is built
  on. The Info.plist's `LSMinimumSystemVersion` is read from the game's own
  `LC_BUILD_VERSION`, so the two agree.
- `AURORA_SDL3_PROVIDER=vendor`, and `CMAKE_DISABLE_FIND_PACKAGE_*` for abseil, libpng,
  FreeType, zstd, fmt, xxHash, Tracy and pkg-config: aurora then builds or fetches each
  and links it in statically, where `macos-release` finds Homebrew's dylibs in
  /opt/homebrew. zlib, bzip2 and SQLite come from the system, as on every Mac.
- `SDL_HIDAPI_LIBUSB=OFF`: SDL built from source finds Homebrew's libusb and would load
  `libusb-1.0.dylib` by name at run time, which a player's Mac doesn't have (and the
  loader's default search never reaches /opt/homebrew anyway). Off, the build doesn't
  depend on whether the builder has libusb. Controllers go through macOS's
  GameController and IOKit HID as before.
- rustup's Rust for the game's own (`cmake/SkiesRust.cmake`), which every Mac build prefers when
  it is installed (`brew install rustup`): Rust's standard library comes ready-made with the
  compiler, and Homebrew's own Rust 1.93.1 has one built for macOS 26, which the prelink warns
  about 432 times. With rustup's 1.100.0 no part is marked newer than 13.0 and the link is
  quiet (2026-12-24). Not run on macOS 13. A build folder configured before keeps the cargo it
  found: `-DSKIES_CARGO=/opt/homebrew/opt/rustup/bin/cargo` changes it.
- `-fmacro-prefix-map=<source>/=`: `__FILE__` in the game and in what it fetched names
  `src/...` rather than the checkout's path in a home folder. Our Rust gets the same from
  `--remap-path-prefix` in `cmake/SkiesRust.cmake`, on every platform but a Debug build: its
  panic messages had put the path in the app 15 times (2026-12-24).

`package.sh` checks the result: one architecture, arm64; no library outside /usr/lib and
/System and no Homebrew run path; and none of the build machine's home folder, user
name, full name (`id -F`) or git `user.name`/`user.email` in any file of the image (the
prebuilt Dawn and nod keep their own builders' paths, which it counts but allows).

The debug information gets the same check, for the user name on its own too, before it is
zipped. DWARF names every source by its full path, so `package.sh` first turns the home
folder's name into as many x's (`/Users/xxxxxxx/...`) in both dSYMs. At the same length
every offset still holds, and the UUID that matches a dSYM to its app stays; `dwarfdump
--verify` has to pass. Function names and line numbers in a crash report are unaffected.

## The bundle

```
Skies Eternal.app/Contents/
  Info.plist            from platforms/macos/Info.plist.in
  PkgInfo
  MacOS/skies-eternal   the game; with no --disc it opens the launcher
  MacOS/dcaudio         the Dreamcast music importer
  Resources/AppIcon.icns
  Resources/initial_pipeline_cache.db   the starter shader list (decision 0052)
  Resources/Licenses/   (the download's copy only)
```

- `CFBundleIdentifier` is `io.github.itsendymion.skieseternal`. SDL's pref path is
  named by the app, not the identifier, so the port's own folder stays
  `~/Library/Application Support/Skies Eternal/` whether the game starts from the app or
  from Terminal.
- `CFBundleShortVersionString` is a tag's numbers (`v1.2.3` gives 1.2.3), else 0.0.0;
  `CFBundleVersion` is the commit count, and `SkiesEternalVersion` the whole version.
- `NSHighResolutionCapable` gives the window the Retina backing; without it an app is
  drawn at half resolution and scaled. `LSApplicationCategoryType` is role-playing
  games, which also lets macOS 14's Game Mode switch on full screen
  (`LSSupportsGameMode`).
- In an app, SDL's base path is `Contents/Resources`; the launcher (`host/dreamcast.rs`) looks for dcaudio
  in `../MacOS` from there. "Beside the game" in the launcher's disc and font search is
  therefore inside the bundle, where players don't put things; the port's own folder and
  the file buttons are the Mac's ways in.
- A soft reset restarts the process with `execv(argv[0])`, which a start by Finder gives
  as the executable's full path.

On the Mac the launcher's font search skips `~/Documents/Dolphin Emulator`: Dolphin
keeps its GC folder in `~/Library/Application Support/Dolphin` there, and looking in
Documents makes macOS ask the player to grant the app that folder on its first start.

## Signing

`sign-app.sh` signs dcaudio, then the app, ad hoc (`codesign --sign -`), after clearing
extended attributes codesign refuses. An ad-hoc signature has no certificate and so names
nobody; it is what lets Apple silicon run the code at all. The download isn't notarized
(that needs a Developer ID, in a legal name), so Gatekeeper refuses the first start of
a downloaded copy: on macOS 15 and later the player allows it under System Settings >
Privacy & Security > Open Anyway (Sequoia removed the Control-click > Open way round),
on 13 and 14 with Control-click > Open. Running from a quarantined place (the DMG, or
Downloads without moving it) works too, from a read-only copy macOS makes (App
Translocation); nothing the port writes is beside the app.

## The icon

`tools/android/app_icon.py macos` draws `platforms/macos/AppIcon.icns` and its 1024 px
master, `AppIcon-1024.png`, from the same vectors as the Android and Linux icons (the
`moonlit` variant, docs/android.md "App icon"): the part of the art a launcher shows,
inside Apple's grid (an 824 px rounded square with 185 px corners, 100 px in from
the edges of the 1024 canvas, over a soft shadow), each size drawn from the vectors.
The .icns holds PNG entries for 16 to 1024 (`icp4`, `icp5`, `ic07` to `ic14`).
