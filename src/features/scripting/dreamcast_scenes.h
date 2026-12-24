/*
 * --dreamcast-scenes (docs/restorations.md): two scenes with what Legends cut from them, put
 * back as their scripts load. As cigar.h, nothing here needs the game, and the units-only
 * preset tests it on made-up scripts (tests/scripting/field_script_tests.c).
 */

#ifndef SKIES_DREAMCAST_SCENES_H
#define SKIES_DREAMCAST_SCENES_H

#include "field_script.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_RAMIREZ_SCRIPT "me131i"  /* before the last battle */
#define SKIES_MERCHANT_SCRIPT "me018a" /* the Nasr merchant's shop */

/*
 * Each writes into `out` the script's Lua (`lua`, `length` bytes, as fs_decompile writes it)
 * with its commands added. Returns 1, or 0 with `error` saying which line it could not find
 * exactly once; the scene then plays as the disc has it, with the mods' additions if there
 * are any.
 */
int skies_ramirez_patch(const char *lua, size_t length, FsBuffer *out, char *error, size_t size);

/* The greeting also has a word in `messages`, changed only where the text is the US disc's. */
int skies_merchant_patch(const char *lua, size_t length, FsMessages *messages, FsBuffer *out, char *error,
                         size_t size);

#ifdef __cplusplus
}
#endif

#endif
