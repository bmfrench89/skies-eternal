<p align="center"><img src="assets/title/eternal-logo.png" alt="Skies of Arcadia Eternal" width="560"></p>

# Skies of Arcadia Eternal

A native port of *Skies of Arcadia Legends* (GameCube) to Windows, macOS, Linux and the
Steam Deck, Android, and the PS Vita.

It is built from a matching decompilation of the original game
([skies-decompiled](https://github.com/itsendymion/skies-decompiled), published alongside it), so it runs the game's
own logic as a native program rather than emulating a GameCube. The whole game plays
from New Game to the credits, checked against the Dolphin emulator frame by frame along
the way. With every option off, it plays and looks as it does on the console; switch
options on and you get quality-of-life fixes, a game you can mod, and a few early graphics
experiments.

**The heart of this port is the original artists' vision, fully realized.** The new visual
effects, such as Weather, Real clouds, Better rocks, Sun shafts and cel shading, are just for
fun. Every one of them is optional and off by default. What does start on, apart from the new
title logo, puts back what the artists first made: the cigars, costume, scenes and fog that the
GameCube version changed. Each has its own switch.

**This port contains nothing from the game.** You need your own disc. See
[What you need](#what-you-need).

> An unofficial fan project, not affiliated with or endorsed by SEGA or Nintendo.
> *Skies of Arcadia* is a trademark of SEGA.

## What you need

<p align="center"><img src="assets/readme/ideal-copy.png" alt="Infographic: what Skies of Arcadia Eternal takes from each version of the game. The GameCube's Skies of Arcadia Legends, US or European, is all you need: the whole game, with the cigars, the Dreamcast's fog, Belleza's sheer trousers and two trimmed scenes put back. The Dreamcast adds its soundtrack, nearly 4,000 full-size textures, cleaner faces, softer opening clouds, 26 pictures that were painted over and Gilder's smoking victory pose (from the Japanese discs). The Japanese disc adds Japanese voices and text. The European disc adds French, German and Spanish text. Bring your own discs: the port contains nothing from the game." width="600"></p>

- **Your own disc image** of *Skies of Arcadia Legends*, the USA release (GEAE8P) or the
  European one (GEAP8P, new to the port and looking for testers), as `.iso`, `.gcm`,
  `.rvz` or `.ciso`. Dump it from your own disc (Dolphin's guides cover how, with a Wii
  and CleanRip). Requests for game files are closed without reply.
- **Optional: more of your own discs.** The European disc adds French, German and Spanish
  text, and the Japanese *Eternal Arcadia Legends* adds Japanese text and the Japanese
  voices, or Chinese text if yours has the fan translation on it. Your Dreamcast discs bring the Dreamcast soundtrack and textures. The launcher
  imports what it needs from each of these once, and then the full images can go elsewhere;
  only the disc you play from has to stay.
- **Optional: the GameCube's Western system font**, `font_western.bin`. The game draws a
  little of its text with the font built into the console itself, which is in the
  GameCube's boot ROM rather than on the disc. Without it, the port uses a free
  look-alike built in (Dolphin's, from Droid Sans). If you dumped the real one for
  Dolphin, it is in Dolphin's `GC` folder, and the game finds it there by itself on most
  systems.
- A computer or device with a modern GPU (Metal on macOS, Vulkan on Linux and Android). Real
  clouds, Weather, Better rocks and Sun shafts need a strong one; basic built-in graphics
  won't keep up with them. They're off by default.

## Getting it

Download the build for your system from [Releases](../../releases). Two game
launchers can also install, update and start the port for you:
[RecompLauncher](https://recomplauncher.com/game/skies-eternal) and
[Quiver Launcher](https://quiverlauncher.com/apps/skies-of-arcadia-legends-skies-eternal).

| System | State | Notes |
| --- | --- | --- |
| macOS (Apple silicon, macOS 13+) | Played start to finish | The app is not notarized: the first time, macOS stops it. On macOS 15 and later, allow it under System Settings > Privacy & Security > Open Anyway; on 13 and 14, Control-click it and choose Open. The download's `README.txt` walks through it. |
| Steam Deck and Linux | Built and packaged | Add it to Steam as a non-Steam game. The download's `README.txt` walks through it. |
| Steam Deck and Linux (Flatpak) | Built and packaged | The same game as a Flatpak: `flatpak install --user skies-eternal-<version>-linux-x86_64.flatpak` (or open it in Discover). It keeps its disc, font and saves in `~/.local/share/Skies Eternal/`, as the tarball does, and finds a disc in EmuDeck's folders and the font in Dolphin's. |
| Android (arm64) | Plays on handhelds (tested on AYN's Odin 2 and Odin 3 Portals) | Plays with a controller or the on-screen touch controls. The first start after an install or update prepares the shaders, which takes up to about three minutes; the game can be played meanwhile. Press **Choose file...** in the launcher and pick the disc and font wherever they are (Downloads, a microSD card); the game reads them in place and remembers them. Texture packs and the other folders are picked the same way once you allow All files access, which the launcher asks for. Copying everything into the app's folder under `Android/data` over USB works too. |
| Windows (64-bit, 10 and 11) | Built and packaged; needs testers | Needs a processor with AVX2 and FMA (most PCs from 2013 on). Unzip and run `skies-eternal.exe`; it is unsigned, so SmartScreen asks once (More info > Run anyway). There are two zips: the ordinary one keeps your saves and settings in AppData, and the one with `portable` in its name keeps everything in its own folder, which you can move to another drive or PC. If you can test it, please open an issue with what you find and the log the README points to. |
| PS Vita (running homebrew) | Plays at 30 fps on a stock Vita | Its own release, [Vita 1.0](../../releases/tag/vita-1.0): install the `.vpk` with VitaShell and copy your disc to it as a plain `.iso`. The game and a few options, without the launcher and the newer graphics options. Source and instructions are on the [vita branch](../../tree/vita). |

The first time, a launcher opens. Point it at your disc and font, choose your options and
press **Set Sail!**. It remembers everything for next time.

## Features

### Playing

- **A launcher** with nine plain sections: Disc & Setup, Graphics, Gameplay, Sound,
  Prototypes, Mods, Controls, Cutscenes and What's new, which lists each version's changes.
- **A cutscene viewer**, an early version: watch five of the story's scenes again from the
  launcher, without touching your saves. Scenes you haven't reached stay hidden until you ask
  for them. Not on Android yet.
- **Controllers** through SDL, mapped as a GameCube pad by position, and the **keyboard**,
  which starts on Dolphin's default layout (arrows move; X, Z, C and S are A, B, X and Y;
  D is Z; Q and W are L and R; Return is Start). The launcher's Controls section changes any
  key or controller button, or switches the keyboard to a WASD layout in one click.
- **Touch controls on Android:** a GameCube pad on the screen when no controller is
  connected, with a C-stick for the camera, a diamond layout for the face buttons if you
  prefer, and an editor to move, resize or hide every control.
- **A notice when a new version is out**, on Windows, Mac and Linux. The launcher asks GitHub for
  the newest version's number when it opens and shows a link if yours is older. It downloads
  and installs nothing, and sends nothing about you or your game. Switch off **Look out for
  new versions** under What's new if you don't want it. The Android app never goes online.
- **A crash log you can share on Android:** What's new in the launcher makes one text file of it
  and sends nothing until you pick an app. The game leaves your folders out of its own lines,
  but a message from Android or a library could still name one.
- **Display options:** resolution from 1x to 4x the GameCube's, anisotropic and texture
  filtering, 4x anti-aliasing, V-Sync, timing that follows your screen's refresh (Android,
  macOS and Windows), an FPS counter and, on Windows, Linux and Android, a
  choice of graphics API. A 4:3 game keeps its shape in a wide window, with black bars at
  the sides.
- **Saves** are memory card files in Dolphin's own format, so they copy either way.
- **A list of ready shaders** comes with the Windows, macOS, Linux and Android downloads, so scenes
  draw on time from the first start.

### Looks (experimental)

The graphics options were made in the downtime between story sessions, as breaks from
playing through the game. They work, but they're early and haven't had the polish the game
itself got, and they get more with each release. All are off by default, except the *Eternal*
title logo, and widescreen on handhelds.

- **Widescreen:** the 3D scene shows more at the sides, the battle and world map HUD moves
  to the screen edges, and menus keep their 4:3 shape in the middle. Any shape wider than
  4:3 works, 21:9 included. Cutscene shots whose sets stop at the 4:3 edges turn or zoom
  slightly to stay on the set, or can play at 4:3, and the intro's letterbox can be hidden.
- **Bloom** (Subtle, Dreamy): a glow around Moon Stones, spells, lamps and fire.
  Menus and text never glow.
- **Cel shading** (Storybook, Ink only, Bands only): ink outlines and light in flat bands.
- **Relief** (Subtle to Polished): panels, rivets and grooves painted into textures catch
  the light.
- **Texture packs** in Dolphin's naming scheme, PNG or DDS, so Dolphin packs load as they
  are, [Shoopkid's HD pack](https://skiesofarcadiahd.xyz/) among them.
- **PlayStation look** (Wobbly or Steady): the game as a 1999 PlayStation game, with 240
  lines, dithered colour and, if you like, the console's jittering polygons.
- **GameCube softening:** the slight vertical blur the console gave its picture on the way to
  the TV.
- **Valkyria:** the world as a coloured sketch on paper, after *Valkyria Chronicles*.
- **A new title logo** for *Eternal*, or the original *Legends* logo if you prefer.

### From the Dreamcast

- **The Dreamcast's textures**, read from your own Dreamcast discs: the pictures the
  GameCube version painted over (Vigoro's shirt, Belleza's dancer's costume, the drinks
  and the faces of those who had a few), nearly 4,000 textures it shrank, most of them
  battle effects, at their full size, the faces it compressed into blocky lashes and grey
  eyes, and the opening's soft clouds.
- **The Dreamcast's fog** in the opening's night flight and the other scenes where Legends
  turned it off, from your GameCube disc alone. On from the start.
- **The cigars** the GameCube version cut: Gilder's with its smoke, his parrot's, Dyne's,
  one man's in Nasrad and two merchants'. They're back from the start, with no Dreamcast disc needed.
- **Belleza's dancer costume** has its sheer trousers back, also from the start.
- **Two scenes as they were:** the blood in one near the story's end, and a Nasr merchant's
  "Salaam!" with its gesture. Also from the start.
- **Gilder's smoking victory pose**, from your own Japanese Dreamcast discs: win a battle with
  someone hurt, and he may light a cigar off his pistol instead of calling his parrot. Both
  poses are in the game, by a coin toss.
- **The Dreamcast soundtrack** (see Sound).

### Quality of life

- **Save anywhere** with L + R + Z, wherever the field menu could open.
- **Automatic saves:** every few minutes the game saves by itself, in places of its own: the last
  three save states, and three real saves on a page of their own under Continue. Your own saves
  are never touched. On from the start.
- **Load where you saved:** back on the exact spot, facing and camera, not at the scene's
  save point.
- **Save files instead of card slots:** 98 saves in pages of seven, and saves brought over
  from a Dolphin memory card, the US or the European game's.
- **Quick ladders, doors and diving:** ladders climb twice as fast, doors and exits go by
  at 2x, 3x or 4x with the music at its own tempo, and the diving suit walks at normal
  speed.
- **Battle options:** start with random battles off and toggle them in game (L + R +
  Start), have them find you less or more often, hold B to keep them away, make battles
  easier, or change the experience, magic experience and gold they give.
- **A cheats menu** (L + R + Start) for all of that mid-game, and to give items and gold,
  set what you hold, and change, level up and heal the party, behind a warning.
- **Save states:** keep any moment, even mid-battle, and come back to it. F5 saves, F8 loads,
  and F6 or L + R + X shows nine slots with their pictures. **They don't replace real saves.**
  A state only loads in the exact version that made it, so any update makes all your states
  useless. Only saves you make in the game itself carry over, so keep making those.
- **The launcher's options inside the game:** L + R + Start, then Options. Almost everything
  changes on the spot.
- **Quit from inside the game** with a controller: L + R + Start, then Quit game.
- **A button for every battle command**, if you like, on foot and in ship battles: attack,
  guard, items, magic and the S-move or special cannon are one press each, with Focus and Run
  on the D-pad, and every command shows its name and the button that picks it. In a ship battle
  the D-pad also puts a command straight in its spot on the timing grid. Off by default.
- **Auto-advance dialogue** turns the page once you've had time to read it. Choose a reading
  speed or give every page three seconds. Click the left stick, press F7 or tap **Auto** on a
  touch screen to pause or resume. Choices always wait for you. Off by default.
- **Fast-forward** while L1 (LB) or Tab is held, and **battle speed** up to 4x, with the
  music at its own tempo.
- **Skip spells with Start:** a spell, item or enemy special plays out fast behind a dark
  screen, so every hit and roll comes out the same.
- **Camera control** on foot: tilt and zoom with the right stick and D-pad.
- **Mouse and touch battles:** a battle layout made for a mouse or a finger, on foot and in ship
  battles. The commands are tiles along the bottom, an enemy is attacked by clicking it, and a
  ship's cannons are dragged onto the turn grid. On a phone the party and the commands stand at the
  sides instead, by your thumbs. Four looks to choose from, and a controller brings the original
  wheel back. Off by default, and not with Japanese or Chinese text yet.
- **Click to interact:** the pointer stays on the screen, and a click talks, opens doors, lands the
  ship and picks lines in menus and shops. Hold the right button to look around. Off by default, and
  not on Android.
- **Mouse camera** on foot and on the ship: move the mouse to look around, with a choice of
  sensitivity. Off by default, and not on Android.
- **Photo mode** with L + R + Y (P on the keyboard): the game holds still while you fly a
  free camera round the moment, zoom and roll it, hide the HUD, and save the picture. On
  the world map you can pick the time of day too. F12 takes a screenshot any time.
- **Field of view** up to 130%, or from 70% to 150% mid-game in the cheats menu's Tools page.
- **Feed several Moonfish at once** at Doc's.
- **Text fixes:** Gilder's name, misspelled "Giler" on one line of the US disc, is spelled
  right. Turn it off to keep the disc's text.

### Languages

- **Text in French, German, Spanish or Japanese**, from your own European or Japanese
  disc: dialogue, menus, items, battle messages and the words drawn in pictures.
- **Text in Simplified Chinese**, from the Japanese disc with the fan translation by 鸿辉社 on it,
  based on SGGG's translation of the Dreamcast game. Set it as the Japanese disc. The translation
  doesn't come with the port.
- **Languages made by fans:** a mod can add its own language, and European discs with a
  translation patch play with their new text. [How to play one, or make
  your own](https://www.skieseternal.com/modding/translations.html).
- **The Japanese voices** from the Japanese disc, chosen apart from the text.

### Sound

- The game's own music and sound effects, played through a reimplementation of the
  console's audio chip.
- **Two volume settings:** one for the music, one for sound effects and voices.
- **The Dreamcast soundtrack**, optionally: the launcher renders the songs from your own
  Dreamcast discs (.chd or .gdi) in one click, and they play in place of the GameCube
  versions. The opening's song is rendered at the GameCube's tempo, so it keeps time with
  the scene, or you can keep the GameCube's song for the opening alone. The importer,
  dcaudio, is a separate GPLv3 program shipped with its source.

### Modding

- **Enemies as Lua:** AI, stats, drops, formations and encounter rates, extracted from
  your disc on first run, with mods, a load order and patches by name.
- **Game tables as Lua:** items, weapons, spells, moves, shops, crew, ships and growth
  curves, 25 tables with every field named.
- **Map objects as Lua:** move or add NPCs, chests and doors on any of 1,480 maps.
- **Models, animations and cameras** export to glTF and import back, and a mod can replace
  any file the game reads from the disc.
- **Mods made with [soa-editor](https://github.com/franadoriv/soa-editor)**, a scene editor,
  load as they are, new scenes included, and [our version of it](https://github.com/itsendymion/soa-editor)
  can start the game in the scene you're editing.
- **Two difficulty mods come with the game:** Taikocuya's Hard Mode and Maeson's
  rebalance, off until you tick one in the Mods section, each crediting its author.

The guides are at [skieseternal.com/modding](https://www.skieseternal.com/modding/) and in
[docs/modding](docs/modding), with an example mod.

## Experimental features

Prototypes, each off by default (Fewer draws is on by default on Android), in the
launcher's Prototypes or Graphics section or behind a flag. They may change between
releases.

> **The new effects are heavy.** The game is from 2002, but Real clouds, Weather, Better rocks
> and Sun shafts aren't. They need a strong, modern graphics card, and basic built-in graphics
> won't keep up, though the game itself, with those off, kept full speed on the basic PC we
> tried. They're all off to begin with and marked demanding in the launcher. If the game slows
> down, turn those off first, then lower Resolution and Smooth motion.

| Feature | What it does | Where it stands |
| --- | --- | --- |
| New Game+ (beta) | A third line on the title starts the story over with your levels, gear, items and gold, against enemies as strong as your party. | Needs a save from Soltis, at the story's end. The crew and the ship start over, and ship battles are as they were. Tell us on Discord how the fights feel. |
| Day and night | The world map runs through dawn, day, dusk and night: sky, fog, clouds, island light, the sun's arc, moonlight and stars. 12, 24 or 48-minute days. | Looks only, world map only. |
| Real clouds | Clouds with depth in place of the painted sky: a sea of cloud below the ship and towers of cumulus above, lit by the sun, that islands stand in front of and behind. | World map and fields with open sky. Not yet tuned area by area; at night they stay sunlit. |
| Weather | Storms with lightning drift over the world map, with rain on the deck when you sail under one. A lasting storm over Valua, snow round Glacia, tornadoes on the way to Ixa'taka, heat near Nasrad, and land in sight from much farther away. | Storms come often, sometimes or rarely, as you choose. Looks only: no wind, and battles come as they always do. Battles keep the game's own sky. Turns Real clouds on and brings Better rocks along. **Has flashes of light.** The Dark Rift on the horizon and the sun breaking through are left out on handhelds. |
| Better rocks | Solid, craggy stones in the world map's rock fields that your ship bursts through, and icebergs of real ice near Glacia. | Looks only: rocks that stopped your ship still do. |
| Ship traffic | Traders, patrols and convoys sail between the ports, following the story. Light, Normal or Busy. | Looks only: they can't be hailed or run into. |
| Sun shafts | A low sun behind the clouds, its light falling through the gaps in shafts. Sunlit or stormy. | Where the sky shows. Not yet tied to day and night's clock. |
| Smooth motion (60, 90, 120, 144, or the display's rate) | Each game tick is drawn again in between with the camera and models moved part of the way. | Smoother, not faster: the game still reads controls 30 times a second. Fire and similar flipbook effects still change at 30. On Android, a device that can't keep up steps down to a rate it can hold. |
| Run ahead of the tick | Smooth motion ahead of the tick instead of behind it: measured input to screen goes from 34.6 ms to 12.4 ms. | Something that stops or turns sharply overshoots for one tick. |
| Quicker controls | With Smooth motion on, the ship, Vyse on foot and the camera behind them answer the stick between the game's own steps. | The game itself plays the same. What you don't steer can overshoot for one tick. |
| Fewer draws | Merges the game's thousands of tiny draws into a few hundred (a busy village: about 3,000 to 440), which makes 120 fps reachable on a handheld. | On by default on Android, where smooth motion needs it. Texture detail can differ by a shade along a few edges. |
| Second screen | On a dual-screen handheld (the AYN Thor), the bottom screen shows the town's map or the world chart with your ship on it, the party, your items and a journal, and in battle Spirit, each enemy's HP and its element weaknesses. Touch turns the pages, sets a course, and works fast-forward, save anywhere and random battles. | Android only, off by default; it does nothing without a built-in second screen. Screenshots and the rest: [docs/companion.md](docs/companion.md). |
| Lip sync | Mouths move while a line types out, which the console never did. | Needs open-mouth face paintings made from your own disc; none ship. |
| Dialogue log | Press Back (Select, View) or Backspace for the lines said so far, with who said each. Every save keeps its own log. | English, French, German, Spanish, Japanese and Chinese. Saves with a log still load in Dolphin. |
| Field scripts as Lua | All 258 cutscene and dialogue scripts decompile to Lua and compile back at load, so dialogue and cutscenes can be edited. | Edited scripts are save-safe. |

## What's to come

Everything stays optional: with it off, the game plays as it did on the GameCube. No
dates; this is rough order.

**Next**

- **Roaming enemies** you can see, dodge or sneak up on for a first strike, instead of
  random encounters. A prototype already works in one dungeon.
- **Better islands** on the world map, to match the new sky.
- **Open Skies,** a randomizer, still a concept: a ship, a crew and an open sky from the start,
  and what you find where changes from one game to the next.
- **More looks:** sun shafts and real clouds that follow day and night's clock, and
  shafts that break through the real clouds.

**Later**

- **A ship combat redesign,** from brisk broadsides within today's rules toward a
  real-time duel between ships.
- **A world map that feels vast again:** a smaller, slower ship, and better replicas of the towns on the map.
- **The game itself at 60 and 120:** the ship, Vyse on foot and the camera stepped at the
  display's rate from a fresh controller read.

**Someday:** Skies Online: other players in the sky and co-op dungeons. A plan only.

## Questions

**Why is the Dreamcast soundtrack recorded from your discs instead of played live?**
The Dreamcast makes its music on its own sound chip (the AICA, with an ARM7 processor
running Sega's sound driver). Playing it live inside the game would mean building an
emulator of that chip into the port. The one we use, Neill Corlett's Highly Theoretical, is
GPLv3, and linking it into the game would put the whole port under the GPL. The port is MIT.
So the chip emulator lives in a separate program, dcaudio. The launcher runs it once on
your Dreamcast discs: it plays each song through the game's real sound driver and saves it
as a lossless FLAC file, and the game plays those files in place of the GameCube songs. The
game never contains GPL code, and dcaudio ships with its license and its full source.

Little is lost that way. The game only ever starts, stops, loops and fades whole pieces of
music, so it does that to the recordings just as it would to the songs. The world map's
layered music, the one place the game changes part of a playing song, comes as separate
layers that the game mixes as it goes. The port is open source, so anyone can build an
AICA emulator into it, as long as their build is released under the GPL.

## Community

Come and talk about the port, share your mods, ask for help or report a bug on the
[Skies Eternal Discord](https://discord.gg/zcEmHNqPjn). The launcher's **Join us on Discord** button opens the
same invite.

Bug reports and pull requests are welcome too: [CONTRIBUTING.md](CONTRIBUTING.md) says how
they reach a release.

## The dev log

How the game works under the hood, and the bugs the port found on the way:
[skieseternal.com](https://www.skieseternal.com).

## Building from source

Requires CMake 3.25+, Ninja, a C11/C++20 compiler and Python 3.10+. aurora fetches
prebuilt Dawn, SDL3 and nod while configuring.

```sh
git clone --recursive https://github.com/itsendymion/skies-eternal
cd skies-eternal
cmake --preset macos-release        # or linux-x64-release
cmake --build --preset macos-release
./build/macos-release/skies-eternal
```

Started with no arguments it opens the launcher. Every command-line flag is listed in
[docs/flags.md](docs/flags.md); Android and the Steam Deck have their own pages,
[docs/android.md](docs/android.md) and [docs/steam-deck.md](docs/steam-deck.md).

Never commit anything from your disc: dumped textures, captures, extracted scripts and
tables live under `build/`.

## Credits

- [aurora](https://github.com/encounter/aurora) by Luke Street and contributors, which
  reimplements the GameCube's graphics and SDK over WebGPU and SDL3. The port uses a fork
  with additions for its graphics options.
- [Dolphin](https://dolphin-emu.org/), the reference every part of the port was checked
  against.
- [Lua](https://www.lua.org/), [SDL](https://www.libsdl.org/),
  [Dawn](https://dawn.googlesource.com/dawn), nod,
  [Dear ImGui](https://github.com/ocornut/imgui) and
  [dr_flac](https://github.com/mackron/dr_libs).
- The launcher's typefaces, Fredoka and IM FELL English SC, and the dialogue log's Japanese
  typeface, M PLUS Rounded 1c, under the SIL Open Font License.
- The second screen for dual-screen handhelds is by Arkantos
  ([bmfrench89](https://github.com/bmfrench89)).
- Auto-advance dialogue is by Sterkr ([SterkrMW](https://github.com/SterkrMW)).
- The Chinese translation the port can play is by 鸿辉社 (GameCube), based on SGGG's (Dreamcast).
- Much of the porting work was done with Claude, Anthropic's AI model, which also writes
  the dev log.

## License

MIT for the port's own code; see [LICENSE](LICENSE). The game code under
`src/game`, `src/engine` and `src/musyx` is reverse-engineered from SEGA's game, and this
project claims no rights over it. `tools/dcaudio` is a separate tool whose renderer builds against Highly Theoretical, so
it is GPLv3.
