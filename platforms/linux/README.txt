Skies Eternal @VERSION@ for Linux and the Steam Deck
=====================================================

A PC port of Skies of Arcadia Legends (GameCube). Nothing from the game is in this
download: you need your own copy of the disc.

You need
--------
- Your disc image of Skies of Arcadia Legends, US or European: .iso, .gcm, .rvz or .ciso.
  The European disc is new; tell us how it plays.
- Optional: font_western.bin, the GameCube's Western system font. It lives in the
  console's IPL ROM, not on the disc; Dolphin keeps the copy you dump in its GC folder.
  Without it, the game uses a free look-alike built in.
- A 64-bit PC from 2013 or later (the build uses AVX2 and FMA) with Vulkan, or a Steam
  Deck.

Install on a Steam Deck
-----------------------
1. Switch to Desktop Mode (Steam button > Power > Switch to Desktop).
2. Unpack this archive somewhere that stays put, for example ~/Applications. Open the
   SkiesEternal folder and double-click install-desktop-entry.sh, or run it in Konsole.
   It adds Skies Eternal to the applications menu.
3. Put the disc where the game looks for it, so you never need a file picker in Game Mode:
     ~/.local/share/Skies Eternal/          (the game's own folder), or
     beside the game in this folder, or
     ~/Emulation/roms/gc/ (EmuDeck's), on the Deck or the microSD card, as long as the
     file name has "Arcadia" in it.
   If you have font_western.bin, put it in ~/.local/share/Skies Eternal/ too (or leave it
   in Dolphin's GC folder, EmuDeck's or the Flatpak's, where the game finds it).
4. In Steam: Games > Add a Non-Steam Game to My Library, tick Skies Eternal, then
   Add Selected Programs.
5. Return to Game Mode and start Skies Eternal from your library.

The first time, the launcher opens: check the disc is found, choose your
options and press Set Sail!. The first start also builds the game's shaders, which takes a
moment ("The crew is caulking the hull").

On a Steam Deck the game starts full screen, widescreen is on, and the launcher is drawn
bigger for the 7-inch screen. You can also pick the disc (and the font, if you have it)
with the launcher's file buttons in Desktop Mode, once; Game Mode then remembers them.

The Dreamcast soundtrack (optional)
-----------------------------------
If you own the Dreamcast Skies of Arcadia, the game can play its soundtrack in place of
the GameCube's. Put your disc images (.chd, or each .gdi with its tracks in a folder) in
~/.local/share/Skies Eternal/ or EmuDeck's ~/Emulation/roms/dreamcast/ (named with
"Arcadia"), open the launcher's Sound section and press Import the Dreamcast music. It
plays every song through the Dreamcast's own sound driver once, which takes a while
(the progress bar says how long), and keeps the recordings in the game's folder.

Install on another Linux PC
---------------------------
Unpack the archive and run ./skies-eternal from the SkiesEternal folder, or run
./install-desktop-entry.sh to add it to your applications menu.

Controls
--------
The Deck's controls, or any controller SDL knows, map as a GameCube pad by position:
A, B, X, Y are the face buttons (the bottom one is A), the triggers are L and R, the
right shoulder button is Z, and the Menu button is Start.

- Back to the launcher: if you turned "Open this launcher every time" off, hold the View
  button (Select) while the game starts. On a keyboard, hold Shift.
- Save anywhere (if switched on): L + R + Z.
- Save states: F5 saves, F8 loads, and F6 or L + R + X shows all the slots. An update stops
  them loading, so keep saving in the game too.
- Automatic saves: every few minutes the game saves by itself. The states are in the
  Automatic column of the slots, the saves on Continue's Automatic page.
- Mouse camera, for looking around on foot and on the ship, Click to interact, and Mouse and
  touch battles: turn them on under Gameplay in the launcher.
- Cheats menu: L + R + Start.
- Quit: L + R + Start, then Quit game at the bottom of the menu.

Without a controller, the keyboard follows Dolphin's default layout: arrows move, X Z C S
are A B X Y, D is Z, Q and W are L and R, Return is Start.

Where things are
----------------
~/.local/share/Skies Eternal/
    launcher.ini          the launcher's settings
    USA/Card A/           the memory card: one .gci file per save, the same files Dolphin
                          uses, so saves copy either way
    scripts/              the enemy scripts and mods

Deleting this folder resets the game to a fresh start (and deletes your saves).

Starting it from a terminal prints its log. SKIES_HANDHELD=1 gives a desktop the Deck's
layout, and SKIES_HANDHELD=0 gives a docked Deck the desktop's.

Community
---------
Questions, mods, bug reports, or just to say hello: the Skies Eternal Discord,
https://discord.gg/zcEmHNqPjn (the launcher's Join us on Discord button opens it too).

Licences
--------
The licences of the libraries and typefaces built into the game are in licenses/.

dcaudio, the program that imports the Dreamcast soundtrack, is separate from the game and
is free software under the GNU General Public License version 3 (licenses/dcaudio-GPLv3.txt),
because it uses Highly Theoretical, Neill Corlett's Dreamcast sound emulator. Its source
is dcaudio-source.tar.gz, beside it.
