# The Flatpak

The Linux download also ships as a Flatpak, `io.github.itsendymion.skieseternal`: one
`.flatpak` file a player installs with `flatpak install --user <file>` on a Steam Deck or
any Linux desktop, which then appears in the applications menu (and so in Steam's "Add a
Non-Steam Game") with the ship icon. Decision [0037](decisions/0037-flatpak.md); the
tarball it repacks is [steam-deck.md](steam-deck.md)'s.

Status (2026-12-08): built and installed on the OLED Deck (SteamOS, Game Mode) by
`build.sh` (a 22 MB bundle, 43 MB installed), and 1800 frames from boot ran clean from
it: the shared folder, `running on a Steam Deck (Valve Galileo)`, Vulkan on the runtime's
RADV (Mesa 26.2.8), sound through PipeWire, the Steam Deck Controller, on X11 under
gamescope; no errors.

## What it is

The Flatpak repacks the tarball `platforms/linux/package.sh` makes: the same stripped
binary (Ubuntu 22.04, x86-64-v3, the C++ runtime linked in), `dcaudio` beside it in
`/app/bin`, the licences in `/app/share/licenses/<app id>` and dcaudio's source in
`/app/share/skies-eternal`. It does not build the game itself: the binary every Linux
player runs is one binary, tested once, and the build keeps needing aurora's prebuilt
Dawn and SDL, which a Flatpak build would fetch from the network (Flathub's builders
allow no network, so the port could not go on Flathub from source anyway; it ships the
bundle from its own releases).

The runtime is `org.freedesktop.Platform` 26.08, whose C library is newer than the 2.35
the binary needs. It supplies the Vulkan driver (Mesa's RADV on the Deck; Flatpak installs
the matching NVIDIA extension on an NVIDIA system), X11, Wayland, PipeWire's PulseAudio
and zlib, all the binary opens.

| File | What |
| --- | --- |
| `platforms/linux/flatpak/io.github.itsendymion.skieseternal.yml` | the manifest: runtime, permissions, and the install of the tarball's files |
| `…/io.github.itsendymion.skieseternal.desktop` | the menu entry, named and iconed by the app id |
| `…/io.github.itsendymion.skieseternal.metainfo.xml` | AppStream metadata (software centres, `flatpak info`); `build.sh` fills in the release |
| `…/build.sh` | stages the manifest with the tarball, validates the entry and metadata, runs flatpak-builder, writes the bundle |

The icons are `platforms/linux/icons`' ship, installed under the app id.

## Building it

```sh
platforms/linux/package.sh build/linux-x64-steamdeck dist
platforms/linux/flatpak/build.sh dist/skies-eternal-<version>-linux-x86_64.tar.gz dist [--install]
```

`build.sh` writes `dist/skies-eternal-<version>-linux-x86_64.flatpak`, which names
Flathub as the runtime's source, so installing it fetches the runtime too. It needs
`flatpak` and `flatpak-builder`, or on a Steam Deck the Builder Flatpak
(`flatpak install --user flathub org.flatpak.Builder`, run outside the distrobox
container); it adds Flathub as a user remote and installs the 26.08 SDK the first time.
Its work folder is `<out>/.flatpak-work` (a cache for later builds; delete it freely).

**In CI,** the `flatpak` job follows the `steamdeck` one when "Also build the Steam Deck
and Linux download and its Flatpak" is ticked, and uploads
`skies-eternal-linux-x86_64-flatpak`.

## The sandbox

| Permission | Why |
| --- | --- |
| `--socket=x11`, `--socket=wayland`, `--share=ipc` | the window; both, so SDL chooses as it does outside the sandbox, and Game Mode's gamescope (X11) works |
| `--socket=pulseaudio` | sound, through PipeWire on the Deck |
| `--share=network` | the launcher's notice of a newer version, which asks GitHub for its number ([launcher.md](launcher.md#new-versions)); a Flatpak installed from a file hears of it no other way (Endymion, 2027-01-01). Nothing else goes online |
| `--device=all` | the GPU, and controllers: SDL's own drivers (DualSense, Switch, Steam controllers) read `/dev/hidraw`, which `--device=input` doesn't give |
| `--filesystem=xdg-data/Skies Eternal:create` | the game's own folder, the same one the tarball uses (below) |
| `--filesystem=~/Emulation:ro`, `~/emulation:ro`, `/run/media:ro` | EmuDeck's GameCube and Dreamcast folders, on the Deck or a microSD card, where the launcher finds a disc by itself (both spellings: the OLED Deck's EmuDeck, on its card, is `emulation`, with `~/emulation` linking to it) |
| `--filesystem=xdg-data/dolphin-emu/GC:ro`, `~/.dolphin-emu/GC:ro`, `~/.var/app/org.DolphinEmu.dolphin-emu/data/dolphin-emu/GC:ro` | Dolphin's GC folder (native and Flatpak), where the font a player dumped already is |

No `--talk-name=org.freedesktop.ScreenSaver`: in a sandbox SDL never calls it, and keeps
the screen awake through the portal's Inhibit instead (SDL_dbus.c). Game Mode's portals
(holo, gamescope) have no Inhibit, so a run there logs `Error enabling screensaver: That
operation is not supported` at exit; Steam keeps the Deck awake for a game it started, and
KDE's portal in Desktop Mode has Inhibit (2026-12-08).

A disc or font anywhere else comes in through the launcher's file buttons: SDL's file
dialog goes through the desktop's file-chooser portal, which hands the sandbox a
`/run/user/<uid>/doc/...` path that stays valid across starts, so launcher.ini keeps it.
Nothing else of the player's home is visible.

## The game's folder

Outside a Flatpak the port's folder is SDL's pref path, `~/.local/share/Skies Eternal/`.
Inside, SDL answers the sandbox's `~/.var/app/<app id>/data/Skies Eternal/`. Flatpak
mounts an `xdg-data/...` permission there as well as at its own path (seen on the Deck,
2026-12-08: aurora's `dawn_cache.db`, which goes to SDL's pref path, landed in the host's
folder, and an empty mount point is left in `~/.var/app`), so the files would be shared
either way; but the launcher and the log would name the sandbox's path, which isn't the
one the player's README gives. `skies_user_folder()` (src/host/user_folder.c) takes the
host's path when `FLATPAK_ID` is set: `$HOST_XDG_DATA_HOME/Skies Eternal/` or
`~/.local/share/Skies Eternal/`, which the manifest exposes. So both downloads share
launcher.ini, the memory card (`USA/Card A`, Dolphin's GCI files), the scripts, and the
disc and font a player copies in; switching from one to the other keeps the saves, and
the player's README holds for both. If the folder can't be made (a player took the
permission away), it falls back to the sandbox's.

`skies_app_identity()` (same file) gives SDL the Flatpak's app id before it starts, as
Wayland's app id and X11's window class, so the desktop matches the window to the
Flatpak's menu entry, with its name and icon; outside a Flatpak SDL keeps the
executable's name, which the tarball's `skies-eternal.desktop` matches.

## On a Steam Deck

Install the `.flatpak` in Desktop Mode (double-click it, which opens Discover, or
`flatpak install --user skies-eternal-<version>-linux-x86_64.flatpak` in Konsole), then
Steam's Games > Add a Non-Steam Game to My Library lists Skies Eternal; Steam starts it
with `flatpak run`. Steam's `SteamDeck=1` passes into the sandbox, and the board name is
read from `/sys`, so `skies_handheld()` holds as for the tarball.

Game Mode has no file-chooser portal, so the launcher's file buttons do nothing
there inside the Flatpak; the launcher already tells a Deck player to copy the files in,
or to pick them in Desktop Mode.

With an empty game folder (`flatpak run --env=HOST_XDG_DATA_HOME=/tmp/skies-fresh ...`,
the sandbox's own /tmp) the launcher found the disc on the Deck's microSD card through
`~/emulation`, and said where to copy the font (2026-12-08, build 853319c).

## Still to check

- Desktop Mode (the menu entry and icon, Discover), and a start from Steam in Game Mode.
- The CI job (not yet run).
