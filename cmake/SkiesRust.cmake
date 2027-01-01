# The game's Rust: one static library (src/rust) built with cargo, each part behind a plain C
# interface.
#
# The launcher (src/launcher, decision 0055, src/launcher/include/skies_launcher.h) is always in it.
# SKIES_SCENE_RUST adds the 2.0 scene layer (src/scene, decision 0054,
#   src/scene/include/skies_scene.h). The game draws through it unless the
#   run's environment has SKIES_SCENE=0 (src/features/graphics/scene.c, the development notes). OFF:
#   the build has no scene layer and draws as 1.x does.

include_guard(GLOBAL)

option(SKIES_SCENE_RUST "Build and link the 2.0 scene layer" ON)

set(_skies_rust_features launcher traffic)
if (SKIES_SCENE_RUST)
  list(APPEND _skies_rust_features scene)
endif ()
set(_skies_rust_headers "")
set(_skies_rust_sources "")
foreach (_skies_part ${_skies_rust_features})
  set(_skies_part_dir "${PROJECT_SOURCE_DIR}/src/${_skies_part}")
  list(APPEND _skies_rust_headers "${_skies_part_dir}/include/skies_${_skies_part}.h")
  file(GLOB_RECURSE _skies_part_sources CONFIGURE_DEPENDS "${_skies_part_dir}/src/*.rs")
  list(APPEND _skies_rust_sources ${_skies_part_sources} "${_skies_part_dir}/Cargo.toml")
endforeach ()
list(APPEND _skies_rust_sources "${PROJECT_SOURCE_DIR}/src/traffic/lanes.txt") # built in by the tests and ship_traffic

# On a Mac rustup's cargo goes before Homebrew's own Rust, whose standard library is built for the
# macOS it was packaged on (26 in 1.93.1); rustup's is for macOS 11 on (docs/macos.md).
set(_skies_cargo_hints "$ENV{CARGO_HOME}/bin" "$ENV{HOME}/.cargo/bin")
if (CMAKE_HOST_APPLE)
  list(APPEND _skies_cargo_hints /opt/homebrew/opt/rustup/bin /usr/local/opt/rustup/bin)
endif ()
find_program(SKIES_CARGO cargo HINTS ${_skies_cargo_hints})
if (NOT SKIES_CARGO)
  message(FATAL_ERROR "The game's Rust (${_skies_rust_features}) needs cargo (https://rustup.rs)")
endif ()

# The Rust target for this build's platform and architecture.
if (APPLE)
  if (CMAKE_OSX_ARCHITECTURES MATCHES "x86_64" AND NOT CMAKE_OSX_ARCHITECTURES MATCHES "arm64")
    set(_skies_rust_target x86_64-apple-darwin)
  elseif (CMAKE_OSX_ARCHITECTURES MATCHES "arm64" OR CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
    set(_skies_rust_target aarch64-apple-darwin)
  else ()
    set(_skies_rust_target x86_64-apple-darwin)
  endif ()
elseif (ANDROID)
  if (ANDROID_ABI STREQUAL "x86_64")
    set(_skies_rust_target x86_64-linux-android)
  else ()
    set(_skies_rust_target aarch64-linux-android)
  endif ()
elseif (WIN32)
  if (MINGW)
    set(_skies_rust_target x86_64-pc-windows-gnu)
  else ()
    set(_skies_rust_target x86_64-pc-windows-msvc)
  endif ()
elseif (CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
  set(_skies_rust_target aarch64-unknown-linux-gnu)
else ()
  set(_skies_rust_target x86_64-unknown-linux-gnu)
endif ()

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(_skies_rust_profile_args "")
  set(_skies_rust_profile_dir debug)
else ()
  set(_skies_rust_profile_args --release)
  set(_skies_rust_profile_dir release)
endif ()

set(_skies_rust_dir "${PROJECT_SOURCE_DIR}/src/rust")
get_filename_component(_skies_compiler_dir "${CMAKE_C_COMPILER}" DIRECTORY)
set(_skies_cargo_target_dir "${CMAKE_CURRENT_BINARY_DIR}/cargo")
if (WIN32 AND NOT MINGW)
  set(_skies_rust_lib_name skies_rust.lib)
else ()
  set(_skies_rust_lib_name libskies_rust.a)
endif ()
set(SKIES_RUST_LIBRARY
    "${_skies_cargo_target_dir}/${_skies_rust_target}/${_skies_rust_profile_dir}/${_skies_rust_lib_name}")

string(JOIN "," _skies_rust_feature_list ${_skies_rust_features})
# The launcher's notice of a newer version asks GitHub (docs/launcher.md, "New versions"), so only
# the systems named here have it: on any other, Android's app among them, nothing goes online.
if (CMAKE_SYSTEM_NAME MATCHES "^(Windows|Darwin|Linux)$")
  string(APPEND _skies_rust_feature_list ",new-version")
endif ()
# The oldest macOS the program is for (the app's preset sets it). Without it the prelinked object
# is marked as built for the macOS it was built on, and the final link warns.
set(_skies_rust_macos_env "")
set(_skies_rust_macos_flag "")
if (APPLE AND CMAKE_OSX_DEPLOYMENT_TARGET)
  set(_skies_rust_macos_env "MACOSX_DEPLOYMENT_TARGET=${CMAKE_OSX_DEPLOYMENT_TARGET}")
  set(_skies_rust_macos_flag "-mmacosx-version-min=${CMAKE_OSX_DEPLOYMENT_TARGET}")
endif ()
# Rust writes the source's path into panic messages: without the checkout's folder, as the app's
# preset has it for C (docs/macos.md), so that no home folder is in what ships. A debug build
# keeps the whole path for the debugger. One flag, so it needs no separator, and spaces are fine.
set(_skies_rust_remap "")
if (NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
  set(_skies_rust_remap "CARGO_ENCODED_RUSTFLAGS=--remap-path-prefix=${PROJECT_SOURCE_DIR}/=")
endif ()
# cargo runs the first rustc on the PATH, which must be the one beside it.
get_filename_component(_skies_cargo_dir "${SKIES_CARGO}" DIRECTORY)
add_custom_command(
  OUTPUT "${SKIES_RUST_LIBRARY}"
  COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${_skies_cargo_target_dir}" ${_skies_rust_macos_env}
          ${_skies_rust_remap} "--modify" "PATH=path_list_prepend:${_skies_cargo_dir}" --
          "${SKIES_CARGO}" build --locked --lib --manifest-path "${_skies_rust_dir}/Cargo.toml"
          --features ${_skies_rust_feature_list} --target ${_skies_rust_target} ${_skies_rust_profile_args}
  DEPENDS ${_skies_rust_sources} "${_skies_rust_dir}/src/lib.rs" "${_skies_rust_dir}/Cargo.toml"
          "${_skies_rust_dir}/Cargo.lock"
  COMMENT "Building the game's Rust: ${_skies_rust_feature_list} (cargo, ${_skies_rust_target})"
  USES_TERMINAL
  VERBATIM)

# aurora's prebuilt nod is a Rust static library too, with its own copy of Rust's standard
# library, so linking both clashes (duplicate rust_eh_personality and the rest). The game's
# library is therefore prelinked into one object whose only global symbols are the functions
# the game calls: its standard library stays private to it. On Windows nod is a DLL, and the
# library is linked as cargo builds it.
set(_skies_rust_exports "${_skies_cargo_target_dir}/skies_rust_exports.txt")
set(_skies_rust_prelinked_object "${_skies_cargo_target_dir}/skies_rust_prelinked.o")
set(_skies_rust_prelinked "${_skies_cargo_target_dir}/libskies_rust_prelinked.a")
# The exports are the functions the headers declare, each at the start of its line.
set(_skies_rust_symbols "")
foreach (_skies_rust_header ${_skies_rust_headers})
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_skies_rust_header}")
  file(STRINGS "${_skies_rust_header}" _skies_header_symbols REGEX "^[a-z][a-z0-9_ ]* \\*?skies_[a-z_]+\\(")
  list(TRANSFORM _skies_header_symbols REPLACE "^[^(]*(skies_[a-z_]+)\\(.*$" "\\1")
  if (NOT _skies_header_symbols)
    message(FATAL_ERROR "No functions found in ${_skies_rust_header}")
  endif ()
  list(APPEND _skies_rust_symbols ${_skies_header_symbols})
endforeach ()
if (APPLE)
  if (_skies_rust_target MATCHES "^aarch64")
    set(_skies_rust_arch arm64)
  else ()
    set(_skies_rust_arch x86_64)
  endif ()
  list(TRANSFORM _skies_rust_symbols PREPEND "_" OUTPUT_VARIABLE _skies_rust_export_lines)
  # Apple's linker takes at most three exception personality routines in one program. The app
  # has C++'s, Objective-C's (SDL linked statically) and Rust's, which must then be one
  # function for our Rust and nod's: ours stays global, as a weak definition that gives way
  # to nod's.
  set(_skies_rust_personality "_rust_eh_personality")
  list(APPEND _skies_rust_export_lines "${_skies_rust_personality}")
  string(JOIN "\n" _skies_rust_export_text ${_skies_rust_export_lines})
  file(CONFIGURE OUTPUT "${_skies_rust_exports}" CONTENT "${_skies_rust_export_text}\n" @ONLY)
  add_custom_command(
    OUTPUT "${_skies_rust_prelinked}"
    COMMAND "${CMAKE_C_COMPILER}" -arch ${_skies_rust_arch} ${_skies_rust_macos_flag} -r -nostdlib
            "-Wl,-force_load,${SKIES_RUST_LIBRARY}" "-Wl,-exported_symbols_list,${_skies_rust_exports}"
            -o "${_skies_rust_prelinked_object}"
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/port/machoweaken.py"
            "${_skies_rust_prelinked_object}" "${_skies_rust_personality}"
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${_skies_rust_prelinked}"
    COMMAND "${CMAKE_AR}" crs "${_skies_rust_prelinked}" "${_skies_rust_prelinked_object}"
    DEPENDS "${SKIES_RUST_LIBRARY}" "${_skies_rust_exports}" "${PROJECT_SOURCE_DIR}/tools/port/machoweaken.py"
    COMMENT "Prelinking the game's Rust (its standard library kept private)"
    VERBATIM)
  set(SKIES_RUST_LIBRARY "${_skies_rust_prelinked}")
elseif (UNIX)
  if (ANDROID)
    set(_skies_objcopy_names llvm-objcopy) # the NDK's, not the computer's own objcopy
  else ()
    set(_skies_objcopy_names objcopy llvm-objcopy)
  endif ()
  find_program(SKIES_OBJCOPY NAMES ${_skies_objcopy_names} HINTS "${_skies_compiler_dir}" NO_CMAKE_FIND_ROOT_PATH)
  if (NOT SKIES_OBJCOPY)
    message(FATAL_ERROR "Prelinking the game's Rust needs objcopy")
  endif ()
  set(_skies_rust_linker "${CMAKE_C_COMPILER}")
  # Both libraries hold a pointer to rust_eh_personality in a section group of the same name
  # (DW.ref.rust_eh_personality), of which the final link keeps one: ours, private by then, so
  # nod's code had none to refer to. GNU ld dissolves our groups here (lld learned the option
  # in version 19; the NDK's links without it).
  set(_skies_rust_ungroup "")
  if (ANDROID)
    list(APPEND _skies_rust_linker "--target=${CMAKE_C_COMPILER_TARGET}")
  else ()
    set(_skies_rust_ungroup "-Wl,--force-group-allocation")
  endif ()
  string(JOIN "\n" _skies_rust_export_text ${_skies_rust_symbols})
  file(CONFIGURE OUTPUT "${_skies_rust_exports}" CONTENT "${_skies_rust_export_text}\n" @ONLY)
  add_custom_command(
    OUTPUT "${_skies_rust_prelinked}"
    COMMAND ${_skies_rust_linker} -r -nostdlib ${_skies_rust_ungroup} -Wl,--whole-archive "${SKIES_RUST_LIBRARY}" -Wl,--no-whole-archive
            -o "${_skies_rust_prelinked_object}"
    COMMAND "${SKIES_OBJCOPY}" "--keep-global-symbols=${_skies_rust_exports}" "${_skies_rust_prelinked_object}"
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${_skies_rust_prelinked}"
    COMMAND "${CMAKE_AR}" crs "${_skies_rust_prelinked}" "${_skies_rust_prelinked_object}"
    DEPENDS "${SKIES_RUST_LIBRARY}" "${_skies_rust_exports}"
    COMMENT "Prelinking the game's Rust (its standard library kept private)"
    VERBATIM)
  set(SKIES_RUST_LIBRARY "${_skies_rust_prelinked}")
endif ()
list(TRANSFORM _skies_rust_headers REPLACE "/[^/]*$" "" OUTPUT_VARIABLE _skies_rust_includes)
add_custom_target(skies_rust_cargo DEPENDS "${SKIES_RUST_LIBRARY}")

add_library(skies_rust STATIC IMPORTED GLOBAL)
set_target_properties(skies_rust PROPERTIES
  IMPORTED_LOCATION "${SKIES_RUST_LIBRARY}"
  INTERFACE_INCLUDE_DIRECTORIES "${_skies_rust_includes}")
add_dependencies(skies_rust skies_rust_cargo)
# What Rust's standard library needs from the system (cargo rustc -- --print native-static-libs).
# On Windows that list leaves out synchronization, for WaitOnAddress and WakeByAddress*, which
# its threads and locks use.
if (WIN32 AND NOT MINGW)
  set_property(TARGET skies_rust PROPERTY INTERFACE_LINK_LIBRARIES
               kernel32 advapi32 ntdll userenv ws2_32 dbghelp bcrypt synchronization)
elseif (APPLE)
  set_property(TARGET skies_rust PROPERTY INTERFACE_LINK_LIBRARIES "-liconv")
elseif (ANDROID)
  set_property(TARGET skies_rust PROPERTY INTERFACE_LINK_LIBRARIES dl m)
else ()
  set_property(TARGET skies_rust PROPERTY INTERFACE_LINK_LIBRARIES pthread dl m rt util)
endif ()
