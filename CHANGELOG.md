# What's new in Skies Eternal

Each release's notes, newest first. The launcher's What's new section shows this file, and a release's notes on GitHub start from its section here.

## 1.4.3 (2026-12-17)

- **Smoother 60 fps in busy scenes on Android.** On handhelds with a Snapdragon 8 Gen 2, such as the AYN Thor and Odin 2, motion at 60 stuttered in heavy scenes like the inside of Alfonso's ship, even while standing still on one line of dialogue. Every frame reached the screen on time, but the in-between frames showed the scene a little too far along, so movement stepped long, short, long, short. Each in-between frame now shows the scene where the screen shows it. And when a device can't make the in-between frames in time, smooth motion now steps down to a rate it can keep, rather than showing fewer frames unevenly.
- **No more pause when the intro's logo appears.** The new logo's artwork is now prepared in the background while the game boots, instead of all at once on the logo's first frame, which froze the picture for about half a second on handhelds.
- **The system bars hide again when you come back to the game on Android.** After the file picker, the notification shade or Recents, the game asks Android once more to hide the status and navigation bars. A player on an AYN Thor started from the Cocoon frontend saw the bars stay over the game; if they still stay on your device, the game writes what it found to system-bars.txt in its folder, and attaching that file to a GitHub issue tells us why.
- **The same maths on every system.** The game's sines, cosines and rotations now come from its own maths library, the one the GameCube ran, instead of each system's. A difference in the last digit could set a long session on another path on one system than on another; now every build works them out alike.

## 1.4.2 (2026-12-17)

- **Android draws each scene on time from the first run.** A new install had none of the game's shaders ready, so the first time through each scene some things appeared late, such as the fortress searchlights in the opening. The APK now carries a starter shader cache, the list of nearly 5,900 ways the game draws, and the launcher prepares them in the background the first time it opens (its footer counts them down; about a minute on an AYN Odin 3). On a fresh install the opening then draws everything on time.
- **Fewer draws is on by default on Android.** It merges the game's thousands of small draws into a few hundred, which a handheld's graphics chip needs for smooth motion above 30: without it, a player on an AYN Thor had stutter and crackling sound at 60. The game itself now turns it on, so games started from RecompLauncher get it too. You can still turn it off under Graphics, and the launcher then marks it recommended.
- **The opening keeps its timing with the Dreamcast soundtrack.** The new game's opening scene is cut to the GameCube's music, and the Dreamcast's version of the song plays a little faster: by the end of the scene it ran nearly two seconds ahead. The Dreamcast music import now plays that song at the GameCube's tempo, still with the Dreamcast's own instruments, and it keeps to the scene within a few hundredths of a second. **If you imported the Dreamcast music before, import it again** (Sound > Dreamcast soundtrack) to get the retimed song; the launcher reminds you under that row. Or turn on Sound > GameCube music for the opening, new in this version, to hear the GameCube's song in that scene instead.

## 1.4.1 (2026-12-16)

- **Quick doors keep the music at its own speed.** Going through a door or an exit with Quick doors on now speeds up only the game, the way fast-forward does: the music no longer plays twice as fast and high-pitched. Quick doors also works in every game started from the launcher now, where before it did nothing outside the developers' paced mode, and it can go 3x or 4x as well as 2x.
- **Hard Mode's enemies stay in their own part of the world map.** Hard Mode gives one region of the world map new groups of enemies for its random battles, and the game used them in nearly every region. The other regions have their own battles again. The game updates your copy of the mod by itself.
- **A rare freeze is gone.** The game could stop for good when a ship or a character appeared, because the original game reads past the end of some models and only luck makes it stop.

## 1.4.0 (2026-12-15)

- **Gilder has his cigar back.** On the Dreamcast, Gilder smoked when you first met him. The GameCube version cut the cigar, its smoke and the moment he draws on it, but left it all on the disc. His parrot had one too, and gets a new one in its beak. Turn on Gilder's cigar under Graphics to see the scene as it was. You don't need a Dreamcast disc.
- **The Dreamcast's original textures.** If you own the Dreamcast game, Graphics > Dreamcast textures reads your discs and brings back the pictures the GameCube version painted over: Vigoro's bare chest, Belleza's dancer's costume, the wine and spirits, and the faces of those who had been drinking them. They show over a texture pack too.
- **Sharper battle effects.** The same import brings nearly 4,000 textures that the GameCube version shrank, most of them spells and other battle effects, in their full Dreamcast size. A texture pack's own pictures come first where it has them.

## 1.3.0 (2026-12-15)

- **Windows now needs a processor from about 2013 or later.** The Windows version now does its sums exactly as the Mac and Steam Deck versions do, where before tiny rounding differences could add up over a long session. It takes a processor with AVX2 and FMA: Intel Core from the 4th generation on, or any AMD Ryzen. Some Pentium and Celeron PCs sold after 2013 lack them. On an older PC the game says so and closes; 1.2.0 still runs there.
- **No more tearing in full screen on the Mac.** Fast camera pans, such as the opening's cutscenes, could show a horizontal line flickering across the picture. The game now waits for the display before showing each frame.
- **Lighter on the processor.** The way the game hands each frame's drawing to the graphics side was reworked: for the same stretch of play, an AYN Odin 3 now spends 42% fewer processor cycles and a Steam Deck 31% less processor time, and a Mac about a third less.
- **No more slowdown at 60 fps after the Draco.** With smooth motion at 60 or more, the game could slow nearly to a stop in the scenes after the ship battle against the Draco. Versions 1.0 to 1.2 had this too.
- **Faster fast-forward on the Steam Deck and Linux.** While fast-forwarding, the game now works out the next frame while the last one is still being prepared for drawing, instead of waiting for it. On a Steam Deck at 10 W the opening runs flat out in about 18% less time. The Mac does it too, though there the difference is too small to measure.
- **Menus in French, German and Spanish.** Menus, items, magic, shops, the battle's messages, the journal, the wanted list and the save screen now come from the European disc in the language you choose, where 1.2.0 showed only the dialogue in it. The signs the European font could not draw are right too: the shop's "×" showed as "~", and the "? ? ?" of what you have not found yet as "H H H".
- **Words in pictures follow the text language.** With French, German, Spanish or Japanese text, the title menu, the battle command ring, the party window, the field menu, the save and shop screens and the ship battle gauges now show that language's own artwork from its disc, as the European and Japanese releases do, where before they stayed English. So do the enemies' name tags in battle: 軍艦兵 in Japanese, and the European release's own names ("Ferratus" for "Soldier") in French, German and Spanish. The same goes for the ships' names in a ship battle, the world map's region names and the ending's last card, and in Japanese for the captions that introduce a character or a ship and the text that opens the title's demonstration.
- **More of the Japanese text.** The battle's banners ("Attack", "Critical Hit"), the results screen, the world map's place names, the ship's menu, treasure chests and several descriptions are now in Japanese, and two ship battle messages no longer start mid-sentence. The ending's closing verses, which were cut off and too large, are drawn whole.
- **Fixes for the European disc and Japanese text.** The game-over screen no longer crashes in French, German or Spanish. Playing from the European disc alone, opening the field menu no longer crashes, and it shows the party's level, HP and MP again. With Japanese text, Continue finds your saves again (it looked for the Japanese game's save name). Also from the European disc alone, text that was blank is back: the ship equipment list's "Cannot Change Equipment", "New file" in the save list, the crew list's question marks and the disc-error messages. In French, "Niv" no longer covers the level's first digit on the results screen.
- **Change Crew no longer crashes.** Picking a crew post on the field menu's Change Crew page stopped the game, in every language.
- **Safer ship battles.** The commands that place a ship battle's camera passed on only part of an address in the Windows and Linux builds, which could close the game, and two other memory errors as a battle starts are gone, as are four as a ship battle ends.
- **The journal shows every entry you have written.** Its list could show "? ? ?" for some of them, a different few in each save.
- **The dialogue log reads Japanese.** With Japanese text, the log now shows the lines in Japanese, kana and kanji, with who said each, in a rounded Japanese typeface (M PLUS Rounded 1c) that sits beside the launcher's Fredoka.

## 1.2.0 (2026-12-14)

- **French, German and Spanish.** Choose a European disc in Disc & Setup, or play from the European disc alone, and Text language offers French, German and Spanish: the field dialogue comes from that disc, and the menus stay English for now. European discs are new to the port, so we're looking for testers: please tell us how yours plays.
- **Japanese text and voices.** Choose the Japanese disc (Eternal Arcadia Legends) in Disc & Setup, then pick Japanese under Text language for the dialogue, menus, items and battle messages, or Japanese under Sound > Voices for the original Japanese cast. Text and voices are separate settings, so you can mix them however you like. The game still runs from your US disc.
- **Skip spells with Start.** A new Gameplay option, off until you turn it on. Press Start during a party member's spell or item, or an enemy's spell or special, and it plays out fast behind a dark screen; Start again skips the rest, and the screen says "Skipping" while it does. In a ship battle, Start resolves the rest of the turn. Nothing is cut, so every hit, drop and roll comes out as if you'd watched.
- **Two difficulty mods come with the game.** Taikocuya's Hard Mode 1.0 (https://github.com/Taikocuya/SOALHM) and Maeson's rebalance, Skies of Arcadia Legends Maeson 1.51 (https://www.romhacking.net/hacks/2859/), converted to the port's Lua mods, are in the Mods section, off until you tick one. Each one's README credits its author and links the original. Maeson's hack also stops random battles while B is held: turn on the launcher's Gameplay option Hold B to avoid battles for that. The bundled mods double as worked examples for mod makers.
- **Modding docs on the website.** Everything about making mods, from enemy scripts to data tables and disc mods, is now at https://www.skieseternal.com/modding/
- **RecompLauncher and Quiver Launcher.** Both game launchers can install, update and start Skies Eternal from its releases: the downloads carry their setup file, their Play goes straight to the title with the settings you chose in either place, and the saves and mods live in the launcher's own folder for the game. There is a new Mac zip for them beside the disk image, and the debug downloads are renamed so the launchers never take one for the game.
- **Dialogue log (prototype).** Turn it on under Prototypes, then press Back (Select, View) or Backspace for the lines said so far, with who said each. Every save keeps its own log, so after a long break, loading a save shows what was said just before it. The tag that links a save to its log sits in bytes the game never reads, so saves still load in Dolphin. For now the log shows English, French, German and Spanish; with Japanese text it can't show the Japanese characters yet.
- **Live battles carry a warning.** The prototype has had no balance work yet, so some fights are far too easy or too hard; the launcher and the docs now say so.
- **Mods reach everything they edit.** A mod can change all 256 story-battle rows (only the first 72 before), bring data tables of its own, give one enemy its own AI without changing every enemy that shares its program, and give different stats to the same enemy in a story battle and on a field map. The scripts folder is converted again once, on the first run.
- **More for mods to change.** Bringing the difficulty mods over took new features, and every mod can use them:
  - **One copy of an enemy:** an enemy patch can change the copy in one field map, one battle file or one world-map area and leave its other copies alone.
  - **Descriptions:** a mod can rewrite item, spell, ship-spell and crew descriptions, so the text matches the changed numbers.
  - **New tables:** treasure chest contents, the music of story battles, and the unlock choices.
  - **Mod rules:** a few settings the game keeps in its code rather than its data (the power of Blue Rogues and Prophecy, how many of an item you can hold from a shop, how often random battles come) can be set in a mod's rules.lua. The docs list each one.
- **For mod makers:** tools/mods/disc_mod.py turns a disc mod's changed files into a Lua mod, writing only what the mod changes, including descriptions, per-place enemy patches and mod rules. Both bundled mods were made with it.
- **What's new in the launcher.** This list, in the launcher's new What's new section, which opens by itself the first time you start a new version. New versions are announced on https://www.skieseternal.com and the Discord; the launcher never goes online by itself.

## 1.1.0 (2026-12-11)

- **Windows fixes.** The black screen and the crash at the title on Windows are fixed, and so is the red tint. A crash now writes a report with the game's own function names.
- **No font to find.** A free stand-in for the console's font is built in, so the launcher's font row is optional.
- **Window or full screen** in the launcher, with F11 to switch, and the window opens where the system puts it, never larger than the screen.
- **Prototypes:** a PlayStation look (wobbly or steady) and Valkyria, a painterly sketch mode.
- **Quick Moonfish** feeds Maria's bird several Moonfish a round.
- Fixes for smooth motion (the diving ripple, the battle swirl, the fast-forward overlay) and for loading where you saved.

## 1.0.0 (2026-12-10)

- The first public release: Skies of Arcadia Legends on Windows, macOS, Linux, the Steam Deck and Android, from your own disc.
