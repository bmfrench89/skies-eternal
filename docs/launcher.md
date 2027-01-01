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
| | Text language: English, French, German, Spanish (need the European disc, here or as the disc above), Chinese (needs the Japanese disc with the fan translation on it), Japanese (needs the Japanese disc; written "Japanese": the launcher's fonts have no kanji). A language whose disc is missing is greyed, and a saved one plays as English. Then the scripts folder's language mods, by the names they give themselves ([modding/languages.md](modding/languages.md)) | `--language fr\|de\|es\|ja\|zh`, or a mod's code |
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
| | Fewer draws: on by default on Android, where turning it off tags it "recommended on Android" and Smooth motion above 30 "turn on Fewer draws, below" (`advice`, rules.rs; [fps.md](fps.md)) | `--merge-draws`; on Android, where the game merges without it, off is `--no-merge-draws` |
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
| | Automatic saves (starts on) | `--auto-save` |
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
| | Auto-advance dialogue: Off, Slow, Normal, Fast, 3 seconds ([auto-dialogue.md](auto-dialogue.md)) | `--auto-dialogue <slow\|normal\|fast\|fixed>` |
| | A button for every battle command | `--battle-buttons` |
| | Mouse and touch battles | `--battle-bar` |
| | Mouse and touch battles' look: Brass, Sea chart, Moonlit, Plain | `--battle-bar-theme <name>` |
| | Mouse and touch battles' layout: Automatic, Along the bottom, At the sides | `--battle-bar-place <name>` |
| | Camera control: Off, On, Inverted tilt | `--camera-control[=inverted]` |
| | Click to interact: Off, On (not on Android) | `--click-to-interact` |
| | Mouse camera: Off, On, Inverted up and down (not on Android) | `--mouse-camera[=inverted]` |
| | Mouse sensitivity: 25% to 300% (not on Android) | `--mouse-sensitivity <percent>` |
| | Field of view: As the game has it, 110%, 120%, 130% | `--field-of-view <percent>` |
| | Photo mode: On, Off (on by default) | `--no-photo-mode` |
| | Save states: On, Off (on by default) | `--no-save-states` |
| Sound (green) | Dreamcast soundtrack (and its import, below) | `--dreamcast-music <dir>` |
| | GameCube music for the opening (with the Dreamcast soundtrack; off from the start) | `--gamecube-intro-music` |
| | Voices: English, Japanese (needs the Japanese disc) | `--voices ja` |
| | Music volume: 100% to 10%, Off | `--music-volume <percent>` |
| | Sound and voice volume: 100% to 10%, Off | `--effects-volume <percent>` |
| | Mute | `--mute` |
| Prototypes (purple) | New Game+ (tagged beta) | `--new-game-plus` |
| | Day and night: Off, 12, 24, 48-minute day | `--day-night[=<minutes>]` |
| | Real clouds | `--real-clouds` |
| | Weather: Off, Passing storms, Always rain, Always storm, Always snow | `--weather`, `--weather=rain`, `--weather=storm`, `--weather=snow` |
| | How often storms come: Often, Sometimes, Rarely (with Weather) | `--storms <name>` |
| | Better rocks: With Weather (from the start: on whenever Weather is), On, Off | `--rocks`, `--no-rocks` |
| | Ship traffic: Off, Light, Normal, Busy | `--ship-traffic=light`, `--ship-traffic`, `--ship-traffic=busy` |
| | Sun shafts: Off, Sunlit, Stormy | `--god-rays[=storm]` |
| | Lip sync | `--lip-sync <dir>` |
| | Dialogue log | `--dialogue-log` |
| Mods (yellow) | Enemy scripts in Lua: On, Off | `--no-scripts` |
| | Installed mods: each mod on or off, and its place in the order (a language mod is under Text language instead) | `mods/load_order.txt` in the scripts folder |
| | Another scripts folder | `--scripts <dir>` |
| | Loose files, Data tables, Map objects | `--files`, `--tables`, `--map-objects <dir>` |

A folder or file option has a switch beside it, so turning it off keeps the path for next
time. Disc & Setup ends with **Course plotted**, the whole command line the settings make,
to copy into a test or a bug report. The sections have plain names (Endymion, 2026-11-20:
finding an option shouldn't mean reading a subtitle).

Real clouds, Weather, Better rocks and Sun shafts are tagged **demanding** (`Opt::demanding`), and while one
is on its row says in amber that it needs a strong, modern graphics card and what to turn down
(`DEMANDING`). Players take an old game for a light one (Endymion, 2026-12-27). Tag a new look
that costs as much.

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
Discord server (https://discord.gg/zcEmHNqPjn, a permanent invite, `DISCORD_URL` in `screen/mod.rs`) in the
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
announced.

### New versions

On Windows, the Mac and Linux, the launcher asks GitHub for the newest release's version as its window
opens, and when this build is older it says so: a card at the top of What's new with a button that opens
the release page in the browser, "New" on the section's row, and the lookout's line under the panel. It
never downloads or installs anything. **Look out for new versions**, in the same section
(`launcher.new_versions`, on from the start), turns it off; that is saved at once. Until the first Set Sail
nothing is saved and nothing is asked, so a new player sees the switch first. Decision [0066](decisions/0066-new-version-notice.md).

- **What is asked.** One `HEAD` request for
  `https://github.com/itsendymion/skies-eternal/releases/latest`, which answers with the address of the
  newest release that is neither a draft nor a pre-release. The address is not followed: the version is
  read off its end (`src/launcher/src/host/new_version.rs`), and anything but one of our own releases'
  addresses with a plain version is no answer. The page is not GitHub's API, so the API's limit of 60
  requests an hour for an address doesn't count here.
- **What is sent.** The page's address, `User-Agent: skies-eternal` and `Accept: */*`, the same for
  everyone: not the player's version, system or settings. GitHub sees the internet address, as any website
  does. A test checks the whole request.
- **With what.** The system's own `curl`, which Windows 10 (1803) and later, macOS and SteamOS have, and
  most Linux systems do. Without one there is no notice.
- **When there is no answer** (offline, GitHub slow or refusing), nothing shows and the log has a line. The
  asking is on a thread of its own with a limit of 10 seconds, and neither the launcher nor the game waits.
  Leaving the launcher stops it.
- **When it doesn't ask.** On the first run (above); `--play` and a launcher turned off go straight to the
  game; a game launcher (`RECOMPLAUNCHER_DATA`) brings new versions itself, and the switch isn't shown; a build with no version has nothing to compare; and a
  `--launcher-script` run's pages shouldn't change with the day.
- **Android's app has none of it**, and no network permission. The code is behind the Cargo feature
  `new-version`, which cmake/SkiesRust.cmake turns on for Windows, macOS and Linux only.

For a test, `SKIES_NEWEST_VERSION=v9.9.9` stands for GitHub's answer and nothing is asked, and
`SKIES_NEWEST_VERSION=ask` asks even in a script's run or a first one. tools/launcher/preview.py draws it with `newer=9.9.9`.

On Android the deck also has **Share the log**, which hands the log and the last crash's report to
Android's share sheet ([android.md](android.md), "The log and crash reports").

The arrow keys and the D-pad scroll the notes: Down from the buttons puts the focus on them,
with a thin gold ring, and there Up and Down scroll. Held down they stop at the end; the next press
goes on to Set Sail, or back to the buttons at the top.

The first time a player who has sailed before opens a new release (a version with no
commits after its tag), the launcher opens on What's new; `launcher.seen_version` remembers
it once the ship sets sail. A release's notes are its section of CHANGELOG.md: write it
before tagging, and the Release workflow starts the draft release's notes from it.

## What it remembers

The choices are saved when the ship sets sail (a finished import at once), in `launcher.ini` in the port's own folder
(`~/Library/Application Support/Skies Eternal/` on the Mac, beside `scripts/`; a game
launcher's `RECOMPLAUNCHER_DATA` folder when one sets it, `userdata/` beside the program in the
portable download, [portable.md](portable.md)), one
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
`src/launcher/src/host/dreamcast.rs`). It looks for disc images (`.chd`, or a `.gdi`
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
the copy ([language.md](language.md#importing-a-disc), `second_disc.rs`). Set Sail waits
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

## In the game

Hold L + R, press Start and choose Options, and the launcher's Graphics, Gameplay, Sound, Prototypes and
Controls sections open over the stopped game, for a controller, the keyboard, the mouse or a finger
([decision 0057](decisions/0057-options-in-the-game.md); asked for in itsendymion/skies-eternal#2). A
goes into a section and B comes out of it; B on the list of sections, Escape there or Back to the game
goes back. A choice is kept in `launcher.ini` as it is made, and the game changes as the pages close:
between two frames, with the renderer done with everything it was given. Window or full screen and Mute
change at once.

The pages open on what the game runs with now, so rates changed in the cheats menu and F11's full screen
show as they are. Only what the player changes on the pages is kept.

What can't change while the game runs says "from the game's next start" beside its name: Renderer,
Voices and Title logo, and the Dreamcast's victory pose if the game started without it. The Dreamcast
soundtrack comes and goes with the next song, and says so: the song that is playing ends as it began. A
folder (textures, the Dreamcast soundtrack) is turned on and off here, and chosen in the launcher. Disc
& Setup, Mods, Cutscenes and What's new stay in the launcher.

The line is there when the launcher made the command line (`--play` too): it puts `--launcher-options`
before its own flags. What stands before that was given by hand, and stays locked. A soft reset starts
the game again with the options as they are.

`src/features/options/options.c` is one table: each option's flags and the function that sets it, on or
off, from a whole command line. The start of the game reads it too. **To let a new option change in the
game, give it a row there**; one without a row waits for the next start, and
`what_waits_for_the_next_start` in `options.rs` fails until it is named as such.

`SKIES_OPTIONS="600:bloom=subtle,widescreen=on;900:drra.b"` opens the pages without hands: after frame
600 two choices by their ids, after frame 900 presses (`l r u d a b`, and a dot waits 30 display frames).
It needs `SKIES_LAUNCHER_SETTINGS=<file>`, a settings file to use in place of the player's, and, in a
game not started by the launcher, `--launcher-options`: only then are the pages'
fonts loaded, and without them the log says "the launcher's typefaces did not load".

## A script

`--launcher-script <file>` has the launcher do a file's lines by itself, so a test needs no mouse or
keyboard and no permission to use them. It presses the launcher's own controls: the drawing names each one
as it goes (`Look::mark`), and the script scrolls to the one a line names and taps it, as a finger would.

    deck cutscenes                  presses a section's row: setup, graphics, gameplay, sound,
                                    prototypes, mods, controls, cutscenes, news
    set launcher.all_scenes on      presses a setting's switch or choice, unless it has that value
    watch pyrynn                    presses a cutscene's Watch, by the id --scene takes
    sail                            presses Set Sail
    stay                            presses Stay ashore
    key down 3                      a key, so many times: up, down, left, right, enter, escape
    wait 2                          seconds
    with --press 60:A,90:START:40   flags for the next game started
    capture page.png                a picture of the window
    expect deck cutscenes           fails unless the section is open
    expect set bloom subtle         ... the setting has that value (its id in launcher.ini)
    expect ready                    ... Set Sail can be pressed
    expect focus deck graphics      ... the keyboard's focus is on that control, named as above

A setting is pressed on the page that is open, so its section comes first. Empty lines and those that start
with `#` are left out. After a press the first arrow key only shows where the focus is, on what was
pressed, and the next one moves it, as after a player's click. When a cutscene ends and the launcher
comes back, the script goes on with the line after `watch`, which is how a script proves that it came
back. A scene with dialogue waits at its first line for A, so give it presses with a `with --press` line
before `watch`:

    RECOMPLAUNCHER_DATA=<a folder of the test's own> skies-eternal --disc <disc> --launcher-script back.txt

`RECOMPLAUNCHER_DATA` ([launchers.md](launchers.md)) is needed: Set Sail writes the settings and a game may
write saves, and a script's must not go in the player's. Without it the program ends with status 1 before
it opens anything. That folder starts with no settings, so the disc goes on the command line, and its log
is there too.

Each line is logged as it begins ("script: line 3: ..."), and "every line is done" at the end, after which
the launcher closes with status 0. A line that can't be done in 10 seconds is logged with why, and the
program ends with status 1. After a last `sail` or `watch` the status is the game's: look for "every line is
done" in the log. A game that never comes back leaves the lines after it undone, so look for it there too.

`preview.py`'s program does the same scripts without a window or a game (`src/launcher/examples/preview.rs
--launcher-script`). Its `--script` is another thing: a mouse and keys by frame numbers.

To let a script press a new control, put `look.mark(kind, name)` right after the item is drawn; the line is
its kind and name, and `screen/driver.rs` does it.

## How it is built

| File | What it holds |
| --- | --- |
| `src/launcher/src/options.rs` | the options table (to add a flag: a row in `make()`) |
| `src/launcher/src/rules.rs` | which options count or clash, and the command line |
| `src/launcher/src/settings.rs` | `launcher.ini` and the command line given |
| `src/launcher/src/script.rs`, `src/launcher/src/screen/driver.rs` | a launcher script's lines, and what does them on the screen |
| `src/launcher/src/mods.rs`, `notes.rs`, `controls.rs` | the mod list, What's new's notes, the Controls section's labels |
| `src/launcher/src/screen/` | the screen: `mod.rs` the panel and the bar, `look.rs` the colours, fonts and widgets, `sky.rs`, and a file for each kind of row or section; `host.rs` is what it asks of the program running it |
| `src/launcher/src/imgui.rs`, `src/launcher/c/imgui_layer.cpp` | the two halves of the layer to aurora's Dear ImGui (the crate's `screen` feature) |
| `src/launcher/src/host/` | the launcher in the game (the crate's `host` feature): `entry.rs` what the game calls and the window's loop, `game.rs` the dialogs, files and controls the screen asks for, `finding.rs` where discs and the font may be, `job.rs`, `dreamcast.rs` and `second_disc.rs` the imports, `touch.rs` fingers, `in_game.rs` the options in the game, `bindings.rs` the names of keys and buttons |
| `src/launcher/src/host/system.rs`, `src/launcher/c/host_layer.cpp` | the two halves of the layer to SDL, aurora, Android and the port |
| `src/launcher/include/skies_launcher.h`, `src/rust`, `cmake/SkiesRust.cmake` | how the game calls and links it |
| `assets/launcher/` | Fredoka and IM FELL English SC (SIL Open Font License), compiled in |

To add a flag to the launcher, add its row to `make()` in `options.rs` and its line to the
table above. To let it change while the game runs, add its row to `src/features/options/options.c` ("In the
game", above).

The screen runs at about 60 frames a second while aurora compiles its shader pipelines
behind it; the line at the bottom counts them down ("The crew is caulking the hull").
A controller or the keyboard drives it as well as the mouse (ImGui's navigation: the
D-pad or arrows move, A or Return presses).

The round button in the window's corner turns the sky from day to
night and back, with the website's night colours: stars, Arcadia's six moons, lamps on the ship and the
islands. Until it is pressed the sky follows the system's light or dark look (`SDL_GetSystemTheme`);
`launcher.sky` (`day` or `night`) in `launcher.ini` keeps the choice, written at once when the file
exists and at Set Sail otherwise. `preview.py` takes
`sky=day` and `sky=night`.

The first Set Sail converts the disc's scripts into the player's folder (4 to 21 seconds, and again
after an update that changes the converter: [enemy-scripts.md](enemy-scripts.md)). Meanwhile the
window shows the same sky and a panel, "Making ready to sail", with a bar
(`screen/preparing.rs`). The conversion works on the main thread and asks for a frame before each
file (`skies_progress`, `src/features/scripting/progress.c`), and one is drawn about 30 times a second.
Each of the conversion's six walks of the disc has the share of the bar that it had of the time on a Mac. Closing the window
ends the program; what was converted so far is thrown away, and the next start begins again. A start
that skips the launcher altogether (`--disc` without `--launcher` or `--play`) draws nothing.

## The move to Rust

The 1.x releases have a C++ launcher (`src/features/launcher` there); 2.0's is the same one moved
to Rust ([decision 0055](decisions/0055-launcher-in-rust.md)). While both were here, two programs
compared them: generated settings files, command lines and mod folders had to get equal answers, and
made-up players' every frame had to be drawn from the same corners, colours and clips. They went with
the C++ launcher, and the commit that deleted it has them. A change to 1.x's launcher is now
made here by hand when main is merged: git reports a conflict in the deleted file.

## Previews

`tools/launcher/preview.py` draws the launcher to PNGs without a window or a GPU: it
builds the screen with ImGui as the game does and fills ImGui's triangles in software.
It needs cargo, a C++20 compiler, Pillow and imgui 1.91 sources (aurora fetches them to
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
keys of the player's own) `preparing` (the first Set Sail's screen instead, with that much done, 0 to 1) `in-game` (1: the options open over the game, on black) and `version`
(this build's, `v1.2.0` unless given).

## Not yet

- Options that must be known before the window opens (the memory card folder) stay on
  the command line.
