# Links the game: the decomp units (skies_game), the port's runtime (bridge and
# platform layer), aurora, and the definitions tools/port/linkgen.py generates for
# every symbol nothing else defines (the retail image, data symbols and trap stubs).

include_guard(GLOBAL)

# The port's own host code, compiled against aurora's headers and without the
# prelude: src/host (the console runtime), src/sdk (SDK calls forwarded to aurora),
# src/formats (disc formats read into host layout), src/features (the port's
# additions) and src/devtools (autopilot, captures, traces). The development notes.
add_library(skies_runtime OBJECT
  src/sdk/bridge_generated.c
  src/sdk/card.c
  src/sdk/dvd.c
  src/sdk/gx_copy.cpp
  src/sdk/gx_draw.c
  src/sdk/gx_objects.c
  src/sdk/gx_sync.cpp
  src/sdk/msl_math.c
  src/sdk/mtx_trig.c
  src/devtools/autopilot.c
  src/devtools/navigate.c
  src/sdk/pad.c
  src/devtools/skynav.c
  src/host/audio.c
  src/host/audio_output.c
  src/host/display_clock.c
  src/host/dsp.c
  src/devtools/capture.cpp
  src/features/graphics/cel_shade.cpp
  src/devtools/trace_2d.cpp
  src/devtools/trace_callers.c
  src/features/logo/title_logo.cpp
  src/features/logo/intro_logo.cpp
  ${CMAKE_CURRENT_BINARY_DIR}/generated/eternal_logo_png.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/intro_pieces_png.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/intro_flight_png.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/intro_silhouettes_png.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/intro_edges_png.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/intro_outline_png.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/intro_mask_png.c
  src/features/controls/controls.c
  src/features/controls/mouse.c
  src/features/controls/menu_click.c
  src/features/controls/mouse_click.c
  src/launcher/c/imgui_layer.cpp
  src/launcher/c/host_layer.cpp
  ${CMAKE_CURRENT_BINARY_DIR}/generated/changelog_md.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/skies_version.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/launcher_fredoka_medium_ttf.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/launcher_fredoka_semibold_ttf.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/launcher_fell_ttf.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/launcher_japanese_ttf.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/launcher_letters_ttf.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/free_font_bin.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/bundled_mods.c
  src/features/graphics/look_pipelines.cpp
  src/features/graphics/bloom.cpp
  src/features/graphics/psx.cpp
  src/features/graphics/painterly.cpp
  src/features/graphics/god_rays.cpp
  src/features/graphics/real_clouds.cpp
  src/features/graphics/cloud_walls.cpp
  src/features/graphics/light_beams.cpp
  src/features/graphics/bump_map.cpp
  src/features/graphics/frame_rate.c
  src/features/graphics/live_step.c
  src/features/graphics/facing.c
  src/features/graphics/rocks.c
  src/features/graphics/fine_rocks.cpp
  src/features/graphics/rock_shapes.cpp
  src/features/graphics/scene.c
  src/features/graphics/scene_pose.c
  src/features/graphics/scene_reach.c
  src/features/graphics/widescreen.c
  src/features/graphics/widescreen_bars.cpp
  src/features/cheats/cheat_menu.cpp
  src/features/cheats/cheat_editor.cpp
  src/features/cheats/game_edit.c
  src/features/photo/photo_mode.cpp
  src/features/controls/battle_bar.c
  src/features/controls/battle_bar_draw.cpp
  src/features/controls/battle_bar_theme.cpp
  src/features/controls/bar_canvas.cpp
  src/features/controls/battle_bar_events.c
  src/features/controls/ship_bar.c
  src/features/controls/battle_buttons.c
  src/features/controls/battle_buttons_draw.cpp
  src/features/controls/touch_controls.cpp
  src/features/controls/touch_layout.cpp
  src/features/graphics/shader_notice.cpp
  src/features/graphics/render_options.cpp
  src/features/graphics/soften.cpp
  src/features/graphics/stretch.cpp
  src/features/cheats/cheats.c
  src/devtools/coverage.c
  src/features/cheats/easy_battles.c
  src/features/scenes/scene_list.c
  src/features/scenes/scene_player.c
  src/features/cheats/rates.c
  src/features/live_battle/live_battle.c
  src/features/live_battle/live_battle_hud.cpp
  src/features/live_battle/slow_time.c
  src/features/newgameplus/new_game_plus.c
  src/features/newgameplus/title_line.c
  src/devtools/convcheck.c
  src/devtools/disc_status.c
  src/features/music/dc_music.c
  src/features/music/volume.c
  src/host/disc_layout.c
  src/formats/musyx_data.c
  src/formats/font_data.c
  src/host/font.c
  src/sdk/gx_misc.c
  src/host/interrupts.c
  src/host/libc.c
  src/host/log.c
  src/host/log_private.c
  src/host/replace_process.cpp
  src/host/crash_report.c
  src/host/crash_report_android.c
  src/host/divide.c
  src/host/write_barrier.c
  src/formats/model_data.c
  src/host/os.c
  src/host/user_folder.c
  src/host/handheld.c
  src/host/fast_cores.c
  src/host/glibc_compat.c
  src/formats/retail_data.c
  src/formats/region_dol.c
  src/formats/region_text.c
  ${CMAKE_CURRENT_BINARY_DIR}/generated/region_maps.c
  src/features/savestate/save_state.c
  src/features/savestate/save_state_area.c
  src/features/savestate/save_state_file.c
  src/features/savestate/save_state_program.c
  src/features/savestate/save_state_room.c
  src/features/savestate/hold.cpp
  src/features/savestate/save_state_slots.cpp
  src/features/savestate/save_state_gx.cpp
  src/features/savestate/save_state_notice.cpp
  src/features/saves/auto_save.c
  src/features/saves/save_anywhere.c
  src/features/companion/companion.c
  src/features/companion/companion_book.c
  src/features/saves/load_where_saved.c
  src/features/saves/unplaced_load.c
  src/features/saves/save_files.c
  src/features/options/options.c
  src/features/options/options_screen.cpp
  src/features/quickmove/quick_move.c
  src/features/startscene/start_scene.c
  src/features/fastforward/fast_forward.cpp
  src/features/fastforward/spell_skip.cpp
  src/features/camera/camera_control.c
  src/features/camera/mouse_camera.c
  src/features/dialogue/auto_advance.c
  src/features/dialogue/lip_sync.c
  src/features/dialogue/dialogue_log.cpp
  src/features/scripting/enemy_hook.c
  src/features/scripting/ship_hook.c
  src/features/scripting/extract_scripts.c
  src/features/scripting/progress.c
  src/features/scripting/field_hook.c
  src/features/tables/tables_game.c
  src/features/mapobjects/map_extract.c
  src/features/mapobjects/map_hook.c
  src/features/modfiles/mod_files.c
  src/features/modfiles/bundled_mods.c
  src/features/language/disc_source.c
  src/features/language/disc_import.c
  src/features/language/language.c
  src/features/language/language_tools.c
  src/features/language/european_labels.c
  src/features/language/word_pictures.c
  src/features/language/voices.c
  src/features/effects/effect_extract.c
  src/features/worldmap/day_night.c
  src/features/worldmap/ship_traffic.c
  src/features/worldmap/far_land.c
  src/features/worldmap/stars.cpp
  src/features/worldmap/weather.cpp
  src/formats/save_data.c
  src/devtools/sound_test.c
  src/formats/script_data.c
  src/formats/archive_data.c
  src/formats/battle_files.c
  src/formats/sprite_files.c
  src/formats/battle_data.c
  src/formats/texture_data.c
  src/formats/texture_images.cpp
  src/features/graphics/texture_pack.cpp
  src/features/restorations/dreamcast_fog.c
  src/features/restorations/dreamcast_textures.cpp
  src/features/restorations/pose_files.c
  src/features/restorations/restored_models.c
  src/features/restorations/smoking_pose.c
  src/devtools/trace.c
  src/devtools/events.c
  src/devtools/sense.c
  src/devtools/explore.c
  src/devtools/battle_watch.c
  src/devtools/battle_driver.c
  src/devtools/press.c
  src/devtools/ship_watch.c
  src/devtools/ship_driver.c
  src/devtools/save_driver.c
  src/devtools/heal_driver.c
  src/devtools/shop_driver.c
  src/devtools/pilot.c
  src/host/trap.c
  src/host/vi.c)
# The Eternal title logo (docs/title-logo.md), compiled in as its PNG bytes.
add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/eternal_logo_png.c
  COMMAND ${CMAKE_COMMAND} -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/assets/title/eternal-logo.png
          -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/eternal_logo_png.c -DSYMBOL=skies_eternal_logo_png
          -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/title/eternal-logo.png ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
  VERBATIM)
# The intro fly-in's pieces of the logo (tools/title/prepare_intro.py).
foreach(art pieces flight silhouettes edges outline mask)
  add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/intro_${art}_png.c
    COMMAND ${CMAKE_COMMAND} -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/assets/title/intro/${art}.png
            -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/intro_${art}_png.c -DSYMBOL=skies_intro_${art}_png
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/title/intro/${art}.png ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
    VERBATIM)
endforeach()
# The battle bar's pieces, by theme (src/features/controls/battle_bar_theme.cpp, tools/art/battle_bar_pieces.py).
file(GLOB skies_bar_pngs CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/battle-bar/*/*.png)
foreach(png ${skies_bar_pngs})
  get_filename_component(piece ${png} NAME_WE)
  get_filename_component(theme ${png} DIRECTORY)
  get_filename_component(theme ${theme} NAME)
  set(source ${CMAKE_CURRENT_BINARY_DIR}/generated/bar_${theme}_${piece}_png.c)
  add_custom_command(
    OUTPUT ${source}
    COMMAND ${CMAKE_COMMAND} -DINPUT=${png} -DOUTPUT=${source} -DSYMBOL=skies_bar_${theme}_${piece}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
    DEPENDS ${png} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
    VERBATIM)
  list(APPEND skies_bar_pieces ${source})
endforeach()
target_sources(skies_runtime PRIVATE ${skies_bar_pieces})
# The maps that let another region's disc play (config/regions, decision 0047).
file(GLOB skies_region_maps CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/config/regions/*.json)
add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/region_maps.c
  COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tools/region/dolmap.py emit-c
          ${CMAKE_CURRENT_BINARY_DIR}/generated/region_maps.c ${skies_region_maps}
  DEPENDS ${skies_region_maps} ${CMAKE_CURRENT_SOURCE_DIR}/tools/region/dolmap.py
          ${CMAKE_CURRENT_SOURCE_DIR}/tools/region/textmap.py ${CMAKE_CURRENT_SOURCE_DIR}/tools/region/langmap.py
  VERBATIM)
# The release notes the launcher's What's new shows (CHANGELOG.md).
add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/changelog_md.c
  COMMAND ${CMAKE_COMMAND} -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/CHANGELOG.md
          -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/changelog_md.c -DSYMBOL=skies_changelog_md
          -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/CHANGELOG.md ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
  VERBATIM)
# The free stand-in for the console's font, used when the player chooses none (assets/font).
add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/free_font_bin.c
  COMMAND ${CMAKE_COMMAND} -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/assets/font/font_western_free.bin
          -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/free_font_bin.c -DSYMBOL=skies_free_font_bin
          -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/font/font_western_free.bin ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
  VERBATIM)
# The mods the game ships (assets/mods, docs/modding/disc-mods.md "Bundled mods"), written
# into the scripts folder by bundled_mods.c.
file(GLOB_RECURSE skies_bundled_mod_files CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/mods/*)
add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/bundled_mods.c
  COMMAND ${CMAKE_COMMAND} -DINPUT_DIR=${CMAKE_CURRENT_SOURCE_DIR}/assets/mods
          -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/bundled_mods.c -DSYMBOL=skies_bundled_mod_files
          -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFolder.cmake
  DEPENDS ${skies_bundled_mod_files} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFolder.cmake
  VERBATIM)
# The launcher's typefaces (assets/launcher, docs/launcher.md).
foreach(font "fredoka_medium:Fredoka-Medium" "fredoka_semibold:Fredoka-SemiBold" "fell:IMFellEnglishSC-Regular"
             "japanese:MPLUSRounded1c-Medium-log" "letters:MPLUSRounded1c-Medium-letters")
  string(REPLACE ":" ";" font_parts "${font}")
  list(GET font_parts 0 font_symbol)
  list(GET font_parts 1 font_file)
  add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/launcher_${font_symbol}_ttf.c
    COMMAND ${CMAKE_COMMAND} -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/assets/launcher/${font_file}.ttf
            -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/generated/launcher_${font_symbol}_ttf.c
            -DSYMBOL=skies_launcher_${font_symbol}_ttf -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/assets/launcher/${font_file}.ttf ${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake
    VERBATIM)
endforeach()
target_include_directories(skies_runtime PUBLIC
  src/host src/sdk src/formats src/devtools
  src/features/graphics src/features/logo src/features/cheats src/features/saves src/features/music
  src/features/worldmap)
# dvd.c reads the disc's file system table through nod, which aurora's DVD layer
# links publicly.
target_link_libraries(skies_runtime PRIVATE aurora::core aurora::gx aurora::dvd)
# gx_copy.cpp includes aurora's gx.hpp, which includes Abseil's containers (found on
# the desktop through the system include path; Android has no system Abseil).
target_link_libraries(skies_runtime PRIVATE absl::flat_hash_map absl::btree)
# The game's Rust (cmake/SkiesRust.cmake).
target_link_libraries(skies_runtime PRIVATE skies_rust)
if (SKIES_SCENE_RUST)
  target_compile_definitions(skies_runtime PRIVATE SKIES_SCENE_RUST=1)
endif ()
# save_state_file.c packs save states with the zstd aurora already provides for its caches.
target_link_libraries(skies_runtime PRIVATE zstd::libzstd)
# The Lua runtime, converter and checker (cmake/SkiesScripting.cmake, decision 0023).
target_link_libraries(skies_runtime PRIVATE skies_language_mods skies_scripting)
# The game's data tables in Lua (decision 0025).
target_link_libraries(skies_runtime PRIVATE skies_tables)
# The battle effect files in Lua (decision 0028).
target_link_libraries(skies_runtime PRIVATE skies_effects)
# title_logo.cpp decodes the logo with the libpng aurora already provides (PNG::PNG,
# defined globally by aurora's extern/CMakeLists.txt).
target_link_libraries(skies_runtime PRIVATE PNG::PNG)
# dc_music.c plays the Dreamcast soundtrack's FLAC files (tools/dcaudio) with dr_flac, one
# header, public domain or MIT No Attribution. SOURCE_SUBDIR names a folder dr_libs doesn't
# have, so its own CMakeLists (tests and tools) stays out of the build.
include(FetchContent)
FetchContent_Declare(dr_libs
  GIT_REPOSITORY https://github.com/mackron/dr_libs
  GIT_TAG 806ee9ada8ca9827b22f76827f739c290f37ba48 # flac-0.13.4
  SOURCE_SUBDIR skies-header-only)
FetchContent_MakeAvailable(dr_libs)
target_include_directories(skies_runtime SYSTEM PRIVATE "${dr_libs_SOURCE_DIR}")
# display_clock.c times the display's refreshes (docs/display-sync.md): a CVDisplayLink on the
# Mac, the DWM's timing on Windows (Android's Choreographer is looked up in libandroid by name).
if (APPLE)
  target_link_libraries(skies_runtime PRIVATE "-framework CoreVideo" "-framework CoreGraphics")
elseif (WIN32)
  target_link_libraries(skies_runtime PRIVATE dwmapi)
endif ()

# linkgen reads symbol tables with llvm-nm (or the toolchain's nm, which on macOS
# and in the Android NDK is LLVM's).
get_filename_component(_skies_compiler_dir "${CMAKE_C_COMPILER}" DIRECTORY)
find_program(SKIES_NM NAMES llvm-nm HINTS "${_skies_compiler_dir}")
if (NOT SKIES_NM)
  set(SKIES_NM "${CMAKE_NM}")
endif ()
if (NOT SKIES_NM)
  message(FATAL_ERROR "linkgen needs llvm-nm; set SKIES_NM to its path")
endif ()

set(_skies_link_dir "${CMAKE_CURRENT_BINARY_DIR}/link")
set(_skies_link_objects "${_skies_link_dir}/objects.txt")
set(_skies_link_runtime "${_skies_link_dir}/runtime.txt")
set(_skies_link_libraries "${_skies_link_dir}/libraries.txt")
set(_skies_link_source "${_skies_link_dir}/skies_link.c")
set(SKIES_BOOT_REPORT "${_skies_link_dir}/BOOT.md")
set(_skies_link_library_files "")
# The port's own libraries that game code calls (the mod rules, decision 0045) define
# symbols too: without them linkgen would stub those calls and the link would see both.
foreach (_lib IN LISTS SKIES_GAME_AURORA_LIBRARIES ITEMS skies_language_mods skies_scripting skies_tables)
  list(APPEND _skies_link_library_files "$<TARGET_FILE:${_lib}>")
endforeach ()
file(GENERATE OUTPUT "${_skies_link_objects}"
  CONTENT "$<JOIN:$<TARGET_OBJECTS:skies_game>,\n>\n")
file(GENERATE OUTPUT "${_skies_link_runtime}" CONTENT "$<JOIN:$<TARGET_OBJECTS:skies_runtime>,\n>\n")
file(GENERATE OUTPUT "${_skies_link_libraries}" CONTENT "$<JOIN:${_skies_link_library_files},\n>\n")

if (APPLE)
  set(_skies_strip_underscore --strip-underscore)
else ()
  set(_skies_strip_underscore "")
endif ()
add_custom_command(
  OUTPUT "${_skies_link_source}" "${SKIES_BOOT_REPORT}"
  COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/port/linkgen.py"
    --objects "${_skies_link_objects}"
    --runtime "${_skies_link_runtime}"
    --libraries "${_skies_link_libraries}"
    --nm "${SKIES_NM}"
    ${_skies_strip_underscore}
    --decomp "${SKIES_DECOMP_DIR}"
    --out "${_skies_link_source}"
    --report "${SKIES_BOOT_REPORT}"
  DEPENDS
    "${PROJECT_SOURCE_DIR}/tools/port/linkgen.py"
    "${PROJECT_SOURCE_DIR}/tools/port/names.py"
    "${PROJECT_SOURCE_DIR}/config/names.json"
    "${PROJECT_SOURCE_DIR}/config/retail_data.json"
    "${_skies_link_objects}"
    "${_skies_link_runtime}"
    "${_skies_link_libraries}"
    $<TARGET_OBJECTS:skies_game>
    $<TARGET_OBJECTS:skies_runtime>
    ${_skies_link_library_files}
  COMMENT "Generating link stubs for symbols nothing defines"
  VERBATIM)

if (ANDROID)
  # SDL's Java activity loads the game as libmain.so and calls its SDL_main, which
  # aurora_main's library defines (lib/main.cpp). platforms/android packages the
  # library from android/jniLibs, a copy without debug info (Gradle's own strip
  # step does not run with the NDK the preset builds with); the build directory
  # keeps the full library, android/libmain.so, for symbolising crashes.
  add_library(skies-eternal SHARED src/app/main.c "${_skies_link_source}")
  set_target_properties(skies-eternal PROPERTIES
    OUTPUT_NAME main
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/android")
  add_custom_command(TARGET skies-eternal POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/android/jniLibs/${ANDROID_ABI}"
    COMMAND ${CMAKE_STRIP} --strip-debug -o "${CMAKE_CURRENT_BINARY_DIR}/android/jniLibs/${ANDROID_ABI}/libmain.so"
            "$<TARGET_FILE:skies-eternal>"
    VERBATIM)
  # -Bsymbolic-functions: the library's calls to its own functions go straight to them. A shared
  # library's otherwise go through a stub that looks the function up, in case another library
  # replaces it, which nothing here does: 1.6 ms of CPU a tick over three threads in session 39's
  # heavy cutscene (simpleperf, Odin 3, 2026-12-22).
  target_link_options(skies-eternal PRIVATE "LINKER:-u,SDL_main" "LINKER:--no-undefined" "LINKER:-Bsymbolic-functions")
  target_link_libraries(skies-eternal PRIVATE log)
  # The activity loads this one first: it puts libmain.so at the same address in every run.
  add_library(skiesloader SHARED src/app/android_loader.c)
  target_link_libraries(skiesloader PRIVATE dl log)
  set_target_properties(skiesloader PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/android")
  add_custom_command(TARGET skiesloader POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/android/jniLibs/${ANDROID_ABI}"
    COMMAND ${CMAKE_STRIP} --strip-debug
            -o "${CMAKE_CURRENT_BINARY_DIR}/android/jniLibs/${ANDROID_ABI}/libskiesloader.so"
            "$<TARGET_FILE:skiesloader>"
    VERBATIM)
  add_dependencies(skies-eternal skiesloader)
else ()
  add_executable(skies-eternal src/app/main.c "${_skies_link_source}")
  # The starter shader list (decision 0052), beside the game, where aurora looks for it. The
  # packages copy it from assets/ themselves; Android's goes into the APK (docs/android.md).
  set(_skies_starter_list "${CMAKE_CURRENT_BINARY_DIR}/initial_pipeline_cache.db")
  add_custom_command(OUTPUT "${_skies_starter_list}"
    COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/assets/starter_pipeline_cache.db" "${_skies_starter_list}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/starter_pipeline_cache.db"
    COMMENT "Copying the starter shader list"
    VERBATIM)
  add_custom_target(skies_starter_list DEPENDS "${_skies_starter_list}")
  add_dependencies(skies-eternal skies_starter_list)
endif ()
target_link_libraries(skies-eternal PRIVATE skies_game skies_runtime skies_tables skies_language_mods skies_scripting ${SKIES_GAME_AURORA_LIBRARIES})
target_link_libraries(skies-eternal PRIVATE skies_rust)
if (UNIX AND NOT APPLE)
  # Tells builds apart, for save states (src/features/savestate/save_state_program.c).
  target_link_options(skies-eternal PRIVATE "LINKER:--build-id=sha1")
endif ()

# `cmake --build --preset <preset> --target boot_report` copies BOOT.md to
# docs/inventory, where it is committed.
add_custom_target(boot_report
  COMMAND "${CMAKE_COMMAND}" -E copy "${SKIES_BOOT_REPORT}" "${PROJECT_SOURCE_DIR}/docs/inventory/BOOT.md"
  DEPENDS "${SKIES_BOOT_REPORT}"
  COMMENT "Copying BOOT.md to docs/inventory"
  VERBATIM)
