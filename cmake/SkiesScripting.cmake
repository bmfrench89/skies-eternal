# The embedded Lua 5.4 and the enemy scripts' runtime, converters and checkers (decision
# 0023, docs/enemy-scripts.md). None of it needs aurora or the game, so the units-only
# preset builds it too, with its tests (tests/scripting, run by tools/checks.sh).

include_guard(GLOBAL)

set(SKIES_LUA_DIR "${PROJECT_SOURCE_DIR}/extern/lua")
if (NOT EXISTS "${SKIES_LUA_DIR}/lua.h")
  message(FATAL_ERROR "extern/lua is empty: run `git submodule update --init`.")
endif ()

# The core and the libraries a script may use (base, string, table, math, utf8); not
# io, os, debug, package or coroutine, nor the interpreters (lua.c, luac.c) and the
# test harness (ltests.c, onelua.c).
set(_skies_lua_sources
  lapi.c lcode.c lctype.c ldebug.c ldo.c ldump.c lfunc.c lgc.c llex.c lmem.c lobject.c
  lopcodes.c lparser.c lstate.c lstring.c ltable.c ltm.c lundump.c lvm.c lzio.c
  lauxlib.c lbaselib.c lmathlib.c lstrlib.c ltablib.c lutf8lib.c)
list(TRANSFORM _skies_lua_sources PREPEND "${SKIES_LUA_DIR}/")
add_library(skies_lua STATIC ${_skies_lua_sources})
target_include_directories(skies_lua SYSTEM PUBLIC "${SKIES_LUA_DIR}")
set_target_properties(skies_lua PROPERTIES C_STANDARD 99 POSITION_INDEPENDENT_CODE ON)
if (MSVC)
  target_compile_definitions(skies_lua PRIVATE _CRT_SECURE_NO_WARNINGS)
endif ()

add_library(skies_scripting STATIC
  src/features/scripting/scripting.c
  src/features/scripting/script_files.cpp
  src/features/scripting/enemy_api.c
  src/features/scripting/mod_rules.c
  src/features/scripting/program_check.c
  src/features/scripting/ship_api.c
  src/features/scripting/field_files.c
  src/features/scripting/moonfish.c
  src/features/scripting/script_edits.c
  src/features/scripting/cigar.c
  src/features/scripting/dreamcast_scenes.c
  src/formats/enemy_program.c
  src/formats/field_script.c
  src/formats/field_compile.c
  src/formats/field_decompile.c
  src/formats/ship_rules.c
  src/formats/map_objects.c
  src/features/mapobjects/map_lua.c
  src/features/mapobjects/map_files.c)
target_include_directories(skies_scripting PUBLIC src/features/scripting src/features/mapobjects src/formats)
target_link_libraries(skies_scripting PUBLIC skies_lua)
set_target_properties(skies_scripting PROPERTIES POSITION_INDEPENDENT_CODE ON)

# The field scripts as Lua (decision 0024, docs/modding/field-scripts.md): made-up scripts only.
add_executable(field_script_tests tests/scripting/field_script_tests.c)
target_link_libraries(field_script_tests PRIVATE skies_scripting)
# The round trip of the player's own field scripts (run by hand, never by checks.sh: it
# needs the disc; see the comment at the top of the source).
add_executable(field_disc_check tests/scripting/field_disc_check.c)
target_link_libraries(field_disc_check PRIVATE skies_scripting)

# The game's data tables as Lua (decision 0025, docs/game-tables.md): the codec, from the
# layouts tools/tables/tables.py generates, and its tests on made-up records.
# enemy_tables.c is the enemy scripts' formations, rates and event battles, which go
# through the codec (decision 0023).
add_library(skies_tables STATIC src/features/tables/tables.c src/features/scripting/enemy_tables.c)
target_include_directories(skies_tables PUBLIC src/features/tables)
target_link_libraries(skies_tables PUBLIC skies_scripting)
set_target_properties(skies_tables PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_executable(tables_tests tests/tables/tables_tests.c)
target_link_libraries(tables_tests PRIVATE skies_tables)
target_compile_definitions(tables_tests PRIVATE
  SKIES_TABLES_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/tables_tests_out")

# On the player's own disc: every byte of the enemy files is in a list a mod can reach, a
# record, or unused space (run by hand, never by checks.sh: it needs the disc; see the
# comment at the top of the source and docs/modding/coverage.md).
add_executable(mod_coverage_check tests/modding/mod_coverage_check.c)
target_link_libraries(mod_coverage_check PRIVATE skies_tables)

# tools/mods/disc_mod.py's helper: enemy programs from a mod's files to proven Lua
# (docs/modding/disc-mods.md). Reads only what it is given.
add_executable(enemy_ai_lua tools/mods/enemy_ai_lua.c)
target_link_libraries(enemy_ai_lua PRIVATE skies_scripting skies_tables)

# The map object lists (decision 0026, docs/map-objects.md): made-up lists only.
add_executable(map_objects_tests tests/mapobjects/map_objects_tests.c)
target_link_libraries(map_objects_tests PRIVATE skies_scripting)
target_compile_definitions(map_objects_tests PRIVATE
  SKIES_MAP_TEST_FOLDER="${CMAKE_CURRENT_BINARY_DIR}/map_objects_test_folder")

# Languages made by players (decision 0058, docs/modding/languages.md): the characters, the
# letters the port draws (assets/language) and the reading of a mod, with their tests on
# made-up mods, texts and executables.
add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/language_letters_bin.c
  COMMAND ${CMAKE_COMMAND} -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/assets/language/letters.bin
          -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/language_letters_bin.c -DSYMBOL=skies_language_letters_bin
          -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/language/letters.bin ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
  VERBATIM)
add_library(skies_language_mods STATIC
  src/features/language/text_page.c
  src/features/language/letters.c
  src/features/language/shift_jis.c
  src/features/language/language_mod.c
  src/features/language/chinese_disc.c
  src/features/language/language_files.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/language_letters_bin.c)
target_include_directories(skies_language_mods PUBLIC src/features/language)
target_link_libraries(skies_language_mods PUBLIC skies_scripting)
set_target_properties(skies_language_mods PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_executable(language_mod_tests tests/language/language_mod_tests.c)
target_link_libraries(language_mod_tests PRIVATE skies_language_mods)
target_compile_definitions(language_mod_tests PRIVATE
  SKIES_LANGUAGE_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/language_mod_tests_out")
add_executable(chinese_disc_tests tests/language/chinese_disc_tests.c)
target_link_libraries(chinese_disc_tests PRIVATE skies_language_mods)
add_executable(region_text_tests tests/language/region_text_tests.c src/formats/region_text.c src/formats/region_dol.c)
target_include_directories(region_text_tests PRIVATE src/host src/formats extern/aurora/include)
target_compile_definitions(region_text_tests PRIVATE TARGET_PC)
target_link_libraries(region_text_tests PRIVATE skies_language_mods)

# When a heavy scene's threads go to a phone's fast cores (src/host/fast_cores.h).
add_executable(fast_cores_tests tests/host/fast_cores_tests.c)
target_include_directories(fast_cores_tests PRIVATE src/host)
# What the Android log leaves out, and its crash reports, tried on Linux (docs/android.md).
add_executable(log_private_tests tests/host/log_private_tests.c src/host/log_private.c)
target_include_directories(log_private_tests PRIVATE src/host)
if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|aarch64)$")
  add_executable(crash_report_tests tests/host/crash_report_tests.c src/host/crash_report_android.c)
  target_include_directories(crash_report_tests PRIVATE src/host)
  target_compile_definitions(crash_report_tests PRIVATE SKIES_CRASH_REPORT_TEST)
  target_compile_options(crash_report_tests PRIVATE -O0 -fno-omit-frame-pointer)
  target_link_options(crash_report_tests PRIVATE "LINKER:--build-id=sha1")
  target_link_libraries(crash_report_tests PRIVATE ${CMAKE_DL_LIBS})
endif ()
add_executable(draw_names_tests tests/host/draw_names_tests.c)
target_include_directories(draw_names_tests PRIVATE src/features/graphics)

# When the weather's storms come and how hard they rain (src/features/worldmap/storm_schedule.h).
add_executable(storm_schedule_tests tests/host/storm_schedule_tests.c)
target_include_directories(storm_schedule_tests PRIVATE src/features/worldmap)
# Which voices the music's and the effects' volumes are for (src/features/music/volume.c), on made-up tables.
add_executable(volume_tests tests/host/volume_tests.c)
target_include_directories(volume_tests PRIVATE src/host src/features/music src/game/include extern/aurora/include)
target_compile_definitions(volume_tests PRIVATE TARGET_PC)
if(UNIX)
  target_link_libraries(storm_schedule_tests PRIVATE m)
endif()

# How strong New Game+ makes the enemies (src/features/newgameplus/new_game_plus_scale.h).
add_executable(new_game_plus_tests tests/host/new_game_plus_tests.c)
target_include_directories(new_game_plus_tests PRIVATE src/features/newgameplus)
if(UNIX)
  target_link_libraries(new_game_plus_tests PRIVATE m)
endif()

# Saves brought in from a memory card, US and European (src/features/saves/save_files.c).
add_executable(save_import_tests tests/host/save_import_tests.c src/features/saves/save_files.c)
target_include_directories(save_import_tests PRIVATE src/host extern/aurora/include)
target_compile_definitions(save_import_tests PRIVATE TARGET_PC
  SKIES_SAVE_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/save_import_tests_out")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/save_import_tests_out")

# When an automatic save is made (src/features/saves/auto_save_when.h).
add_executable(auto_save_tests tests/host/auto_save_tests.c)
target_include_directories(auto_save_tests PRIVATE src/features/saves)

# MusyX asked for a sequence that has ended (src/musyx/fn_80267B04.c, fn_80267A20.c).
add_executable(sequence_gone_tests tests/host/sequence_gone_tests.c)
target_include_directories(sequence_gone_tests PRIVATE src/game/include)

# Page timing, shortcuts and scripted waits, with no disc or display.
add_executable(auto_dialogue_tests tests/host/auto_dialogue_tests.c src/features/dialogue/auto_advance.c)
target_include_directories(auto_dialogue_tests PRIVATE src/features/dialogue)

# Which command each button picks on the battle's wheel (src/features/controls/battle_buttons.c).
add_executable(battle_buttons_tests tests/host/battle_buttons_tests.c)
target_include_directories(battle_buttons_tests PRIVATE src/host src/features/controls extern/aurora/include)
target_compile_definitions(battle_buttons_tests PRIVATE TARGET_PC)

# What a click presses on foot and in conversations (src/features/controls/mouse_click.c).
add_executable(mouse_click_tests tests/host/mouse_click_tests.c)
target_include_directories(mouse_click_tests PRIVATE src/host extern/aurora/include)
target_compile_definitions(mouse_click_tests PRIVATE TARGET_PC)

# And in the game's menus (src/features/controls/menu_click.c).
add_executable(menu_click_tests tests/host/menu_click_tests.c)
target_include_directories(menu_click_tests PRIVATE src/host extern/aurora/include)
target_compile_definitions(menu_click_tests PRIVATE TARGET_PC)

# What a click or a tap orders in a battle, and the presses it becomes (src/features/controls/battle_bar.c).
add_executable(battle_bar_tests tests/host/battle_bar_tests.c)
target_include_directories(battle_bar_tests PRIVATE src/host src/features/controls src/game/include extern/aurora/include)
target_compile_definitions(battle_bar_tests PRIVATE TARGET_PC)
# And in a ship battle (src/features/controls/ship_bar.c).
add_executable(ship_bar_tests tests/host/ship_bar_tests.c src/features/controls/battle_bar.c src/features/controls/ship_bar.c)
target_include_directories(ship_bar_tests PRIVATE src/host src/features/controls extern/aurora/include)
target_compile_definitions(ship_bar_tests PRIVATE TARGET_PC)
if(NOT WIN32)
  target_link_libraries(battle_bar_tests PRIVATE m)
  target_link_libraries(ship_bar_tests PRIVATE m)
endif()

# The mouse's turn of the camera on foot (src/features/camera/mouse_camera.c).
add_executable(mouse_camera_tests tests/host/mouse_camera_tests.c)
target_include_directories(mouse_camera_tests PRIVATE src/host extern/aurora/include)
target_compile_definitions(mouse_camera_tests PRIVATE TARGET_PC)
if(UNIX)
  target_link_libraries(mouse_camera_tests PRIVATE m)
endif()

# Made-up programs, scripts and records only: nothing from a disc. (After skies_tables:
# the enemies' stats go through the tables codec.)
add_executable(scripting_tests tests/scripting/scripting_tests.c)
target_link_libraries(scripting_tests PRIVATE skies_scripting skies_tables)
target_compile_definitions(scripting_tests PRIVATE
  SKIES_SCRIPTING_TEST_DATA="${PROJECT_SOURCE_DIR}/tests/scripting/data"
  SKIES_SCRIPTING_EXAMPLE_MOD="${PROJECT_SOURCE_DIR}/docs/modding/example-mod"
  SKIES_SCRIPTING_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/scripting_tests_out")

# The texture decoders of the Dreamcast import (docs/restorations.md), on made-up pictures.
add_executable(texture_images_tests tests/formats/texture_images_tests.cpp src/formats/texture_images.cpp)
target_include_directories(texture_images_tests PRIVATE src/formats)
target_compile_features(texture_images_tests PRIVATE cxx_std_20)

# The files of Gilder's smoking victory pose (docs/restorations.md), from made-up ones.
add_executable(pose_files_tests tests/formats/pose_files_tests.c src/features/restorations/pose_files.c
  src/host/disc_layout.c)

# The battle effect files as Lua tables (decision 0028, docs/effect-scripts.md): the
# reader and builder of the retail bytes, the writer and compiler of the Lua, and their
# tests on made-up tables.
add_library(skies_effects STATIC src/formats/effect_script.c src/features/effects/effect_lua.c
  src/features/effects/effect_files.c)
target_include_directories(skies_effects PUBLIC src/features/effects src/formats)
target_link_libraries(skies_effects PUBLIC skies_scripting)
set_target_properties(skies_effects PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_executable(effects_tests tests/effects/effects_tests.c)
target_link_libraries(effects_tests PRIVATE skies_effects)
target_compile_definitions(effects_tests PRIVATE
  SKIES_EFFECTS_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/effects_tests_out")
# The round trip of the player's own effect files (run by hand, never by checks.sh: it
# needs the disc; see the comment at the top of the source).
add_executable(effect_disc_check tests/effects/effect_disc_check.c)
target_link_libraries(effect_disc_check PRIVATE skies_effects)
