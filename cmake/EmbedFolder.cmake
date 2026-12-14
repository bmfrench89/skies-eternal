# Writes a C source holding every file under a folder: cmake -DINPUT_DIR=<folder>
# -DOUTPUT=<file.c> -DSYMBOL=<name> -P EmbedFolder.cmake. Defines
# `const SkiesEmbeddedFile SYMBOL[]` ({path relative to the folder, bytes, size}, in path
# order, ending with {0, 0, 0}); src/features/modfiles/bundled_mods.c declares the same struct.
file(GLOB_RECURSE _files RELATIVE "${INPUT_DIR}" "${INPUT_DIR}/*")
list(SORT _files)
set(_body "")
set(_table "")
set(_n 0)
foreach(_file IN LISTS _files)
  get_filename_component(_name "${_file}" NAME)
  if(_name MATCHES "^\\.")
    continue()
  endif()
  file(READ "${INPUT_DIR}/${_file}" _hex HEX)
  string(LENGTH "${_hex}" _length)
  math(EXPR _size "${_length} / 2")
  if(_size EQUAL 0)
    set(_bytes "0")
  else()
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _bytes "${_hex}")
    string(REGEX REPLACE "((0x..,){32})" "\\1\n" _bytes "${_bytes}")
  endif()
  string(APPEND _body "static const unsigned char file_${_n}[] = {\n${_bytes}\n};\n")
  string(APPEND _table "    {\"${_file}\", file_${_n}, ${_size}},\n")
  math(EXPR _n "${_n} + 1")
endforeach()
file(WRITE "${OUTPUT}" "/* Generated from ${INPUT_DIR} by cmake/EmbedFolder.cmake. */\n"
     "typedef struct SkiesEmbeddedFile {\n    const char *path;\n    const unsigned char *data;\n"
     "    unsigned long size;\n} SkiesEmbeddedFile;\n\n${_body}\n"
     "const SkiesEmbeddedFile ${SYMBOL}[] = {\n${_table}    {0, 0, 0},\n};\n")
