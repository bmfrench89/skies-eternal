# The launcher

Started without `--disc` (double-clicking the app, or on Android, which has no command
line), the game opens a launcher in its own window: a sky with clouds rolling by, floating
islands, a little ship crossing it, the Eternal logo, six sections of options, Controls,
Cutscenes, What's new and a **Set Sail!** button. Setting sail starts the game with the command line the choices stand for,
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
| | Resolution: Match the window, 1x (480 lines), 2x, 3x, 4x ([graphics-options.md](graphics-options.md)) | `--resolution <n>` |
| | Renderer: Automatic and the system's own APIs (Direct3D 12, Direct3D 11, Vulkan on Windows; Vulkan, OpenGL on Linux; Vulkan, OpenGL ES on Android); not on the Mac, which has only Metal. A change restarts the game; one that fails to start goes back to Automatic | `--renderer <name>` |
| | V-Sync: on by default on the Mac, off elsewhere | `--vsync`, `--no-vsync` |
| | Sync to display: on by default ([display-sync.md](display-sync.md)) | off: `--no-display-sync` |
| | Gauges and panels reach: 21:9, 16:9, the whole screen (with Widescreen) | `--hud-aspect <w:h>` (`--hud-aspect full` for the whole screen) |
| | Cutscene framing: Zoom where the set runs out, Every cutscene at 4:3, Never (with Widescreen; [widescreen.md](widescreen.md)) | `--cutscene-bars all\|none` |
| | Cutscene letterbox: Shown, Hidden (with Widescreen) | `--no-letterbox` |
| | Smooth motion: 30, 60, 90, 120, 144, Match the display | `--fps <n>`, `--fps display` |
| | Run ahead of the tick | `--fps-lead <n>` in place of `--fps` |
| | Show FPS | `--show-fps` |
| | Fewer draws: on by default on Android, where turning it off tags it "recommended on Android" and Smooth motion above 30 "turn on Fewer draws, below" (`advice`, launcher_model.cpp; [fps.md](fps.md)) | `--merge-draws`; on Android, where the game merges without it, off is `--no-merge-draws` |
| | Anti-aliasing (MSAA): Off, 4x. Greys out cel shading's Storybook and Ink only, Valkyria, Sun shafts and Real clouds, and is greyed while any of them is on (`clashes`, below) | `--msaa 4` |
| | GameCube softening | `--soften` |
| | Texture filtering: As the game sets it, Sharp, Smooth (greyed under the PlayStation look) | `--texture-filter sharp\|smooth` |
| | Anisotropic filtering: Off, 2x, 4x, 8x, 16x (greyed with Sharp texture filtering or the PlayStation look) | `--anisotropy <n>` |
| | Bloom: Off, Subtle, Dreamy | `--bloom[=subtle\|dreamy]` |
| | Cel shading: Off, Storybook, Ink only, Bands only | `--cel-shade[=lines\|bands]` |
| | PlayStation look: Off, Wobbly, Steady. Greys out cel shading's Storybook and Ink only and Valkyria (their ink breaks into dashes), and Texture filtering and Anisotropic filtering (no effect under it) | `--psx[=steady]` (`=geometry` or `=screen` for one half, for comparing) |
| | Valkyria (prototype) | `--valkyria` |
| | Relief: Off, Subtle, Carved, Deep, Polished | `--bump-map[=subtle\|strong\|strong,shiny]` |
| | Texture pack | `--textures <dir>` |
| | Dreamcast textures (and their import, below) | `--dreamcast-textures <dir>` |
| | Which Dreamcast textures: Both, Originals, Full size (with Dreamcast textures) | `--dreamcast-textures-use originals,faces,clouds` or `full-size,faces,clouds` |
| | Dreamcast faces: On, Off (with Dreamcast textures; on by default) | `--no-dreamcast-faces` |
| | Dreamcast intro clouds: On, Off (with Dreamcast textures; on by default) | `--no-dreamcast-clouds` |
| | Gilder's smoking victory pose (with Dreamcast textures; on by default) | `--dreamcast-victory-pose` |
| | Dreamcast fog (starts on) | `--dreamcast-fog` |
| | Cigars (starts on) | `--cigar` |
| | Belleza's dancer costume (starts on) | `--dreamcast-dancer` |
| | Dreamcast scenes (starts on) | `--dreamcast-scenes` |
| | Text fixes: On, Off (on by default) | `--no-text-fixes` |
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
| | A button for every battle command | `--battle-buttons` |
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

Some looks can't be on together. An option's `clashes` list names the options (or one
option's choices, `cel_shade=lines`) it can't be used with, and the launcher reads it both
ways: whichever was turned on first stays on, and the other is greyed with a tag such as
"off while Anti-aliasing (MSAA) is on" or "Storybook and Ink only off while Anti-aliasing
(MSAA) is on", and is left off the command line. A flag given on the command line wins over
a saved setting, so `--launcher --god-rays` greys MSAA rather than the reverse. A `!` entry
(`"!psx"`) is one way: the option does nothing while the other is on, so it is greyed then
and never greys the other (texture filtering under the PlayStation look). The clashes
are the pairs that break, not ones that merely look odd; [graphics-options.md](graphics-options.md)
has the list and why.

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

With the arrows or a controller's D-pad: up from Set Sail is the deck list, at the deck shown; up
and down there change the deck, right goes to its first option in sight and left comes back.
Down past the last option is Set Sail again. A switch or a button is pressed with Space or A.

## Controls

The section under a ship's wheel lists every GameCube control (A, B, X, Y, Z, Start, L,
R, each way of the stick, the D-pad and the C-stick) with what it does in the game, its key
and controller 1's button. Click a key or a button (or move onto it and press A or Return),
then press the key or button to put there; a key or button another control had swaps over,
so none is ever on two. Two keyboard layouts are a click away: Dolphin's (the default) and
WASD. Everything saves as it changes, to aurora's own files, which the game reads: see
[controls.md](controls.md).

On Android the section starts with the touch controls: when they show (When there's no
controller, Always, Never), the face buttons (GameCube, Diamond), their size (Small, Medium,
Large) and their strength (Faint, Medium, Bold), which make `--touch-controls on|off`,
`--touch-style diamond`, `--touch-size small|large` and `--touch-opacity 35|85`, then
**Arrange...**, which opens the editor that moves, resizes and hides them
([controls.md](controls.md#touch-controls)).

## Cutscenes

A row for each scene of the viewer ([cutscene-viewer.md](cutscene-viewer.md)) with a Watch
button, which starts the game with `--scene <id>` for that run only. A scene no save on the card
has seen is "Not reached yet", until the switch above the list is on (`launcher.all_scenes`).
When the scene ends the launcher comes back on this section. Android has no such section.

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

The choices are saved when the ship sets sail (a finished import at once), in `launcher.ini` in the port's own folder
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

Once imported, neither the music nor the textures need the Dreamcast discs again.

## The European and Japanese discs' import

Under each of those rows, while it holds a full disc image, **Import what the game needs** copies
the files the game borrows into the `discs` folder of the port's own folder and points the row at
the copy ([language.md](language.md#importing-a-disc), `second_disc_import.cpp`). Set Sail waits
while it runs. An import made by an older version that lacks files this one reads says so under its
row, and an import chosen as the disc to play from is refused.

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
| `src/features/launcher/second_disc_import.cpp` | the European and Japanese discs' import, on a thread of its own |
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

Each shot is a name and its keys: `deck` (0 to 8: Controls is 6, Cutscenes 7, What's new last), `time` (seconds, which moves the ship
and clouds), `base` (command-line flags, `+` for spaces), `settings` (a launcher.ini, or
`none`), `mods`, `shaders` (a count), `sail` (seconds since Set Sail), `import` (the
Dreamcast music import: `none`, `found`, `37+112` running, `done`, `failed`, `missing`),
`texture-import` (the Dreamcast textures', the same way), `old-import` (1: the
soundtrack's folder is from before 1.4.2, with its hint), `scenes` (1 or 0 for each cutscene: a save has seen it or not), `controls` (the Controls section:
`pad` with an Xbox controller, `none`, `listen` with the B row waiting for a key, `own` for
keys of the player's own) and `version` (this build's, `v1.2.0` unless given).

## Not yet

- Options that must be known before the window opens (the memory card folder) stay on
  the command line.
