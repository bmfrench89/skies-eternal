cmake_minimum_required(VERSION 3.25)
project(skies_eternal LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if (ANDROID)
  # The game is a shared library there, and the object libraries go into it.
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif ()

# The decomp is read-only input. The pinned submodule is the default; point
# this at another checkout to build against unpinned decomp changes.
set(SKIES_DECOMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/extern/skiesrebuilt-direct" CACHE PATH
  "skiesrebuilt-direct checkout to take game sources from")
if (NOT EXISTS "${SKIES_DECOMP_DIR}/src/matching" OR NOT EXISTS "${SKIES_DECOMP_DIR}/config/GEAE8P/symbols.txt")
  message(FATAL_ERROR "SKIES_DECOMP_DIR does not look like a skiesrebuilt-direct checkout: ${SKIES_DECOMP_DIR}\n"
    "Run `git submodule update --init` or pass -DSKIES_DECOMP_DIR=<path>.")
endif ()
message(STATUS "Decomp sources: ${SKIES_DECOMP_DIR}")

set(SKIES_SANITIZE "" CACHE STRING "Sanitizers for every target, e.g. address")
if (SKIES_SANITIZE)
  add_compile_options(-fsanitize=${SKIES_SANITIZE} -fno-omit-frame-pointer)
  add_link_options(-fsanitize=${SKIES_SANITIZE})
  # Abseil's swiss tables change layout under a sanitizer (iterator generations),
  # so aurora's sanitized code would disagree with a prebuilt abseil (Homebrew's,
  # say) and crash in aurora_initialize. NDEBUG_SANITIZER keeps the plain layout.
  add_compile_definitions(NDEBUG_SANITIZER)
  # The headers also mark a freed table slot as off limits, and the library's own code
  # takes the mark away when it hands the slot out again. A prebuilt library has no such
  # code, so AddressSanitizer reports a use-after-poison that isn't one. Leave the
  # installed one out, and aurora fetches abseil and builds it with the sanitizer.
  set(CMAKE_DISABLE_FIND_PACKAGE_absl ON)
  # Its headers come first for every target: another Homebrew package can put
  # /opt/homebrew/include, with the installed abseil's headers in it, ahead of them.
  include(FetchContent)
  include_directories(BEFORE "${FETCHCONTENT_BASE_DIR}/abseil-cpp-src")
endif ()

# The CPU every target is built for (-march): x86-64-v3 for the Windows presets (decision
# 0050) and the Steam Deck's (decision 0034). Its FMA lets the sources retail built with
# multiply-add fusing fuse as the Gekko did, which a plain x86-64 build can't (decision
# 0013).
set(SKIES_CPU "" CACHE STRING "Target CPU for every target (-march), e.g. x86-64-v3")
if (SKIES_CPU)
  add_compile_options(-march=${SKIES_CPU})
endif ()

# Links the C++ runtime into the executable (Linux), so a download runs on a system whose
# libstdc++ is older than the one it was built with (decision 0034).
option(SKIES_STATIC_CXX_RUNTIME "Link libstdc++ and libgcc statically" OFF)
if (SKIES_STATIC_CXX_RUNTIME)
  add_link_options(-static-libstdc++ -static-libgcc)
endif ()

# The function trace build (--trace-coverage, --trace-fn, --knock-out): every game
# function behind a wrapper that records its calls (src/devtools/coverage.c,
# tools/coverage/wrap.py; docs/coverage.md). SKIES_FUNCTION_COVERAGE is its old name.
option(SKIES_FUNCTION_TRACE "Wrap every game function to record, log or skip its calls" OFF)
option(SKIES_FUNCTION_COVERAGE "Old name of SKIES_FUNCTION_TRACE" OFF)
if (SKIES_FUNCTION_COVERAGE)
  set(SKIES_FUNCTION_TRACE ON)
endif ()

# Without aurora only the decomp units build. Aurora downloads Dawn, SDL3 and nod
# at configure time, which some environments (cloud sessions) cannot reach.
option(SKIES_WITH_AURORA "Build aurora and the game executable" ON)

find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
include(cmake/SkiesGame.cmake)
include(cmake/SkiesScripting.cmake)

if (NOT SKIES_WITH_AURORA)
  message(STATUS "SKIES_WITH_AURORA is OFF: building the decomp units only")
  return()
endif ()

# The game reads the user's own disc image through aurora's DVD layer (nod).
set(AURORA_ENABLE_DVD ON CACHE BOOL "" FORCE)
add_subdirectory(extern/aurora EXCLUDE_FROM_ALL)

# Every aurora library; the game links all but the mouse and THP video ones.
set(SKIES_AURORA_LIBRARIES
  aurora_core aurora_os aurora_gx aurora_gd aurora_pad aurora_ms aurora_si
  aurora_main aurora_mtx aurora_vi aurora_thp aurora_card aurora_dvd)
set(SKIES_GAME_AURORA_LIBRARIES
  aurora_core aurora_os aurora_gx aurora_gd aurora_pad aurora_si
  aurora_main aurora_mtx aurora_vi aurora_card aurora_dvd)

include(cmake/SkiesVersion.cmake)
include(cmake/SkiesRust.cmake)
include(cmake/SkiesLink.cmake)

# dcaudio, the Dreamcast music importer the launcher runs (tools/dcaudio, decision 0018):
# a separate GPLv3 program built beside the game, with its source archive. The game links
# none of it.
option(SKIES_WITH_DCAUDIO "Build the Dreamcast music importer beside the game" ON)
if (SKIES_WITH_DCAUDIO)
  add_subdirectory(tools/dcaudio)
  add_dependencies(skies-eternal dcaudio)
endif ()

# `cmake --build --preset macos-app --target app` puts the game together as
# "Skies Eternal.app" in the build directory (platforms/macos/make-app.sh, docs/macos.md),
# to start with a double-click; platforms/macos/package.sh makes the download from it.
if (APPLE AND NOT IOS)
  add_custom_target(app
    COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/platforms/macos/make-app.sh"
      "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Putting together Skies Eternal.app"
    VERBATIM)
  add_dependencies(app skies-eternal)
  if (SKIES_WITH_DCAUDIO)
    add_dependencies(app dcaudio)
  endif ()
endif ()

# The Windows .exe (platforms/windows, docs/windows.md, decision 0039): the ship icon and
# version information (skies-eternal.rc.in), a manifest, and a GUI program, so a
# double-click opens no console window; the log then goes to a file in the port's own
# folder (src/host/log.c). The DLLs it needs are copied beside it, so the build directory
# runs as it is and platforms/windows/package.py packs them from there.
if (WIN32)
  # The version (cmake/SkiesVersion.cmake), and for the numeric one Windows wants, the
  # tag's numbers (0.0.0 untagged) and the commit count, which only grows, as the Mac
  # app's CFBundleVersion (platforms/macos/make-app.sh).
  execute_process(COMMAND git rev-list --count HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE _skies_build_number
    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if (NOT _skies_build_number MATCHES "^[0-9]+$" OR _skies_build_number GREATER 65535)
    set(_skies_build_number 0)
  endif ()
  set(_skies_numbers 0 0 0)
  if (SKIES_VERSION MATCHES "^v?([0-9]+)(\\.([0-9]+))?(\\.([0-9]+))?(-.*)?$")
    set(_skies_numbers "${CMAKE_MATCH_1}" "${CMAKE_MATCH_3}" "${CMAKE_MATCH_5}")
    list(TRANSFORM _skies_numbers REPLACE "^$" "0")
  endif ()
  list(JOIN _skies_numbers "," SKIES_VERSION_NUMBERS)
  string(APPEND SKIES_VERSION_NUMBERS ",${_skies_build_number}")
  set(SKIES_WINDOWS_ICON "${CMAKE_CURRENT_SOURCE_DIR}/platforms/windows/skies-eternal.ico")
  configure_file(platforms/windows/skies-eternal.rc.in "${CMAKE_CURRENT_BINARY_DIR}/windows/skies-eternal.rc" @ONLY)
  message(STATUS "Windows version: ${SKIES_VERSION} (${SKIES_VERSION_NUMBERS})")
  target_sources(skies-eternal PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/windows/skies-eternal.rc"
    platforms/windows/skies-eternal.manifest
    src/host/cpu_check.c)
  # The check for a processor too old for SKIES_CPU has to run on that processor.
  set_source_files_properties(src/host/cpu_check.c PROPERTIES COMPILE_OPTIONS "-march=x86-64")
  set_target_properties(skies-eternal PROPERTIES WIN32_EXECUTABLE ON)
  # A map of the link, which package.py turns into skies-eternal.sym: the function names
  # a crash report gives its stack's frames (src/host/crash_report.c).
  target_link_options(skies-eternal PRIVATE "/MAP:$<TARGET_FILE_DIR:skies-eternal>/skies-eternal.map")
  include(extern/aurora/cmake/AuroraCopyRuntimeDLLs.cmake)
  aurora_copy_runtime_dlls(skies-eternal)
endif ()

# `cmake --build --preset <preset> --target inventory` regenerates docs/inventory
# against every aurora library, built or not by the game target. It reads the decomp's
# research notes, which the public decomp doesn't carry, so the public port leaves the
# generator out (decision 0038) and has no such target.
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/inventory/inventory.py")
set(_inventory_libs "")
foreach (_lib IN LISTS SKIES_AURORA_LIBRARIES)
  list(APPEND _inventory_libs --aurora-lib "$<TARGET_FILE:${_lib}>")
endforeach ()
add_custom_target(inventory
  COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/inventory/inventory.py"
    --decomp "${SKIES_DECOMP_DIR}"
    --aurora "${CMAKE_CURRENT_SOURCE_DIR}/extern/aurora"
    --work "${CMAKE_CURRENT_BINARY_DIR}/inventory"
    --out "${CMAKE_CURRENT_SOURCE_DIR}/docs/inventory"
    --cc "${CMAKE_C_COMPILER}"
    ${_inventory_libs}
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  COMMENT "Generating docs/inventory"
  VERBATIM)
add_dependencies(inventory ${SKIES_AURORA_LIBRARIES})
endif ()
