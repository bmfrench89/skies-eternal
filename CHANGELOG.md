# What's new in Skies Eternal

Each release's notes, newest first. The launcher's What's new section shows this file, and a release's notes on GitHub start from its section here.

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
