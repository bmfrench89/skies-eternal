# Command-line flags

Every flag `skies-eternal` takes, grouped by what it is for. `skies-eternal --help`
prints the same list with the longer usage notes; this page is the index, with a link to
each flag's own page where there is one. The source of truth is the usage text in
[src/app/main.c](../src/app/main.c): add a flag there and here together.

To play, Endymion runs `~/projects/skies-play/play.sh --save-anywhere`, which picks the
newest build and passes the play-session flags; add any flag below after it, or
`--launcher` to choose the rest in the launcher ([launcher.md](launcher.md)).

## The launcher

| Flag | What it does | Page |
| --- | --- | --- |
| (none) | Started without `--disc`, the game opens the launcher, which picks the disc, font and options and saves them. | [launcher.md](launcher.md) |
| `--launcher` | Opens the launcher even with `--disc`: the flags given show locked and the launcher adds the rest. | [launcher.md](launcher.md) |
| `--play` | Takes the launcher's saved settings without showing it, unless the disc won't open or Shift or a controller's Select is held: what a game launcher's Play passes. | [launchers.md](launchers.md) |
| `--launcher-record <file>` | Adds the flags the launcher chose to the end of the file's first line (play.sh's `argsN.txt`). | [launcher.md](launcher.md) |
| `--launcher-script <file>` | Opens the launcher and has it do the file's lines by itself: sections, settings, Watch, Set Sail, and checks. For tests; needs `RECOMPLAUNCHER_DATA=<folder>`. | [launcher.md](launcher.md#a-script) |
| `--no-launcher` | Without `--disc`, prints the usage instead of opening the launcher. | [launcher.md](launcher.md) |

`SKIES_HANDHELD=1` (or `0`) lays the launcher out as on a handheld and starts full screen
(or not), in place of what the game detects (Android, a Steam Deck: [steam-deck.md](steam-deck.md)).

## Required

Without the launcher:

| Flag | What it does |
| --- | --- |
| `--disc <path>` | Your disc image: `.iso`, `.gcm`, `.rvz` or `.ciso`. |
| `--font <font_western.bin>` | The GameCube's Western system font (from the console's IPL ROM, as Dolphin dumps it). Without it, the game looks for `font_western.bin` in the folder it starts from, then uses the free stand-in built in (Dolphin's, from Droid Sans: `assets/font`). A file that won't load as a font is logged and the stand-in used. |

## Language

Other languages come from the European disc, and other voices from the Japanese one, layered over the US one
([decision 0046](decisions/0046-language-from-a-second-disc.md)).

| Flag | What it does | Page |
| --- | --- | --- |
| `--language <code>` | `fr`, `es` or `de`: dialogue, menus and item text in French, Spanish or German, from the European disc; `ja`: Japanese dialogue, menus and item text from the Japanese disc (`--jp-disc`, decision 0048); `zh`: Chinese, from that disc with the fan translation on it (decision 0064). `en`, the default, is the US disc alone. Any other code is a language mod's ([modding/languages.md](modding/languages.md)). Without the European disc the game says so in the log and plays in English. | [language.md](language.md) |
| `--eu-disc <path>` | The European disc (Skies of Arcadia Legends, GEAP8P), any image `--disc` takes. Only read for a European `--language`; the game still runs from the US disc. | [language.md](language.md) |
| `--import-discs <dir>` | Copies what the port uses of the discs `--eu-disc` and `--jp-disc` name into `<dir>/european.skiesdisc` and `<dir>/japanese.skiesdisc`, checks the copies, then exits. Those files then go to `--eu-disc` and `--jp-disc` in place of the full images. | [language.md](language.md#importing-a-disc) |
| `--voices <en\|ja>` | `ja`: the Japanese cast's voices, from the Japanese disc (`--jp-disc`), whatever the text's language. `en`, the default, is the US disc's. Without the Japanese disc the game says so in the log and the English voices play. | [language.md](language.md#voices) |
| `--jp-disc <path>` | The Japanese disc (Eternal Arcadia Legends, GEAJ8P), any image `--disc` takes, for the Japanese voices and text. The game still runs from the US disc. | [language.md](language.md) |
| `--export-language <dir>` | Writes the disc's dialogue and menu text into `<dir>` as a language mod to translate (in `--language` `en`, `fr`, `es` or `de`) and exits. | [modding/languages.md](modding/languages.md) |
| `--check-language <file>` | With `--language <a mod's code>`: writes what the mod leaves in English and what does not fit, and exits. | [modding/languages.md](modding/languages.md) |
| `--share-language <dir>` | With `--language <a mod's code>`: writes a copy of the mod without the lines that are still the disc's, and exits. | [modding/languages.md](modding/languages.md) |
| `--check-language-scripts <file>` | With `--language ja` (or a language mod's code): puts every field script through the Japanese text splice, writes one line per script (whether it plays in Japanese, messages and inline texts spliced, messages kept) and exits. | [language.md](language.md#japanese) |

## Graphics

All of these are off by default; with none of them, the game draws as the console does.

| Flag | What it does | Page |
| --- | --- | --- |
| `--cel-shade[=lines\|bands]` | A cartoon look: ink outlines round models and along creases, and light in flat bands. `=lines` or `=bands` turns on one half. | [cel-shading.md](cel-shading.md) |
| `--bloom[=subtle\|dreamy]` | A glow round the 3D scene's bright, colourful parts (Moon Stones, spells, lamps, fire). Menus and text never glow. | [bloom.md](bloom.md) |
| `--anisotropy <n>` | Anisotropic filtering, 2, 4, 8 or 16, for the 3D world's linear-filtered textures; menus, text and the HUD keep the game's filtering. | [graphics-options.md](graphics-options.md) |
| `--texture-filter sharp\|smooth` | The 3D world's texture filtering: `sharp` samples every texture nearest (crisp pixels), `smooth` every one linear. Menus, text and the HUD keep the game's. | [graphics-options.md](graphics-options.md) |
| `--msaa 4` | 4x multisample anti-aliasing. Off (with a log line) while cel shading's ink (`--cel-shade`, `=lines`), `--valkyria`, `--god-rays` or `--real-clouds` is on, which read aurora's single-sampled normal buffer. | [graphics-options.md](graphics-options.md) |
| `--soften` | The GameCube's own softening: each line of the finished picture, menus and text included, blended with the ones above and below it, as the console's copy to the screen does. | [graphics-options.md](graphics-options.md) |
| `--resolution <n>` | Draws the picture at n (1 to 8) times the GameCube's 480 lines at the window's shape, then box-filters it to the window. Default: the window's own size. | [graphics-options.md](graphics-options.md) |
| `--renderer <name>` | aurora's graphics API: `auto`, `metal`, `d3d12`, `d3d11`, `vulkan`, `opengl`, `opengles`. A start that never shows 30 frames sets the next start back to `auto` (`renderer_starting.txt` in the port's folder). | [graphics-options.md](graphics-options.md) |
| `--vsync`, `--no-vsync` | Wait, or don't, for the display's refresh before showing a picture. On by default on the Mac, off elsewhere; `--fast` never waits. | [graphics-options.md](graphics-options.md) |
| `--no-display-sync` | Keeps the console's 59.94 fields a second. By default, where the system times its display's refreshes (Android, the Mac, Windows) and a whole number of them fits a tick within 0.5%, the game ticks on them (0.17% faster on a 60 Hz screen, the sound with it), so no picture is held a refresh longer every ten seconds. `SKIES_DISPLAY_SYNC` holds its tunables. | [display-sync.md](display-sync.md) |
| `--show-fps` | A small pictures-a-second counter in the top-left corner (not in `--background` runs). | [graphics-options.md](graphics-options.md) |
| `--bump-map[=subtle\|strong\|shiny,...]` | Relief on surfaces: panels, rivets and grooves painted into a texture catch the light. Combine options with commas. | [bump-mapping.md](bump-mapping.md) |
| `--textures <dir>` | Loads a texture pack: PNG or DDS files named as Dolphin names custom textures (`tex1_...`), such as a compressed copy made by `tools/textures/compress.py`. | [texture-packs.md](texture-packs.md) |
| `--dreamcast-textures <dir>` | Draws the Dreamcast's own textures from a folder the import made: the originals of pictures Legends painted over, above a texture pack's, and below it full-size copies of ones the GameCube shrank, and the faces and intro clouds its compression blurred. | [restorations.md](restorations.md) |
| `--dreamcast-textures-use <list>` | With `--dreamcast-textures`: only these kinds, a comma list of `originals`, `full-size`, `faces` and `clouds`. | [restorations.md](restorations.md) |
| `--no-dreamcast-faces` | With `--dreamcast-textures`: leaves out the Dreamcast's faces. | [restorations.md](restorations.md) |
| `--no-dreamcast-clouds` | With `--dreamcast-textures`: leaves out the Dreamcast's intro clouds. | [restorations.md](restorations.md) |
| `--import-dreamcast-textures <dir>` | Makes that folder from `--disc` and the player's Dreamcast discs, then exits. | [restorations.md](restorations.md) |
| `--dreamcast-disc <path>` | With `--import-dreamcast-textures`: a Dreamcast disc, `.chd` or `.gdi`. Given once for each disc. | [restorations.md](restorations.md) |
| `--no-texture-mips` | With `--textures`: leaves the pack's PNGs at one level instead of building their mip chains as they load (they shimmer when drawn small). | [texture-packs.md](texture-packs.md) |
| `--day-night[=<minutes>]` | Day and night on the world map: the sky, fog, clouds and light follow a clock run from play time through dawn, day, dusk and night (a 24-minute day by default). Looks only. `SKIES_DAY_NIGHT=hold=dusk` holds a look; the tunables are in the design doc. | |
| `--ship-traffic[=light\|normal\|busy]` | Prototype. More ships in the world map's sky, sailing lanes between ports. Looks only. `SKIES_SHIP_TRAFFIC=log` lists those in sight every 10 seconds, `SKIES_SHIP_TRAFFIC=lanes=<file>` tries another lane file (`tools/traffic/plan_lanes.py` lays them), `SKIES_SHIP_TRAFFIC=scale=<n>` other sizes (0.5 to 4). | |
| `--real-clouds` | Prototype. Raymarched volumetric clouds in place of the game's painted sky: a sea of cloud below and cumulus above, fixed in the world, on the world map and in the fields (tuned for the Dark Rift too). Lit by the god rays' sun. `SKIES_REAL_CLOUDS` holds the tunables. | [real-clouds.md](real-clouds.md) |
| `--weather[=drift\|storm\|rain\|snow]` | Prototype. Storms with lightning in the real clouds, which it turns on, and rain under them: adrift over the world map, or everywhere with `=storm` or `=rain`; `=snow` has it snow everywhere. Looks only: no wind, no change to battles. `SKIES_WEATHER` holds the tunables. | [weather.md](weather.md) |
| `--storms <often\|sometimes\|rarely>` | How often `--weather`'s storms adrift come, on foot and on the world map: `often` (the default), `sometimes` (half as much rain) or `rarely` (a quarter). | [weather.md](weather.md) |
| `--rocks[=<name>=<value>,...]` | Prototype. Solid, craggy stones in the world map's rock fields in place of the game's plain boulders and flat pictures; the ship bursts a way through them that closes behind it. Looks only. `--weather` turns it on too. The names are the tunables (`hole=0`: the ship parts nothing). | [rocks.md](rocks.md) |
| `--no-rocks` | Leaves the game's own rocks, with `--weather` too. | [rocks.md](rocks.md) |
| `--god-rays[=sun\|storm\|light]` | Prototype. Light shafts from a low sun behind the clouds (`=storm`: darker and harder; `=light`: faint shafts from the scene's own light). `SKIES_GOD_RAYS` holds the tunables. | [god-rays.md](god-rays.md) |
| `--fps <n>` | Prototype. Shows n pictures a second (60, 90, 120, 144) where the game draws 30: each game tick is drawn again between ticks with the camera and models moved part of the way. Looks only. Works with `--fast --pace` (play.sh). Works with `--bloom` and `--cel-shade`; off with `--fast` without `--pace`; `SKIES_FPS` holds the tunables. | [fps.md](fps.md) (caveats), the development notes |
| `--fps-lead <n>` | Prototype. `--fps` with the pictures ahead of the tick instead of behind it: each tick is shown as soon as it is drawn, then the camera and models carry on as they were moving, which removes `--fps`'s tick (33 ms) of delay. Something that stops or turns sharply overshoots for one tick; colours and fades keep `--fps`'s timing. `SKIES_FPS=lead=0..1` sets how far ahead (default 1). Not with `--fps`. | [fps.md](fps.md#--fps-lead-pictures-ahead-of-the-tick), the development notes |
| `--quick-controls` | Prototype. With `--fps` or `--fps-lead`: the world map's ship, Vyse on foot and the camera behind them answer the stick between the game's ticks. The cheats menu's Tools page turns it off and on while playing. Looks only: the game plays the same. | [fps.md](fps.md#--quick-controls-the-stick-between-ticks), the development notes |
| `--fps display` | `--fps` at the display's refresh rate: the pictures a tick are the refresh over 29.97 (rounded down, within 5%), 2 to 16. | [fps.md](fps.md), [graphics-options.md](graphics-options.md) |
| `--widescreen` | Fills a wide window: the 3D scene shows more at the sides, the in-game HUD (battle, ship battle, the field minimap, the world map's gauges) and the menus' side panels (save and load, the shop, the battle results, the title's copyright line) move to the window's edges, and screen-wide fills, fades and parchment stretch across. Opens the window at 16:9; resize it to any shape wider than 4:3. | [widescreen.md](widescreen.md) |
| `--hud-aspect <w:h>` | With `--widescreen`: the HUD and panels stop at the sides of a centred area of that shape (a number such as `2.33` works too) when the window is wider; default `21:9`, so 16:9 and 21:9 pin to the window's edges and 32:9 to its middle 21:9. `full` lets them reach any window's edges; `4:3` keeps them centred. | [widescreen.md](widescreen.md) |
| `--no-letterbox` | With `--widescreen`: leaves out the black bars a cutscene draws over the top and bottom of the picture (the attract intro's), so the picture fills the window. | [graphics-options.md](graphics-options.md) |
| `--fullscreen` | Starts full screen: SDL's borderless kind, at the display's own resolution. F11 swaps between a window and full screen during play. | |
| `--windowed` | Starts in a window, on a handheld too (a Steam Deck otherwise starts full screen). | |
| `--window-size <w>x<h>` | Opens the window at that size (for checking an aspect such as 21:9 unattended). Without `--widescreen`, a size that isn't 4:3 shows the 4:3 picture with black bars (captures are the 4:3 picture alone). | [widescreen.md](widescreen.md) |
| `--lip-sync <dir>` | Mouths open and close while a line types out (the console never moves a mouth), from open-mouth face paintings in `<dir>` made by `tools/textures/mouths.py`. A face without one stays still. | [lip-sync.md](lip-sync.md) |
| `--legacy-title-logo` | The original *Skies of Arcadia Legends* logo on the title screen instead of the *Eternal* one. | [title-logo.md](title-logo.md) |
| `--title-logo-scale <f>` | The *Eternal* title logo's size against the Legends logo's frame, about its centre (0.25 to 1.5; default 0.75). | [title-logo.md](title-logo.md) |

## Saves and play

| Flag | What it does | Page |
| --- | --- | --- |
| `--card-dir <dir>` | Keeps memory card A as a GCI folder at `<dir>/USA/Card A` (Dolphin's layout) instead of the per-user folder. | [saves.md](saves.md) |
| `--scene <id>` | Plays one of the story's cutscenes from a cleared game, then ends (or goes back to the launcher). No save is read or written. An unknown id lists them. | [cutscene-viewer.md](cutscene-viewer.md) |
| `--save-anywhere` | L + R + Z on controller 1 opens the save menu wherever the field menu could open. | [saves.md](saves.md) |
| `--companion` | On an Android handheld with two screens, the bottom one shows the map or the world chart, the party, the items, a journal, and in battle both sides. Nothing without a built-in second screen. | [companion.md](companion.md) |
| `--start-scene <me###x>` | Starts a new game straight in that scene of the field, with Vyse in the party and no logos, demo, title or menus. For trying a map or a script out. | [start-scene.md](start-scene.md) |
| `--load-where-saved` | A loaded save puts the player back where he saved (map, spot, facing, camera and the scene's colour) instead of where the scene puts him after a load, most often its save point. | [saves.md](saves.md#load-where-saved) |
| `--save-files` | The save and Continue screens skip the memory card question; L and R turn pages of seven, 98 saves in the same folder. | [saves.md](saves.md) |
| `--auto-save` | Every few minutes, when nobody is steering, saves a state in one of three slots of their own and (with `--save-files`) a save on Continue's Automatic page. Never touches the player's own. | [saves.md](saves.md#automatic-saves) |
| `--import-card <file>` | Copies the Skies saves on a Dolphin card image (`.raw`, `.gcp`) or a `.gci` into the card folder as the game starts, each into a free file, never over one. | [saves.md](saves.md) |
| `--no-encounters` | Starts with random battles off on foot and on the world map. L + R + Start opens the cheats menu that turns them back on. | |
| `--encounters-from <frame>` | Turns random battles on at that frame (for a soak test). | |
| `--encounter-rate <r>[,<r>]` | Random battles r times as often for the same distance (0.25 to 4, in quarters); a second value after a comma is the world map's. 1 by default. | [cheats.md](cheats.md#rates) |
| `--exp-rate <r>`, `--gold-rate <r>`, `--magic-exp-rate <r>` | What a won battle gives, on foot and ship to ship (magic experience on foot only): off, or 0.25 to 4. 1 by default. | [cheats.md](cheats.md#rates) |
| `--hold-b-skips-battles` | No random battle starts while B is held on controller 1. | [cheats.md](cheats.md#rates) |
| `--easy-battles` | The party stays at full HP and enemies at 1 HP (in a ship battle, the party's hull and spirit full, the enemy's hull at 1). | |
| `--invincible` | Only the party stays at full HP. | |
| `--invincible-from <frame>` | `--easy-battles` until that frame, then `--invincible`. | |
| `--easy-until <frame>` | `--easy-battles` until that frame, then no cheat: a replay wins its battles up to there, and the battles after it play as the game does (HP drops show). | [live-battles.md](live-battles.md) |
| `--sparring-from <frame>` | `--easy-battles` until that frame, then the party stays at 9999 HP (so no hit knocks a member out) and the enemies at full HP, so a battle never ends. | |
| `--sturdy-from <frame>` | `--easy-battles` until that frame, then the party stays at 9999 HP (maximum too) and the enemies are left alone, so a boss loses HP through its phases while nobody in the party is knocked out. `oracle.py replay --sturdy-from` does the same in Dolphin (with `--seeds`: it spares an instant knock-out at a breakpoint, [cheats.md](cheats.md)); `--invincible-from` can't, since it only writes HP back from outside. | [game/soltis-and-the-end.md](game/soltis-and-the-end.md) |
| `--live-battles` | Prototype. Battles play in real time: the leader moves with the stick, strikes with A, guards with R and opens the command ring with X while battle time crawls; enemies wind up and act when their readiness fills. `SKIES_LIVE` holds the tunables; `SKIES_LIVE=hud=1` keeps the SP gauge and the leader's status box on screen through actions, `hud=2` all four boxes. | [live-battles.md](live-battles.md) |
| `--new-game-plus` | Beta. A third line on the title, New Game+: the story from its start with the levels, gear, items and gold of a save made in Soltis, against enemies as strong as the party. | [new-game-plus.md](new-game-plus.md) |
| `--cheat <file>` | Memory writes as Dolphin's `write_memory` or an Action Replay code makes them, one per line. | [cheats.md](cheats.md) |
| `--battle-buttons` | Each command of a battle has its own button, shown with its name on the command wheel: A Attack (what the wheel shows), B Guard, X Items, Y Magic, Z S-Move, the D-pad's up Focus, down Run, left back a member, right the weapon's colour, Start the status window. A ship battle's the same (Z the special cannon, right the crew's commands), and on its turn grid the D-pad's left, down, up, right place the command in round 1, 2, 3, 4 (left, down, right in a party of three). Off by default. | [controls.md](controls.md#battle-buttons) |
| `--battle-bar` | Battles get a layout for the mouse and touch. On foot: the whole field in view, the commands as tiles along the bottom beside the party (keys 1 to 7), one scrolling list for magic, S-moves and items, and an enemy attacked by clicking it. Between ships: a card for each gun and tiles for the rest, clicked or dragged onto a round of the turn grid (keys 1 to 0). The right button, Esc or the Back tile goes back. A controller, or a key that stands for one, brings the wheel back; the mouse or a finger brings the bar. Not in live battles or Japanese. Off by default. | [controls.md](controls.md#the-battle-bar) |
| `--battle-bar-theme <brass\|chart\|moonlit\|plain>` | What `--battle-bar` is made of: an airship's brass and blue steel (the default), parchment on dark wood, night-blue glass with silver moons, or plain panels. | [controls.md](controls.md#the-battle-bars-look) |
| `--battle-bar-place <auto\|bottom\|sides>` | Where `--battle-bar` has the commands in battles on foot: `sides` puts the party at the left and the commands at the right of a wide picture, so the fight shows from top to bottom; `bottom` is the bar; `auto` (the default) is `sides` for a finger on a screen as wide as a phone's. | [controls.md](controls.md#the-battle-bar) |
| `--auto-dialogue <slow\|normal\|fast\|fixed\|off>` | Advances completed pages while leaving choices to you. Longer pages get more time, or pick `fixed` for three seconds. F7 or a click of the left stick pauses and resumes during dialogue. Off by default. | [auto-dialogue.md](auto-dialogue.md) |
| `--quick-ladders` | Climbs ladders and ropes twice as fast. Every rung ends where the console's does, so Vyse gets on and off at the same spots. Off by default (recorded sessions replay as played). | [quick-move.md](quick-move.md) |
| `--quick-doors[=<2\|3\|4>]` | Fast-forwards a door or an exit the player starts (an A press at a door, walking into an exit): the game's own frames, unchanged, play twice as fast in real time (or 3 or 4 times), as fast-forward plays them (the music and sound keep their tempo and pitch), until the player has control again or the next area has loaded. Under `--fast` without `--pace` it does nothing. A message, a door that turns out locked and every door a cutscene opens play at the console's speed. `--record-pad` notes each door's change of speed, so a session replays the same with it on or off. | [quick-move.md](quick-move.md) |
| `--quick-diving` | Walks as fast in the diving suit (Mt. Kazai's flooded halls) as out of it, his steps sped up to match. Off by default. | [quick-move.md](quick-move.md) |
| `--quick-moonfish` | At Doc's, one feeding gives Maria's bird every Moonfish you carry, up to its next change of form or story scene, in place of one fish a round. Every fish still counts and still brings its gift. Off by default. | [quick-move.md](quick-move.md) |
| `--cigar` | Gilder smokes a cigar when Vyse first meets him, as on the Dreamcast, and his parrot, Dyne, a man in Nasrad and two merchants have theirs. Off without the launcher, whose switch starts on. | [restorations.md](restorations.md) |
| `--dreamcast-dancer` | The trousers of the costume Belleza dances in are see-through, as on the Dreamcast. Off without the launcher, whose switch starts on. | [restorations.md](restorations.md) |
| `--dreamcast-scenes` | The blood on Ramirez's hand before the last battle, and the greeting of the Nasr merchant in his shop ("Salaam!", with its gesture), as on the Dreamcast. Off without the launcher, whose switch starts on. | [restorations.md](restorations.md) |
| `--dreamcast-victory-pose` | With `--dreamcast-textures`, from an import of the Japanese Dreamcast discs: in about half the battles won with someone hurt, Gilder's victory pose is the Dreamcast's, lighting a cigar, and in the others Legends' with his parrot. | [restorations.md](restorations.md) |
| `--victory-pose <cigar\|parrot>` | With `--dreamcast-victory-pose`: the one or the other in every battle, for a test. | [restorations.md](restorations.md) |
| `--dreamcast-fog` | Scenes whose fog Legends turns off are fogged as on the Dreamcast, where GX can match it: the opening's night flight over the clouds, burning Nasr at night, Alfonso's escape and the Black Spell pirates among them. Off without the launcher, whose switch starts on. | [restorations.md](restorations.md) |
| `--fast-forward <2\|3\|4>` | While L1 (LB) on a controller or Tab on the keyboard is held, the game runs that many times as fast, anywhere; it is back to the console's speed the moment it is let go. Every tick runs as at normal speed (only the time between them shrinks) and the sound keeps real time: the music's tempo and pitch are unchanged. Off by default. | [fast-forward.md](fast-forward.md) |
| `--battle-speed <2\|3\|4>` | Battles and ship battles run that many times as fast, the same way; clicking the right stick or pressing the `` ` `` key turns it off and on during play. Off by default. | [fast-forward.md](fast-forward.md) |
| `--dialogue-log` | Keeps the dialog box's lines: Back (Select, View) on a controller or Backspace on the keyboard opens them over the game, with who said each. Up and Down scroll, L and R turn a page, B closes it. While it is open the game sees the controller released. Off by default. | [dialogue-log.md](dialogue-log.md) |
| `--no-save-states` | Turns save states off: F5 and F8 (the quick slot), and F6 or L + R + X (the slots). On by default. | [save-states.md](save-states.md) |
| `--touch-controls <auto\|on\|off>` | Draws a GameCube pad over the game for a touch screen: the stick and D-pad on the left, A, B, X and Y on the right, L, R and Z at the top, Start at the bottom. `auto` (Android's default) shows it when the game starts with no controller, hides it once a controller or the keyboard is used and brings it back at a touch; `on` always shows it; `off` (the desktop's default) never does. | [controls.md](controls.md#touch-controls) |
| `--touch-size <small\|medium\|large>` | The touch controls' size (0.85, 1 or 1.15 times). Medium by default. | [controls.md](controls.md#touch-controls) |
| `--touch-style <gamecube\|diamond>` | The touch controls' face buttons: the GameCube's arrangement (the default), or a diamond with A at the bottom, B left, X right and Y on top. The launcher's Arrange... moves them (`touch_layout.txt`). | [controls.md](controls.md#touch-controls) |
| `--touch-opacity <percent>` | How much the touch controls show over the game, 10 to 100. 60 by default. | [controls.md](controls.md#touch-controls) |
| `--camera-control[=inverted]` | On foot, the right stick's up and down tilts the follow camera and the D-pad's up and down zooms it (half to 1.6 times the area's distance), so the D-pad no longer walks Vyse there; L + R puts both back. `=inverted` tilts the other way. Fixed and rail cameras are unchanged. Off by default. | [camera-control.md](camera-control.md) |
| `--click-to-interact` | The pointer stays on the screen and clicks play the game: a left click does what A does on foot, on the ship and in conversations, and picks the line it is on at a choice, in the field menu, shops, the save menu and the title; a right click goes back in menus, and the wheel moves the cursor. The right button held turns the camera, on foot and round the ship. Off by default. | [controls.md](controls.md#a-click) |
| `--mouse-camera[=inverted]` | On foot, the mouse turns the follow camera round Vyse and tilts it; on the world map it looks round the ship. The pointer is held in the window meanwhile; menus, messages, battles and losing the window let it go. A left click does what A does on foot, on the ship and in conversations, where it picks the line of a choice it is made on; in the field menu, shops, the save menu and the title it picks the line it is on, a right click goes back and the wheel moves the cursor ([controls.md](controls.md#a-click)). `=inverted` tilts the other way. Off by default. | [camera-control.md](camera-control.md#the-mouse) |
| `--mouse-sensitivity <percent>` | How far the mouse camera turns, 10 to 500: a tenth of a degree a count at 100, the default. | [camera-control.md](camera-control.md#the-mouse) |
| `--retail-card-pacing` | Runs the save menu's card work one step a frame, as retail does, for frame-for-frame comparisons with Dolphin. | [saves.md](saves.md) |

## Audio

| Flag | What it does | Page |
| --- | --- | --- |
| `--music-volume <percent>` | How loud the music is, 0 to 100: the GameCube's or `--dreamcast-music`'s. | [audio.md](audio.md) |
| `--effects-volume <percent>` | The same for everything else: effects and voices. | [audio.md](audio.md) |
| `--mute` | Plays nothing. | [audio.md](audio.md) |
| `--dreamcast-music <dir>` | Plays the Dreamcast soundtrack (rendered from your own discs by `tools/dcaudio`) wherever `<dir>` has the song. | [audio.md](audio.md) |
| `--sound-test <song[:variant]>` | Plays a song from the disc's `/sound` folder once the title screen is up (a MusyX bank such as `m0231`, or a stream such as `m02`). | [audio.md](audio.md) |
| `--dump-audio <file.wav>` | Records the game's audio output, and each tick's sample in it to `<file>.ticks.txt` (to put captured pictures on the sound's timeline). | [audio.md](audio.md) |
| `--dump-seconds <n>` | With `--dump-audio`, stops the run after n seconds of it. | [audio.md](audio.md) |

## Scripted and unattended runs

`tools/run/run.py` wraps these for unattended runs (a background window, cleanup, a cap
on parallel runs, FATAL and ASan detection).

| Flag | What it does | Page |
| --- | --- | --- |
| `--fast` | Runs on a virtual clock: nothing waits for vsync, so scripted runs finish sooner and repeat exactly. | |
| `--pace` | Holds `--fast`'s clock to real time, so a person can play a session that replays exactly. | |
| `--retail-disc-polls` | Under `--fast`, a poll of the disc drive moves the clock only when the game spins on it, as on the console, so a streamed song's refills no longer stretch frames (the once-a-second judder in the staff roll). Opt-in: it changes load timing, so recordings made without it replay only without it. play.sh passes it and writes it into `argsN.txt`; it becomes the default once the playthrough recordings and soaks are finished. | [0031](decisions/0031-retail-disc-polls.md) |
| `--background` | No Dock icon (macOS), errors logged without a dialog, and a window that never takes the focus or the keyboard, not even when clicked. | |
| `--frames <n>` | Stops after n presented frames. | |
| `--press <frame:buttons[:hold],...>` | Presses buttons on controller 1 at given frames: `A`, `B`, `X`, `Y`, `Z`, `L`, `R`, `START`, `UP`/`DOWN`/`LEFT`/`RIGHT` (the D-pad), `SUP`/`SDOWN`/`SLEFT`/`SRIGHT` (the stick), joined with `+`; `hold` is in frames (4 by default). | |
| `--capture <frame,...>` | Saves those frames as PNGs: the frame at the window's shape with `--widescreen`, else the 4:3 picture without its black bars. | |
| `--capture-dir <dir>` | Where `--capture` writes. | |
| `--record-pad <file>` | Writes controller 1 as the game reads it, one line per change, and each change of fast-forward's speed as a `# fast-forward FRAME SPEED` line, which `--replay-pad` plays back. An option changed in the game ([launcher.md](launcher.md#in-the-game)) is an `# option FRAME FLAG ...` line, which a replay changes at the same frame. A page `--auto-dialogue` turned is a `# dialogue FRAME` line. With `SKIES_FPS=live=1` it also notes what the live step read between the game's reads, as `# live` lines. | |
| `--replay-pad <file>` | Plays a recorded file back as controller 1; the controller takes over once it runs out. | |
| `--pace-after-replay` | With `--replay-pad`, holds `--fast` to real time once the replay ends. | |
| `--autopilot <file>` | Walks the player along waypoints and presses buttons. | [autopilot.md](autopilot.md) |
| `SKIES_FAST_FORWARD=<n>@<from>-<to>[,...]` | Environment, for tests: the game's speed is n over those presented frames, as if the button were held. | [fast-forward.md](fast-forward.md) |

## Tracing and checks

| Flag | What it writes |
| --- | --- |
| `--trace-rng <file>` | The game's random-number state after every frame, to compare two builds' runs of one route. |
| `--trace-seeds <file>` | Each reseed of the random numbers with its frame, for `tools/oracle/oracle.py replay --seeds`. |
| `--trace-area <file>` | Who each battle move with an area reaches: the acting command, every character's position and cell, the battle grid, the rectangle of cells, the sweeping triangle or the moving probe the effect tested with, the ids it found, and the slots let off untouched. With `--easy-battles` or `--sparring-from`, each HP drop as well. See [game/battles.md](game/battles.md). |
| `--trace-dvd <file>` | Each disc read's request and completion with its frame. |
| `--trace-pos <file>` | The player's position and heading whenever they change. |
| `--trace-action <file>` | The player's action state, sub-state, motion, motion frame and position whenever they change (ladders, ropes, getting on and off: [game/moving-around.md](game/moving-around.md)). |
| `--trace-frame-time <file>` | Each frame that took the host longer than a field, in milliseconds. |
| `--trace-coverage <file>` | Function trace build only: every game function that ran, with its calls, first and last frame and callers ([coverage.md](coverage.md)). |
| `--trace-fn <names>` | Function trace build only: each call of the named functions (names, `fn_<address>` or `0x<address>`), its arguments, result and caller, to `--trace-fn-log <file>` (default `trace-fn.txt`). `--trace-fn-frames A-B`, `--trace-fn-max N` and `--trace-fn-bytes N` (pointer bytes before and after) narrow or widen it ([coverage.md](coverage.md)). |
| `--knock-out <name[=value],...>` | Function trace build only: skips the named functions; one with a result returns 0 or the value given, to see what a function is for by what breaks without it ([coverage.md](coverage.md)). |
| `--trace-2d <file>` | Every distinct 2D draw's screen rectangle and texture name, for widescreen layouts ([widescreen.md](widescreen.md)). |
| `--trace-2d-callers <file>` | With `--widescreen`: each distinct 2D primitive's screen rectangle, texture and stack of game functions, with its frames, for finding who draws a HUD piece ([widescreen.md](widescreen.md)). `SKIES_TRACE_2D_ALL=1` keeps every primitive, not only those near a side (a menu's middle pieces). |
| `--trace-2d-stretched <file>` | With `--widescreen`: the same table for each textured 2D primitive the widescreen stretch widens (its rectangle before the stretch), for finding pictures it stretches ([widescreen.md](widescreen.md)). |
| `--dump-textures <dir>` | Every texture the game binds, to `<dir>/texture_dumps`, named as Dolphin names them, for making texture packs ([texture-packs.md](texture-packs.md)). |
| `--check-converters <file>` | Runs every disc format converter over every file of its format, one line per conversion, then exits. |
