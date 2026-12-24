/*
 * --cigar (docs/restorations.md): Gilder's introduction, field/me222a.sct, with the cigar
 * the Dreamcast game gave him, put back as the scene loads.
 *
 * Nothing here needs the game: the change is made to the scene's Lua, decompiled from the
 * player's own disc as the scene loads (src/features/scripting/field_hook.c), and the
 * units-only preset tests it on a made-up script (tests/scripting/field_script_tests.c).
 */

#ifndef SKIES_CIGAR_H
#define SKIES_CIGAR_H

#include "field_script.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The script the change is for (field/me222a.sct). */
#define SKIES_CIGAR_SCRIPT "me222a"

/*
 * Writes into `out` the scene's Lua (`lua`, `length` bytes, as fs_decompile writes it) with
 * the cigar's commands added. Returns 1, or 0 with `error` saying which line it could not
 * find exactly once (a script a mod has changed): the scene then plays as it was, with the
 * mods' additions if there are any, and never with part of the change.
 */
int skies_cigar_patch(const char *lua, size_t length, FsBuffer *out, char *error, size_t size);

#ifdef __cplusplus
}
#endif

#endif
