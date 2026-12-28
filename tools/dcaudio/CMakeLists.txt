# dcaudio: the Dreamcast soundtrack from the player's own discs (README.md).
#
# A program of its own, GPLv3 because it links Highly Theoretical, built beside the game
# and shipped beside it with its source (dcaudio-source.tar.gz); the game runs it and
# links none of it (decision 0018). It builds on its own too:
#
#   cmake -S tools/dcaudio -B build/dcaudio -DCMAKE_BUILD_TYPE=Release && cmake --build build/dcaudio
#
# Highly Theoretical and libchdr are fetched at pinned commits. To build offline (from the
# source archive, say), point FETCHCONTENT_SOURCE_DIR_DCAUDIO_HT and
# FETCHCONTENT_SOURCE_DIR_DCAUDIO_CHDR at copies of them.
cmake_minimum_required(VERSION 3.25)
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(dcaudio LANGUAGES C)
  set(CMAKE_C_STANDARD 11)
  set(DCAUDIO_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}")
else ()
  # Beside the game, where the launcher looks for it.
  set(DCAUDIO_OUTPUT_DIR "${CMAKE_BINARY_DIR}")
endif ()

include(FetchContent)
# Neither is added as a project of its own (libchdr's CMakeLists builds a "zstd" target
# that would clash with aurora's): SOURCE_SUBDIR names a folder they don't have.
FetchContent_Declare(dcaudio_ht
  GIT_REPOSITORY https://github.com/kode54/Highly_Theoretical
  GIT_TAG 2998a4bf550949cd2daee249e725a64462cf15e0
  SOURCE_SUBDIR dcaudio-sources-only)
FetchContent_Declare(dcaudio_chdr
  GIT_REPOSITORY https://github.com/rtissera/libchdr
  GIT_TAG 47d794151b2b64f6aba60304e6480f4f5a2bc24b
  SOURCE_SUBDIR dcaudio-sources-only)
FetchContent_MakeAvailable(dcaudio_ht dcaudio_chdr)

if (MSVC)
  set(_dcaudio_quiet /w)
else ()
  set(_dcaudio_quiet -w)
endif ()

# Highly Theoretical's AICA and ARM7 core. yam.c gives __fastcall regparm(3) on every
# non-Windows target; that attribute exists only on x86, so arm64 (Apple Silicon, Android)
# fails to compile. A copy keeps it on i386 alone.
set(_ht "${dcaudio_ht_SOURCE_DIR}/Core")
file(READ "${_ht}/yam.c" _yam)
string(REPLACE "#define __fastcall __attribute__((regparm(3)))"
  "#if defined(__i386__)\n#define __fastcall __attribute__((regparm(3)))\n#else\n#define __fastcall\n#endif"
  _yam "${_yam}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ht/yam.c" CONTENT "${_yam}" @ONLY)
add_library(dcaudio_ht STATIC
  "${_ht}/sega.c" "${_ht}/dcsound.c" "${_ht}/arm.c" "${CMAKE_CURRENT_BINARY_DIR}/ht/yam.c")
target_include_directories(dcaudio_ht PUBLIC "${_ht}")
target_compile_definitions(dcaudio_ht PUBLIC EMU_COMPILE EMU_LITTLE_ENDIAN DISABLE_SSF)
target_compile_options(dcaudio_ht PRIVATE ${_dcaudio_quiet})

# libchdr and the decoders it bundles, for .chd images.
set(_chdr "${dcaudio_chdr_SOURCE_DIR}")
add_library(dcaudio_chdr STATIC
  "${_chdr}/src/libchdr_bitstream.c" "${_chdr}/src/libchdr_cdrom.c" "${_chdr}/src/libchdr_chd.c"
  "${_chdr}/src/libchdr_codec_avhuff.c" "${_chdr}/src/libchdr_codec_cdfl.c" "${_chdr}/src/libchdr_codec_cdlz.c"
  "${_chdr}/src/libchdr_codec_cdzl.c" "${_chdr}/src/libchdr_codec_cdzs.c" "${_chdr}/src/libchdr_codec_flac.c"
  "${_chdr}/src/libchdr_codec_huff.c" "${_chdr}/src/libchdr_codec_lzma.c" "${_chdr}/src/libchdr_codec_zlib.c"
  "${_chdr}/src/libchdr_codec_zstd.c" "${_chdr}/src/libchdr_flac.c" "${_chdr}/src/libchdr_huffman.c"
  "${_chdr}/deps/lzma-26.02/src/LzmaDec.c" "${_chdr}/deps/miniz-3.1.2/miniz.c"
  "${_chdr}/deps/zstd-1.5.7/zstddeclib.c")
target_include_directories(dcaudio_chdr PUBLIC "${_chdr}/include")
target_compile_definitions(dcaudio_chdr PRIVATE
  WANT_RAW_DATA_SECTOR=1 WANT_SUBCODE=1 VERIFY_BLOCK_CRC=1 LOWRAM_TARGET=0
  MINIZ_NO_ARCHIVE_APIS MINIZ_NO_DEFLATE_APIS MINIZ_NO_STDIO MINIZ_NO_TIME _CRT_SECURE_NO_WARNINGS)
target_compile_options(dcaudio_chdr PRIVATE ${_dcaudio_quiet})

add_executable(dcaudio dcaudio.c cut.c disc.c flac.c json.c render.c textures.c util.c)
target_link_libraries(dcaudio PRIVATE dcaudio_ht dcaudio_chdr)
target_compile_definitions(dcaudio PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
set_target_properties(dcaudio PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${DCAUDIO_OUTPUT_DIR}")
if (WIN32)
  target_link_libraries(dcaudio PRIVATE shell32)
else ()
  find_package(Threads REQUIRED)
  target_link_libraries(dcaudio PRIVATE Threads::Threads m)
endif ()
# The ARM7 interpreter is most of the work, and a debug build's -O0 makes an import take
# hours: optimise whatever the build type (MSVC's debug flags refuse /O2 beside /RTC1).
if (NOT MSVC)
  foreach (_target dcaudio dcaudio_ht dcaudio_chdr)
    target_compile_options(${_target} PRIVATE -O2)
  endforeach ()
endif ()

# Its source, for whoever receives the program (GPLv3 section 6): this folder's sources,
# Highly Theoretical and libchdr at the commits it was built from, and the licence.
set(DCAUDIO_SOURCE_ARCHIVE "${DCAUDIO_OUTPUT_DIR}/dcaudio-source.tar.gz")
set(_dcaudio_sources CMakeLists.txt README.md pack_source.cmake
  cut.c cut.h dcaudio.c disc.c disc.h flac.c flac.h json.c json.h render.c render.h textures.c textures.h util.c util.h)
list(TRANSFORM _dcaudio_sources PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/" OUTPUT_VARIABLE _dcaudio_source_paths)
add_custom_command(OUTPUT "${DCAUDIO_SOURCE_ARCHIVE}"
  COMMAND "${CMAKE_COMMAND}"
    "-DSOURCES=${_dcaudio_source_paths}"
    "-DHT=${dcaudio_ht_SOURCE_DIR}"
    "-DCHDR=${dcaudio_chdr_SOURCE_DIR}"
    "-DSTAGE=${CMAKE_CURRENT_BINARY_DIR}/source"
    "-DOUT=${DCAUDIO_SOURCE_ARCHIVE}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/pack_source.cmake"
  DEPENDS ${_dcaudio_source_paths}
  COMMENT "Packing dcaudio's source"
  VERBATIM)
add_custom_target(dcaudio_source ALL DEPENDS "${DCAUDIO_SOURCE_ARCHIVE}")
add_dependencies(dcaudio dcaudio_source)

# Android runs it from the app's native library folder, where only lib*.so files are
# packaged and unpacked: platforms/android packages android/jniLibs and android/assets.
if (ANDROID)
  add_custom_command(TARGET dcaudio POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/android/jniLibs/${ANDROID_ABI}"
    COMMAND "${CMAKE_STRIP}" --strip-debug -o "${CMAKE_BINARY_DIR}/android/jniLibs/${ANDROID_ABI}/libdcaudio.so"
            "$<TARGET_FILE:dcaudio>"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/android/assets/licenses"
    COMMAND "${CMAKE_COMMAND}" -E copy "${DCAUDIO_SOURCE_ARCHIVE}" "${CMAKE_BINARY_DIR}/android/assets/licenses/"
    COMMAND "${CMAKE_COMMAND}" -E copy "${dcaudio_ht_SOURCE_DIR}/Core/COPYING.txt"
            "${CMAKE_BINARY_DIR}/android/assets/licenses/dcaudio-GPLv3.txt"
    # The built-in system font's licence (assets/font), which the APK carries with these.
    COMMAND "${CMAKE_COMMAND}" -E copy "${CMAKE_SOURCE_DIR}/assets/font/font-licenses.txt"
            "${CMAKE_BINARY_DIR}/android/assets/licenses/system-font-Apache-2.0.txt"
    # The language mods' letters' (assets/language).
    COMMAND "${CMAKE_COMMAND}" -E copy "${CMAKE_SOURCE_DIR}/assets/language/OFL.txt"
            "${CMAKE_BINARY_DIR}/android/assets/licenses/language-letters-OFL.txt"
    VERBATIM)
endif ()
