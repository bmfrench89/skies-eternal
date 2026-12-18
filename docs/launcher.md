# The launcher

Started without `--disc` (double-clicking the app, or on Android, which has no command
line), the game opens a launcher in its own window: a sky with clouds rolling by, floating
islands, a little ship crossing it, the Eternal logo, six sections of options, What's new
and a **Set Sail!** button. Setting sail starts the game with the command line the choices stand for,
exactly as if it had been typed (decision [0030](decisions/0030-launcher.md)).

    skies-eternal                      # the launcher
    skies-eternal --launcher [flags]   # the launcher, with these flags locked in
    skies-eternal --disc <disc> ...    # no launcher, as before
    tools/run/play.sh --launcher       # Endymion's play session, with the launcher on top

## The sections

Each section is under one of the Moons' colours. Every option is one or more command-line
flags; with every option at its first value, the game plays as the console did.

| Deck | Option | Flags |
| --- | --- | --- |
| Disc & Setup (silver) | Disc image | `--disc` |
| | System font (optional: without one, the built-in free stand-in) | `--font` (found by itself in the start folder, beside the game or in Dolphin's `GC` folder) |
| | European disc (optional, for French, German and Spanish; not needed when the disc above is the European one) | `--eu-disc <path>` |
| | Japanese disc (optional, for the Japanese voices and text) | `--jp-disc <path>` |
| | Text language: English, French, German, Spanish (need the European disc, here or as the disc above), Japanese (needs the Japanese disc; written "Japanese": the launcher's fonts have no kanji). A language whose disc is missing is greyed, and a saved one plays as English | `--language fr\|de\|es\|ja` |
| | Open this launcher every time | none: off sails straight on with the saved settings |
| Graphics (blue) | Widescreen | `--widescreen` |
| | Window or full screen: Window, Full screen (borderless); not on Android | `--windowed`, `--fullscreen` |
| | Gauges and panels reach: 21:9, 16:9, the whole screen (with Widescreen) | `--hud-aspect <w:h>` (`--hud-aspect full` for the whole screen) |
| | Smooth motion: 30, 60, 90, 120, 144 | `--fps <n>` |
| | Run ahead of the tick | `--fps-lead <n>` in place of `--fps` |
| | Fewer draws: on by default on Android, where turning it off tags it "recommended on Android" and Smooth motion above 30 "turn on Fewer draws, below" (`advice`, launcher_model.cpp; [fps.md](fps.md)) | `--merge-draws`; on Android, where the game merges without it, off is `--no-merge-draws` |
| | Bloom: Off, Subtle, Glowing, Dreamy | `--bloom[=subtle\|dreamy]` |
| | Cel shading: Off, Storybook, Ink only, Bands only | `--cel-shade[=lines\|bands]` |
| | PlayStation look: Off, Wobbly, Steady | `--psx[=steady]` (`=geometry` or `=screen` for one half, for comparing) |
| | Valkyria (prototype) | `--valkyria` |
| | Relief: Off, Subtle, Carved, Deep, Polished | `--bump-map[=subtle\|strong\|strong,shiny]` |
| | Texture pack | `--textures <dir>` |
| | Dreamcast textures (and their import, below) | `--dreamcast-textures <dir>` |
| | Which Dreamcast textures: Both, Originals, Full size (with Dreamcast textures) | `--dreamcast-textures-use <originals\|full-size>` |
| | Gilder's cigar | `--cigar` |
| | Title logo: Eternal, Legends | `--legacy-title-logo` |
| Gameplay (red) | Save anywhere | `--save-anywhere` |
| | Load where you saved | `--load-where-saved` |
| | Save files (starts on) | `--save-files` |
| | Bring saves from Dolphin | `--import-card <file>` |
| | Random battles: On, Off at the start | `--no-encounters` |
| | Battles: As written, Unsinkable, Breezy | `--invincible`, `--easy-battles` |
| | How often battles find you: 1/4x, 1/2x, As written, 2x, 3x, 4x | `--encounter-rate <r>` |
| | Hold B to avoid battles | `--hold-b-skips-battles` |
| | Experience, Magic experience, Gold: None, 1/2x, As written, 2x, 3x, 4x | `--exp-rate`, `--magic-exp-rate`, `--gold-rate <r>` |
| | Quick ladders | `--quick-ladders` |
| | Quick doors: Off, 2x, 3x, 4x | `--quick-doors`, `--quick-doors=<n>` |
| | Quick diving | `--quick-diving` |
| | Feed several Moonfish at once | `--quick-moonfish` |
| | Fast-forward while held (L1/LB or Tab): Off, 2x, 3x, 4x | `--fast-forward <n>` |
| | Battle speed: As written, 2x, 3x, 4x | `--battle-speed <n>` |
| | Skip spells with Start | `--skip-spells` |
| | Camera control: Off, On, Inverted tilt | `--camera-control[=inverted]` |
| | Field of view: As the game has it, 110%, 120%, 130% | `--field-of-view <percent>` |
| | Photo mode: On, Off (on by default) | `--no-photo-mode` |
| Sound (green) | Dreamcast soundtrack (and its import, below) | `--dreamcast-music <dir>` |
| | GameCube music for the opening (with the Dreamcast soundtrack; off from the start) | `--gamecube-intro-music` |
| | Voices: English, Japanese (needs the Japanese disc) | `--voices ja` |
| | Mute | `--mute` |
| Prototypes (purple) | Live battles | `--live-battles` |
| | Day and night: Off, 12, 24, 48-minute day | `--day-night[=<minutes>]` |
| | Real clouds | `--real-clouds` |
| | Sun shafts: Off, Sunlit, Stormy | `--god-rays[=storm]` |
| | Lip sync | `--lip-sync <dir>` |
| | Dialogue log | `--dialogue-log` |
| Mods (yellow) | Enemy scripts in Lua: On, Off | `--no-scripts` |
| | Installed mods: each mod on or off, and its place in the order | `mods/load_order.txt` in the scripts folder |
| | Another scripts folder | `--scripts <dir>` |
| | Loose files, Data tables, Map objects | `--files`, `--tables`, `--map-objects <dir>` |

A folder or file option has a switch beside it, so turning it off keeps the path for next
time. Disc & Setup ends with **Course plotted**, the whole command line the settings make,
to copy into a test or a bug report. The sections have plain names (Endymion, 2026-11-20:
finding an option shouldn't mean reading a subtitle).

The scripted-run, trace and capture flags (`--fast`, `--press`, `--trace-*` and the rest
in [flags.md](flags.md)) are not in the launcher; give them on the command line with
`--launcher` and they pass through. So do the three that must be known before the window
opens: `--card-dir`, `--dump-textures` and `--background` (which never shows the
launcher).

Under the panel, **Stay ashore** quits and **Join us on Discord** opens the players'
Discord server (https://discord.gg/zcEmHNqPjn, a permanent invite, `kDiscordUrl` in `launcher_ui.h`) in the
system's browser, or on Android the Discord app when it is installed. On a small screen
the button says just **Discord**.

A game launcher (RecompLauncher, Quiver Launcher) starts it with `--launcher --play
--disc=<disc>`: `--play` takes the saved settings without showing the window, unless the
disc won't open or Shift or Select is held ([launchers.md](launchers.md)).

## What's new

The last section, under a compass star, shows the release notes: this build's version
(`skies_version`, cmake/SkiesVersion.cmake) and [CHANGELOG.md](../CHANGELOG.md), compiled
in. Above them, buttons open the website and the Discord, where new versions are
announced. The launcher never goes online itself: no update check, no network permission
on Android or in the Flatpak (Endymion, 2026-12-13: players would be wary of it, and an
updater is a security risk).

The first time a player who has sailed before opens a new release (a version with no
commits after its tag), the launcher opens on What's new; `launcher.seen_version` remembers
it once the ship sets sail. A release's notes are its section of CHANGELOG.md: write it
before tagging, and the Release workflow starts the draft release's notes from it.

## What it remembers

The choices are saved when the ship sets sail, in `launcher.ini` in the port's own folder
(`~/Library/Application Support/Skies Eternal/` on the Mac, beside `scripts/`; a game
launcher's `RECOMPLAUNCHER_DATA` folder when one sets it), one
`id = value` line each; `id.use = off` turns a path off without forgetting it. Changing
the mods writes the scripts folder's `mods/load_order.txt`, listing the mods that are on
in order (docs/modding/enemy-scripts.md, "Load order"); a mod left off stays in the folder.

With **Open this launcher every time** off, the game sails straight on with the saved
settings, as long as the disc still opens. Hold Shift or a controller's Select (the Steam
Deck's View button) as it starts, or start it with `--launcher`, to come back.

On a handheld (Android, a Steam Deck: `skies_handheld()`, [steam-deck.md](steam-deck.md))
widescreen starts on, the launcher is laid out bigger and its scrollbar is wider. Besides
the port's own folder, the launcher looks for the disc beside the game and, on Linux, in
EmuDeck's `Emulation/roms/gc` (a file named with "arcadia").

## The Dreamcast soundtrack's import

Under the Dreamcast soundtrack row, the launcher makes the soundtrack from the player's
own Skies of Arcadia Dreamcast discs (decision [0018](decisions/0018-dreamcast-music.md),
`src/features/launcher/dc_import.cpp`). It looks for disc images (`.chd`, or a `.gdi`
with its tracks) in the port's own folder (any image there), beside the game, in the
GameCube disc's folder and in EmuDeck's `Emulation/roms/dreamcast` (images named with
"arcadia", in the folder or a folder inside it), every few seconds while it is open.
With discs found, **Import the Dreamcast music** starts at once; **Import from my
Dreamcast discs...** (or **Other discs...**) opens a file dialog that takes one or both
discs, and a lone "Disc 1" brings the "Disc 2" beside it. On Android it asks for All files
access first ([android.md](android.md), "Folders, saves and Dreamcast discs"), since dcaudio
reads the discs by path.

The import runs `dcaudio` ([tools/dcaudio](../tools/dcaudio/README.md)), a separate
program beside the game (`libdcaudio.so` in the app's native library folder on Android),
with its output and errors on a pipe: a progress bar counts its renders (each song, and
each stem of the world-map songs), with the time left from the pace so far and a Cancel
button. Set Sail waits while it runs. It writes to `dcmusic.importing` in the port's own
folder; when it succeeds that folder replaces `dcmusic` and the row points at it, switched
on. A failure shows dcaudio's own message, and a cancelled or failed import leaves the
old `dcmusic` as it was. dcaudio is GPLv3 (it links Highly Theoretical), so the game only
starts it and reads what it writes. `skies-eternal --import-dreamcast-music <dir>
--dreamcast-disc <disc 1> --dreamcast-disc <disc 2>` runs the same import without a
window, then exits.

Since 1.4.2 the import renders the opening's song, m0372_0, at the GameCube's tempo
(`--tempo m0372_0=734`, `music_import_args`; [audio.md](audio.md), "The opening's
song"), so the scene and the Dreamcast music keep together and **GameCube music for the
opening** starts off: it is for a player who prefers the GameCube's song there, or has a
soundtrack imported before. For such a folder (its manifest gives m0372_0 no
`"tempo_ms"`) a dim line under the soundtrack's row says the opening's song runs ahead
and to import again, unless that toggle is on; the game logs a warning for it too.

The Dreamcast textures row under Graphics has the same panel, for `dctextures`
([restorations.md](restorations.md)). It also reads the GameCube disc chosen in Disc &
Setup, so that has to be chosen first, and its bar counts how far the whole import is.

## With flags

`--launcher` with other flags: those flags stay as given and their options show locked
("set on the command line"); the launcher adds the rest. `--launcher-record <file>` adds
the flags the launcher chose to the end of the file's first line: `play.sh --launcher`
passes its session's `argsN.txt`, so `--replay-pad padN.txt $(cat argsN.txt)` replays the
session with the same options. `--no-launcher` without `--disc` prints the usage, as
before the launcher.

A soft reset (a game over's return to the title) restarts the process with the
launcher's command line, so the launcher shows once a session.

## How it is built

| File | What it holds |
| --- | --- |
| `src/features/launcher/launcher_model.cpp` | the options table (each option's flags, choices and the flags that lock it), `launcher.ini`, the command line, the mod list |
| `src/features/launcher/launcher_ui.cpp` | the screen: the sky, ship and islands drawn with ImGui's draw lists, the decks, the toggles and Set Sail; draws only |
| `src/features/launcher/launcher.cpp` | aurora's frame loop, SDL's file and folder dialogs, finding the font, checking the disc opens, handing argv back to `main` |
| `src/features/launcher/dc_import.cpp` | the Dreamcast music import: finding dcaudio and the discs, running it and reading its progress, putting its folder in place |
| `src/features/launcher/release_notes.cpp` | What's new's notes: versions and the bit of Markdown the notes use |
| `assets/launcher/` | Fredoka and IM FELL English SC (SIL Open Font License), compiled in |

To add a flag to the launcher, add its row to `make_options()` in `launcher_model.cpp`
and its line to the table above.

The screen runs at about 60 frames a second while aurora compiles its shader pipelines
behind it; the line at the bottom counts them down ("The crew is caulking the hull").
A controller or the keyboard drives it as well as the mouse (ImGui's navigation: the
D-pad or arrows move, A or Return presses).

## Previews

`tools/launcher/preview.py` draws the launcher to PNGs without a window or a GPU: it
builds the screen with ImGui as the game does and fills ImGui's triangles in software.
It needs a C++20 compiler, Pillow and imgui 1.91 sources (aurora fetches them to
`build/<preset>/_deps/imgui-src`; any copy will do), so a session with no Mac can see a
change to the screen:

    python3 tools/launcher/preview.py --imgui build/macos-debug/_deps/imgui-src \
        "papers:deck=0,settings=none" "mods:deck=5,mods=drill_sergeant/_pink_village"

Each shot is a name and its keys: `deck` (0 to 6, What's new last), `time` (seconds, which moves the ship
and clouds), `base` (command-line flags, `+` for spaces), `settings` (a launcher.ini, or
`none`), `mods`, `shaders` (a count), `sail` (seconds since Set Sail), `import` (the
Dreamcast music import: `none`, `found`, `37+112` running, `done`, `failed`, `missing`),
`texture-import` (the Dreamcast textures', the same way), `old-import` (1: the
soundtrack's folder is from before 1.4.2, with its hint) and `version` (this build's, `v1.2.0` unless given).

## Not yet

- Options that must be known before the window opens (the memory card folder) stay on
  the command line.
