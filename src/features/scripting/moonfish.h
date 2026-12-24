/*
 * --quick-moonfish (docs/quick-move.md): Doc's Moonfish feeding scene, field/me260a.sct,
 * changed as it loads so that one feeding gives Maria's bird several Moonfish.
 *
 * Nothing here needs the game: the change is made to the scene's Lua, decompiled from the
 * player's own disc as the scene loads (src/features/scripting/field_hook.c), and the
 * units-only preset tests it on a made-up script (tests/scripting/field_script_tests.c).
 */

#ifndef SKIES_MOONFISH_H
#define SKIES_MOONFISH_H

#include "field_script.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The script the change is for (field/me260a.sct). */
#define SKIES_MOONFISH_SCRIPT "me260a"

/*
 * Writes into `out` the scene's Lua (`lua`, `length` bytes, as fs_decompile writes it) with
 * the change made: three lines of doc00_main01 rerouted and functions added at the end,
 * and adds to `messages` (its text table) the lines that tell of 2 to 6 fish given.
 * Returns 1, or 0 with `error` saying which line it could not find (another disc's script,
 * or one a mod has changed): the scene then plays as it was, with the mods' additions if
 * there are any. When only the line telling of the fish given is not as the USA disc has it,
 * the rest is changed and that line keeps the disc's words.
 */
int skies_moonfish_patch(const char *lua, size_t length, FsMessages *messages, FsBuffer *out, char *error,
                         size_t size);

#ifdef __cplusplus
}
#endif

#endif
