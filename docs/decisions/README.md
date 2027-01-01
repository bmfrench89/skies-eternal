# Decisions

| Record | Decision |
| --- | --- |
| [0001](0001-decomp-as-pinned-submodule.md) | Consume the decomp as a pinned, read-only submodule |
| [0003](0003-native-lp64-execution-model.md) | Run the decomp's C natively as 64-bit code |
| [0004](0004-build-time-transforms.md) | Mechanical build-time transforms alongside hand overrides |
| [0005](0005-runtime-retail-data.md) | Load retail data from the user's disc at startup |
| [0006](0006-musyx-over-host-dsp.md) | Compile MusyX from the decomp over a host DSP |
| [0007](0007-own-the-game-code-after-boot.md) | Boot first, then make the game code the port's own |
| [0008](0008-shared-state-and-guest-addresses.md) | One shared object per retail label; guest addresses in 32-bit slots |
| [0009](0009-field-tasks-and-actors.md) | Field tasks keep a host header; actors keep retail layout |
| [0010](0010-battle-objects-and-data.md) | Battle members, globals and state keep retail layout; the battle object keeps a host state pointer; battle files are converted at load |
| [0011](0011-dolphin-as-rendering-oracle.md) | Dolphin is the oracle for what the port draws |
| [0012](0012-menu-objects.md) | Menu screen table and node payloads keep retail layout; their address words are guest addresses |
| [0013](0013-floating-point-fidelity.md) | Floating point the way retail computed it: float/double prototypes and fused multiply-add |
| [0014](0014-layout-driven-transforms.md) | Derive mechanical layout changes and disc conversions from tables; first work of the next milestone |
| [0015](0015-disc-read-timing.md) | Disc reads take the console drive's time |
| [0016](0016-memory-card-saves.md) | Memory card saves in retail's format: the card menu's payload keeps retail layout, the save image is converted at the card |
| [0017](0017-save-anywhere.md) | Save anywhere (`--save-anywhere`, L + R + Z) opens the game's own save menu where the field menu could open |
| [0018](0018-dreamcast-music.md) | Offer the Dreamcast soundtrack, rendered offline from the user's own discs (proposed) |
| [0019](0019-aurora-fork.md) | Carry the port's aurora changes on the itsendymion/aurora fork |
| [0020](0020-cheats-menu.md) | A cheats menu the controller drives (L + R + Start), recorded with the session; random battles on foot and on the world map |
| [0021](0021-restructure-into-modules.md) | Restructure the decomp units into modules: import once, consolidate module by module, add-ons behind options, hooks and a game-state interface |
| [0022](0022-function-names.md) | Give the game's functions names: one table (`config/names.json`), applied by `tools/port/names.py`, only where a function is understood; the retail address stays in the marker |
| [0023](0023-scripting-language.md) | Script enemies in embedded, sandboxed Lua 5.4, converted from the player's own disc and proven against its programs; constants, never strings |
| [0024](0024-field-scripts-compile-to-bytecode.md) | Field scripts in a Lua subset compiled to the game's own bytecode at load, proven per file at extraction; full Lua only through one escape command |
| [0025](0025-game-tables-in-lua.md) | The game's data tables (items, spells, moves, shops, crew, ships, growth) as Lua patches, every field named in one schema, proven byte for byte, applied before the data loads |
| [0026](0026-map-objects.md) | Map object lists as Lua, extracted from the player's disc, round-tripped byte for byte and matched by fingerprint; edits play through a block of their own |
| [0027](0027-models-as-gltf.md) | Models, animations and cameras as glTF, exported as the game draws them and written back by patching the disc's file; proven by comparing what the game would draw, over the whole disc |
| [0028](0028-effect-scripts-as-lua-tables.md) | Battle effect files (.std, .sst) as Lua tables built back to the retail bytes, proven byte for byte over what the game reads at extraction |
| [0029](0029-mod-files.md) | Mods replace whole disc files (models and any other) through aurora's DVD overlay: each mod's `files/` folder in load order, then `--files`; put in place after the converters read the disc |
| [0030](0030-launcher.md) | A launcher in the game's own window (aurora's ImGui), whose only output is the command line main then reads; one table of options; settings in launcher.ini beside the scripts folder |
| [0031](0031-retail-disc-polls.md) | Under `--fast`, a disc poll moves the clock only when it spins (`--retail-disc-polls`); opt-in until the playthrough recordings are done, then the default |
| [0032](0032-save-files.md) | Save files: the card menu skips its card question and pages its seven-row list over 98 files in slot A's folder, the first seven the card's; off by default so recorded sessions replay as before |
| [0033](0033-load-where-saved.md) | Load where saved: a load's placement, camera, colour, lights and ship map become the saved ones, recorded in image bytes retail never uses; off by default |
| [0034](0034-steam-deck.md) | The Steam Deck and Linux download: a tarball built on Ubuntu 22.04 for x86-64-v3 (FMA for the fused sources) with the C++ runtime linked in; the Deck a handheld like Android; nothing in Game Mode needs a keyboard or a file picker |
| [0035](0035-global-names.md) | Give the game's globals names: a `data` section in `config/names.json` (name, what, evidence), applied by `names.py`; the tools that read labels go through the table, so generated layouts stay keyed by address |
| [0036](0036-mac-app.md) | Ship the Mac as `Skies Eternal.app` in a DMG: Apple silicon, macOS 13 on, self-contained (the `macos-app` preset builds SDL3 and the rest in), signed ad hoc under `io.github.itsendymion.skieseternal`, nothing of the builder's in what ships |
| [0037](0037-flatpak.md) | Ship a Flatpak of the Linux download beside the tarball: it repacks the tarball, opens only where the launcher looks, and shares the game folder |
| [0039](0039-windows-zip.md) | Ship Windows as a zip of `SkiesEternal/`, no installer: built in CI with clang-cl, the Visual C++ runtime app-local, a GUI program logging to a file in `%APPDATA%\Skies Eternal`, the ship icon and Endymion's version information in the .exe, unsigned |
| [0040](0040-float-constants-as-literals.md) | The compiler's `.sdata2` float and double constants are written as literals with the DOL's bits (`tools/port/floatlits.py`), proven by a bit check and the replay suite; the one exception to keeping retail data out of git |
| [0042](0042-built-in-system-font.md) | Build in Dolphin's free stand-in for the console's IPL font (Droid Sans, Apache 2.0, `assets/font`): the player's own `--font` still wins, the launcher's font row is optional, and a font that won't load falls back to it |
| [0043](0043-integer-division-by-zero.md) | An integer division by zero gives the GameCube's result on x86-64, from a fault handler |
| [0044](0044-game-launchers.md) | List the port on RecompLauncher and Quiver Launcher: `recomplauncher.json` in every download, `--play` for their Play, `RECOMPLAUNCHER_DATA` as the port's own folder, debug files named so neither takes them for the game, and a Mac zip |
| [0045](0045-mod-rules.md) | Mod rules: a mod's `rules.lua` sets named numbers of the game's code (Prophecy's power, the shop limit, the encounter scale), the console's value until a mod sets one |
| [0046](0046-language-from-a-second-disc.md) | Other languages come from a second disc layered over the US one: the US disc stays the base, the European disc lends its files through the DVD overlay, `--language` picks one from a list that community translations can join (English is the US disc alone; other languages tested where runs reach them, marked as looking for testers), the game code changes only where a language meets it, and nothing from either disc is committed |
| [0047](0047-european-disc-alone.md) | The European disc plays alone: the loader rebuilds its DOL's data in the US layout from a generated map of addresses (`config/regions/GEAP8P.json`, `tools/region/dolmap.py`), checked byte for byte against the US DOL and by SHA-1 at load; the port keeps running its US code; looking for testers |
| [0048](0048-japanese-text.md) | Japanese text from the Japanese disc over the US one: the US code, scripts and data stay, and the font, each script's messages and the executable's text come from the Japanese disc by a generated map of addresses |
| [0049](0049-european-menu-text.md) | French, German and Spanish menus, items and battle text from the European disc's string tables, put into the US data at load by a generated map of addresses and table indices, with the European executable's layout shifts |
| [0050](0050-windows-x86-64-v3.md) | Build Windows for x86-64-v3, the download included: its FMA makes the fused sources round as on the Mac, the Steam Deck and the Gekko; costs PCs without AVX2 and FMA (mostly pre-2013), which get a message |
| [0051](0051-dreamcast-textures.md) | The Dreamcast's textures are imported from the player's own discs, matched to their GameCube disc on their machine; the originals load above a texture pack and the full-size copies below it; off by default |
| [0052](0052-starter-shader-cache.md) | The starter shader cache (pipeline configs from playing on the Mac, no disc assets or strings, frame numbers turned into ranks) is committed and ships in every APK and, since 2.0, every desktop download; `pipeline_seed.py check` fails when an aurora change leaves it stale |
| [0053](0053-photo-mode.md) | Photo mode freezes one tick, drawn with view culling off, and replays it under a free camera every display frame (zoom and far plane through the aurora fork's replay lens); the game sees the controller released, so pad recordings stay valid; no typed console |
| [0054](0054-scene-layer-in-rust.md) | 2.0 keeps the game's deterministic 30 Hz tick and draws from a retained scene recorded at the engine's draw functions; the scene layer and renderer are Rust behind a plain C header, the game code stays C until a call-by-call harness moves it; the Vita stays on 1.x |
| [0055](0055-launcher-in-rust.md) | The 2.0 launcher moves to Rust unchanged in look, still drawn with aurora's Dear ImGui through a small C layer; 1.x keeps the C++ one |
| [0056](0056-save-states.md) | 2.0's save states are a copy of the game's memory between two frames, for the build that made them; the Mac program starts at a fixed address so its pointers hold; a quick slot and eight numbered ones, on by default |
| [0057](0057-options-in-the-game.md) | 2.0 opens the launcher's options over the stopped game; one table says what each option does, at the start and between two frames |
| [0058](0058-language-mods.md) | Languages made by players: a mod folder with its own name in the language list |
| [0059](0059-scene-drawing-by-default.md) | On 2.0's branch the scene path draws every tick by default, with true half-way poses and what is out of sight left out; `SKIES_SCENE=0` draws as 1.x does |
| [0061](0061-new-game-plus.md) | A New Game+ hands over the characters, gear, items and gold of a save from Soltis, not the crew, ship or key items, and enemies rise to the party's level |
| [0062](0062-portable-download.md) | A second Windows zip, the same program with `portable.txt` beside it, keeps everything it writes in its own `userdata/`; it stops rather than fall back to AppData |
| [0063](0063-automatic-saves.md) | Automatic saves: every few minutes, when nobody is steering, a save state and an ordinary save together, three of each in places of their own; Continue opens on the newest, on in the launcher |
| [0064](0064-chinese-disc.md) | The fan translation of the Japanese disc into Chinese plays as a language of its own, `zh`, from the player's image; the port knows the disc by its font and holds none of the translation |
| [0066](0066-new-version-notice.md) | The launcher asks GitHub for the newest release's version and says when this one is older: a notice and a link, never a download; the system's curl asks, nothing of the player is sent, and Android has none of it |
