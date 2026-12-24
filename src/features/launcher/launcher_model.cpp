/*
 * The launcher's options and settings (launcher_model.h, docs/launcher.md).
 */

#include "launcher_model.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

namespace skies::launcher {

namespace {

bool g_disc_european = false;

#ifdef __ANDROID__
bool g_handheld = true;
bool g_android = true;
#else
bool g_handheld = false;
bool g_android = false;
#endif

std::vector<Option> make_options() {
  std::vector<Option> o;
  /* Disc & Setup: what the game needs. */
  o.push_back({"disc", kSetup, Kind::File, "Disc image",
               "Your own copy of Skies of Arcadia Legends, from the US or the European disc (the European one is new: "
               "tell us how it plays): .iso, .gcm, .rvz or .ciso. No disc, no voyage.",
               "--disc", {}, "", {"--disc"}, false, nullptr});
  o.push_back({"font", kSetup, Kind::File, "System font",
               "The GameCube's own Western font, font_western.bin, which Dolphin keeps in its GC folder. "
               "It lives in the console, not on the disc. Optional: without it the game uses a free "
               "look-alike built in, and the game's own font draws almost everything anyway.",
               "--font", {}, "", {"--font"}, false, nullptr});
  o.push_back({"eu_disc", kSetup, Kind::File, "European disc",
               "Optional: Skies of Arcadia Legends from Europe, for its French, German and Spanish "
               "(Text language, below). The game still runs from the disc above; if that one is the "
               "European disc, it has them already. Import it once and the full image isn't needed again.",
               "--eu-disc", {}, "", {"--eu-disc"}, false, nullptr});
  o.push_back({"jp_disc", kSetup, Kind::File, "Japanese disc",
               "Optional: Eternal Arcadia Legends, the Japanese GameCube disc, for its Japanese voices "
               "(Sound, Voices) and text (Text language, below). The game still runs from the disc above. Import "
               "it once and the full image isn't needed again.",
               "--jp-disc", {}, "", {"--jp-disc"}, false, nullptr});
  /* Another language's text over the US disc (decisions 0046 and 0048, docs/language.md), each
   * from the disc that holds it. The launcher's fonts have no kanji, so Japanese is written in
   * English. */
  o.push_back({"language", kSetup, Kind::Choice, "Text language",
               "The words on screen: dialogue, menus, items, battle messages and the words drawn in "
               "pictures. French, German and Spanish come from the European disc, Japanese from the "
               "Japanese disc; greyed languages need theirs, above. The voices are their own setting "
               "(Sound).",
               nullptr,
               {{"en", "English", ""},
                {"fr", "French", "--language fr", "eu_disc"},
                {"de", "German", "--language de", "eu_disc"},
                {"es", "Spanish", "--language es", "eu_disc"},
                {"ja", "Japanese", "--language ja", "jp_disc"}},
               "en", {"--language"}, false, nullptr});
  o.push_back({kShowEveryTime, kSetup, Kind::Toggle, "Open this launcher every time",
               "Off: the game sails straight to the title with these settings. Hold Shift, or a "
               "controller's Select (View, Back) button, as it starts (or start it with --launcher) to "
               "come back here.",
               nullptr, {}, "on", {}, false, nullptr});

  /* Graphics. */
  o.push_back({"widescreen", kGraphics, Kind::Toggle, "Widescreen",
               "Fills a wide window: more sky at the sides, and the gauges and menu panels out at the "
               "edges where the console had them. The sky was always wider than 4:3.",
               "--widescreen", {}, g_handheld ? "on" : "off", {"--widescreen"}, false, nullptr});
#ifndef __ANDROID__
  /* Full screen is SDL's borderless kind, the desktop's own resolution; F11 switches
   * during play (src/host/vi.c). A handheld starts full screen. */
  o.push_back({"display", kGraphics, Kind::Choice, "Window or full screen",
               "Full screen covers the whole display without a border, at the display's own resolution, "
               "so switching away is instant. F11 swaps between the two while you play.",
               nullptr, {{"window", "Window", "--windowed"}, {"fullscreen", "Full screen (borderless)", "--fullscreen"}},
               g_handheld ? "fullscreen" : "window", {"--fullscreen", "--windowed"}, false, nullptr});
#endif
  /* Resolution (src/features/graphics/render_options.cpp): aurora's frame buffer scaled from
   * the GameCube's 640x480 at the window's shape, then fitted to the window. */
  o.push_back({"resolution", kGraphics, Kind::Choice, "Resolution",
               "How many lines the picture is drawn with before it is fitted to the window. 2x to 4x the "
               "GameCube's 480 draw it bigger and shrink it to fit, which smooths every edge if the graphics "
               "card can keep up; 1x is the console's own 480 lines, crisp and easy on a handheld.",
               nullptr,
               {{"window", "Match the window", ""}, {"1", "1x (480 lines)", "--resolution 1"},
                {"2", "2x", "--resolution 2"}, {"3", "3x", "--resolution 3"}, {"4", "4x", "--resolution 4"}},
               "window", {"--resolution"}, false, nullptr});
#if !defined(__APPLE__)
  /* The renderer (aurora's backend), chosen as aurora opens the window: main reads it from
   * here before the launcher opens, and a change restarts the game (src/app/main.c). A Mac
   * has only Metal. */
  o.push_back({"renderer", kGraphics, Kind::Choice, "Renderer",
#ifdef __ANDROID__
               "Which graphics API draws the game. Automatic picks the best one the device has. Try the other "
               "if the screen stays black or the game closes as it starts; it takes effect the next time the "
               "game starts, and one that fails to start puts this back to Automatic.",
#else
               "Which graphics API draws the game. Automatic picks the best one the system has. Try another "
               "if the screen stays black or the game closes as it starts: the game restarts with it, and one "
               "that fails to start puts this back to Automatic.",
#endif
               nullptr,
               {{"auto", "Automatic", ""},
#ifdef _WIN32
                {"d3d12", "Direct3D 12", "--renderer d3d12"},
                {"d3d11", "Direct3D 11", "--renderer d3d11"},
                {"vulkan", "Vulkan", "--renderer vulkan"}},
#elif defined(__ANDROID__)
                {"vulkan", "Vulkan", "--renderer vulkan"},
                {"opengles", "OpenGL ES", "--renderer opengles"}},
#else
                {"vulkan", "Vulkan", "--renderer vulkan"},
                {"opengl", "OpenGL", "--renderer opengl"}},
#endif
               "auto", {"--renderer"}, false, nullptr});
#endif
  /* V-Sync (src/app/main.c's vsync_wanted): on by default on the Mac, where presenting
   * without it tore in full screen; elsewhere the VI layer paces
   * the frames and aurora presents in mailbox mode, which never tears. */
#ifdef __APPLE__
  o.push_back({"vsync", kGraphics, Kind::Toggle, "V-Sync",
               "Each picture waits for the display's next refresh, so a fast camera pan never tears. Off "
               "shows each picture the moment it is drawn: a hair less delay, and a tear line in fast pans.",
               nullptr, {}, "on", {"--vsync", "--no-vsync"}, false, nullptr, "--no-vsync"});
#else
  o.push_back({"vsync", kGraphics, Kind::Toggle, "V-Sync",
               "Each picture waits for the display's next refresh. Off still never tears where the graphics "
               "driver can swap pictures in between refreshes (most can), with a hair less delay; turn it on if "
               "a fast camera pan shows a tear line.",
               "--vsync", {}, "off", {"--vsync", "--no-vsync"}, false, nullptr});
#endif
  /* Display sync (src/host/vi.c, docs/display-sync.md): on by default; it does anything only
   * where the system times its display's refreshes (Android, the Mac, Windows). */
  o.push_back({"display_sync", kGraphics, Kind::Toggle, "Sync to display",
               "Ticks the game on the display's own refreshes when they are within a hair of the "
               "GameCube's (0.17% faster on a 60 Hz screen, the sound with it), so no picture is held a "
               "refresh longer every ten seconds. Off keeps the GameCube's exact clock.",
               nullptr, {}, "on", {"--display-sync", "--no-display-sync"}, false, nullptr, "--no-display-sync"});
  o.push_back({"hud_aspect", kGraphics, Kind::Choice, "Gauges and panels reach",
               "How far out the gauges and menu panels go on a wide screen. On an ultrawide, 21:9 keeps "
               "them within sight of the middle; the sky still fills it all.",
               nullptr,
               {{"21:9", "21:9", ""}, {"16:9", "16:9", "--hud-aspect 16:9"}, {"full", "The whole screen", "--hud-aspect full"}},
               "21:9", {"--hud-aspect"}, false, "widescreen"});
  o.push_back({"cutscene_bars", kGraphics, Kind::Choice, "Cutscene framing",
               "Some scenes were only built as far as the old square screen showed, so a wide one sees "
               "where the set stops. Those shots zoom in a little so the set fills the screen, or every "
               "cutscene can play at 4:3 with black bars at the sides.",
               nullptr,
               {{"listed", "Zoom where the set runs out", ""}, {"all", "Every cutscene at 4:3", "--cutscene-bars all"},
                {"none", "Never (show the edges)", "--cutscene-bars none"}},
               "listed", {"--cutscene-bars"}, false, "widescreen"});
  /* The letterbox (src/features/graphics/widescreen.c, docs/widescreen.md): the two black
   * bars some cutscenes draw over the top and bottom of the picture. */
  o.push_back({"letterbox", kGraphics, Kind::Choice, "Cutscene letterbox",
               "The black bars above and below some cutscenes, like the intro that plays when the title "
               "screen sits idle. Hidden lets the picture and its effects fill the wide screen.",
               nullptr, {{"shown", "Shown", ""}, {"hidden", "Hidden", "--no-letterbox"}},
               "shown", {"--no-letterbox"}, false, "widescreen"});
  o.push_back({"fps", kGraphics, Kind::Choice, "Smooth motion",
               "Draws in-between pictures so the camera and models glide. Looks only: the game still "
               "thinks 30 times a second. Match the display draws as many as the screen refreshes for "
               "(165 Hz, 240 Hz and the rest), in whole steps of 30.",
               nullptr,
               {{"30", "30 (as built)", ""}, {"60", "60", "--fps 60"}, {"90", "90", "--fps 90"},
                {"120", "120", "--fps 120"}, {"144", "144", "--fps 144"},
                {"display", "Match the display", "--fps display"}},
               "30", {"--fps", "--fps-lead"}, true, nullptr});
  o.push_back({"fps_lead", kGraphics, Kind::Toggle, "Run ahead of the tick",
               "Shows each moment as soon as it is drawn and carries the motion on, which cuts a frame "
               "of delay. Something that stops sharply can overshoot a hair.",
               nullptr, {}, "off", {"--fps", "--fps-lead"}, true, "fps"});
  o.push_back({"show_fps", kGraphics, Kind::Toggle, "Show FPS",
               "A small counter in the top corner: the pictures shown each second.",
               "--show-fps", {}, "off", {"--show-fps"}, false, nullptr});
  o.push_back({"merge_draws", kGraphics, Kind::Toggle, "Fewer draws",
               "Sends the scenery to the GPU in big batches instead of thousands of small pieces: a "
               "busy village runs about twice as fast on a handheld. Texture detail can differ by a "
               "shade along a few edges.",
               "--merge-draws", {}, g_android ? "on" : "off", {"--merge-draws", "--no-merge-draws"}, false, nullptr,
               /* On Android the game merges by default (src/app/main.c), so off says so. */
               g_android ? "--no-merge-draws" : nullptr});
#ifdef __ANDROID__
  /* A dual-screen handheld's second display (the AYN Thor's bottom screen): the party, the
   * place and the battle (src/features/companion, fork). Nothing shows without one. */
  o.push_back({"companion", kGraphics, Kind::Toggle, "Second screen",
               "On a handheld with two screens, the bottom one shows the party's HP and MP, where you "
               "are, and in battle the Spirit gauge and the enemies' HP.",
               "--companion", {}, "on", {"--companion"}, false, nullptr});
#endif
  /* Anti-aliasing and texture filtering (src/features/graphics/render_options.cpp, the
   * itsendymion/aurora fork's aurora_set_msaa and aurora_set_texture_filtering). */
  o.push_back({"msaa", kGraphics, Kind::Choice, "Anti-aliasing (MSAA)",
               "Smooths the jagged steps along rigging, masts, rails and hull edges. Can't be used with cel "
               "shading's ink, Valkyria, sun shafts or real clouds, which read the shape of the scene from a "
               "picture MSAA doesn't keep.",
               nullptr, {{"off", "Off", ""}, {"4", "4x", "--msaa 4"}},
               "off", {"--msaa"}, false, nullptr, nullptr, {"cel_shade=on", "cel_shade=lines", "valkyria", "god_rays", "real_clouds"}});
  /* The console's own vertical filter (src/features/graphics/soften.cpp). */
  o.push_back({"soften", kGraphics, Kind::Toggle, "GameCube softening",
               "Blurs the picture slightly from top to bottom, menus and all, the way a GameCube does on its "
               "way to the TV. Off is sharper than the GameCube ever was.",
               "--soften", {}, "off", {"--soften"}, false, nullptr});
  o.push_back({"texture_filter", kGraphics, Kind::Choice, "Texture filtering",
               "How the 3D world's textures blend between their pixels. Sharp keeps every pixel crisp, a "
               "retro look; Smooth blends the few the game leaves blocky. Menus and text stay as they are.",
               nullptr,
               {{"game", "As the game sets it", ""}, {"sharp", "Sharp", "--texture-filter sharp"},
                {"smooth", "Smooth", "--texture-filter smooth"}},
               "game", {"--texture-filter"}, false, nullptr, nullptr, {"!psx"}});
  o.push_back({"anisotropy", kGraphics, Kind::Choice, "Anisotropic filtering",
               "Keeps decks and floors clean where they run away from the camera at a slant, instead of "
               "breaking into grain. Shows most at Resolution 1x or 2x, and costs next to nothing.",
               nullptr,
               {{"off", "Off (as built)", ""}, {"2", "2x", "--anisotropy 2"}, {"4", "4x", "--anisotropy 4"},
                {"8", "8x", "--anisotropy 8"}, {"16", "16x", "--anisotropy 16"}},
               "off", {"--anisotropy"}, false, nullptr, nullptr, {"texture_filter=sharp", "!psx"}});
  o.push_back({"bloom", kGraphics, Kind::Choice, "Bloom",
               "A glow round the bright, colourful things: Moon Stones, spells, lamps and fire. "
               "Menus and text never glow.",
               nullptr,
               {{"off", "Off", ""}, {"subtle", "Subtle", "--bloom=subtle"}, {"dreamy", "Dreamy", "--bloom=dreamy"}},
               "off", {"--bloom"}, true, nullptr});
  o.push_back({"cel_shade", kGraphics, Kind::Choice, "Cel shading",
               "Ink outlines round models and light in flat bands, like a storybook.",
               nullptr,
               {{"off", "Off", ""}, {"on", "Storybook", "--cel-shade"}, {"lines", "Ink only", "--cel-shade=lines"},
                {"bands", "Bands only", "--cel-shade=bands"}},
               "off", {"--cel-shade"}, true, nullptr});
  o.push_back({"psx", kGraphics, Kind::Choice, "PlayStation look",
               "Skies as a 1999 PlayStation game: 240 lines, dithered colour and crunchy textures. "
               "Wobbly adds the console's jittering polygons and swimming textures. Menus and text "
               "stay sharp.",
               nullptr,
               {{"off", "Off", ""}, {"on", "Wobbly", "--psx"}, {"steady", "Steady", "--psx=steady"}},
               "off", {"--psx"}, true, nullptr, nullptr,
               /* The inks are drawn at the full picture's size from normals the 240-line look
                * doesn't keep: they break into dashes and specks (Mac, 2026-12-20,
                * docs/graphics-options.md). */
               {"cel_shade=on", "cel_shade=lines", "valkyria"}});
  o.push_back({"valkyria", kGraphics, Kind::Toggle, "Valkyria",
               "The world as a coloured sketch on paper: soft painted colour, pencil lines, hatching in "
               "the shadows and a paper border, after Valkyria Chronicles (where Vyse and Aika once "
               "turned up).",
               "--valkyria", {}, "off", {"--valkyria"}, true, nullptr});
  o.push_back({"bump_map", kGraphics, Kind::Choice, "Relief",
               "Panels, rivets and grooves painted into the textures catch the light as if they stood out.",
               nullptr,
               {{"off", "Off", ""}, {"subtle", "Subtle", "--bump-map=subtle"}, {"on", "Carved", "--bump-map"},
                {"strong", "Deep", "--bump-map=strong"}, {"shiny", "Polished", "--bump-map=strong,shiny"}},
               "off", {"--bump-map"}, true, nullptr});
  o.push_back({"textures", kGraphics, Kind::Folder, "Texture pack",
               "A folder of repainted textures, named the way Dolphin names custom textures (tex1_...): "
               "PNGs, or a compressed copy of them (tools/textures/compress.py) that loads faster.",
               "--textures", {}, "", {"--textures"}, false, nullptr});
  /* The Dreamcast's textures and the cigar (docs/restorations.md). */
  o.push_back({"dreamcast_textures", kGraphics, Kind::Folder, "Dreamcast textures",
               "What the GameCube release painted over, as it first was: Vigoro's shirt, Belleza's dancer's "
               "costume, the drinks and the faces of those who had a few. And the effects it shrank, full size.",
               "--dreamcast-textures", {}, "", {"--dreamcast-textures"}, false, nullptr});
  /* The faces and the clouds have switches of their own, which take them out of whichever of
   * these is picked (main.c). */
  o.push_back({"dreamcast_textures_kinds", kGraphics, Kind::Choice, "Which Dreamcast textures",
               "The originals are the pictures that were changed, and show over a texture pack's. The full-size "
               "ones are sharper copies, mostly of battle effects; a texture pack's own come first.",
               nullptr,
               {{"both", "Both", ""},
                {"originals", "Originals", "--dreamcast-textures-use originals,faces,clouds"},
                {"full-size", "Full size", "--dreamcast-textures-use full-size,faces,clouds"}},
               "both", {"--dreamcast-textures-use"}, false, "dreamcast_textures"});
  o.push_back({"dreamcast_faces", kGraphics, Kind::Choice, "Dreamcast faces",
               "The Dreamcast's own faces, where the GameCube squeezed them and smudged the eyes: the 64-pixel "
               "faces in the field and the crew's in battle, with every blink and grin. Faces Legends drew "
               "again bigger stay. An import older than this switch lacks them: import again.",
               nullptr, {{"on", "On", ""}, {"off", "Off", "--no-dreamcast-faces"}}, "on",
               {"--no-dreamcast-faces", "--dreamcast-textures-use"}, false, "dreamcast_textures"});
  o.push_back({"dreamcast_clouds", kGraphics, Kind::Choice, "Dreamcast intro clouds",
               "The night sky's clouds round Fina's ship in the opening, and other skies like Valua's, soft as "
               "on the Dreamcast: the GameCube's have half the shades of see-through and look blotchy. An import older than this switch "
               "lacks them: import again.",
               nullptr, {{"on", "On", ""}, {"off", "Off", "--no-dreamcast-clouds"}}, "on",
               {"--no-dreamcast-clouds", "--dreamcast-textures-use"}, false, "dreamcast_textures"});
  o.push_back({"dreamcast_victory_pose", kGraphics, Kind::Toggle, "Gilder's smoking victory pose",
               "Win a battle with someone hurt and Gilder may light a cigar, as on the Dreamcast, where Legends "
               "gave him his parrot. Both stay in the game: it's a coin toss. Only the Japanese discs have the pose, "
               "and an import older than this switch lacks it: import again.",
               "--dreamcast-victory-pose", {}, "on", {"--dreamcast-victory-pose"}, false, "dreamcast_textures"});
  /* The fog, the cigars, the costume and the scenes start on, unlike the console's way the other rows begin with
   * (Endymion, 2026-12-21): they are the scenes as first made, and need nothing imported, so
   * a player sees them without having to know to look. The game's own flags stay off without
   * the launcher, so scripted runs and Dolphin comparisons are Legends' as before. */
  o.push_back({"dreamcast_fog", kGraphics, Kind::Toggle, "Dreamcast fog",
               "The fog the scenes ask for, which Legends' code skips: the opening's night flight sinks into the "
               "night's navy, burning Nasr into the dark, Alfonso's escape into black, as on the Dreamcast. "
               "Off shows them as the GameCube did. Nothing to import.",
               "--dreamcast-fog", {}, "on", {"--dreamcast-fog"}, false, nullptr});
  o.push_back({"cigar", kGraphics, Kind::Toggle, "Cigars",
               "Gilder lights up when you first meet him, as he did on the Dreamcast: the cigar, its smoke "
               "and all. His parrot, Vyse's father Dyne, a man in Nasrad and two merchants have theirs too. Off is the "
               "GameCube's cut. Nothing to import.",
               "--cigar", {}, "on", {"--cigar"}, false, nullptr});
  o.push_back({"dreamcast_dancer", kGraphics, Kind::Toggle, "Belleza's dancer costume",
               "The sheer trousers of the costume Belleza dances in, which the GameCube version made solid. "
               "The changed top is one of the Dreamcast textures. Nothing to import.",
               "--dreamcast-dancer", {}, "on", {"--dreamcast-dancer"}, false, nullptr});
  o.push_back({"dreamcast_scenes", kGraphics, Kind::Toggle, "Dreamcast scenes",
               "What the GameCube version cut from two scenes: the blood in one near the story's end, and a Nasr "
               "merchant's greeting, word and gesture. Nothing to import.",
               "--dreamcast-scenes", {}, "on", {"--dreamcast-scenes"}, false, nullptr});
  /* The US English text's fixes (docs/restorations.md), on by default. */
  o.push_back({"text_fixes", kGraphics, Kind::Choice, "Text fixes",
               "Puts right a typo in the English text: Gilder's name, spelled \"Giler\" on one line aboard "
               "the Delphinus. Your disc is not changed.",
               nullptr, {{"on", "On", ""}, {"off", "Off", "--no-text-fixes"}}, "on", {"--no-text-fixes"}, false,
               nullptr});
  o.push_back({"title_logo", kGraphics, Kind::Choice, "Title logo",
               "Which logo greets you at the title screen.",
               nullptr, {{"eternal", "Eternal", ""}, {"legends", "Legends", "--legacy-title-logo"}},
               "eternal", {"--legacy-title-logo", "--title-logo-scale"}, false, nullptr});

  /* Gameplay. */
  o.push_back({"save_anywhere", kGameplay, Kind::Toggle, "Save anywhere",
               "L + R + Z (Q + W + D on the keyboard) opens the save menu wherever the field menu could "
               "open. Even halfway up a dungeon.",
               "--save-anywhere", {}, "off", {"--save-anywhere"}, false, nullptr});
  o.push_back({"load_where_saved", kGameplay, Kind::Toggle, "Load where you saved",
               "Loading a save puts you back on the spot you saved on, facing the same way, with the "
               "camera as it was, instead of at the place's save point.",
               "--load-where-saved", {}, "off", {"--load-where-saved"}, false, nullptr});
  o.push_back({"save_files", kGameplay, Kind::Toggle, "Save files",
               "Saving and Continue go straight to your saves, no memory card to pick, and L and R turn "
               "pages: 98 saves instead of the card's 7. The first 7 are the card's own.",
               /* On from the start, unlike the console's way the other rows begin with
                * (Endymion, 2026-11-21): a player has no recordings for the card question
                * to keep. */
               "--save-files", {}, "on", {"--save-files"}, false, nullptr});
  o.push_back({"import_card", kGameplay, Kind::File, "Bring saves from Dolphin",
               "A Dolphin memory card (.raw) or a .gci: its Skies saves join yours as the game starts, "
               "each in a free file. Nothing is overwritten, and a save already here is skipped.",
               "--import-card", {}, "", {"--import-card"}, false, nullptr});
  o.push_back({"encounters", kGameplay, Kind::Choice, "Random battles",
               "Whether pirates, monsters and the occasional angry bird jump you as you travel. "
               "L + R + Start changes it during play, on foot and on the world map separately.",
               nullptr, {{"on", "On", ""}, {"off", "Off at the start", "--no-encounters"}},
               "on", {"--no-encounters", "--encounters-from"}, false, nullptr});
  o.push_back({"battles", kGameplay, Kind::Choice, "Battles",
               "Unsinkable keeps the party at full HP. Breezy also leaves every enemy one hit from "
               "defeat, in ship battles too.",
               nullptr,
               {{"normal", "As written", ""}, {"invincible", "Unsinkable", "--invincible"},
                {"easy", "Breezy", "--easy-battles"}},
               "normal", {"--easy-battles", "--invincible", "--invincible-from", "--sparring-from"}, false, nullptr});
  /* Rates (src/features/cheats/rates.c): 1x is the console's; the cheats menu's second
   * page changes them during play. */
  o.push_back({"encounter_rate", kGameplay, Kind::Choice, "How often battles find you",
               "2x means twice as many random battles for the same distance travelled, on foot and in "
               "the sky alike. The cheats menu (X for its rates page) sets the two apart.",
               nullptr,
               {{"0.25", "1/4x", "--encounter-rate 0.25"}, {"0.5", "1/2x", "--encounter-rate 0.5"},
                {"1", "As written", ""}, {"2", "2x", "--encounter-rate 2"}, {"3", "3x", "--encounter-rate 3"},
                {"4", "4x", "--encounter-rate 4"}},
               "1", {"--encounter-rate"}, false, nullptr});
  o.push_back({"hold_b", kGameplay, Kind::Toggle, "Hold B to avoid battles",
               "While B is held, no random battle starts. Let go and the danger picks up where it left off.",
               "--hold-b-skips-battles", {}, "off", {"--hold-b-skips-battles"}, false, nullptr});
  o.push_back({"exp_rate", kGameplay, Kind::Choice, "Experience",
               "What each crew member earns from a won battle, on foot or ship to ship.",
               nullptr,
               {{"off", "None", "--exp-rate off"}, {"0.5", "1/2x", "--exp-rate 0.5"}, {"1", "As written", ""},
                {"2", "2x", "--exp-rate 2"}, {"3", "3x", "--exp-rate 3"}, {"4", "4x", "--exp-rate 4"}},
               "1", {"--exp-rate"}, false, nullptr});
  o.push_back({"magic_exp_rate", kGameplay, Kind::Choice, "Magic experience",
               "What each battle teaches the Moon Stones, so new spells come sooner or later.",
               nullptr,
               {{"off", "None", "--magic-exp-rate off"}, {"0.5", "1/2x", "--magic-exp-rate 0.5"},
                {"1", "As written", ""}, {"2", "2x", "--magic-exp-rate 2"}, {"3", "3x", "--magic-exp-rate 3"},
                {"4", "4x", "--magic-exp-rate 4"}},
               "1", {"--magic-exp-rate"}, false, nullptr});
  o.push_back({"gold_rate", kGameplay, Kind::Choice, "Gold",
               "The gold a won battle leaves in the party's purse. Shop prices stay put.",
               nullptr,
               {{"off", "None", "--gold-rate off"}, {"0.5", "1/2x", "--gold-rate 0.5"}, {"1", "As written", ""},
                {"2", "2x", "--gold-rate 2"}, {"3", "3x", "--gold-rate 3"}, {"4", "4x", "--gold-rate 4"}},
               "1", {"--gold-rate"}, false, nullptr});
  o.push_back({"quick_ladders", kGameplay, Kind::Toggle, "Quick ladders",
               "Climbs ladders and ropes twice as fast. Every rung still ends where the console's does, "
               "so Vyse steps off right where he always has.",
               "--quick-ladders", {}, "off", {"--quick-ladders"}, false, nullptr});
  o.push_back({"quick_doors", kGameplay, Kind::Choice, "Quick doors",
               "Fast-forwards the doors and exits you go through, as fast-forward does: the music keeps its "
               "tempo and pitch.",
               nullptr,
               {{"off", "Off", ""}, {"on", "2x", "--quick-doors"}, {"3", "3x", "--quick-doors=3"},
                {"4", "4x", "--quick-doors=4"}},
               "off", {"--quick-doors"}, false, nullptr});
  o.push_back({"quick_diving", kGameplay, Kind::Toggle, "Quick diving",
               "The diving suit walks as fast as Vyse does on dry land. Mt. Kazai's flooded halls, "
               "without the wading.",
               "--quick-diving", {}, "off", {"--quick-diving"}, false, nullptr});
  o.push_back({"quick_moonfish", kGameplay, Kind::Toggle, "Feed several Moonfish at once",
               "At Doc's, one feeding gives Maria's bird all the Moonfish you carry, up to its next change "
               "or story scene. Every fish's gift still comes.",
               "--quick-moonfish", {}, "off", {"--quick-moonfish"}, false, nullptr});
  /* Fast-forward (src/features/fastforward, docs/fast-forward.md): the ticks faster, the
   * sound at real time. Off by default. */
  o.push_back({"fast_forward", kGameplay, Kind::Choice, "Fast-forward while held",
               "Hold L1 (LB) or Tab and the game races ahead, anywhere: battles, cutscenes, the open "
               "sky. Let go and it's back to normal. The music keeps its tempo and pitch.",
               nullptr,
               {{"off", "Off", ""}, {"2", "2x", "--fast-forward 2"}, {"3", "3x", "--fast-forward 3"},
                {"4", "4x", "--fast-forward 4"}},
               "off", {"--fast-forward"}, false, nullptr});
  o.push_back({"battle_speed", kGameplay, Kind::Choice, "Battle speed",
               "Every battle, on foot or ship to ship, plays this much faster. Click the right stick (or press `) "
               "to switch it off and on mid-fight. The music keeps its tempo and pitch.",
               nullptr,
               {{"1", "As written", ""}, {"2", "2x", "--battle-speed 2"}, {"3", "3x", "--battle-speed 3"},
                {"4", "4x", "--battle-speed 4"}},
               "1", {"--battle-speed"}, false, nullptr});
  /* The spell skip (src/features/fastforward/spell_skip.cpp, docs/fast-forward.md). */
  o.push_back({"skip_spells", kGameplay, Kind::Toggle, "Skip spells with Start",
               "Press Start during a spell, an item or an enemy's special and it's over in a blink, the way "
               "Start skips an S-move; in a ship battle, the whole turn. It plays out fast behind a dark "
               "screen, so every hit and roll is the same.",
               "--skip-spells", {}, "off", {"--skip-spells"}, false, nullptr});
  /* Battle buttons (src/features/controls/battle_buttons.c, docs/controls.md). */
  o.push_back({"battle_buttons", kGameplay, Kind::Toggle, "A button for every battle command",
               "No more turning the wheel: each command shows the button that picks it. Guard, Items, Magic and "
               "S-Move are one press away, with Focus and Run on the D-pad. Ship battles too, and there the "
               "D-pad also picks a command's turn on the grid. The stick still works.",
               "--battle-buttons", {}, "off", {"--battle-buttons"}, false, nullptr});
  o.push_back({"camera_control", kGameplay, Kind::Choice, "Camera control",
               "On foot, the right stick's up and down tilts the camera and the D-pad's up and down "
               "zooms (Vyse walks with the stick). L + R puts it back behind him. Fixed cameras stay fixed.",
               nullptr,
               {{"off", "Off", ""}, {"on", "On", "--camera-control"},
                {"inverted", "Inverted tilt", "--camera-control=inverted"}},
               "off", {"--camera-control"}, false, nullptr});
  /* Field of view (src/features/camera/camera_control.c, docs/camera-control.md). */
  o.push_back({"field_of_view", kGameplay, Kind::Choice, "Field of view",
               "See more of the world at once, on foot, at sea and in battle. Change it mid-game from the "
               "cheats menu's Tools page (L + R + Start, then Y).",
               nullptr,
               {{"100", "As the game has it", ""}, {"110", "110%", "--field-of-view 110"},
                {"120", "120%", "--field-of-view 120"}, {"130", "130%", "--field-of-view 130"}},
               "100", {"--field-of-view"}, false, nullptr});
  /* Photo mode (src/features/photo/photo_mode.cpp, docs/photo-mode.md), on by default. */
  o.push_back({"photo_mode", kGameplay, Kind::Choice, "Photo mode",
               "L + R + Y (or P) freezes the moment and hands you a free camera: fly out of the room, "
               "zoom, roll, hide the HUD, and press A to save the picture. F12 saves a screenshot any time.",
               nullptr, {{"on", "On", ""}, {"off", "Off", "--no-photo-mode"}}, "on", {"--no-photo-mode"}, false,
               nullptr});

  /* Sound. */
  o.push_back({"dreamcast_music", kSound, Kind::Folder, "Dreamcast soundtrack",
               "The Dreamcast's music in place of the GameCube's: richer instruments and the original mix. "
               "Import it from your own Dreamcast discs below, or choose a folder dcaudio made.",
               "--dreamcast-music", {}, "", {"--dreamcast-music"}, false, nullptr});
  o.push_back({"gamecube_intro_music", kSound, Kind::Toggle, "GameCube music for the opening",
               "The new game's opening, Fina's flight and Alfonso's ship, is cut to the GameCube's music, so the "
               "import plays the Dreamcast's song there at the GameCube's tempo. This plays the GameCube's own "
               "song instead, for a soundtrack imported before 1.4.2 or if you prefer it.",
               /* Off from the start: the import renders m0372_0 at the GameCube's tempo
                * (kOpeningTempo, dc_import.h; docs/audio.md, "The opening's song"). */
               "--gamecube-intro-music", {}, "off", {"--gamecube-intro-music"}, false, "dreamcast_music"});
  o.push_back({"voices", kSound, Kind::Choice, "Voices",
               "Who shouts the battle cries and speaks in the scenes: the English cast, or the original Japanese "
               "cast from the Japanese disc (Setup). The text stays in its own language.",
               nullptr, {{"en", "English", ""}, {"ja", "Japanese", "--voices ja"}},
               "en", {"--voices"}, false, "jp_disc"});
  o.push_back({"mute", kSound, Kind::Toggle, "Mute",
               "Silence on deck. Nothing plays at all.", "--mute", {}, "off", {"--mute"}, false, nullptr});

  /* Prototypes. */
  o.push_back({"live_battles", kPrototypes, Kind::Toggle, "Live battles",
               "Battles in real time: the leader moves with the stick, strikes with A and guards with R, "
               "and X opens the command ring while time crawls. No balance work has been done yet, so expect "
               "some fights to be far too easy or too hard.",
               "--live-battles", {}, "off", {"--live-battles"}, true, nullptr});
  o.push_back({"day_night", kPrototypes, Kind::Choice, "Day and night",
               "The world map's sky, fog, clouds and light turn through dawn, day, dusk and night. "
               "Looks only; battles and saves are untouched.",
               nullptr,
               {{"off", "Off", ""}, {"12", "12-minute day", "--day-night=12"}, {"24", "24-minute day", "--day-night"},
                {"48", "48-minute day", "--day-night=48"}},
               "off", {"--day-night"}, true, nullptr});
  o.push_back({"real_clouds", kPrototypes, Kind::Toggle, "Real clouds",
               "Clouds with depth in place of the painted sky: a sea of cloud below the ship and towers "
               "of cumulus above, lit by the sun, that islands stand in front of and behind.",
               "--real-clouds", {}, "off", {"--real-clouds"}, true, nullptr});
  o.push_back({"god_rays", kPrototypes, Kind::Choice, "Sun shafts",
               "A low sun behind the clouds, its light falling through the gaps in shafts.",
               nullptr,
               {{"off", "Off", ""}, {"sun", "Sunlit", "--god-rays"}, {"storm", "Stormy", "--god-rays=storm"}},
               "off", {"--god-rays"}, true, nullptr});
  /* The dialogue log (src/features/dialogue/dialogue_log.cpp, docs/dialogue-log.md). */
  o.push_back({"dialogue_log", kPrototypes, Kind::Toggle, "Dialogue log",
               "Missed a line, or back after a while? Press Back (Select, View) or Backspace for what was said "
               "before, with who said it. Each save keeps its own. Up and Down scroll, B closes it.",
               "--dialogue-log", {}, "off", {"--dialogue-log"}, true, nullptr});
  o.push_back({"lip_sync", kPrototypes, Kind::Folder, "Lip sync",
               "Mouths open and close while a line types out, from a folder of painted open-mouth faces "
               "(tools/textures/mouths.py).",
               "--lip-sync", {}, "", {"--lip-sync"}, true, nullptr});

  /* Mods. */
  o.push_back({"scripts", kMods, Kind::Choice, "Enemy scripts in Lua",
               "Enemies think in Lua converted from your disc, which is what mods change. "
               "Off: the disc's own programs, and no mods.",
               nullptr, {{"on", "On", ""}, {"off", "Off", "--no-scripts"}}, "on", {"--no-scripts", "--scripts"},
               false, nullptr});
  o.push_back({"scripts_folder", kMods, Kind::Folder, "Another scripts folder",
               "Plays the scripts and mods in this folder instead of the game's own.",
               "--scripts", {}, "", {"--scripts", "--no-scripts"}, false, "scripts"});
  o.push_back({"files", kMods, Kind::Folder, "Loose files",
               "Plays with the files in this folder, laid out as the disc is, in place of the disc's.",
               "--files", {}, "", {"--files"}, false, nullptr});
  o.push_back({"tables", kMods, Kind::Folder, "Data tables",
               "Items, weapons, spells and the rest as edited in this folder (--extract-tables writes them).",
               "--tables", {}, "", {"--tables"}, false, nullptr});
  o.push_back({"map_objects", kMods, Kind::Folder, "Map objects",
               "Each map's people, chests and doors as edited in this folder (--extract-maps writes them).",
               "--map-objects", {}, "", {"--map-objects"}, false, nullptr});

  /* Controls: the touch controls (src/features/controls/touch_controls.cpp, docs/controls.md),
   * on Android, where a phone or a tablet may have no controller. Listed above the keys. */
  if (g_android) {
    o.push_back({"touch_controls", kControls, Kind::Choice, "Touch controls",
                 "A GameCube pad on the screen: the stick and the D-pad under your left thumb, A, B, X, Y and "
                 "the C-stick under your right. Without a controller it shows from the start; pick one up and it gets out "
                 "of the way, and a touch brings it back.",
                 nullptr,
                 {{"auto", "When there's no controller", ""}, {"on", "Always", "--touch-controls on"},
                  {"off", "Never", "--touch-controls off"}},
                 "auto", {"--touch-controls"}, false, nullptr});
    o.push_back({"touch_style", kControls, Kind::Choice, "Face buttons",
                 "The GameCube's own arrangement (a big A with B, X and Y round it), or a plain diamond like a "
                 "Switch's or an Xbox's, with A at the bottom, B left, X right and Y on top.",
                 nullptr, {{"gamecube", "GameCube", ""}, {"diamond", "Diamond, like a Switch", "--touch-style diamond"}},
                 "gamecube", {"--touch-style"}, false, nullptr});
    o.push_back({"touch_size", kControls, Kind::Choice, "Touch controls' size",
                 "Bigger buttons for big thumbs, smaller ones to see more of the sky.", nullptr,
                 {{"small", "Small", "--touch-size small"}, {"medium", "Medium", ""},
                  {"large", "Large", "--touch-size large"}},
                 "medium", {"--touch-size"}, false, nullptr});
    o.push_back({"touch_opacity", kControls, Kind::Choice, "Touch controls' strength",
                 "How much the pad shows over the game.", nullptr,
                 {{"35", "Faint", "--touch-opacity 35"}, {"60", "Medium", ""}, {"85", "Bold", "--touch-opacity 85"}},
                 "60", {"--touch-opacity"}, false, nullptr});
  }
  return o;
}

std::string trim(const std::string &text) {
  size_t first = text.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) {
    return {};
  }
  size_t last = text.find_last_not_of(" \t\r\n");
  return text.substr(first, last - first + 1);
}

std::vector<std::string> split(const char *args) {
  std::vector<std::string> out;
  std::istringstream stream(args != nullptr ? args : "");
  std::string token;
  while (stream >> token) {
    out.push_back(token);
  }
  return out;
}

/* Whether a path option is in use: it has a path and its ".use" switch is not off. */
bool path_used(const Settings &settings, const Option &option) {
  return !settings.get(option).empty() && settings.get(std::string(option.id) + ".use") != "off";
}

/* Whether an option counts as on, for another's `needs`. */
bool counts(const Settings &settings, const Option &option) {
  std::string value = settings.get(option);
  switch (option.kind) {
  case Kind::Toggle:
    return value == "on";
  case Kind::Choice:
    if (value == "on") {
      return true;
    }
    for (const Choice &choice : option.choices) {
      if (value == choice.value) {
        return choice.args[0] != 0;
      }
    }
    return false;
  default:
    return path_used(settings, option);
  }
}

/* Whether the command line holds a choice's flags: "--msaa 4" (the flag and its value) or
 * "--cel-shade=lines" (in one), or a bare "--bloom" given alone. */
bool base_holds(const BaseArgs &base, const char *args) {
  std::vector<std::string> tokens = split(args);
  if (tokens.empty()) {
    return false;
  }
  std::string flag = tokens[0];
  std::string value = tokens.size() > 1 ? tokens[1] : "";
  if (size_t equals = flag.find('='); equals != std::string::npos) {
    value = flag.substr(equals + 1);
    flag = flag.substr(0, equals);
  }
  if (!base.has(flag.c_str())) {
    return false;
  }
  return value.empty() ? base.value(flag.c_str()).empty() || base.value(flag.c_str()).rfind("--", 0) == 0
                       : base.value(flag.c_str()) == value;
}

/* The option's value as the command line decides it, for one that is locked: the choice whose
 * flags it holds (else the initial), or a toggle's on or off. */
std::string locked_value(const Option &option, const BaseArgs &base) {
  switch (option.kind) {
  case Kind::Toggle:
    return option.flag != nullptr && base.has(option.flag) ? "on" : "off";
  case Kind::Choice:
    for (const Choice &choice : option.choices) {
      if (choice.args[0] != 0 && base_holds(base, choice.args)) {
        return choice.value;
      }
    }
    /* A bare flag no choice has as its own ("--bloom") is the first look it can have. */
    for (const Choice &choice : option.choices) {
      const std::string first = split(choice.args).empty() ? "" : split(choice.args)[0];
      const size_t equals = first.find('=');
      if (equals != std::string::npos && base_holds(base, first.substr(0, equals).c_str())) {
        return choice.value;
      }
    }
    return option.initial;
  default:
    return option.flag != nullptr ? base.value(option.flag) : "";
  }
}

/* Whether an option is on for a clash, as saved or as the command line decides it (not as
 * other clashes leave it, so the rules below never go round in a circle): on at all
 * (`value` empty), or set to `value`. */
bool clash_on(const Option &option, const std::string &value, const Settings &settings, const BaseArgs &base) {
  if (locked(option, base)) {
    std::string now = locked_value(option, base);
    if (!value.empty()) {
      return now == value;
    }
    return now != option.initial && now != "off" && !now.empty();
  }
  if (!needs_met(option, settings, base)) {
    return false;
  }
  if (!value.empty()) {
    return settings.get(option) == value;
  }
  return counts(settings, option);
}

/* "id" or "id=value", split. */
std::pair<std::string, std::string> clash_parts(const char *entry) {
  std::string text = entry;
  size_t equals = text.find('=');
  if (equals == std::string::npos) {
    return {text, ""};
  }
  return {text.substr(0, equals), text.substr(equals + 1)};
}

/* One clash between `option` and another: the other option, the value of each that clashes
 * (empty: on at all). */
struct Clash {
  const Option *other;
  std::string other_value;
  std::string my_value;
  bool yields = false; /* "!id": `option` does nothing while the other is on, so always gives way */
};

std::vector<Clash> clashes_of(const Option &option) {
  std::vector<Clash> out;
  for (const char *entry : option.clashes) {
    bool yields = entry[0] == '!';
    auto [id, value] = clash_parts(entry + (yields ? 1 : 0));
    if (const Option *other = find(id)) {
      out.push_back({other, value, "", yields});
    }
  }
  for (const Option &other : options()) {
    for (const char *entry : other.clashes) {
      if (entry[0] == '!') {
        continue; /* one way: `other` gives way, never `option` */
      }
      auto [id, value] = clash_parts(entry);
      if (id == option.id) {
        out.push_back({&other, "", value});
      }
    }
  }
  return out;
}

/* Whether a clash with an option the command line turns on keeps `option` off (so it is off
 * for its own clashes too). */
bool yields_to_command_line(const Option &option, const Settings &settings, const BaseArgs &base) {
  if (locked(option, base)) {
    return false;
  }
  for (const Clash &clash : clashes_of(option)) {
    if (locked(*clash.other, base) && clash_on(*clash.other, clash.other_value, settings, base) &&
        clash_on(option, clash.my_value, settings, base)) {
      return true;
    }
  }
  return false;
}

/* Whether the clash keeps `option` (at `mine`, its clashing value) from being used: the other
 * is on, and either this one isn't or the other is listed first (when both are on the first
 * wins, so the player can always turn it off and free the other). One the command line
 * decides is never kept from it, and beats one it doesn't. */
bool clash_blocks(const Option &option, const Clash &clash, const std::string &mine, const Settings &settings,
                  const BaseArgs &base) {
  if (locked(option, base) || !clash_on(*clash.other, clash.other_value, settings, base)) {
    return false; /* the command line decides this one */
  }
  if (locked(*clash.other, base)) {
    return true; /* the command line's beats the settings' */
  }
  if (yields_to_command_line(*clash.other, settings, base)) {
    return false; /* the other is kept off by the command line */
  }
  if (clash.yields) {
    return true; /* this one does nothing while the other is on */
  }
  return !clash_on(option, mine, settings, base) || clash.other < &option;
}

} // namespace

std::string saved_setting(const std::string &folder, const std::string &id) {
  Settings settings;
  settings.load(folder + "launcher.ini");
  return settings.get(id);
}

const Option *blocker(const Option &option, const Settings &settings, const BaseArgs &base) {
  for (const Clash &clash : clashes_of(option)) {
    if (clash.my_value.empty() && clash_blocks(option, clash, "", settings, base)) {
      return clash.other;
    }
  }
  return nullptr;
}

const Option *choice_blocker(const Option &option, const Choice &choice, const Settings &settings,
                             const BaseArgs &base) {
  for (const Clash &clash : clashes_of(option)) {
    if (clash.my_value == choice.value && clash_blocks(option, clash, clash.my_value, settings, base)) {
      return clash.other;
    }
  }
  return nullptr;
}

void set_handheld(bool on) { g_handheld = on; }

void set_disc_european(bool on) { g_disc_european = on; }

bool handheld() { return g_handheld; }

void set_android(bool on) { g_android = on; }

bool android() { return g_android; }

const char *advice(const Option &option, const Settings &settings, const BaseArgs &base, bool *warning) {
  *warning = false;
  const Option *merge = find("merge_draws");
  /* An option the command line decides is left to it. */
  if (!g_android || merge == nullptr || locked(*merge, base) || locked(option, base) ||
      effective(*merge, settings, base) == "on") {
    return nullptr;
  }
  const std::string id = option.id;
  if (id == "merge_draws") {
    return "recommended on Android";
  }
  if (id == "fps" && effective(option, settings, base) != option.initial) {
    *warning = true;
    return "turn on Fewer draws, below";
  }
  return nullptr;
}

const std::vector<Option> &options() {
  static const std::vector<Option> all = make_options();
  return all;
}

const Option *find(const std::string &id) {
  for (const Option &option : options()) {
    if (id == option.id) {
      return &option;
    }
  }
  return nullptr;
}

std::string Settings::get(const Option &option) const {
  auto it = values.find(option.id);
  return it != values.end() ? it->second : std::string(option.initial);
}

std::string Settings::get(const std::string &id) const {
  if (const Option *option = find(id)) {
    return get(*option);
  }
  auto it = values.find(id);
  return it != values.end() ? it->second : std::string();
}

bool Settings::on(const std::string &id) const { return get(id) == "on"; }

bool Settings::load(const std::string &path) {
  std::ifstream file(path);
  if (!file) {
    return false;
  }
  std::string line;
  while (std::getline(file, line)) {
    line = trim(line);
    if (line.empty() || line[0] == '#') {
      continue;
    }
    size_t equals = line.find('=');
    if (equals == std::string::npos) {
      continue;
    }
    values[trim(line.substr(0, equals))] = trim(line.substr(equals + 1));
  }
  /* Bloom had a "Glowing" (on) until 1.6.1, which was Subtle by another name. */
  if (get("bloom") == "on") {
    values["bloom"] = "subtle";
  }
  return true;
}

bool Settings::save(const std::string &path) const {
  std::ofstream file(path, std::ios::trunc);
  if (!file) {
    return false;
  }
  file << "# Skies Eternal launcher settings (docs/launcher.md). The launcher rewrites this file\n"
          "# each time it sets sail; each line is an option's id and its value.\n";
  for (const auto &[key, value] : values) {
    file << key << " = " << value << "\n";
  }
  return static_cast<bool>(file);
}

bool BaseArgs::has(const char *flag) const {
  size_t length = std::char_traits<char>::length(flag);
  for (const std::string &arg : args) {
    if (arg == flag || (arg.size() > length && arg.compare(0, length, flag) == 0 && arg[length] == '=')) {
      return true;
    }
  }
  return false;
}

std::string BaseArgs::value(const char *flag) const {
  size_t length = std::char_traits<char>::length(flag);
  for (size_t i = 0; i < args.size(); ++i) {
    if (args[i] == flag && i + 1 < args.size()) {
      return args[i + 1];
    }
    if (args[i].size() > length && args[i].compare(0, length, flag) == 0 && args[i][length] == '=') {
      return args[i].substr(length + 1);
    }
  }
  return {};
}

bool locked(const Option &option, const BaseArgs &base) {
  for (const char *owner : option.owners) {
    if (base.has(owner)) {
      return true;
    }
  }
  return false;
}

bool needs_met(const Option &option, const Settings &settings, const BaseArgs &base) {
  if (option.needs == nullptr) {
    return true;
  }
  const Option *need = find(option.needs);
  return need != nullptr && !locked(*need, base) && counts(settings, *need);
}

bool choice_met(const Choice &choice, const Settings &settings, const BaseArgs &base) {
  if (choice.needs == nullptr) {
    return true;
  }
  if (g_disc_european && std::string(choice.needs) == "eu_disc") {
    return true;
  }
  const Option *need = find(choice.needs);
  if (need == nullptr) {
    return false;
  }
  return locked(*need, base) ? true : counts(settings, *need);
}

std::string effective(const Option &option, const Settings &settings, const BaseArgs &base) {
  std::string value = settings.get(option);
  if (option.kind == Kind::Choice) {
    for (const Choice &choice : option.choices) {
      if (value == choice.value &&
          (!choice_met(choice, settings, base) || choice_blocker(option, choice, settings, base) != nullptr)) {
        return option.initial;
      }
    }
  }
  return value;
}

std::vector<std::string> settings_args(const Settings &settings, const BaseArgs &base) {
  std::vector<std::string> out;
  for (const Option &option : options()) {
    if (locked(option, base) || !needs_met(option, settings, base) || blocker(option, settings, base) != nullptr) {
      continue;
    }
    std::string value = effective(option, settings, base);
    std::vector<std::string> args;
    switch (option.kind) {
    case Kind::Toggle:
      if (value == "on" && option.flag != nullptr) {
        args.push_back(option.flag);
      } else if (value == "off" && option.off_flag != nullptr) {
        args.push_back(option.off_flag);
      }
      break;
    case Kind::Choice:
      for (const Choice &choice : option.choices) {
        if (value == choice.value) {
          args = split(choice.args);
        }
      }
      break;
    case Kind::File:
    case Kind::Folder:
      if (option.flag != nullptr && path_used(settings, option)) {
        args.push_back(option.flag);
        args.push_back(value);
      }
      break;
    }
    /* --fps-lead is --fps with the pictures ahead of the tick: the same count. */
    if (std::string(option.id) == "fps" && !args.empty() && settings.on("fps_lead")) {
      args[0] = "--fps-lead";
    }
    out.insert(out.end(), args.begin(), args.end());
  }
  return out;
}

/* A mod folder's mod.txt: its `name:`, `author:` and `link:` (an http(s) page only), and
 * whether it says `starts: off`. */
static void read_mod_txt(const std::filesystem::path &folder, Mod *mod, bool *starts_off) {
  std::ifstream file(folder / "mod.txt");
  std::string line;
  while (std::getline(file, line)) {
    size_t colon = line.find(':');
    if (colon == std::string::npos) {
      continue;
    }
    std::string key = trim(line.substr(0, colon)), value = trim(line.substr(colon + 1));
    if (key == "name") {
      mod->title = value;
    } else if (key == "author") {
      mod->author = value;
    } else if (key == "link" && (value.rfind("https://", 0) == 0 || value.rfind("http://", 0) == 0)) {
      mod->link = value;
    } else if (key == "starts") {
      *starts_off = value == "off";
    }
  }
}

std::vector<Mod> read_mods(const std::string &scripts_folder, bool *has_order_file) {
  namespace fs = std::filesystem;
  std::vector<Mod> mods;
  std::error_code error;
  fs::path folder = fs::path(scripts_folder) / "mods";
  std::set<std::string> folders;
  for (const auto &entry : fs::directory_iterator(folder, error)) {
    if (entry.is_directory(error)) {
      folders.insert(entry.path().filename().string());
    }
  }
  std::ifstream order(folder / "load_order.txt");
  *has_order_file = static_cast<bool>(order);
  std::set<std::string> listed;
  if (order) {
    std::string line;
    while (std::getline(order, line)) {
      line = trim(line);
      if (line.empty() || line[0] == '#' || listed.count(line) != 0 || folders.count(line) == 0) {
        continue;
      }
      listed.insert(line);
      Mod mod{line, true, "", "", ""};
      bool starts_off = false;
      read_mod_txt(folder / line, &mod, &starts_off);
      mods.push_back(mod);
    }
  }
  for (const std::string &name : folders) {
    if (listed.count(name) != 0) {
      continue;
    }
    bool hidden = name[0] == '.' || name[0] == '_';
    if (name[0] == '.') {
      continue;
    }
    Mod mod{name, false, "", "", ""};
    bool starts_off = false;
    read_mod_txt(folder / name, &mod, &starts_off);
    mod.enabled = !*has_order_file && !hidden && !starts_off;
    mods.push_back(mod);
  }
  return mods;
}

bool write_mods(const std::string &scripts_folder, const std::vector<Mod> &mods) {
  std::ofstream file(std::filesystem::path(scripts_folder) / "mods" / "load_order.txt", std::ios::trunc);
  if (!file) {
    return false;
  }
  file << "# Which mods load, in order; a later mod wins (docs/modding/enemy-scripts.md).\n"
          "# The launcher writes this file; a mod not listed here is not loaded.\n";
  for (const Mod &mod : mods) {
    if (mod.enabled) {
      file << mod.name << "\n";
    }
  }
  return static_cast<bool>(file);
}

const ControlLabel &control_label(int control) {
  /* What each does is from the decomp where it is given: X opens the field menu
   * (field_menu_opener_task), Start shows or hides the minimap on foot
   * (minimap_toggle_on_start), L and R and the C-stick turn the camera (docs/camera-control.md),
   * L + R + Z saves anywhere (docs/saves.md). */
  static const ControlLabel labels[SKIES_CONTROL_COUNT] = {
      {"A", "Buttons", "Confirm, talk"},
      {"B", "Buttons", "Cancel"},
      {"X", "Buttons", "Open the menu"},
      {"Y", "Buttons", ""},
      {"Z", "Buttons", "With L and R: save anywhere"},
      {"Start", "Buttons", "Minimap on foot"},
      {"L", "Buttons", "Turn the camera"},
      {"R", "Buttons", "Turn the camera"},
      {"Up", "Stick", "Move"},
      {"Down", "Stick", "Move"},
      {"Left", "Stick", "Move"},
      {"Right", "Stick", "Move"},
      {"Up", "D-pad", ""},
      {"Down", "D-pad", ""},
      {"Left", "D-pad", ""},
      {"Right", "D-pad", ""},
      {"Up", "C-stick", ""},
      {"Down", "C-stick", ""},
      {"Left", "C-stick", "Turn the camera"},
      {"Right", "C-stick", "Turn the camera"},
  };
  static const ControlLabel none = {"", "", ""};
  return control >= 0 && control < SKIES_CONTROL_COUNT ? labels[control] : none;
}

const char *layout_label(int layout) {
  switch (layout) {
  case SKIES_LAYOUT_DOLPHIN:
    return "Dolphin's";
  case SKIES_LAYOUT_WASD:
    return "WASD";
  default:
    return "";
  }
}

const std::vector<const char *> &lookout_lines() {
  static const std::vector<const char *> lines = {
      "Lookout reports clear skies and a light breeze off the Blue Moon.",
      "Rigging checked twice. Mostly.",
      "Charts updated. Several islands have drifted a little.",
      "All hands accounted for. The cook is still counting.",
      "Cannons polished, harpoons sharpened, snacks rationed.",
      "Sails patched where something with very large teeth tried them.",
      "The sky below the clouds goes on a long way. Best not to check how far.",
      "Somebody has been feeding the ship's cat Moon Berries again.",
      "Weather: fair. Odds of a sky whale: never zero.",
      "The helm sticks a little to port. Charming, really.",
  };
  return lines;
}

} // namespace skies::launcher
