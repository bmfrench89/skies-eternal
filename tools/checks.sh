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
python3 -m unittest discover -s tools/bot -p "test_*.py"
python3 -m unittest discover -s tools/oracle -p "test_*.py"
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
step "Every #include in quotes names a file of this branch, also in the sources units-only leaves out"
python3 tools/port/includecheck.py check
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
step "Lua scripting: sandbox, converter, and the converted Lua matches its program on every path"
cmake --build --preset units-only --target scripting_tests >/dev/null
build/units-only/scripting_tests
step "Disc mods to Lua patches, on a made-up disc and mod (docs/modding/disc-mods.md)"
cmake --build --preset units-only --target enemy_ai_lua >/dev/null
python3 -m unittest discover -s tools/mods -p "test_*.py"
step "Field scripts: decompile, compile back and compare, on made-up scripts (decision 0024)"
cmake --build --preset units-only --target field_script_tests >/dev/null
build/units-only/field_script_tests

step "Languages made by players: the characters, the letters, a mod's text and the menus (tests/language)"
cmake --build --preset units-only --target language_mod_tests chinese_disc_tests region_text_tests >/dev/null
build/units-only/language_mod_tests
build/units-only/chinese_disc_tests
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

step "Fast cores: when a heavy scene's threads go to them and come back (src/host/fast_cores.h)"
cmake --build --preset units-only --target fast_cores_tests >/dev/null
build/units-only/fast_cores_tests
step "The Android log: what it leaves out, and a crash's report (docs/android.md)"
cmake --build --preset units-only --target log_private_tests >/dev/null
build/units-only/log_private_tests
if [ "$(uname -s)" = Linux ]; then
  cmake --build --preset units-only --target crash_report_tests >/dev/null
  build/units-only/crash_report_tests
fi
echo "== The names --fps pairs pieces by (docs/fps.md, Names)"
cmake --build --preset units-only --target draw_names_tests >/dev/null
build/units-only/draw_names_tests

step "Weather: when storms come and how hard they rain (docs/weather.md)"
cmake --build --preset units-only --target storm_schedule_tests >/dev/null
build/units-only/storm_schedule_tests

step "The music's and the effects' volumes: what each voice belongs to (docs/audio.md)"
cmake --build --preset units-only --target volume_tests >/dev/null
build/units-only/volume_tests

step "New Game+: how strong the enemies get (docs/new-game-plus.md)"
cmake --build --preset units-only --target new_game_plus_tests >/dev/null
build/units-only/new_game_plus_tests

step "Saves brought in from a memory card, US and European (docs/saves.md)"
cmake --build --preset units-only --target save_import_tests >/dev/null
build/units-only/save_import_tests

step "Automatic saves: when one is made (docs/saves.md)"
cmake --build --preset units-only --target auto_save_tests >/dev/null
build/units-only/auto_save_tests

step "Music: a sequence that has ended is asked to go on"
cmake --build --preset units-only --target sequence_gone_tests >/dev/null
build/units-only/sequence_gone_tests

step "Auto-advance dialogue: page timing, pauses and player choices"
cmake --build --preset units-only --target auto_dialogue_tests >/dev/null
build/units-only/auto_dialogue_tests

step "Battle buttons: which command each button picks, and when it does nothing (docs/controls.md)"
cmake --build --preset units-only --target battle_buttons_tests >/dev/null
build/units-only/battle_buttons_tests
cmake --build --preset units-only --target battle_bar_tests >/dev/null
build/units-only/battle_bar_tests
cmake --build --preset units-only --target ship_bar_tests >/dev/null
build/units-only/ship_bar_tests

step "The mouse camera: which way it turns, its limits, and walls (docs/camera-control.md)"
cmake --build --preset units-only --target mouse_camera_tests >/dev/null
build/units-only/mouse_camera_tests

step "A mouse click: what it presses on foot, in conversations and at a choice (docs/controls.md)"
cmake --build --preset units-only --target mouse_click_tests >/dev/null
build/units-only/mouse_click_tests

step "The mouse in the menus: the way to a line, back, and the wheel (docs/controls.md)"
cmake --build --preset units-only --target menu_click_tests >/dev/null
build/units-only/menu_click_tests

step "Texture decoders: the GameCube's and the Dreamcast's layouts, on made-up pictures (docs/restorations.md)"
cmake --build --preset units-only --target texture_images_tests >/dev/null
build/units-only/texture_images_tests

step "The launcher's own tests: finding discs, reading dcaudio, running the imports, looking for a new version"
CARGO_TARGET_DIR=build/cargo-launcher cargo test --quiet --locked --lib --features host,new-version --manifest-path src/launcher/Cargo.toml
# Android's has no notice of a new version.
CARGO_TARGET_DIR=build/cargo-launcher cargo check --quiet --locked --lib --features host --manifest-path src/launcher/Cargo.toml

step "Ship traffic: ships keep to their lanes, never jump, and come and go only in port"
CARGO_TARGET_DIR=build/cargo-traffic cargo test --quiet --lib --manifest-path src/traffic/Cargo.toml

step "The smoking victory pose's files, made from made-up ones of both games (docs/restorations.md)"
cmake --build --preset units-only --target pose_files_tests >/dev/null
build/units-only/pose_files_tests

printf '\nAll configuration checks passed.\n'
