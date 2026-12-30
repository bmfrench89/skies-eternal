# The portable download

`skies-eternal-<version>-windows-x64-portable.zip` is the Windows download for players who
want nothing in AppData (Endymion, 2026-12-28, after a player asked): the saves, the settings
and everything else the game writes stay in the `SkiesEternal` folder, which can be moved
between folders, drives and PCs. Decision [0062](decisions/0062-portable-download.md).

## How it works

It is the ordinary download's files, the same `skies-eternal.exe`, plus **`portable.txt`**.
When that file is beside the program, the port's own folder is `userdata/` there instead of
`%APPDATA%\Skies Eternal` (`portable_data`, `src/host/user_folder.c`), and the shader
caches go in `userdata/cache/`. The log, the crash report and the crash dump follow (`skies_kept_folder`). What is
in the file doesn't matter; it tells the player what it is for.

- **A game launcher's folder wins.** Under RecompLauncher or Quiver Launcher,
  `RECOMPLAUNCHER_DATA` ([launchers.md](launchers.md)) is used as in any download, so it does no
  harm if one of them picks this zip.
- **`--card-dir`** still names another folder for the memory card.
- **Paths in `launcher.ini` move with the folder.** A path inside the program's folder is
  written from `{game}/` (`Settings::movable`, `src/launcher/src/settings.rs`), so a disc kept in the
  folder still opens when the drive letter changes. A path elsewhere is kept whole.
- **A folder that can't be written to** (Program Files) stops the start with a message that
  names it. The game never goes back to AppData quietly.
- Windows and Linux: `portable.txt` beside the Linux tarball's `skies-eternal` does the same,
  though there is no download for it. Not on Android, in a Mac app (its program is inside the bundle)
  or in the Flatpak (read-only).

What Windows and the graphics driver keep about any program (recent files, the driver's own
shader cache) is outside the port's reach.

## Moving to it, and updating

Both are in the zip's `README.txt`, which `platforms/windows/package.py` writes from
`platforms/windows/README.txt` with the portable version's folder and a section of its own.
From the ordinary download: copy what is in `%APPDATA%\Skies Eternal` into `userdata`. To
update: unzip the new portable version over the folder; no zip holds a `userdata`.

## Checked

2026-12-28, `user_folder.c` against SDL 3.2 on Linux: an ordinary start, a portable one from
a folder with a space and an accent in its name (nothing made in the home folder), a game launcher's folder
over it, and a read-only folder. The Build workflow's Windows job runs the packed
portable .exe, checks its log, crash report and dump land in `userdata`, and that AppData stays empty.
