#!/usr/bin/env bash
# The configuration checks, run locally before pushing a pull request. CI no longer
# runs them on pull requests (Actions minutes are budgeted); the Build workflow's
# "Configuration checks" job runs the same steps when it is started by hand.
#
# Needs the submodules (git submodule update --init), cmake, ninja, clang and
# `pip install libclang==18.1.1`.
set -euo pipefail
cd "$(dirname "$0")/.."

step() { printf '\n== %s\n' "$1"; }

step "The decomp regions copy is current (decision 0038)"
python3 tools/port/decomp.py regions
step "The module map is current (decision 0021)"
python3 tools/port/modules.py check
step "Tool tests"
python3 -m unittest discover -s tools/port -p "test_*.py"
python3 -m unittest discover -s tools/coverage -p "test_*.py"
python3 -m unittest discover -s tools/models -p "test_*.py"
python3 -m unittest discover -s tools/scripting -p "test_*.py"
python3 -m unittest discover -s tools/textures -p "test_*.py"
python3 -m unittest discover -s tools/region -p "test_*.py"
python3 -m unittest discover -s tools/language -p "test_*.py"
python3 -m unittest discover -s tools/android -p "test_*.py"
python3 -m unittest discover -s tools/run -p "test_*.py"
step "The starter shader cache matches aurora (decision 0052)"
python3 tools/android/pipeline_seed.py check
step "The generated SDK bridge is current"
python3 tools/port/bridge.py check
step "The retail data layouts are current"
cmake --preset units-only >/dev/null
python3 tools/port/datalayout.py check
step "The function names table and the tree agree"
python3 tools/port/names.py check
step "Declarations agree with definitions on float and double"
python3 tools/port/prototypes.py check
step "No call through a cast is converted in place by the optimiser, and every call passes its arguments in the registers, classes and widths Windows x64 reads them in"
python3 tools/port/callcheck.py check
step "No call uses the result of a function defined void"
python3 tools/port/voidresult.py check
step "No statement draws from the random chain twice in an order C leaves open"
python3 tools/port/randorder.py check
step "No float converts to an unsigned integer where x86-64 and the Gekko disagree"
python3 tools/port/floatcast.py check
step "No extern retail array x86-64 may take as 16-byte aligned at an address that is not (decision 0034)"
python3 tools/port/aligncheck.py check
step "Retail tables and shared globals agree with the units that read them"
python3 tools/port/layoutcheck.py check
step "The enemy scripts' API table and what is generated from it agree (decision 0023)"
python3 tools/scripting/script_api.py check
step "The field scripts' API table and what is generated from it agree (decision 0024)"
python3 tools/scripting/field_api.py check
step "The effect-command schema agrees with the converter's layout table"
python3 tools/effects/effects.py check
python3 -m unittest discover -s tools/effects -p "test_*.py"
step "Effect files: every made-up command, record and stage type to Lua and back, and the errors (decision 0028)"
cmake --build --preset units-only --target effects_tests >/dev/null
build/units-only/effects_tests
step "Effect patches: a mod's scenes and records replace and join a file's, and bad patches are refused (docs/new-moves.md)"
cmake --build --preset units-only --target effect_merge_tests >/dev/null
build/units-only/effect_merge_tests
step "Effect files the mods build at start-up: patched ones, and new ones for a new enemy (docs/modding/files.md)"
cmake --build --preset units-only --target mod_effects_tests >/dev/null
build/units-only/mod_effects_tests
step "Lua scripting: sandbox, converter, and the converted Lua matches its program on every path"
cmake --build --preset units-only --target scripting_tests >/dev/null
build/units-only/scripting_tests
step "The pagoda's seven fights, from the bundled mod's own script, on a stand-in battle (docs/twin-dragon-pagoda.md)"
cmake --build --preset units-only --target pagoda_fights_tests >/dev/null
build/units-only/pagoda_fights_tests
step "The Crewless Ship's seven fights, the same way (docs/crewless-ship.md)"
cmake --build --preset units-only --target crewless_fights_tests >/dev/null
build/units-only/crewless_fights_tests
step "Disc mods to Lua patches, on a made-up disc and mod (docs/modding/disc-mods.md)"
cmake --build --preset units-only --target enemy_ai_lua >/dev/null
python3 -m unittest discover -s tools/mods -p "test_*.py"
step "The bundled mods' enemy scripts give the API's questions only values the game takes (config/script_api.json)"
python3 tools/mods/check_enemy_calls.py
step "Field scripts: decompile, compile back and compare, on made-up scripts (decision 0024)"
cmake --build --preset units-only --target field_script_tests >/dev/null
build/units-only/field_script_tests
step "Mod rooms: every field script of the bundled mods compiles, with its text and names"
cmake --build --preset units-only --target mod_rooms_tests >/dev/null
build/units-only/mod_rooms_tests
step "Mod models: the game's readers and converters take every model file the bundled mods ship"
cmake --build --preset units-only --target mod_models_tests >/dev/null
build/units-only/mod_models_tests
step "Mod moves: the bundled mods' new S-moves, their table, records, scenes and archives against each other (docs/new-moves.md)"
cmake --build --preset units-only --target mod_moves_tests >/dev/null
build/units-only/mod_moves_tests
step "Mod fighters: the bundled mods' own enemy models, their records, scenes, lights and moves against each other (docs/modding/models.md)"
cmake --build --preset units-only --target mod_fighters_tests >/dev/null
build/units-only/mod_fighters_tests

step "Languages made by players: the characters, the letters, a mod's text and the menus (tests/language)"
cmake --build --preset units-only --target language_mod_tests region_text_tests >/dev/null
build/units-only/language_mod_tests
build/units-only/region_text_tests
step "The game tables' schema names every byte, covers every table's whole symbol or file, and what is generated from it is current (decision 0025, docs/modding/coverage.md)"
python3 tools/tables/tables.py check
python3 -m unittest discover -s tools/tables -p "test_*.py"
step "Game tables: extract, verify byte for byte, patch and errors, on made-up records"
cmake --build --preset units-only --target tables_tests >/dev/null
build/units-only/tables_tests
step "Map objects: the kind table and what is generated from it agree, and the lists round-trip (decision 0026)"
python3 tools/scripting/map_objects.py check
cmake --build --preset units-only --target map_objects_tests >/dev/null
build/units-only/map_objects_tests

step "A copy's patch: made-up files rebuilt, and every bad patch refused (docs/modding/files.md)"
cmake --build --preset units-only --target mod_patch_tests >/dev/null
build/units-only/mod_patch_tests

step "Fast cores: when a heavy scene's threads go to them and come back (src/host/fast_cores.h)"
cmake --build --preset units-only --target fast_cores_tests >/dev/null
build/units-only/fast_cores_tests
echo "== The names --fps pairs pieces by (docs/fps.md, Names)"
cmake --build --preset units-only --target draw_names_tests >/dev/null
build/units-only/draw_names_tests

step "Corner fade: a mod's battle stage fades as its corners' colours do (docs/modding/stages.md)"
cmake --build --preset units-only --target corner_fade_tests >/dev/null
build/units-only/corner_fade_tests
[ "$(grep -c '|= 0x800 | mod_stage_flags();' src/game/battle/stage_objects.c)" -eq 4 ] ||
    { echo "stage_objects.c: one of the four drawers of a stage does not ask mod_stage_flags"; exit 1; }
[ "$(grep -c '^ *fade_corner_colours(' src/engine/render/chunk_cpu.c)" -eq 3 ] ||
    { echo "chunk_cpu.c: the corners of kinds 0x2A (lit, unlit) and 0x23 no longer all fade"; exit 1; }
step "New Game+: how strong the enemies get (docs/new-game-plus.md)"
cmake --build --preset units-only --target new_game_plus_tests >/dev/null
build/units-only/new_game_plus_tests

step "Saves brought in from a memory card, US and European (docs/saves.md)"
cmake --build --preset units-only --target save_import_tests >/dev/null
build/units-only/save_import_tests

step "Battle buttons: which command each button picks, and when it does nothing (docs/controls.md)"
cmake --build --preset units-only --target battle_buttons_tests >/dev/null
build/units-only/battle_buttons_tests

step "Save anywhere: what the buttons and the second screen's Save ask of the game (docs/saves.md)"
cmake --build --preset units-only --target save_anywhere_tests >/dev/null
build/units-only/save_anywhere_tests
# The test stands in for the ship's update, so the real one's line is looked for (a merge could drop it).
grep -qF 'encounter_scene_task_start(save_wanted || skies_save_anywhere_combo() ? 2 : 0)' src/game/field/player_ship.c ||
  { echo "player_ship.c no longer opens the ship's panel for the second screen's Save"; exit 1; }

step "Texture decoders: the GameCube's and the Dreamcast's layouts, on made-up pictures (docs/restorations.md)"
cmake --build --preset units-only --target texture_images_tests >/dev/null
build/units-only/texture_images_tests

step "Walkable floors: what tools/models/ground.py and room.py write, asked about by the game's own floor queries, on made-up model files (docs/modding/models.md, docs/modding/rooms.md)"
cmake --build --preset units-only --target ground_tests >/dev/null
python3 tests/formats/ground_cases.py build/units-only/ground_tests
step "The launcher's own tests: finding discs, reading dcaudio, running the imports"
CARGO_TARGET_DIR=build/cargo-launcher cargo test --quiet --locked --lib --features host --manifest-path src/launcher/Cargo.toml

step "Ship traffic: ships keep to their lanes, never jump, and come and go only in port"
CARGO_TARGET_DIR=build/cargo-traffic cargo test --quiet --lib --manifest-path src/traffic/Cargo.toml

step "The smoking victory pose's files, made from made-up ones of both games (docs/restorations.md)"
cmake --build --preset units-only --target pose_files_tests >/dev/null
build/units-only/pose_files_tests

printf '\nAll configuration checks passed.\n'
