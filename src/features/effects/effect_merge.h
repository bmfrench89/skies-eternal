/*
 * A mod's effect patch: scenes or records merged into a disc effect file (fork,
 * docs/new-moves.md part 1).
 *
 * A mod's effects/<folder>/<name>.lua returns what --extract-scripts writes, with
 * `patch = files.<folder>.<name>` in place of `source`:
 *
 *   return effects {
 *     patch = files.bchara.ma0000_std,
 *     scene(move(62)) { putmodel { start = 12, finish = 40, model = 5000100 } },
 *   }
 *
 * Each scene of the patch takes the place of the file's scene with the same key (every
 * command with that key goes, and the patch's commands stand where the first of them
 * stood), and a key the file lacks is added at its end. An action record table's patch
 * does the same by the records' key (their action, and for 0x18, 0x1D and 0x1E their
 * value). A stage archive takes no patch. The disc's own scenes are never in the mod.
 *
 * Needs Lua and the sandbox, not the game: the units-only preset builds it with its tests.
 */

#ifndef SKIES_EFFECT_MERGE_H
#define SKIES_EFFECT_MERGE_H

#include "effect_script.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

/*
 * Merges `patch` into `base` (both the same kind, commands or records), as the top of this
 * file says; `patch` is left as it is. Counts the scenes or record keys replaced and added.
 * Returns 1, or 0 with the reason in `error` (`base` then unchanged).
 */
int skies_effect_merge(SkiesEffectFile *base, const SkiesEffectFile *patch, int *replaced, int *added, char *error,
                       size_t error_size);

/*
 * Runs a mod's effect file (`text`, named `name` in messages) in `L`, a state with the
 * effect constructors and the files.* constants of the files it may name, and reads what
 * it returns into `out` (free it with skies_effect_free). `*patch` is 1 for a patch
 * (`patch = files.x.y`, whose scripts path goes in `target`), 0 for a whole file (with or
 * without `source`; `target` then empty). Returns 1, or 0 with the reason in `error`.
 */
int skies_effect_mod_file_from_lua(lua_State *L, const char *text, size_t length, const char *name,
                                   SkiesEffectFile *out, int *patch, char *target, size_t target_size, char *error,
                                   size_t error_size);

#ifdef __cplusplus
}
#endif

#endif
