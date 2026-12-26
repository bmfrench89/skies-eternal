/*
 * The battle effect files as Lua tables (docs/effect-scripts.md, decision 0028).
 *
 * --extract-scripts writes each disc file (effect_script.h: a command table, an action
 * record table or a stage archive) as a Lua file that returns one table built with the
 * constructors this file installs:
 *
 *   return effects {                                  -- a command table
 *     source = { file = files.bchara.ma0010_std, fingerprint = 0x... },
 *     scene(move(5)) {                                -- kind 0x18, sub 5
 *       se_request { start = 0, sound = 40 },         -- a command, its fields by name
 *       putmodel { start = 12, finish = 30, model = 1002001, base = { 0.0, 11.0, 15.0 } },
 *     },
 *     scene(action(0x05)) { ... },
 *   }
 *   return actions { source = ..., record { action = 0x18, type = 1, ... }, ... }
 *   return stage { source = ..., entry(0) { model_record { ... }, board = { ...9 rows... } }, ... }
 *
 * A field left out is zero. Integers are checked against their field's width; a float
 * field takes any number (rounded to the nearest f32) or bits(0x...) for its exact bits.
 * Scenes are keyed by move(n), enemy_move(n) and system(n) (kinds 0x18, 0x1D and 0x1E,
 * whose sub picks the scene) and action(kind) for the rest. Every constructor checks its
 * fields when it runs, so a misspelt field is an error at its line; compiling checks
 * them again, so a table changed after it was made cannot slip a wrong value through.
 *
 * Needs Lua and the sandbox (scripting.h), not the game: the units-only preset builds it
 * with its tests.
 */

#ifndef SKIES_EFFECT_LUA_H
#define SKIES_EFFECT_LUA_H

#include "effect_script.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

/* Bump when what the writer writes changes, so players know to extract again. */
#define SKIES_EFFECT_CONVERTER_VERSION 1

/* Adds the constructors and the strict table `control` to a state made by skies_script_open. */
void skies_effect_lua_install(lua_State *L);

/*
 * An action record's `slot` is the number of the game's routine that plays the action, in a
 * table that is the disc's (battle_kind_task_callbacks). A file may name the routine instead
 * ("acting"): `lookup` gives its number, or -1 for a name it does not know. Without a lookup
 * (the tools and the tests outside the game) a name is an error.
 */
typedef int (*SkiesEffectSlotLookup)(const char *name);
void skies_effect_lua_set_slot_lookup(SkiesEffectSlotLookup lookup);

/*
 * The file as a Lua file's text. `relative` is its scripts path without ".lua"
 * ("bchara/ma0010_std", which names files.bchara.ma0010_std) and `disc_path` the disc
 * file it came from, for the comment. Returns a block the caller frees, or NULL with the
 * reason in `error` (a float the writer cannot write so that it reads back the same).
 */
char *skies_effect_to_lua(const SkiesEffectFile *file, const char *relative, const char *disc_path, char *error,
                          size_t error_size);

/*
 * Runs an effect file (`text`, named `name` in messages) in `L`, a state with
 * skies_effect_lua_install's constructors, and reads the table it returns into `out`
 * (free it with skies_effect_free), with the fingerprint its source names in
 * `*fingerprint` (0 when it names none). Returns 1, or 0 with the reason in `error`.
 */
int skies_effect_from_lua(lua_State *L, const char *text, size_t length, const char *name, SkiesEffectFile *out,
                          uint64_t *fingerprint, char *error, size_t error_size);

/* Reads the table at the top of the stack (a value an effect file returns) into `out`. */
int skies_effect_from_table(lua_State *L, const char *name, SkiesEffectFile *out, uint64_t *fingerprint,
                            char *error, size_t error_size);

#ifdef __cplusplus
}
#endif

#endif
