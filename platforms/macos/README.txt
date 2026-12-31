Skies Eternal @VERSION@ for the Mac
====================================

A PC port of Skies of Arcadia Legends (GameCube). Nothing from the game is in this
download: you need your own copy of the disc.

You need
--------
- A Mac with Apple silicon (M1 or later) and macOS 13 Ventura or later.
- Your disc image of Skies of Arcadia Legends, US or European: .iso, .gcm, .rvz or .ciso.
  The European disc is new; tell us how it plays.
- Optional: font_western.bin, the GameCube's Western system font. It lives in the
  console's IPL ROM, not on the disc; Dolphin keeps the copy you dump in its GC folder,
  and the game finds it there by itself. Without it, the game uses a free look-alike
  built in.

Install
-------
1. Drag Skies Eternal onto the Applications folder in this window.
2. Open it from Applications. The first time, macOS stops it, because the app is not
   notarized by Apple (that needs a paid developer account in a real name):
   - macOS 15 Sequoia and later: macOS says it was not opened. Press Done, then open
     System Settings > Privacy & Security, scroll down to "Skies Eternal was blocked",
     press Open Anyway and confirm with your password.
   - macOS 13 and 14: Control-click (or right-click) Skies Eternal in Applications,
     choose Open, then Open again.
   You only do this once. Or, in Terminal:
     xattr -dr com.apple.quarantine "/Applications/Skies Eternal.app"

The first time, the launcher opens: point it at your disc (and the font, if you have
it) with its file buttons, choose your options and press Set Sail!. It remembers everything for next time.
The first start also builds the game's shaders, which takes a moment ("The crew is
caulking the hull").

The launcher also finds the disc (and the font) by itself if you put them in the game's
own folder (see "Where things are").

The Dreamcast soundtrack (optional)
-----------------------------------
If you own the Dreamcast Skies of Arcadia, the game can play its soundtrack in place of
the GameCube's. Put your disc images (.chd, or each .gdi with its tracks in a folder) in
the game's own folder or beside your GameCube disc, open the launcher's Sound section and
press Import the Dreamcast music. It plays every song through the Dreamcast's own sound
driver once, which takes a while (the progress bar says how long), and keeps the
recordings in the game's folder.

Controls
--------
Any controller macOS knows (Xbox, PlayStation, Switch Pro, 8BitDo and others) maps as a
GameCube pad by position: A, B, X, Y are the face buttons (the bottom one is A), the
triggers are L and R, the right shoulder button is Z, and Menu/Options is Start.

Without a controller, the keyboard follows Dolphin's default layout: arrows move, X Z C S
are A B X Y, D is Z, Q and W are L and R, Return is Start.

- Back to the launcher: if you turned "Open this launcher every time" off, hold Shift
  (or a controller's Select/View button) while the game starts.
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
~/Library/Application Support/Skies Eternal/
    launcher.ini          the launcher's settings
    USA/Card A/           the memory card: one .gci file per save, the same files Dolphin
                          uses, so saves copy either way
    scripts/              the enemy scripts and mods

To get there, choose Go > Go to Folder in the Finder and paste the path above. Deleting
this folder resets the game to a fresh start (and deletes your saves).

Community
---------
Questions, mods, bug reports, or just to say hello: the Skies Eternal Discord,
https://discord.gg/zcEmHNqPjn (the launcher's Join us on Discord button opens it too).

Licences
--------
The licences of the libraries and typefaces built into the game are in Licenses/ (and
inside the app, in Contents/Resources/Licenses).

dcaudio, the program that imports the Dreamcast soundtrack, is separate from the game and
is free software under the GNU General Public License version 3 (Licenses/dcaudio-GPLv3.txt),
because it uses Highly Theoretical, Neill Corlett's Dreamcast sound emulator. Its source
is dcaudio-source.tar.gz, beside it.

Skies Eternal is an unofficial fan project, not affiliated with or endorsed by SEGA or
Nintendo. Skies of Arcadia is a trademark of SEGA.
