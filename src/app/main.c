#include <aurora/aurora.h>
#include <aurora/dvd.h>
#include <aurora/gfx.h>
#include <aurora/main.h>

#include "platform.h"
#include "../features/language/disc_import.h"
#include "../features/language/language.h"
#include "../features/language/voices.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __ANDROID__
#include <android/log.h>
#endif

/* The decomp's main(), renamed by the `main` transform (tools/port/transforms.py). */
extern void skies_game_main(void);

/* The launcher (src/features/launcher/launcher.cpp, docs/launcher.md). */
extern int skies_launcher_wanted(int argc, char *argv[]);
extern void skies_launcher_imgui_init(const AuroraWindowSize *size);
extern int skies_launcher_run(int argc, char *argv[], int *out_argc, char ***out_argv);
extern const char *skies_launcher_saved_setting(const char *id);
extern void skies_launcher_save_setting(const char *id, const char *value);

static const char usage[] =
    "Skies Eternal needs your own copy of Skies of Arcadia Legends (USA or Europe) to run.\n\n"
    "Start it with no arguments (or --launcher) to choose the disc and options in the\n"
    "launcher, or with the path to a disc image:\n"
    "    skies-eternal --disc <path to .iso, .gcm, .rvz or .ciso> [--font <font_western.bin>] [--frames <n>]\n"
    "                  [--press <frame:buttons[:hold],...>] [--capture <frame,...> [--capture-dir <dir>]]\n"
    "                  [--dump-textures <dir>] [--cheat <file>] [--card-dir <dir>] [--start-scene <me###x>] [--save-anywhere] [--companion] [--load-where-saved] [--save-files] [--import-card <file>] [--quick-ladders] [--quick-doors[=<2|3|4>]] [--quick-diving] [--quick-moonfish] [--cigar] [--dreamcast-dancer] [--dreamcast-scenes] [--dreamcast-fog] [--no-text-fixes] [--fast-forward <n>] [--battle-speed <n>] [--skip-spells] [--dialogue-log] [--touch-controls <auto|on|off>] [--touch-size <small|medium|large>] [--touch-opacity <percent>] [--touch-style <gamecube|diamond>] [--camera-control[=inverted]] [--field-of-view <percent>] [--no-photo-mode] [--photo-script <spec>] [--no-encounters] [--encounters-from <frame>]\n"
    "                  [--encounter-rate <r>[,<r>]] [--exp-rate <r>] [--gold-rate <r>] [--magic-exp-rate <r>] [--hold-b-skips-battles]\n"
    "                  [--sound-test <song[:variant]>] [--dump-audio <file.wav> [--dump-seconds <n>]]\n"
    "                  [--dreamcast-music <dir> [--gamecube-intro-music]]\n"
    "                  [--import-dreamcast-music <dir> --dreamcast-disc <path> [--dreamcast-disc <path>]]\n"
    "                  [--mute] [--fast] [--background] [--trace-rng <file>] [--trace-gx <file>] [--trace-dvd <file>]\n"
    "                  [--check-converters <file>] [--pace] [--pace-after-replay] [--pace-from <frame>] [--record-pad <file>] [--replay-pad <file>]\n"
    "                  [--trace-pos <file>] [--trace-action <file>] [--trace-actors <first:last:file>] [--trace-events <file>] [--autopilot <file>]\n"
    "                  [--route <file> [--route-log <file>] [--explore-log <file>]] [--trace-frame-time <file>]\n"
    "                  [--easy-battles | --invincible | --invincible-from <frame> | --easy-until <frame> | --sparring-from <frame> | --sturdy-from <frame>] [--retail-card-pacing] [--trace-seeds <file>] [--trace-area <file>]\n"
    "                  [--trace-coverage <file>] [--trace-fn <names> [--trace-fn-log <file>] [--trace-fn-frames <a-b>]\n"
    "                  [--trace-fn-bytes <n>] [--trace-fn-max <n>]] [--knock-out <name[=value],...>]\n"
    "                  [--trace-2d <file>] [--trace-2d-callers <file>] [--legacy-title-logo] [--title-logo-scale <f>] [--cel-shade[=lines|bands]] [--bloom[=subtle|dreamy]] [--psx[=steady|geometry|screen]] [--valkyria]\n"
    "                  [--real-clouds] [--god-rays[=sun|storm|light]]\n"
    "                  [--dreamcast-textures <dir> [--dreamcast-textures-use <originals,full-size,faces,clouds>]\n"
    "                   [--no-dreamcast-faces] [--no-dreamcast-clouds]]\n"
    "                  [--import-dreamcast-textures <dir> --dreamcast-disc <path> [--dreamcast-disc <path>]]\n"
    "                  [--bump-map[=subtle|strong|shiny,...]] [--textures <dir> [--no-texture-mips]] [--day-night[=<minutes>]] [--fps <n|display> | --fps-lead <n|display>] [--merge-draws | --no-merge-draws] [--widescreen [--hud-aspect <w:h>] [--cutscene-bars listed|all|none] [--no-letterbox]] [--window-size <w>x<h>] [--fullscreen | --windowed]\n"
    "                  [--texture-filter sharp|smooth] [--anisotropy <2|4|8|16>] [--msaa 4] [--soften] [--resolution <n>] [--renderer <name>] [--vsync | --no-vsync] [--no-display-sync] [--show-fps]\n"
    "                  [--lip-sync <dir>] [--live-battles] [--scripts <dir> | --no-scripts] [--check-scripts]\n"
    "                  [--extract-scripts <dir>] [--verify-scripts <dir>]\n"
    "                  [--tables <dir>] [--extract-tables <dir>] [--verify-tables <dir>]\n"
    "                  [--map-objects <dir>] [--extract-maps <dir>] [--verify-maps <dir>] [--files <dir>]\n"
    "                  [--language <en|fr|es|de> [--eu-disc <path>]] [--voices <en|ja> --jp-disc <path>]\n"
    "                  [--import-discs <dir> [--eu-disc <path>] [--jp-disc <path>]]\n"
    "                  [--scene <id>]\n"
    "                  [--launcher [--launcher-record <file>] [--play] | --no-launcher]\n\n"
    "--launcher opens the launcher even with --disc given: the flags given stay as they are\n"
    "(shown locked) and the launcher adds the rest from its saved settings; --launcher-record\n"
    "<file> adds the flags it chose to the end of the file's first line (play.sh's argsN.txt).\n"
    "Without --disc the launcher opens unless --no-launcher is given (docs/launcher.md).\n"
    "--play takes the launcher's saved settings without showing it (unless the disc won't\n"
    "open, or Shift or a controller's Select is held): a game launcher's Play\n"
    "(docs/launchers.md).\n\n"
    "--fast runs the game on a virtual clock rather than the host's: video fields, audio\n"
    "interrupts and OS time advance as fast as the host can run them, and nothing waits\n"
    "for vsync, so scripted runs (--press, --capture, --frames) finish sooner and repeat\n"
    "exactly.\n\n"
    "--background is for unattended runs: on macOS the game gets no Dock icon and does\n"
    "not take focus, and errors are logged without a dialog.\n\n"
    "--cheat <file> writes memory as Dolphin's write_memory or an Action Replay code does,\n"
    "after the given frame is presented and before the next one runs. One write per line,\n"
    "'#' starts a comment:\n"
    "    FRAME[-LAST|+] SIZE ADDRESS VALUE\n"
    "FRAME is a presented frame (as --press counts them; 0 is before the game starts),\n"
    "-LAST repeats it every frame to LAST, + every frame from FRAME on; SIZE is 8, 16 or\n"
    "32 (bits); ADDRESS is the console's (0x80xxxxxx, retail data only), or\n"
    "[POINTER]+OFFSET for a heap record, following the retail pointer at POINTER when the\n"
    "write is made (0x90xxxxxx is the port's own MEM1); VALUE is hex, as the game reads\n"
    "it. Decrypted Action Replay RAM writes (00/02/04xxxxxx yyyyyyyy) and writes to a\n"
    "pointer (40/42/44) apply every frame; other code types are rejected.\n"
    "docs/cheats.md has the details.\n\n"
    "--card-dir <dir> keeps the memory card in slot A as a GCI folder at <dir>/USA/Card A,\n"
    "laid out as Dolphin's GC folder, instead of the per-user folder. docs/saves.md has\n"
    "the details.\n\n"
    "--save-anywhere lets L + R + Z on controller 1 open the game's save menu wherever the\n"
    "player could open the field menu, not only at save points and on the world map.\n\n"
    "--load-where-saved puts the player back where he saved when a save loads, facing the\n"
    "same way, instead of where the scene puts him after a load (often its save point).\n\n"
    "--save-files lists your saves without the memory card around them: the save and\n"
    "Continue screens skip the card question, and L and R turn pages of seven, 98 saves in\n"
    "all, kept in the same folder (files 1 to 7 are the card's). --import-card <file>\n"
    "copies the saves on a Dolphin memory card image (.raw, .gcp) or a .gci into it, never\n"
    "over a file. docs/saves.md has the details.\n\n"
    "--quick-ladders climbs ladders and ropes twice as fast, each rung ending where the\n"
    "console's does; --quick-doors[=<2|3|4>] fast-forwards a door or exit the player starts\n"
    "(twice as fast, or 3 or 4 times, the music at its own tempo and pitch as for\n"
    "--fast-forward; the game's frames are unchanged); --quick-diving walks faster in the diving suit; --quick-moonfish feeds\n"
    "Maria's bird every Moonfish you carry in one go, up to its next change or story scene,\n"
    "each fish's gift still given. All four are off by default; docs/quick-move.md has the\n"
    "details.\n\n"
    "--cigar gives Gilder back the cigar (and its smoke) of his introduction, which the\n"
    "GameCube release cut, and his parrot, Dyne, a man in Nasrad and two merchants theirs;\n"
    "it needs no Dreamcast disc. --dreamcast-dancer makes the trousers of Belleza's dancer costume\n"
    "see-through again; no Dreamcast disc. --dreamcast-scenes puts back what was cut from two\n"
    "scenes: the blood in one near the story's end, and a Nasr merchant's greeting.\n"
    "--dreamcast-fog fogs the scenes Legends left without fog as the Dreamcast does (the\n"
    "opening's night flight, burning Nasr, Alfonso's escape and others); no Dreamcast disc.\n"
    "All four are off without them; the launcher's switches for them start on.\n"
    "--dreamcast-victory-pose has Gilder smoke his cigar after about half the battles won with\n"
    "someone hurt, as on the Dreamcast, and leaves the parrot the others; it needs\n"
    "--dreamcast-textures and an import that has the pose. --victory-pose <cigar|parrot> has the\n"
    "one or the other every time.\n"
    "--no-text-fixes leaves the US English text's typo in Gilder's name (\"Giler\") as the\n"
    "disc has it; the fix is on by default. docs/restorations.md.\n\n"
    "--fast-forward <2|3|4> runs the game that many times as fast while L1 (LB) or Tab is\n"
    "held; --battle-speed <2|3|4> runs battles and ship battles that fast, the right stick's\n"
    "click or the ` key turning it off and on. The music keeps its tempo and pitch and no\n"
    "sound is sped up. Both off by default; docs/fast-forward.md has the details.\n\n"
    "--skip-spells lets Start skip a party member's spell, as it skips an S-move: the screen\n"
    "fades to black while the spell plays out fast, so the battle goes on exactly as if it\n"
    "had been watched. Off by default; docs/fast-forward.md has the details.\n\n"
    "--dialogue-log keeps the dialog box's lines: Back (Select, View) on a controller or\n"
    "Backspace on the keyboard opens them over the game, with who said each; Up and Down\n"
    "scroll, L and R turn a page, B closes it. Off by default; docs/dialogue-log.md.\n\n"
    "--touch-controls <auto|on|off> draws a GameCube pad over the game for a touch screen:\n"
    "auto (Android's default) shows it when no controller is connected, hides it once a\n"
    "controller or the keyboard is used and brings it back at a touch; on always shows it,\n"
    "off (the desktop's default) never does. --touch-size <small|medium|large> and\n"
    "--touch-opacity <percent> (10 to 100) change how it looks, and --touch-style diamond\n"
    "puts A, B, X and Y in a diamond (bottom A) in place of the GameCube's arrangement; the\n"
    "launcher's Arrange the touch controls moves them (touch_layout.txt). docs/controls.md.\n\n"
    "--battle-buttons gives each command of a battle on foot its own button, shown on the\n"
    "command wheel: A the one the wheel shows (Attack at first), B Guard, X Items, Y Magic,\n"
    "Z S-Move, the D-pad's up Focus and down Run; left goes back a member, right changes\n"
    "the weapon's colour, Start shows everyone's status. The stick still turns the wheel.\n"
    "Off by default; docs/controls.md.\n\n"
    "--camera-control lets the right stick's up and down tilt the camera on foot, and the\n"
    "D-pad's up and down zoom it (the D-pad then no longer walks him), from the area's own\n"
    "view; L + R puts both back as it swings the camera behind him. =inverted tilts the\n"
    "other way. Off by default;\n"
    "docs/camera-control.md has the details.\n\n"
    "--field-of-view <percent> widens (above 100) or narrows every 3D view, 50 to 200; the\n"
    "cheats menu's Tools page (Y) changes it during play. docs/camera-control.md.\n\n"
    "L + R + Y on controller 1, or P on the keyboard, opens photo mode: the game freezes and a\n"
    "free camera flies round the scene, with zoom, roll and the HUD hidden; A or Space saves the\n"
    "picture to the Screenshots folder, and F12 saves the picture on screen at any time.\n"
    "--no-photo-mode turns it off; --photo-script <spec> opens it and saves shots from a script\n"
    "(tests); docs/photo-mode.md has the details.\n\n"
    "L + R + Start on controller 1 opens the cheats menu, which turns random battles on\n"
    "or off on foot and on the world map. --no-encounters starts with both off;\n"
    "--encounters-from <frame> turns both on at that frame (for a soak test).\n\n"
    "--encounter-rate <r> makes random battles r times as frequent (0.25 to 4, in quarters;\n"
    "<r>,<r> gives on foot and the world map separately); --exp-rate, --gold-rate and\n"
    "--magic-exp-rate scale what a won battle gives (off, or 0.25 to 4). Each is 1 by\n"
    "default, and the cheats menu's second page (X) changes them during play.\n"
    "--hold-b-skips-battles: no random battle starts while B is held. docs/cheats.md has\n"
    "the details.\n\n"
    "--sound-test <song> plays a song from the disc's /sound folder through the game's own\n"
    "sound manager once the title screen is up: a MusyX bank such as m0231 (with :variant\n"
    "for a bank's other songs) or a stream such as m02. --dump-audio <file.wav> records the\n"
    "game's audio output (from the song's start with --sound-test), and --dump-seconds <n>\n"
    "stops the run after n seconds of it. --mute plays nothing; --background, and --fast\n"
    "without --pace, never play audio. docs/audio.md has the details.\n\n"
    "--dreamcast-music <dir> plays the Dreamcast soundtrack, recorded from your own Dreamcast\n"
    "discs by tools/dcaudio, in place of the GameCube's music wherever <dir> has the song.\n"
    "--gamecube-intro-music keeps the GameCube's song for the new game's opening scene,\n"
    "which is timed to it, where the folder has the Dreamcast's: since 1.4.2 the import\n"
    "plays that one at the GameCube's tempo, and an older folder's runs ahead of the cuts.\n"
    "--import-dreamcast-music <dir> makes that folder from your own Dreamcast discs, each\n"
    "named by a --dreamcast-disc (.chd or .gdi), as the launcher does, then exits.\n\n"
    "--trace-rng <file> writes the game's random-number state after every presented frame,\n"
    "for comparing two builds' runs of the same route under --fast; --trace-gx <file>\n"
    "writes a hash of what the frame handed the renderer and of what the renderer handed\n"
    "the GPU; --trace-dvd <file>\n"
    "writes each disc read's request and completion with its frame; --trace-pos <file> writes\n"
    "the player's position and heading whenever they change; --trace-action <file> writes\n"
    "the player's action state, motion, motion frame and position whenever one changes;\n"
    "--trace-frame-time <file>\n"
    "writes each frame that took the host longer than a field, in milliseconds;\n"
    "--trace-seeds <file> writes each reseed of the game's random numbers with its frame,\n"
    "for tools/oracle/oracle.py replay --seeds; --trace-area <file> writes who each battle\n"
    "move with an area reaches, with everyone's positions and cells.\n\n"
    "--pace holds --fast's virtual clock to real time, so a person can play a session that\n"
    "replays exactly. --record-pad <file> writes controller 1 as the game reads it, one\n"
    "line per change; --replay-pad <file> plays such a file back as controller 1, and the\n"
    "controller takes over once it is played out; with --pace-after-replay, --fast is then\n"
    "held to real time, so a replay can bring a player to a scene at full speed;\n"
    "--pace-from <frame> holds it to real time from that frame on. --retail-disc-polls lets\n"
    "a poll of the disc drive move --fast's clock only when the game spins on it, as on the\n"
    "console, so a streamed song's refills no longer stretch frames (play sessions use it;\n"
    "recordings made without it replay only without it).\n\n"
    "--easy-battles keeps the party at full HP and enemies at 1 HP in battle (in a ship\n"
    "battle, the party's hull and spirit full and the enemy ship's hull at 1); --invincible\n"
    "keeps only the party at full HP; --invincible-from <frame> is --easy-battles until\n"
    "that frame and --invincible after it; --easy-until <frame> is --easy-battles until\n"
    "that frame and no cheat after it; --sparring-from <frame> is --easy-battles until\n"
    "that frame, then the party at 9999 HP and the enemies at full HP; --sturdy-from <frame>\n"
    "is the same but leaves the enemies alone, so a boss fight runs through its phases.\n\n"
    "--scene <id> plays one cutscene from a cleared game, with no save read or written, and\n"
    "ends with it (docs/cutscene-viewer.md; an unknown id lists them).\n\n"
    "--retail-card-pacing runs the save menu's card work one step a frame, as retail\n"
    "does, for runs compared with Dolphin frame for frame (docs/saves.md).\n\n"
    "--start-scene <scene> starts a new game straight in a scene of the field (me002a), with\n"
    "Vyse in the party and no logos, title or menus (docs/start-scene.md).\n\n"
    "--autopilot <file> walks the player along waypoints and presses buttons on controller 1\n"
    "(docs/autopilot.md).\n\n"
    "--trace-events <file> writes what happened in the game, one line an event: maps, control,\n"
    "the script entries the player started, choices, battles, saves and event flags.\n"
    "--route <file> plays a route of goals (walk, interact, exit, choose...) by reading the\n"
    "game's state rather than counting frames, advancing dialogue and fighting battles on\n"
    "its own, and writes each goal's frame to --route-log <file> (default route-log.txt);\n"
    "it stops the game when the route ends or a goal fails (docs/routes.md). Its explore goal\n"
    "picks targets from the map's own data and logs them to --explore-log <file> (docs/bot.md).\n\n"
    "--cel-shade gives 3D models a cartoon look the console never had: ink outlines around\n"
    "them and along their creases, and light in flat bands instead of smooth shading.\n"
    "--cel-shade=lines or =bands turns on only one half (docs/cel-shading.md).\n\n"
    "--bloom adds a glow the console never had round the 3D scene's bright, colourful\n"
    "parts: Moon Stones, spells, lamps, fire (=dreamy: a lower threshold and a wider,\n"
    "stronger glow). Menus and text never glow (docs/bloom.md).\n\n"
    "--valkyria repaints the 3D scene as a coloured sketch on paper, after Valkyria\n"
    "Chronicles: soft painted colour, pencil outlines, hatching in the shadows and a\n"
    "border of bare paper (a prototype painterly mode; docs/valkyria.md).\n\n"
    "--real-clouds draws raymarched 3D clouds in place of the painted sky and the world\n"
    "map's sea of cloud, fixed in the world and lit by the god rays' sun (a prototype;\n"
    "docs/real-clouds.md).\n\n"
    "--god-rays adds light shafts the console never had: a low sun in front of the view\n"
    "bursting through the clouds, its rays fanning out (=storm: darker and harder;\n"
    "=light: faint shafts from the scene's own light). A prototype (docs/god-rays.md).\n\n"
    "--bump-map gives the 3D scene's surfaces relief the console never had: panels, rivets\n"
    "and grooves painted into a texture catch the light as if they stood out or sank in.\n"
    "=subtle or =strong sets the depth, =shiny adds a highlight; combine them with commas\n"
    "(--bump-map=strong,shiny; docs/bump-mapping.md).\n\n"
    "--day-night gives the world map a day the console never had: the sky, fog, clouds\n"
    "and light follow a clock run from play time through dawn, day, dusk and night\n"
    "(=<minutes> sets the day's length, 24 by default; SKIES_DAY_NIGHT=hold=dusk holds a\n"
    "look). Looks only: battles, encounters and saves are untouched\n"
    "(docs/flags.md).\n\n"
    "--fps <n> shows n pictures a second (60, 120, 144) where the game draws 30: each game\n"
    "tick is drawn again between ticks with the camera and models moved part of the way.\n"
    "Looks only: the game runs as without it. Works with --cel-shade and --bloom; off\n"
    "with --fast without --pace; SKIES_FPS holds the tunables\n"
    "(docs/fps.md).\n\n"
    "--merge-draws draws the scene in far fewer, larger draws: the game sends each small\n"
    "piece of scenery as its own draw, which a phone's or handheld's GPU pays for many\n"
    "times over. Texture detail can differ by a shade along a few edges (docs/fps.md).\n"
    "On by default on Android; --no-merge-draws turns it off.\n\n"
    "--fps-lead <n> is --fps with the pictures ahead of the tick rather than behind it:\n"
    "each tick is shown as soon as it is drawn, and the pictures after it carry the camera\n"
    "and models on as they were moving, so --fps's tick of delay is gone. A thing that\n"
    "stops or turns sharply overshoots for one tick. SKIES_FPS=lead=0..1 sets how far\n"
    "ahead (1, the default, all the way; 0 is --fps's timing) (docs/fps.md).\n\n"
    "--widescreen fills a wide window: the 3D scene shows more at the sides, the in-game\n"
    "HUD and the menus' side panels move out to the window's edges, keeping their shape,\n"
    "with screen-wide fills, fades and backdrops stretched across. The window opens at 16:9; resize it to any shape wider\n"
    "than 4:3, or open it at another with --window-size, such as 1680x720 for 21:9\n"
    "(docs/widescreen.md). --hud-aspect <w:h> (or a number, such as 2.33) stops the HUD and\n"
    "panels at the sides of a centred area of that shape in a wider window (default 21:9,\n"
    "so a 32:9 screen keeps them in its middle 21:9; full: any window's edges; 4:3 keeps\n"
    "them all centred). Some scenes were built only as far as the 4:3 camera saw;\n"
    "--cutscene-bars listed (the default) zooms those shots in just far enough that the\n"
    "wide picture stops where the set does; all shows every shot a cutscene's camera takes\n"
    "at 4:3 with black side bars instead; none leaves them all wide.\n"
    "--no-letterbox hides the black bars some cutscenes draw above and below the picture\n"
    "(the attract intro's), so it fills the wide window.\n\n"
    "--texture-filter sharp samples the 3D world's textures nearest (crisp texels), smooth\n"
    "linearly; --anisotropy <n> forces n-times anisotropic filtering on every texture the\n"
    "game filters linearly. --msaa 4 smooths edges with four samples a pixel (off while\n"
    "--cel-shade's ink, --valkyria, --god-rays or --real-clouds is on). --resolution <n>\n"
    "draws the picture at n times the GameCube's 480 lines and fits it to the window.\n"
    "--soften blends each line of the picture with its neighbours, as the GameCube does.\n"
    "--renderer picks aurora's graphics API (d3d12, d3d11, vulkan, opengl, opengles; auto\n"
    "by default). --vsync waits for the display's refresh, --no-vsync doesn't (on the Mac\n"
    "presenting waits by default). --show-fps counts the pictures shown each second.\n"
    "--no-display-sync keeps the console's 59.94 fields a second; by default, where the\n"
    "system times its display's refreshes (Android, the Mac, Windows) and they come within\n"
    "0.5% of a whole number a tick, the game ticks on them, 0.17% faster on a\n"
    "60 Hz screen, so no picture is held a refresh longer every ten seconds\n"
    "(docs/display-sync.md).\n"
    "--fps display shows as many pictures as the display refreshes, in whole steps of\n"
    "about 30 (docs/graphics-options.md).\n\n"
    "--fullscreen starts full screen, borderless at the display's resolution; --windowed\n"
    "starts in a window, on a Steam Deck too. F11 swaps between them during play.\n\n"
    "--lip-sync <dir> moves a speaker's mouth while their line types out in the dialog\n"
    "box, which the console never did, using the open-mouth faces painted into <dir> by\n"
    "tools/textures/mouths.py. A face with no art there stays still (docs/lip-sync.md).\n\n"
    "--live-battles plays battles in real time, a prototype of a mode the console never\n"
    "had: the stick moves the leader freely, A strikes, R guards (pressed just before a\n"
    "hit, it counters), X opens the command ring for magic, S-moves and items, the D-pad\n"
    "changes leader; the allies attack on their own and the enemies show what is coming.\n"
    "SKIES_LIVE holds the tunables (docs/live-battles.md).\n\n"
    "--textures <dir> loads a texture pack: PNG or DDS files named as Dolphin names its\n"
    "custom textures (tex1_...), which replace the game's textures they match\n"
    "(docs/texture-packs.md). Each PNG gets its smaller mip levels built as it loads, so a\n"
    "big painting drawn small doesn't shimmer; --no-texture-mips leaves them out.\n\n"
    "--dreamcast-textures <dir> draws the Dreamcast's own textures: the originals of the\n"
    "pictures Legends repainted, over any texture pack's, and the ones the GameCube has in a\n"
    "smaller size, under it, with the faces and the intro's clouds the GameCube's compression\n"
    "blurred. --dreamcast-textures-use takes a comma list of the kinds to draw (originals,\n"
    "full-size, faces, clouds); --no-dreamcast-faces and --no-dreamcast-clouds leave one out.\n"
    "--import-dreamcast-textures <dir> makes that folder from --disc and your own Dreamcast\n"
    "discs, each named by a --dreamcast-disc (.chd or .gdi), then exits (docs/restorations.md).\n\n"
    "--legacy-title-logo shows the original Skies of Arcadia Legends logo on the title\n"
    "screen instead of the Skies of Arcadia Eternal logo (docs/title-logo.md).\n"
    "--title-logo-scale <f> draws the Eternal logo at f times the Legends logo's size\n"
    "(0.25 to 1.5; default 0.75), with \"Eternal\" over \"Press Start\".\n\n"
    "--trace-2d <file> writes the screen rectangle (640x480) and texture pack name of\n"
    "every distinct 2D draw, for planning widescreen layouts (docs/widescreen.md).\n\n"
    "--trace-2d-callers <file> writes, with --widescreen, each distinct 2D primitive's\n"
    "screen rectangle, texture and stack of game functions, with the frames it was drawn\n"
    "in, for finding which function draws a HUD or menu piece (docs/widescreen.md).\n"
    "--trace-2d-stretched <file> writes the same, with --widescreen, for each textured 2D\n"
    "primitive the widescreen stretch widens, for finding pictures it stretches.\n\n"
    "--disc-error <message>:<first>-<last> shows the game's disc-error screen between two\n"
    "frames: 0 fatal error, 1 no disc, 2 cover open, 3 wrong disc, 4 read retry.\n\n"
    "--check-converters <file> runs every disc format converter over every file of its format\n"
    "and writes one line per conversion (path, converter, result, hash), then exits.\n"
    "--check-language-scripts <file>, with --language ja, puts every field script through the\n"
    "Japanese text splice and writes one line per script (docs/language.md), then exits.\n\n"
    "--extract-scripts <dir> converts the enemy programs, ship-battle rules and field scripts on\n"
    "your disc into Lua scripts in <dir>/retail, checking each against the disc, then exits; it\n"
    "fails when any script differs. --verify-scripts <dir> checks the scripts already there the\n"
    "same way. --scripts <dir> plays enemies on foot, enemy ships and the field's events through\n"
    "those scripts, and --check-scripts also runs the disc's program beside each enemy script\n"
    "and stops at the first difference (docs/enemy-scripts.md, docs/modding/field-scripts.md).\n"
    "Without --scripts, enemies and enemy ships play through scripts in the port's own folder,\n"
    "converted from your disc on the first run, with that folder's mods; --no-scripts plays the\n"
    "disc's programs instead.\n\n"
    "--extract-tables <dir> writes the game's data tables on your disc (items, weapons, spells,\n"
    "moves, shops, crew, discoveries, ships, growth) as Lua in <dir>/retail/tables, checks that\n"
    "they give back every byte, and exits. --verify-tables <dir> checks the files already there.\n"
    "--tables <dir> plays with the tables as those files say (docs/game-tables.md).\n\n"
    "--extract-maps <dir> writes the object list of every map on your disc (each NPC, chest,\n"
    "door and trigger) as Lua in <dir>/retail/maps, each checked to read back to the disc's\n"
    "bytes, then exits. --verify-maps <dir> checks the files there against the disc.\n"
    "--map-objects <dir> plays the fields with those files, as edited, in place of the\n"
    "disc's lists (docs/map-objects.md).\n\n"
    "--files <dir> plays with the files in <dir>, laid out as the disc is (<dir>/field/a002a.mld),\n"
    "in place of the disc's files of the same paths: models written by tools/models, or any\n"
    "other file. Each mod's files/ folder in the scripts folder's mods/ does the same, and\n"
    "--files comes last, so it wins (docs/modding/files.md).\n\n"
    "--language <code> plays in another language: fr, es or de take their text from the\n"
    "European disc, which --eu-disc <path> names (Skies of Arcadia Legends, GEAP8P); the US\n"
    "disc stays the one the game runs from. ja takes it from the Japanese disc (--jp-disc).\n"
    "en, the default, is the US disc alone (docs/language.md, decision 0046).\n\n"
    "--voices ja plays the Japanese voice actors' lines, whatever the text's language, from the\n"
    "Japanese disc, which --jp-disc <path> names (Eternal Arcadia Legends, GEAJ8P); en, the\n"
    "default, keeps the English cast (docs/language.md).\n\n"
    "--import-discs <dir> copies what the port uses of the discs --eu-disc and --jp-disc name\n"
    "into <dir>/european.skiesdisc and <dir>/japanese.skiesdisc, checks the copies, then exits.\n"
    "Give those files to --eu-disc and --jp-disc and the full images are no longer needed.";

static const char font_missing[] =
    "Skies Eternal could not load the GameCube system font, not even the one built into "
    "the game. This build looks damaged: download it again. The log has details.";

static void log_callback(AuroraLogLevel level, const char *module, const char *message, unsigned int len) {
    const char *name = "INFO";
    FILE *out = stdout;
    (void)len;

    switch (level) {
    case LOG_DEBUG:
        name = "DEBUG";
        break;
    case LOG_INFO:
        name = "INFO";
        break;
    case LOG_WARNING:
        name = "WARNING";
        break;
    case LOG_ERROR:
        name = "ERROR";
        out = stderr;
        break;
    case LOG_FATAL:
        name = "FATAL";
        out = stderr;
        break;
    }
    /* The save screen asks for the status of all 127 directory entries, and aurora logs
     * an error for each empty one. An empty entry is the answer the game expects
     * (memory_card_find_skies_save skips it), so those lines are noise, thousands of them a session. */
    if (level == LOG_ERROR && strcmp(module, "aurora::card") == 0 &&
        strncmp(message, "Failed to get status of file", 28) == 0) {
        return;
    }
    {
        char line[2200];
        snprintf(line, sizeof(line), "[%s: %s] %s\n", name, module, message);
        skies_console_write(out == stderr, line);
    }
#ifdef __ANDROID__
    /* Android drops stdout: aurora's lines (the GPU, its features, texture loads) go to
     * logcat as the port's own do (skies_vlog). */
    {
        static const int priorities[] = {ANDROID_LOG_DEBUG, ANDROID_LOG_INFO, ANDROID_LOG_WARN, ANDROID_LOG_ERROR,
                                         ANDROID_LOG_FATAL};
        /* As skies_vlog does, for firmware that keeps only error lines from apps (the Odin 3's). */
        if (level < LOG_ERROR && getenv("SKIES_LOG_AS_ERROR") != NULL) {
            __android_log_print(ANDROID_LOG_ERROR, module, "[%s] %s", name, message);
        } else {
            __android_log_print(priorities[level <= LOG_FATAL ? level : LOG_INFO], module, "%s", message);
        }
    }
#endif
    if (level == LOG_FATAL) {
        skies_console_flush();
        abort();
    }
}

/* Reports a startup problem on the console and in a dialog, since a player who
 * double-clicked the app (or any Android user) has no console. */
static int fail(const char *message) {
    skies_show_error(message);
    return 1;
}

/* Whether the flag `--name` is given. */
static int flag(int argc, char *argv[], const char *name) {
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], name) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Whether presenting waits for the display's refresh. The VI layer paces frames itself
 * (src/host/vi.c), and --fast relies on presents that never wait. Without vsync aurora
 * presents in Mailbox mode, which never tears, where the backend has it; Metal has no
 * mailbox, so aurora takes Immediate there, which turns CAMetalLayer's displaySyncEnabled
 * off, and in full screen a Mac showed each new frame from wherever the display had got
 * to: a tear line across the picture in fast camera pans (the opening's cutscenes, a
 * player's report on an M1 Pro; the development notes). On the Mac presenting waits
 * (Fifo) except under --fast: 30 ticks a second, or --fps's rate when it matches the
 * display, come no faster than it refreshes, so a present waits only for the next refresh. */
static int vsync_wanted(int fast, int asked, int refused) {
    if (fast) {
        return 0;
    }
    if (asked || refused) {
        return asked; /* --vsync or --no-vsync (the launcher's V-Sync) */
    }
#ifdef __APPLE__
    return 1;
#else
    return 0;
#endif
}

/* The value of `--name value` or `--name=value`. */
static const char *argument(int argc, char *argv[], const char *name) {
    size_t length = strlen(name);
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], name) == 0 && i + 1 < argc) {
            return argv[i + 1];
        }
        if (strncmp(argv[i], name, length) == 0 && argv[i][length] == '=') {
            return argv[i] + length + 1;
        }
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    /* Windows, started with a double-click: the log goes to a file (docs/windows.md). */
    skies_log_to_file_without_console();
    /* Windows: a hard crash or abort logs its stack (src/host/crash_report.c). */
    skies_crash_reports_install();
    skies_divide_by_zero_install(); /* x86-64: a division by zero gives the GameCube's result */
#ifndef __OPTIMIZE__
    /* CMake's Debug: several times slower, more on a handheld (docs/android.md). */
    skies_log(SKIES_LOG_WARNING, "skies::main",
              "this build is not optimised (a debug preset): too slow to play or to time; build a release preset");
#endif
    skies_restart_configure(argc, argv);
    if (argument(argc, argv, "--import-dreamcast-music") != NULL) {
        /* No window and no game: the launcher's music import, run in the foreground. */
        return skies_import_dreamcast_music(argument(argc, argv, "--import-dreamcast-music"), argc, argv) ? 0 : 1;
    }
    if (argument(argc, argv, "--import-dreamcast-textures") != NULL) {
        /* No window and no game: two discs read and a folder written. */
        return skies_import_dreamcast_textures(argument(argc, argv, "--import-dreamcast-textures"), argc, argv) ? 0 : 1;
    }
    if (argument(argc, argv, "--import-discs") != NULL) {
        /* No window and no game: what the port uses of each second disc, copied and compared. */
        return skies_import_discs(argument(argc, argv, "--import-discs"), argument(argc, argv, "--eu-disc"),
                                  argument(argc, argv, "--jp-disc"))
                   ? 0
                   : 1;
    }
    /* No --disc (a double-click, or Android, which has no command line) or --launcher:
     * the launcher opens in the game's window and makes the command line the rest of main
     * reads (docs/launcher.md). */
    const int launcher = skies_launcher_wanted(argc, argv);
    const char *dump = argument(argc, argv, "--dump-textures");
    int fast = flag(argc, argv, "--fast");
    const int background = flag(argc, argv, "--background");
    /* --card-dir becomes aurora's user folder, whose USA/Card A is slot A's GCI folder
     * (src/sdk/card.c); aurora also keeps its controller-port map and imgui.ini there. */
    const char *card = argument(argc, argv, "--card-dir");
    /* --widescreen opens the window at 16:9; the picture follows the window's shape
     * from then on (src/features/graphics/widescreen.c). */
    int widescreen = flag(argc, argv, "--widescreen");
    /* --window-size <w>x<h> opens the window at that size (a 21:9 check of
     * --widescreen in an unattended run, for one). */
    const char *window_size = argument(argc, argv, "--window-size");
    unsigned int window_width = widescreen || launcher ? 1280 : 0;
    unsigned int window_height = widescreen || launcher ? 720 : 0;
    if (window_size != NULL && sscanf(window_size, "%ux%u", &window_width, &window_height) != 2) {
        return fail(usage);
    }
    skies_app_identity();
    /* --renderer, or the launcher's saved one: aurora picks the backend as it opens the window,
     * before the launcher shows (src/features/graphics/render_options.cpp). */
    const char *renderer = argument(argc, argv, "--renderer");
    if (renderer == NULL && launcher) {
        renderer = skies_launcher_saved_setting("renderer");
    }
    int renderer_fell_back = 0;
    const int backend = skies_renderer_choose(renderer, &renderer_fell_back);
    if (renderer_fell_back && launcher && argument(argc, argv, "--renderer") == NULL) {
        skies_launcher_save_setting("renderer", "auto");
    }
    const AuroraConfig config = {
        .appName = "Skies Eternal",
        .logCallback = &log_callback,
        /* Host structs holding pointers are larger than retail ones, so MEM1 gets
         * more room than the console's 24 MB (plan section 5.4). */
        .mem1Size = SKIES_MEM1_SIZE,
        .mem2Size = ARAM_DEFAULT_SIZE,
        /* --dump-textures <dir> writes each texture the game uses, decoded, to
         * <dir>/texture_dumps, named as Dolphin names its dumps, for comparison. Without
         * it, a game launcher's cache folder (docs/launchers.md), else aurora's choice. */
        .cachePath = dump != NULL ? dump : skies_cache_folder(),
        /* Without it, the port's own folder (the one aurora would pick, or on Android the
         * folder on shared storage where the disc and font go: user_folder.c). */
        .userPath = card != NULL ? card : skies_user_folder(),
        .allowTextureDumps = dump != NULL,
        /* On the Mac presenting waits for the display's refresh, except under --fast,
         * which runs frames as fast as the host can draw them (vsync_wanted). */
        .vsync = vsync_wanted(fast, flag(argc, argv, "--vsync"), flag(argc, argv, "--no-vsync")) != 0,
        .desiredBackend = (AuroraBackend)backend,
        /* A handheld starts full screen (handheld.c). On Android that hides the status and
         * navigation bars (SDL's immersive mode): a window leaves them showing and is
         * 1920x970 on the Odin 2 (docs/android.md). On a Steam Deck the window is the
         * screen's 1280x800 instead of 1280x720 scaled into it (docs/steam-deck.md). */
        /* --fullscreen and --windowed decide it otherwise (the launcher's "Window or full
         * screen"); F11 switches during play (src/host/vi.c). */
        .startFullscreen = flag(argc, argv, "--fullscreen") || (skies_handheld() != 0 && !flag(argc, argv, "--windowed")),
        .windowWidth = window_width,
        .windowHeight = window_height,
        /* The system places the window (aurora takes a negative position as SDL's
         * "undefined"). Left at 0,0, the window's client area started at the screen's
         * corner and Windows put its title bar above the screen. */
        .windowPosX = -1,
        .windowPosY = -1,
        /* The launcher's typefaces join ImGui's default font (launcher.cpp). */
        .imGuiInitCallback = launcher ? &skies_launcher_imgui_init : NULL,
    };
    if (launcher) {
        int chosen_argc = 0;
        char **chosen_argv = NULL;
        aurora_initialize(argc, argv, &config);
        if (window_size == NULL) {
            skies_window_fit_display();
        }
        if (!skies_launcher_run(argc, argv, &chosen_argc, &chosen_argv)) {
            aurora_shutdown();
            return 0; /* Stay ashore */
        }
        argc = chosen_argc;
        argv = chosen_argv;
        /* A soft reset restarts straight into the game with the launcher's command line. */
        skies_restart_configure(argc, argv);
        fast = flag(argc, argv, "--fast");
        widescreen = flag(argc, argv, "--widescreen");
        {
            const int vsync = vsync_wanted(fast, flag(argc, argv, "--vsync"), flag(argc, argv, "--no-vsync")) != 0;
            if (vsync != config.vsync) {
                aurora_enable_vsync(vsync); /* the launcher's V-Sync, or a recorded command line with --fast */
            }
        }
        /* Another renderer chosen in the launcher: the game starts again with it (aurora picks
         * its backend only as it opens the window). Android can't restart itself, so it takes
         * effect from the next start, which reads it from the launcher's settings. */
        {
            const char *chosen = argument(argc, argv, "--renderer");
            /* Blank where the launcher has no renderer row (the Mac): aurora's own pick, as "auto". */
            const char *started = renderer != NULL && renderer[0] != 0 && !renderer_fell_back ? renderer : "auto";
            if (strcmp(chosen != NULL ? chosen : "auto", started) != 0) {
#ifdef __ANDROID__
                skies_log(SKIES_LOG_INFO, "skies::main", "renderer %s: from the next start",
                          chosen != NULL ? chosen : "auto");
#else
                skies_log(SKIES_LOG_INFO, "skies::main", "renderer %s chosen: restarting with it",
                          chosen != NULL ? chosen : "auto");
                skies_restart();
#endif
            }
        }
    }
    const char *disc = argument(argc, argv, "--disc");
    const char *font = argument(argc, argv, "--font");
    const char *frames = argument(argc, argv, "--frames");
    const char *press = argument(argc, argv, "--press");
    const char *capture = argument(argc, argv, "--capture");
    const char *cheat = argument(argc, argv, "--cheat");

    if (background) {
        /* Before SDL starts and before any startup error (src/host/log.c). */
        skies_background_enable();
    }
    if (disc == NULL) {
        return fail(usage);
    }
    if (press != NULL && !skies_pad_script(press)) {
        return fail(usage);
    }
    if (argument(argc, argv, "--record-pad") != NULL && !skies_pad_record(argument(argc, argv, "--record-pad"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--replay-pad") != NULL && !skies_pad_replay(argument(argc, argv, "--replay-pad"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--autopilot") != NULL && !skies_autopilot_open(argument(argc, argv, "--autopilot"))) {
        return 1;
    }
    skies_explore_set_log(argument(argc, argv, "--explore-log"));
    if (argument(argc, argv, "--route") != NULL &&
        !skies_pilot_open(argument(argc, argv, "--route"), argument(argc, argv, "--route-log"))) {
        return 1;
    }
    if (argument(argc, argv, "--trace-events") != NULL &&
        !skies_trace_events_open(argument(argc, argv, "--trace-events"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--pace")) {
        skies_pace_enable();
    }
    if (flag(argc, argv, "--no-display-sync")) {
        skies_display_sync_set(0); /* the console's field clock (docs/display-sync.md) */
    }
    if (flag(argc, argv, "--retail-disc-polls")) {
        skies_retail_disc_polls_enable();
    }
    if (argument(argc, argv, "--pace-from") != NULL) {
        skies_pace_from((unsigned int)strtoul(argument(argc, argv, "--pace-from"), NULL, 10));
    }
    if (flag(argc, argv, "--pace-after-replay")) {
        skies_pad_pace_after_replay();
    }
    /* --capture-dir alone is where the pilot's capture of a failed goal goes. */
    if ((capture != NULL || argument(argc, argv, "--capture-dir") != NULL) &&
        !skies_capture_configure(capture != NULL ? capture : "", argument(argc, argv, "--capture-dir"))) {
        return fail(usage);
    }
    if (cheat != NULL && !skies_cheats_load(cheat)) {
        return fail(usage);
    }
    if (argument(argc, argv, "--disc-error") != NULL &&
        !skies_disc_error_configure(argument(argc, argv, "--disc-error"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--trace-dvd") != NULL && !skies_trace_dvd_open(argument(argc, argv, "--trace-dvd"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--trace-rng") != NULL && !skies_trace_rng_open(argument(argc, argv, "--trace-rng"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--trace-gx") != NULL && !skies_trace_gx_open(argument(argc, argv, "--trace-gx"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--title-logo-scale") != NULL &&
        !skies_title_logo_set_scale(argument(argc, argv, "--title-logo-scale"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--legacy-title-logo")) {
        skies_title_logo_legacy();
        skies_intro_logo_legacy();
    }
    if (argument(argc, argv, "--trace-2d") != NULL) {
        skies_trace_2d_open(argument(argc, argv, "--trace-2d"));
    }
    if (argument(argc, argv, "--trace-2d-callers") != NULL) {
        skies_trace_2d_callers_open(argument(argc, argv, "--trace-2d-callers"));
    }
    if (argument(argc, argv, "--trace-2d-stretched") != NULL) {
        skies_trace_2d_stretched_open(argument(argc, argv, "--trace-2d-stretched"));
    }
    if (argument(argc, argv, "--trace-coverage") != NULL) {
        skies_trace_coverage_open(argument(argc, argv, "--trace-coverage"));
    }
    if ((argument(argc, argv, "--trace-fn") != NULL || argument(argc, argv, "--knock-out") != NULL) &&
        !skies_fn_trace_configure(argument(argc, argv, "--trace-fn"), argument(argc, argv, "--trace-fn-log"),
                                  argument(argc, argv, "--trace-fn-frames"), argument(argc, argv, "--trace-fn-bytes"),
                                  argument(argc, argv, "--trace-fn-max"), argument(argc, argv, "--knock-out"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--trace-seeds") != NULL && !skies_trace_seeds_open(argument(argc, argv, "--trace-seeds"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--trace-frame-time") != NULL &&
        !skies_trace_frame_time_open(argument(argc, argv, "--trace-frame-time"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--trace-pos") != NULL && !skies_trace_pos_open(argument(argc, argv, "--trace-pos"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--trace-action") != NULL && !skies_trace_action_open(argument(argc, argv, "--trace-action"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--trace-actors") != NULL && !skies_trace_actors_open(argument(argc, argv, "--trace-actors"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--trace-area") != NULL && !skies_trace_area_open(argument(argc, argv, "--trace-area"))) {
        return fail(usage);
    }
    if (card != NULL && !skies_card_configure(card)) {
        return fail(usage);
    }
    skies_retail_card_pacing = flag(argc, argv, "--retail-card-pacing");
    if (flag(argc, argv, "--easy-battles")) {
        skies_easy_battles_enable();
    } else if (flag(argc, argv, "--invincible")) {
        skies_invincible_enable();
    } else if (argument(argc, argv, "--sparring-from") != NULL) {
        skies_sparring_from((unsigned int)strtoul(argument(argc, argv, "--sparring-from"), NULL, 10));
    } else if (argument(argc, argv, "--sturdy-from") != NULL) {
        skies_sturdy_from((unsigned int)strtoul(argument(argc, argv, "--sturdy-from"), NULL, 10));
    } else if (argument(argc, argv, "--invincible-from") != NULL) {
        skies_invincible_from((unsigned int)strtoul(argument(argc, argv, "--invincible-from"), NULL, 10));
    } else if (argument(argc, argv, "--easy-until") != NULL) {
        skies_easy_until((unsigned int)strtoul(argument(argc, argv, "--easy-until"), NULL, 10));
    }
    if (flag(argc, argv, "--companion")) {
        skies_companion_configure();
    }
    if (argument(argc, argv, "--scene") != NULL && !skies_scene_configure(argument(argc, argv, "--scene"), launcher)) {
        return 1;
    }
    if (flag(argc, argv, "--save-anywhere") && !skies_scene_active()) {
        skies_save_anywhere_enable();
    }
    if (argument(argc, argv, "--start-scene") != NULL &&
        !skies_start_scene_configure(argument(argc, argv, "--start-scene"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--load-where-saved")) {
        skies_load_where_saved_enable();
    }
    if (flag(argc, argv, "--save-files")) {
        skies_save_files_enable();
    }
    if (argument(argc, argv, "--import-card") != NULL) {
        skies_save_files_import_from(argument(argc, argv, "--import-card"));
    }
    /* The quick moves (src/features/quickmove/quick_move.c, docs/quick-move.md), each off
     * by default so a recorded session replays as it was played. */
    if (flag(argc, argv, "--quick-ladders")) {
        skies_quick_ladders_enable();
    }
    if (flag(argc, argv, "--quick-doors")) {
        skies_quick_doors_enable(2);
    } else if (argument(argc, argv, "--quick-doors") != NULL &&
               !skies_quick_doors_enable((unsigned int)strtoul(argument(argc, argv, "--quick-doors"), NULL, 10))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--quick-diving")) {
        skies_quick_diving_enable();
    }
    if (flag(argc, argv, "--quick-moonfish")) {
        skies_quick_moonfish_enable();
    }
    if (flag(argc, argv, "--cigar")) {
        skies_cigar_enable();
    }
    if (flag(argc, argv, "--dreamcast-scenes")) {
        skies_dreamcast_scenes_enable();
    }
    if (flag(argc, argv, "--dreamcast-dancer")) {
        skies_dreamcast_dancer_enable();
    }
    if (flag(argc, argv, "--dreamcast-victory-pose")) {
        skies_smoking_pose_enable(argument(argc, argv, "--dreamcast-textures"));
    }
    if (argument(argc, argv, "--victory-pose") != NULL && !skies_smoking_pose_force(argument(argc, argv, "--victory-pose"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--dreamcast-fog")) {
        skies_dreamcast_fog_enable();
    }
    /* The US text's fixes (docs/restorations.md), on by default. */
    if (flag(argc, argv, "--no-text-fixes")) {
        skies_text_fixes_disable();
    }
    /* Fast-forward (src/features/fastforward, docs/fast-forward.md), off by default. */
    if (argument(argc, argv, "--fast-forward") != NULL &&
        !skies_fast_forward_set((unsigned int)strtoul(argument(argc, argv, "--fast-forward"), NULL, 10))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--battle-speed") != NULL &&
        !skies_battle_speed_set((unsigned int)strtoul(argument(argc, argv, "--battle-speed"), NULL, 10))) {
        return fail(usage);
    }
    /* The spell skip (src/features/fastforward/spell_skip.cpp), off by default. */
    if (flag(argc, argv, "--skip-spells")) {
        skies_spell_skip_enable();
    }
    /* The dialogue log (src/features/dialogue/dialogue_log.cpp), off by default. */
    if (flag(argc, argv, "--dialogue-log")) {
        skies_dialogue_log_enable();
    }
    /* Touch controls (src/features/controls/touch_controls.cpp, docs/controls.md): auto on
     * Android, off elsewhere. */
    if ((argument(argc, argv, "--touch-controls") != NULL &&
         !skies_touch_controls_set(argument(argc, argv, "--touch-controls"))) ||
        (argument(argc, argv, "--touch-size") != NULL && !skies_touch_size_set(argument(argc, argv, "--touch-size"))) ||
        (argument(argc, argv, "--touch-opacity") != NULL &&
         !skies_touch_opacity_set(atoi(argument(argc, argv, "--touch-opacity")))) ||
        (argument(argc, argv, "--touch-style") != NULL && !skies_touch_style_set(argument(argc, argv, "--touch-style")))) {
        return fail(usage);
    }
    /* Battle buttons (src/features/controls/battle_buttons.c, docs/controls.md), off by default. */
    if (flag(argc, argv, "--battle-buttons")) {
        skies_battle_buttons_enable();
    }
    /* Camera control (src/features/camera/camera_control.c, docs/camera-control.md), off
     * by default so the camera is the console's. */
    if (flag(argc, argv, "--camera-control")) {
        skies_camera_control_enable(0);
    } else if (argument(argc, argv, "--camera-control") != NULL) {
        skies_camera_control_enable(strcmp(argument(argc, argv, "--camera-control"), "inverted") == 0);
    }
    if (argument(argc, argv, "--field-of-view") != NULL &&
        !skies_field_of_view_set(atoi(argument(argc, argv, "--field-of-view")))) {
        return fail(usage);
    }
    /* Photo mode (src/features/photo/photo_mode.cpp, docs/photo-mode.md), on by default: it
     * changes nothing until it is opened. */
    if (flag(argc, argv, "--no-photo-mode")) {
        skies_photo_disable();
    }
    if (argument(argc, argv, "--photo-script") != NULL) {
        skies_photo_script(argument(argc, argv, "--photo-script"));
    }
    if (flag(argc, argv, "--live-battles")) {
        skies_live_battle_enable();
    }
    if (argument(argc, argv, "--scripts") != NULL) {
        skies_scripts_configure(argument(argc, argv, "--scripts"));
    } else if (!flag(argc, argv, "--no-scripts")) {
        /* Enemies play through Lua by default (decision 0023, design step 6), converted
         * from the disc into the port's own folder on the first run. */
        skies_scripts_configure_default();
    }
    if (argument(argc, argv, "--tables") != NULL) {
        skies_tables_configure(argument(argc, argv, "--tables"));
    }
    if (flag(argc, argv, "--check-scripts")) {
        skies_scripts_check_enable();
    }
    if (argument(argc, argv, "--map-objects") != NULL) {
        skies_map_objects_configure(argument(argc, argv, "--map-objects"));
    }
    if (argument(argc, argv, "--files") != NULL) {
        skies_mod_files_configure(argument(argc, argv, "--files"));
    }
    if (argument(argc, argv, "--eu-disc") != NULL) {
        skies_disc_configure(SKIES_DISC_EU, argument(argc, argv, "--eu-disc"));
    }
    if (argument(argc, argv, "--jp-disc") != NULL) {
        skies_disc_configure(SKIES_DISC_JP, argument(argc, argv, "--jp-disc"));
    }
    if (argument(argc, argv, "--language") != NULL) {
        skies_language_configure(argument(argc, argv, "--language"), NULL);
    }
    skies_language_primary_disc(disc);
    skies_companion_disc(disc); /* the world map's regions, read beside the game's own reads */
    if (argument(argc, argv, "--voices") != NULL) {
        skies_voices_configure(argument(argc, argv, "--voices"));
    }
    if (argument(argc, argv, "--lip-sync") != NULL) {
        skies_lip_sync_enable(argument(argc, argv, "--lip-sync"));
    }
    if (flag(argc, argv, "--no-encounters")) {
        skies_cheat_menu_no_encounters();
    }
    if (argument(argc, argv, "--encounters-from") != NULL) {
        skies_cheat_menu_encounters_from((unsigned int)strtoul(argument(argc, argv, "--encounters-from"), NULL, 10));
    }
    {
        /* Rates (src/features/cheats/rates.c, docs/cheats.md "Rates"), each 1x by default. */
        static const struct {
            const char *flag;
            int kind;
        } rate_flags[] = {
            {"--encounter-rate", SKIES_RATE_ENCOUNTERS},
            {"--exp-rate", SKIES_RATE_EXP},
            {"--gold-rate", SKIES_RATE_GOLD},
            {"--magic-exp-rate", SKIES_RATE_MAGIC_EXP},
        };
        for (size_t i = 0; i < sizeof(rate_flags) / sizeof(rate_flags[0]); i++) {
            const char *rate = argument(argc, argv, rate_flags[i].flag);
            if (rate != NULL && !skies_rates_configure(rate_flags[i].kind, rate)) {
                return fail(usage);
            }
        }
    }
    if (flag(argc, argv, "--hold-b-skips-battles")) {
        skies_rates_hold_b_enable();
    }
    if (flag(argc, argv, "--cel-shade")) {
        skies_cel_shade_configure(NULL);
    } else if (argument(argc, argv, "--cel-shade") != NULL &&
               !skies_cel_shade_configure(argument(argc, argv, "--cel-shade"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--bloom")) {
        skies_bloom_configure(NULL);
    } else if (argument(argc, argv, "--bloom") != NULL &&
               !skies_bloom_configure(argument(argc, argv, "--bloom"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--psx")) {
        skies_psx_configure(NULL);
    } else if (argument(argc, argv, "--psx") != NULL && !skies_psx_configure(argument(argc, argv, "--psx"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--valkyria")) {
        skies_painterly_configure(NULL);
    } else if (argument(argc, argv, "--valkyria") != NULL &&
               !skies_painterly_configure(argument(argc, argv, "--valkyria"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--real-clouds")) {
        skies_real_clouds_configure(NULL);
    } else if (argument(argc, argv, "--real-clouds") != NULL &&
               !skies_real_clouds_configure(argument(argc, argv, "--real-clouds"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--god-rays")) {
        skies_god_rays_configure(NULL);
    } else if (argument(argc, argv, "--god-rays") != NULL &&
               !skies_god_rays_configure(argument(argc, argv, "--god-rays"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--day-night")) {
        if (!skies_day_night_configure(NULL)) {
            return fail(usage);
        }
    } else if (argument(argc, argv, "--day-night") != NULL &&
               !skies_day_night_configure(argument(argc, argv, "--day-night"))) {
        return fail(usage);
    }
    /* On by default on Android, where the GPU is tile-based and smooth motion can't keep up
     * without it (docs/android.md, "Defaults"); the default lives here rather than in the
     * launcher because RecompLauncher can start the game without ours. */
#ifdef __ANDROID__
    const int merge_default = 1;
#else
    const int merge_default = 0;
#endif
    if (flag(argc, argv, "--merge-draws") || (merge_default && !flag(argc, argv, "--no-merge-draws"))) {
        aurora_gx_merge_small_draws(true);
    }
    if (flag(argc, argv, "--bump-map")) {
        skies_bump_map_configure(NULL);
    } else if (argument(argc, argv, "--bump-map") != NULL &&
               !skies_bump_map_configure(argument(argc, argv, "--bump-map"))) {
        return fail(usage);
    }
    /* The renderer's options (src/features/graphics/render_options.cpp, docs/graphics-options.md). */
    if ((argument(argc, argv, "--texture-filter") != NULL || argument(argc, argv, "--anisotropy") != NULL) &&
        !skies_texture_filtering_configure(argument(argc, argv, "--texture-filter"),
                                           argument(argc, argv, "--anisotropy"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--msaa") != NULL && !skies_msaa_configure(argument(argc, argv, "--msaa"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--resolution") != NULL &&
        !skies_resolution_configure(argument(argc, argv, "--resolution"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--soften")) {
        skies_soften_enable();
    }
    if (flag(argc, argv, "--show-fps")) {
        skies_show_fps_enable();
    }
    if (argument(argc, argv, "--fps") != NULL && argument(argc, argv, "--fps-lead") != NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::main", "--fps and --fps-lead are two timings of one feature: pick one");
        return fail(usage);
    }
    if ((argument(argc, argv, "--fps") != NULL || argument(argc, argv, "--fps-lead") != NULL) &&
        !skies_frame_rate_configure(argument(argc, argv, "--fps") != NULL ? argument(argc, argv, "--fps")
                                                                         : argument(argc, argv, "--fps-lead"),
                                    fast && !flag(argc, argv, "--pace") && !flag(argc, argv, "--pace-after-replay") &&
                                        argument(argc, argv, "--pace-from") == NULL,
                                    argument(argc, argv, "--fps-lead") != NULL)) {
        return fail(usage);
    }
    if (widescreen) {
        skies_widescreen_configure();
        if (argument(argc, argv, "--hud-aspect") != NULL &&
            !skies_widescreen_hud_aspect(argument(argc, argv, "--hud-aspect"))) {
            return fail(usage);
        }
        if (argument(argc, argv, "--cutscene-bars") != NULL &&
            !skies_widescreen_cutscene_bars(argument(argc, argv, "--cutscene-bars"))) {
            return fail(usage);
        }
        if (flag(argc, argv, "--no-letterbox")) {
            skies_widescreen_hide_letterbox();
        }
    }
    if (flag(argc, argv, "--mute") || background) {
        skies_audio_mute();
    }
    if (argument(argc, argv, "--dump-audio") != NULL &&
        !skies_audio_dump_configure(argument(argc, argv, "--dump-audio"), argument(argc, argv, "--dump-seconds"))) {
        return fail(usage);
    }
    if (argument(argc, argv, "--dreamcast-music") != NULL &&
        !skies_dc_music_configure(argument(argc, argv, "--dreamcast-music"))) {
        return fail(usage);
    }
    if (flag(argc, argv, "--gamecube-intro-music")) {
        skies_dc_music_gamecube_intro();
    }
    if (argument(argc, argv, "--sound-test") != NULL &&
        !skies_sound_test_configure(argument(argc, argv, "--sound-test"))) {
        return fail(usage);
    }

    if (fast) {
        /* Before anything reads the time base (src/host/os.c). */
        skies_fast_enable();
    }
    if (!launcher) {
        aurora_initialize(argc, argv, &config);
        if (window_size == NULL) {
            skies_window_fit_display(); /* a scaled 1280x960 can be taller than the screen */
        }
    }
    skies_frame_rate_fit_display(); /* now that the window is on a display */
    skies_render_options_apply();   /* MSAA and the resolution, before the game's first frame */
    if (flag(argc, argv, "--no-texture-mips")) {
        skies_texture_mips_enabled = 0;
    }
    if (argument(argc, argv, "--textures") != NULL && !skies_texture_pack_load(argument(argc, argv, "--textures"))) {
        aurora_shutdown();
        return fail(usage);
    }
    if (argument(argc, argv, "--dreamcast-textures") != NULL) {
        /* --dreamcast-textures-use names the folders (all four without it); --no-dreamcast-faces
         * and --no-dreamcast-clouds take one out, as the launcher's switches do. */
        const char *use = argument(argc, argv, "--dreamcast-textures-use");
        char folders[256];
        snprintf(folders, sizeof(folders), ",%s,", use != NULL ? use : "originals,full-size,faces,clouds");
        static const char *const dropped[][2] = {{"--no-dreamcast-faces", ",faces,"},
                                                 {"--no-dreamcast-clouds", ",clouds,"}};
        for (size_t i = 0; i < sizeof(dropped) / sizeof(dropped[0]); i++) {
            char *at = strstr(folders, dropped[i][1]);
            if (flag(argc, argv, dropped[i][0]) && at != NULL) {
                memmove(at, at + strlen(dropped[i][1]) - 1, strlen(at + strlen(dropped[i][1]) - 1) + 1);
            }
        }
        if (!skies_dreamcast_textures_load(argument(argc, argv, "--dreamcast-textures"), folders)) {
            aurora_shutdown();
            return fail(usage);
        }
    }
    if (background) {
        skies_background_apply();
    }
    if (skies_disc_import_version(disc) != 0) {
        aurora_shutdown();
        return fail("The disc chosen to play from is an imported one, which holds only the files the game borrows. "
                    "Choose a full disc image (--disc); an import goes in --eu-disc or --jp-disc.");
    }
    if (!aurora_dvd_open(disc)) {
        char message[1024];
        snprintf(message, sizeof(message), "Could not open the disc image \"%s\".", disc);
        aurora_shutdown();
        return fail(message);
    }
    skies_dvd_load_layout(disc);

    /* The console's font: the player's dump (--font, or font_western.bin in the folder the
     * game starts from), else the free stand-in built into the port. It draws only the text
     * shown before the game's own font is read, so a dump that won't load is no reason to
     * stop: say so in the log and use the stand-in. */
    {
        int loaded = 0;
        if (font != NULL) {
            loaded = skies_font_load(font);
            if (!loaded) {
                skies_log(SKIES_LOG_WARNING, "skies::font", "--font %s could not be used: using the built-in font",
                          font);
            }
        } else {
            FILE *here = fopen("font_western.bin", "rb");
            if (here != NULL) {
                fclose(here);
                loaded = skies_font_load("font_western.bin");
            }
        }
        if (!loaded && !skies_font_load_builtin()) {
            aurora_dvd_close();
            aurora_shutdown();
            return fail(font_missing);
        }
    }

    if (!skies_retail_data_load()) {
        aurora_dvd_close();
        aurora_shutdown();
        return fail(argument(argc, argv, "--tables") != NULL
                        ? "The disc could not be loaded with the tables --tables names. The log has details."
                        : "This disc is not Skies of Arcadia Legends (USA or Europe), a version the port can play. "
                          "The log has details.");
    }
    /* Another language's disc beside the one the game runs from (decision 0046), once the
     * retail data loader knows which disc that is; its files go on the disc with the mods'
     * (skies_mod_files_load). */
    if (!skies_language_open()) {
        aurora_dvd_close();
        aurora_shutdown();
        return fail("The language could not be set up. The log has details.");
    }
    skies_voices_open();
    /* The dialogue log's Japanese font, while no frame holds ImGui's font atlas. */
    skies_dialogue_log_prepare();
    /* The touch controls' letters, likewise. */
    skies_touch_prepare();
    skies_battle_buttons_prepare();
    if (argument(argc, argv, "--check-converters") != NULL) {
        /* Decision 0014's harness: no game, just the converters over the disc. */
        int written = skies_check_converters(argument(argc, argv, "--check-converters"));
        aurora_dvd_close();
        aurora_shutdown();
        return written ? 0 : 1;
    }
    if (argument(argc, argv, "--check-language-scripts") != NULL) {
        /* Decision 0048: no game, every field script through the Japanese text splice. */
        int written = skies_check_language_scripts(argument(argc, argv, "--check-language-scripts"));
        aurora_dvd_close();
        aurora_shutdown();
        return written ? 0 : 1;
    }
    if (argument(argc, argv, "--extract-scripts") != NULL || argument(argc, argv, "--verify-scripts") != NULL) {
        /* Decision 0023: no game, the disc's enemy programs converted to Lua and checked. */
        int passed = argument(argc, argv, "--extract-scripts") != NULL
                         ? skies_extract_scripts(argument(argc, argv, "--extract-scripts"))
                         : skies_verify_scripts(argument(argc, argv, "--verify-scripts"));
        aurora_dvd_close();
        aurora_shutdown();
        return passed ? 0 : 1;
    }
    if (argument(argc, argv, "--extract-tables") != NULL || argument(argc, argv, "--verify-tables") != NULL) {
        /* Decision 0025: no game, the disc's data tables written as Lua and checked. */
        int passed = argument(argc, argv, "--extract-tables") != NULL
                         ? skies_extract_tables(argument(argc, argv, "--extract-tables"))
                         : skies_verify_tables(argument(argc, argv, "--verify-tables"));
        aurora_dvd_close();
        aurora_shutdown();
        return passed ? 0 : 1;
    }
    if (argument(argc, argv, "--extract-maps") != NULL || argument(argc, argv, "--verify-maps") != NULL) {
        /* Decision 0026: no game, the disc's object lists written as Lua and checked. */
        int passed = argument(argc, argv, "--extract-maps") != NULL
                         ? skies_extract_maps(argument(argc, argv, "--extract-maps"))
                         : skies_verify_maps(argument(argc, argv, "--verify-maps"));
        aurora_dvd_close();
        aurora_shutdown();
        return passed ? 0 : 1;
    }
    if (!skies_map_objects_load()) {
        aurora_dvd_close();
        aurora_shutdown();
        return fail("--map-objects cannot be used as given. The log has details.");
    }
    if (!skies_scripts_load()) {
        aurora_dvd_close();
        aurora_shutdown();
        return fail("--scripts or --check-scripts cannot be used as given. The log has details.");
    }
    if (!skies_mod_files_load()) {
        aurora_dvd_close();
        aurora_shutdown();
        return fail("--files cannot be used as given. The log has details.");
    }
    if (!skies_cheats_resolve()) {
        aurora_dvd_close();
        aurora_shutdown();
        return fail("A --cheat write has an address the port cannot place. The log has details.");
    }

    /* Retail's main never returns: it boots the game and runs the frame loop. Until
     * the port provides every function the game reaches, it stops at the first one
     * missing (src/host/trap.c, docs/inventory/BOOT.md). */
    skies_vi_start(frames != NULL ? (unsigned int)strtoul(frames, NULL, 10) : 0);
    /* Windows: again, in case a library aurora started replaced the crash handler, and
     * a watchdog that logs where the game thread is when frames stop. */
    skies_crash_reports_install();
    skies_crash_watch_game();
    skies_intro_logo_prepare();
    skies_game_main();
    skies_coverage_write();

    aurora_dvd_close();
    aurora_shutdown();
    return 0;
}
