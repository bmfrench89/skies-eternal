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
  src/features/scripting/mod_places.c
  src/features/worldmap/mod_islands.c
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
target_include_directories(skies_scripting PUBLIC src/features/scripting src/features/mapobjects src/features/worldmap src/formats)
target_link_libraries(skies_scripting PUBLIC skies_lua)
set_target_properties(skies_scripting PROPERTIES POSITION_INDEPENDENT_CODE ON)

# The field scripts as Lua (decision 0024, docs/modding/field-scripts.md): made-up scripts only.
add_executable(field_script_tests tests/scripting/field_script_tests.c)
target_link_libraries(field_script_tests PRIVATE skies_scripting)
# The bundled mods' own rooms, compiled as the game compiles them when it starts.
add_executable(mod_rooms_tests tests/scripting/mod_rooms_tests.c)
target_link_libraries(mod_rooms_tests PRIVATE skies_scripting)
target_compile_definitions(mod_rooms_tests PRIVATE SKIES_BUNDLED_MODS="${PROJECT_SOURCE_DIR}/assets/mods")
# The bundled mods' whole model files, put through the port's readers and converters.
add_executable(mod_models_tests tests/formats/mod_models_tests.c src/formats/model_data.c src/formats/texture_data.c
  src/formats/battle_files.c src/host/disc_layout.c tests/formats/state_stub.c)
target_include_directories(mod_models_tests PRIVATE src/host)
target_link_libraries(mod_models_tests PRIVATE skies_scripting)
target_compile_definitions(mod_models_tests PRIVATE SKIES_BUNDLED_MODS="${PROJECT_SOURCE_DIR}/assets/mods")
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

# A copy's patch (src/features/modfiles/mod_patch.c, docs/modding/files.md "A copy with a
# patch"): made-up files only.
add_executable(mod_patch_tests tests/modding/mod_patch_tests.c src/features/modfiles/mod_patch.c)
target_include_directories(mod_patch_tests PRIVATE src/features/modfiles)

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
  src/features/language/language_files.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/language_letters_bin.c)
target_include_directories(skies_language_mods PUBLIC src/features/language)
target_link_libraries(skies_language_mods PUBLIC skies_scripting)
set_target_properties(skies_language_mods PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_executable(language_mod_tests tests/language/language_mod_tests.c)
target_link_libraries(language_mod_tests PRIVATE skies_language_mods)
target_compile_definitions(language_mod_tests PRIVATE
  SKIES_LANGUAGE_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/language_mod_tests_out")
add_executable(region_text_tests tests/language/region_text_tests.c src/formats/region_text.c src/formats/region_dol.c)
target_include_directories(region_text_tests PRIVATE src/host src/formats extern/aurora/include)
target_compile_definitions(region_text_tests PRIVATE TARGET_PC)
target_link_libraries(region_text_tests PRIVATE skies_language_mods)

# When a heavy scene's threads go to a phone's fast cores (src/host/fast_cores.h).
add_executable(fast_cores_tests tests/host/fast_cores_tests.c)
target_include_directories(fast_cores_tests PRIVATE src/host)
add_executable(draw_names_tests tests/host/draw_names_tests.c)
target_include_directories(draw_names_tests PRIVATE src/features/graphics)
# How a mod's battle stage fades, whose corners have colours of their own (src/game/include/corner_fade.h).
add_executable(corner_fade_tests tests/host/corner_fade_tests.c)
target_include_directories(corner_fade_tests PRIVATE src/game/include)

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

# Which command each button picks on the battle's wheel (src/features/controls/battle_buttons.c).
add_executable(battle_buttons_tests tests/host/battle_buttons_tests.c)
target_include_directories(battle_buttons_tests PRIVATE src/host src/features/controls extern/aurora/include)
target_compile_definitions(battle_buttons_tests PRIVATE TARGET_PC)

# What --save-anywhere's buttons and the second screen's Save ask of the game (fork,
# src/features/saves/save_anywhere.c).
add_executable(save_anywhere_tests tests/host/save_anywhere_tests.c)
target_include_directories(save_anywhere_tests PRIVATE src/host)

# Made-up programs, scripts and records only: nothing from a disc. (After skies_tables:
# the enemies' stats go through the tables codec.)
add_executable(scripting_tests tests/scripting/scripting_tests.c)
target_link_libraries(scripting_tests PRIVATE skies_scripting skies_tables)
target_compile_definitions(scripting_tests PRIVATE
  SKIES_SCRIPTING_TEST_DATA="${PROJECT_SOURCE_DIR}/tests/scripting/data"
  SKIES_SCRIPTING_EXAMPLE_MOD="${PROJECT_SOURCE_DIR}/docs/modding/example-mod"
  SKIES_SCRIPTING_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/scripting_tests_out")
# The Twin Dragon Pagoda's fights, from the bundled mod's own file, on a made-up disc and a
# stand-in battle (fork, docs/twin-dragon-pagoda.md slice 3).
add_executable(pagoda_fights_tests tests/scripting/pagoda_fights_tests.c)
target_link_libraries(pagoda_fights_tests PRIVATE skies_scripting skies_tables)
target_compile_definitions(pagoda_fights_tests PRIVATE
  SKIES_PAGODA_MOD="${PROJECT_SOURCE_DIR}/assets/mods/twin_dragon_pagoda"
  SKIES_PAGODA_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/pagoda_fights_tests_out")
# The Crewless Ship's fights, the same way (fork, docs/crewless-ship.md).
add_executable(crewless_fights_tests tests/scripting/crewless_fights_tests.c)
target_link_libraries(crewless_fights_tests PRIVATE skies_scripting skies_tables)
target_compile_definitions(crewless_fights_tests PRIVATE
  SKIES_CREW_MOD="${PROJECT_SOURCE_DIR}/assets/mods/crewless_ship"
  SKIES_CREW_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/crewless_fights_tests_out")

# The texture decoders of the Dreamcast import (docs/restorations.md), on made-up pictures.
add_executable(texture_images_tests tests/formats/texture_images_tests.cpp src/formats/texture_images.cpp)
target_include_directories(texture_images_tests PRIVATE src/formats)
target_compile_features(texture_images_tests PRIVATE cxx_std_20)

# The walkable floors tools/models/ground.py and room.py write, put to the game's own queries
# on made-up model files (tests/formats/ground_tests.c says what is stubbed). The units are
# built as the game's are, and what the test does not reach is dropped at the link.
# Only tools/checks.sh asks for it: that link is not one every platform's linker makes.
add_library(skies_ground_units OBJECT EXCLUDE_FROM_ALL
  src/engine/resource/model_load.c
  src/engine/resource/model_file.c
  src/engine/resource/model_chunk.c
  src/engine/graphics/model_probe.c
  src/engine/render/matrix.c
  src/engine/render/geometry.c
  src/engine/render/setup.c
  src/game/field/collision_tests.c)
target_include_directories(skies_ground_units PRIVATE src/game/include)
target_compile_options(skies_ground_units PRIVATE
  "$<TARGET_PROPERTY:skies_game,COMPILE_OPTIONS>" -ffunction-sections -fdata-sections)
add_executable(ground_tests EXCLUDE_FROM_ALL tests/formats/ground_tests.c src/formats/model_data.c
  tests/formats/state_stub.c)
target_include_directories(ground_tests PRIVATE src/host)
set_target_properties(ground_tests PROPERTIES C_STANDARD 99)
if (NOT MSVC)
  set_source_files_properties(tests/formats/ground_tests.c PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra")
endif ()
target_link_libraries(ground_tests PRIVATE skies_ground_units)
if (APPLE)
  target_link_options(ground_tests PRIVATE -Wl,-dead_strip)
elseif (NOT MSVC)
  target_link_options(ground_tests PRIVATE -Wl,--gc-sections)
  target_link_libraries(ground_tests PRIVATE m)
endif ()

# The files of Gilder's smoking victory pose (docs/restorations.md), from made-up ones.
add_executable(pose_files_tests tests/formats/pose_files_tests.c src/features/restorations/pose_files.c
  src/host/disc_layout.c)

# The battle effect files as Lua tables (decision 0028, docs/effect-scripts.md): the
# reader and builder of the retail bytes, the writer and compiler of the Lua, and their
# tests on made-up tables.
add_library(skies_effects STATIC src/formats/effect_script.c src/features/effects/effect_lua.c
  src/features/effects/effect_files.c src/features/effects/effect_merge.c)
target_include_directories(skies_effects PUBLIC src/features/effects src/formats)
target_link_libraries(skies_effects PUBLIC skies_scripting)
set_target_properties(skies_effects PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_executable(effects_tests tests/effects/effects_tests.c)
target_link_libraries(effects_tests PRIVATE skies_effects)
target_compile_definitions(effects_tests PRIVATE
  SKIES_EFFECTS_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/effects_tests_out")
# A mod's effect patches merged into a file (fork, docs/new-moves.md part 1).
add_executable(effect_merge_tests tests/effects/effect_merge_tests.c)
target_link_libraries(effect_merge_tests PRIVATE skies_effects)
# The files the mods' effect scripts build at start-up, new ones too, over a made-up disc.
add_executable(mod_effects_tests tests/effects/mod_effects_tests.c src/features/modfiles/mod_effects.c)
target_include_directories(mod_effects_tests PRIVATE src/features/modfiles src/host)
target_link_libraries(mod_effects_tests PRIVATE skies_effects)
target_compile_definitions(mod_effects_tests PRIVATE
  SKIES_MOD_EFFECTS_TEST_OUT="${CMAKE_CURRENT_BINARY_DIR}/mod_effects_tests_out")
# The bundled mods' new S-moves: table, records, scenes and archive against each other
# (docs/new-moves.md).
add_library(skies_battle_parts STATIC tests/effects/battle_parts.c src/formats/model_data.c
  src/formats/texture_data.c src/formats/battle_files.c src/host/disc_layout.c)
target_include_directories(skies_battle_parts PUBLIC src/host tests/effects)
target_link_libraries(skies_battle_parts PUBLIC skies_effects skies_tables)
add_executable(mod_moves_tests tests/effects/mod_moves_tests.c tests/formats/state_stub.c)
target_link_libraries(mod_moves_tests PRIVATE skies_battle_parts)
target_compile_definitions(mod_moves_tests PRIVATE SKIES_BUNDLED_MODS="${PROJECT_SOURCE_DIR}/assets/mods")
# The fighters the bundled mods bring with models of their own: records, scenes, model and archive
# against each other (docs/modding/models.md).
add_executable(mod_fighters_tests tests/effects/mod_fighters_tests.c tests/formats/state_stub.c)
target_link_libraries(mod_fighters_tests PRIVATE skies_battle_parts)
target_compile_definitions(mod_fighters_tests PRIVATE SKIES_BUNDLED_MODS="${PROJECT_SOURCE_DIR}/assets/mods")
# The round trip of the player's own effect files (run by hand, never by checks.sh: it
# needs the disc; see the comment at the top of the source).
add_executable(effect_disc_check tests/effects/effect_disc_check.c)
target_link_libraries(effect_disc_check PRIVATE skies_effects)
