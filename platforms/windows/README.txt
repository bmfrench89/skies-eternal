Skies Eternal @VERSION@ for Windows
===================================

A PC port of Skies of Arcadia Legends (GameCube). Nothing from the game is in this
download: you need your own copy of the disc.

You need
--------
- Windows 10 (version 1903 or later) or Windows 11, 64-bit, with a graphics card that
  runs Direct3D 12 or Vulkan.
- A processor with AVX2 and FMA, which most PCs from 2013 on have: Intel Core from the
  4th generation on, or any AMD Ryzen. Some Pentium and Celeron PCs sold later lack them.
  On an older one the game says so and closes.
- Your disc image of Skies of Arcadia Legends, US or European: .iso, .gcm, .rvz or .ciso.
  The European disc is new; tell us how it plays.
- Optional: font_western.bin, the GameCube's Western system font. It lives in the
  console's IPL ROM, not on the disc; Dolphin keeps the copy you dump in its GC folder,
  and the game finds it there by itself. Without it, the game uses a free look-alike
  built in.

@PORTABLE@Install
-------
1. Unzip this archive somewhere that stays put, for example your Documents or
   C:\Games. Keep everything in the SkiesEternal folder together: the game needs the
   DLLs beside it.
2. Put the disc (and the font, if you have it) where the game finds them by itself, either:
     beside skies-eternal.exe, in the SkiesEternal folder, or
     in the game's own folder, @HOME@ (see "Where things are").
   Or skip this and pick them with the launcher's file buttons.
3. Double-click skies-eternal.exe.

The first time, Windows SmartScreen may say "Windows protected your PC", because the
game is not signed (a signing certificate needs a real name, and the release goes out
under a pseudonym). Click "More info", then "Run anyway". You only do this once.

The launcher opens: check the disc is found, choose your options and press
Set Sail!. It remembers everything for next time. The first start also builds the
game's shaders, which takes a moment ("The crew is caulking the hull").

The Dreamcast soundtrack (optional)
-----------------------------------
If you own the Dreamcast Skies of Arcadia, the game can play its soundtrack in place of
the GameCube's. Put your disc images (.chd, or each .gdi with its tracks in a folder) in
the game's own folder, beside skies-eternal.exe or beside your GameCube disc, open the
launcher's Sound section and press Import the Dreamcast music. It plays every song
through the Dreamcast's own sound driver once, which takes a while (the progress bar says
how long), and keeps the recordings in the game's folder.

Controls
--------
Any controller Windows knows (Xbox, PlayStation, Switch Pro, 8BitDo and others) maps as a
GameCube pad by position: A, B, X, Y are the face buttons (the bottom one is A), the
triggers are L and R, the right shoulder button is Z, and Menu/Start is Start.

Without a controller, the keyboard follows Dolphin's default layout: arrows move, X Z C S
are A B X Y, D is Z, Q and W are L and R, Return is Start.

- Back to the launcher: if you turned "Open this launcher every time" off, hold Shift
  (or a controller's Back/View button) while the game starts.
- Save anywhere (if switched on): L + R + Z.
- Save states: F5 saves, F8 loads, and F6 or L + R + X shows all the slots. An update stops
  them loading, so keep saving in the game too.
- Automatic saves: every few minutes the game saves by itself. The states are in the
  Automatic column of the slots, the saves on Continue's Automatic page.
- Mouse camera, for looking around on foot and on the ship, Click to interact, and Mouse and
  touch battles: turn them on under Gameplay in the launcher.
- Cheats menu: L + R + Start.
- Quit: L + R + Start, then Quit game at the bottom of the menu.

Where things are
----------------
@HOME@\@HOME_NOTE@
    launcher.ini              the launcher's settings
    USA\Card A\               the memory card: one .gci file per save, the same files
                              Dolphin uses, so saves copy either way
    scripts\                  the enemy scripts and mods
    skies-eternal.log         the log of the last session (and .previous.log, the one
                              before)
    skies-eternal-crash.txt   what the last crash was, if there has been one

@HOME_OPEN@ Deleting
this folder resets the game to a fresh start (and deletes your saves).

If something goes wrong
-----------------------
If the game crashed, look for skies-eternal-crash.txt in the folder above and attach it
to your report. It holds nothing about you or your folders.

The game also writes what it does to skies-eternal.log there; if it stops with
an error, the log says why. Please attach it (and skies-eternal.previous.log, if the
problem was in the session before) to your report, with your Windows version and
graphics card. The log names the files the game opened, so it holds your user folder's
path: look it over before you post it.

Run from a Command Prompt, the game's output can be sent elsewhere instead:
    skies-eternal.exe > mylog.txt 2>&1

Community
---------
Questions, mods, bug reports, or just to say hello: the Skies Eternal Discord,
https://discord.gg/zcEmHNqPjn (the launcher's Join us on Discord button opens it too).

Licences
--------
The port's own code is under the MIT licence (licenses\skies-eternal-MIT.txt). The
licences of the libraries and typefaces built into the game are in licenses\. The
Visual C++ runtime DLLs (vcruntime140*.dll, msvcp140*.dll) are Microsoft's, included as
Visual Studio's redistributable files; dxil.dll is Microsoft's DirectX Shader Compiler
(licenses\dxil-Microsoft.txt).

dcaudio, the program that imports the Dreamcast soundtrack, is separate from the game and
is free software under the GNU General Public License version 3 (licenses\dcaudio-GPLv3.txt),
because it uses Highly Theoretical, Neill Corlett's Dreamcast sound emulator. Its source
is dcaudio-source.tar.gz, beside it.

Skies Eternal is an unofficial fan project, not affiliated with or endorsed by SEGA or
Nintendo. Skies of Arcadia is a trademark of SEGA.
