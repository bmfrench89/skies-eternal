# Game launchers: RecompLauncher and Quiver Launcher

Two launchers install, update and start community ports from their GitHub releases:
[RecompLauncher](https://recomplauncher.com) (Windows, Linux, macOS, Android) and
[Quiver Launcher](https://quiverlauncher.com) (the same, plus a TV mode). Decision
[0044](decisions/0044-game-launchers.md) lists Skies Eternal on both from the next major
release. This page is what they need from a release and how the port gives it to them.
Their own rules are RecompLauncher's
[DEVELOPERS.md](https://github.com/elripalda/RecompLauncher/blob/main/docs/DEVELOPERS.md)
and [ADD-SUPPORT.md](https://github.com/elripalda/RecompLauncher/blob/main/docs/ADD-SUPPORT.md),
and Quiver's [providers.md](https://github.com/QuiverLauncher/quiver-launcher/blob/main/docs/providers.md)
(read 2026-12-13).

## What they read

- **The release's files, by name.** Both pick the download for the player's computer from
  words in its name: the system (`windows`, `linux`, `macos`, `android`), the processor
  (`x64`, `x86_64`, `arm64`) and the kind (`.zip`, `.tar.gz`, `.dmg`, `.apk`, `.flatpak`).
  A file with `debug`, `symbols` or `source` in its name is never taken for the game
  (RecompLauncher also skips `pdb`; Quiver doesn't). Both check a download against the
  SHA-256 GitHub records for it.
- **`recomplauncher.json`, inside the download.** RecompLauncher's setup file: what to ask
  the player for (their disc), how to start the game, where it saves, which settings to
  show on the game's page. Quiver Launcher reads the same file for its own easy setup.
  Only the copy in a release counts; the one at the top of this repository is the source
  the packaging scripts copy in.
- **Their catalogs.** The name, artwork, description and console of a listing are entered
  on each site when the port is submitted, not in the release.

## The downloads

| File | For | What changed for the launchers |
| --- | --- | --- |
| `skies-eternal-<v>-windows-x64.zip` | Windows | `recomplauncher.json` beside `skies-eternal.exe` |
| `skies-eternal-<v>-windows-x64-portable.zip` | Windows, by hand | new: keeps its saves beside it ([portable.md](portable.md)); under a launcher it plays as the other zip does |
| `skies-eternal-<v>-linux-x86_64.tar.gz` | Linux, Steam Deck | `recomplauncher.json` beside `skies-eternal` |
| `skies-eternal-<v>-macos-arm64.zip` | Mac, for the launchers | new: `Skies Eternal.app` at the top, `recomplauncher.json` beside it |
| `skies-eternal-<v>-macos-arm64.dmg` | Mac, by hand | unchanged |
| `skies-eternal-<v>-linux-x86_64.flatpak` | Linux | unchanged (both launchers rank it below the tarball) |
| `skies-eternal-<v>-android-arm64.apk` | Android | unchanged |
| `…-windows-x64-debug-pdb.zip`, `…-macos-arm64-debug.dSYM.zip`, `…-macos-arm64-dcaudio-debug.dSYM.zip` | crash reports | renamed from `-pdb.zip` and `.dSYM.zip`: Quiver took a `.dSYM.zip` for the Mac's game (a zip ranks above a disk image) and offered the `-pdb.zip` beside the Windows zip, and RecompLauncher took a `.dSYM.zip` too |

The Windows zip and the tarball keep their one `SkiesEternal/` folder on top: both
launchers unwrap a single top folder, so the program and `recomplauncher.json` land in the
game's folder.

## How the port plays under a launcher

`recomplauncher.json` starts the game with

    --launcher --play --disc=<the player's disc> [--font=<their font_western.bin>]

- **`--play`** (src/launcher/src/host/entry.rs) runs the port's own launcher without
  its window: the saved settings in `launcher.ini` fill in everything the command line
  doesn't give, and the game sails straight to the title, on the first run too (with the
  console's own settings). Holding Shift or a controller's Select still brings the window
  up, and so does a disc that won't open. Quiver's "open the app's own launcher first"
  drops `--play` (and `RECOMPLAUNCHER=1`), leaving `--launcher --disc=…`, which shows the
  window with the disc locked in.
- **`RECOMPLAUNCHER_DATA`** (src/host/user_folder.c): both launchers give the game a
  folder of its own (`recompdata` inside the game's folder) and back up, move and
  uninstall it with the game; writing anywhere else is against RecompLauncher's rules.
  When it is set it becomes the port's own folder (launcher.ini, `scripts/` with the mods,
  the memory card's `USA/Card A`, aurora's controller map, `dcmusic`), and on Windows the
  log, crash report and crash dump go there too. aurora's shader caches go in its `cache/` folder, which
  the launchers' backups leave out. Without the variable nothing changes.
- **`RECOMPLAUNCHER_MODE=bigpicture`** (RecompLauncher's controller view) starts full
  screen unless the command line chose `--windowed`.
- **The settings on the game's page** are lines of `launcher.ini` (`config` and
  `settings` in `recomplauncher.json`): widescreen, window or full screen, smooth motion,
  bloom, cel shading, relief, the title logo, save anywhere, load where you saved, random
  battles and how often, battles, battle speed, fast-forward, experience and gold, camera
  control and mute. A row added to the port's launcher that should show there too gets a
  `settings` entry with the same id and values (`make` in src/launcher/src/options.rs).
- **Saves** are `{data}/USA/Card A` and `{data}/launcher.ini`; **mods** open from an
  "Open Mods Folder" button (`{data}/scripts/mods`).
- The port has no self-updater. Its own launcher's notice of a newer version
  ([launcher.md](launcher.md#new-versions)) is off whenever `RECOMPLAUNCHER_DATA` is set, since the game
  launcher brings the update, so under one the port never goes online.

A player who had been playing from the plain download keeps their saves in the port's
usual folder (docs/saves.md); a launcher install starts its own. To carry them over, copy
`USA/Card A` from the old folder into the launcher's `recompdata` folder (RecompLauncher:
the game's page, Manage, Open Folder).

## Checking a release before it goes out

1. Validate the file: `python3 -m jsonschema` against
   https://recomplauncher.com/schema/recomplauncher.json (CI doesn't yet).
2. In RecompLauncher, Settings > Developers > Developer tools, then "Add a build" with an
   unpacked download (the folder holding `skies-eternal` and `recomplauncher.json`). Its
   Developer tab lists what it found: the program for each system, the disc question, each
   setting with the value it reads from `launcher.ini`, and paths outside `{install}` and
   `{data}` in red.
3. Set it up with the disc, change a setting there, check `recompdata/launcher.ini`, press
   Play: the title should come up with no launcher window, and the save should land in
   `recompdata/USA/Card A`.
4. In Quiver Launcher, add the repository by hand (Add an app > From a git repository) and
   install the rehearsal's files the same way.

## Getting listed (Endymion's go-ahead first)

- **RecompLauncher:** submit `itsendymion/skies-eternal` at
  https://recomplauncher.com/submit?platform=pc and say which parts it supports (Easy
  Setup, settings, saves, Verified Copies by disc ID). A free developer account at
  https://recomplauncher.com/developers (signed in with GitHub) claims the listing and
  speeds up review. Once listed, the public README can carry their badge.
- **Quiver Launcher:** sign in at https://quiverlauncher.com/submit and suggest the
  repository; Quiver's staff review it. The catalog records how much of an app AI wrote
  ("none", "assisted" or "generated"), and the form may ask.
- Both list GitHub releases only once published: a draft release is invisible to them.

## After each release

Starting with 1.4.2 (Endymion, 2026-12-17). Once the release is published:

- **RecompLauncher** reads neither the new release nor the README by itself. In the
  developer hub (https://recomplauncher.com/dev?view=game&game=skies-eternal, signed in with
  GitHub in the Claude app's built-in browser on the Mac, whose sign-in stays for every
  session), press **Refresh From README**, then **Check for a New Release**. It then holds
  the release until its VirusTotal scan finishes (it first said 25 minutes for 1.4.2, then
  "usually within a few hours"; pasting a VirusTotal report link in the hub skips it), so check
  afterwards that https://recomplauncher.com/game/skies-eternal shows the new version and
  the README's current text under From the Developer.
- **Quiver Launcher** holds a new release for 48 hours before offering it; check its
  listing after that.

## Not done yet

- **Known good dumps** (`dumps`): RecompLauncher's verified badge also reads a disc's size
  and CRC32 from Redump. The check by disc ID (`GEAE8P`) already earns Verified Copies; the
  Redump values are left out until someone reads them off redump.org.
- **An AppImage** beside the tarball is what RecompLauncher suggests for Linux; the
  tarball is enough to install.
- **A log file on Linux and macOS** under the launcher (`{data}`), so a crash report
  carries it: those builds log to the terminal only.
