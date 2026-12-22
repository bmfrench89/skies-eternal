/*
 * Lines added to a field script as it loads (docs/restorations.md): what cigar.c and
 * dreamcast_scenes.c share.
 *
 * An edit finds its line in the script's Lua as fs_decompile writes it, by the function it is
 * in and how it starts. When a line is not there exactly once (a script a mod has changed),
 * none of the edits is made, so a scene never plays with part of a change.
 */

#ifndef SKIES_SCRIPT_EDITS_H
#define SKIES_SCRIPT_EDITS_H

#include "field_script.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum EditPlace { EDIT_BEFORE, EDIT_AFTER, EDIT_REPLACE } EditPlace;

typedef struct ScriptEdit {
    const char *function; /* the entry the line is in */
    const char *line;     /* how the line starts, without its indentation */
    EditPlace place;
    const char *added;    /* lines, each ending in a newline, indented as a function's body */
} ScriptEdit;

#define SCRIPT_EDITS_MAX 64

/*
 * Writes into `out` the script's Lua (`lua`, `length` bytes) with the `count` edits made; two
 * edits of one line are made in the table's order. Returns 1, or 0 with `error` saying which
 * line is not there exactly once.
 */
int skies_script_edit(const ScriptEdit *edits, size_t count, const char *lua, size_t length, FsBuffer *out,
                      char *error, size_t size);

#ifdef __cplusplus
}
#endif

#endif
