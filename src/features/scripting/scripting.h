/*
 * The port's embedded Lua 5.4 (decision 0023; docs/enemy-scripts.md): a sandboxed state,
 * the loader that reads scripts from the scripts folder, the strict constant tables
 * (moves, spells) and error reporting.
 *
 * What a script can reach: the base functions that only compute (no load, dofile,
 * loadfile, collectgarbage), string (without dump), table, utf8, and math without
 * random and randomseed. No io, os, debug or package; require reads only Lua source
 * from the scripts folder. Precompiled chunks are refused. Each call into a script
 * runs under an instruction limit, and the state under a memory limit, so a runaway
 * script is an error, not a hang. Randomness reaches a script only through the game's
 * own tests (chance), which draw from the game's generator, so a replay stays a replay.
 *
 * This file and scripting.c need nothing from the game or aurora: the units-only
 * preset builds them with the converter, the checker and their tests (tests/scripting).
 * Game thread only.
 */

#ifndef SKIES_SCRIPTING_H
#define SKIES_SCRIPTING_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

enum { SKIES_SCRIPT_INFO, SKIES_SCRIPT_WARNING, SKIES_SCRIPT_ERROR };

/* Where messages go: stderr until the game sets its logger. */
typedef void (*SkiesScriptReporter)(int level, const char *message);
void skies_script_set_reporter(SkiesScriptReporter reporter);
void skies_script_report(int level, const char *format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;

/* Limits (defaults: 64 MB of memory, ten million instructions per call). */
#define SKIES_SCRIPT_MEMORY_LIMIT (64u << 20)
#define SKIES_SCRIPT_INSTRUCTION_LIMIT 10000000L

/*
 * A new sandboxed state whose require reads from `root` (a folder, or NULL for none).
 * The constant tables `moves` and `spells` start empty. NULL when Lua cannot start.
 */
lua_State *skies_script_open(const char *root);
void skies_script_close(lua_State *L);

/*
 * Compiles Lua source (text only) as a chunk named `name` (a path relative to the
 * scripts folder, used in messages as name:line), with its own environment whose
 * missing names fall back to the sandbox's globals. Every `moves.x`, `spells.x` and
 * other `table.x` naming a strict constant table of this state (skies_script_set_constants)
 * must name an existing constant, and a call written with a plain number to a function
 * that takes only certain ones (skies_script_set_call_arguments) must give one of them. Pushes the function and returns 1, or
 * reports the error and returns 0 with nothing pushed.
 */
int skies_script_compile(lua_State *L, const char *source, size_t length, const char *name);

/* Reads `path` and compiles it as skies_script_compile does. */
int skies_script_compile_file(lua_State *L, const char *path, const char *name);

/*
 * Calls the function below its `arguments` with the instruction limit and a traceback
 * on error. Returns 1 with `results` values pushed, or 0 with the error message
 * pushed (not reported; the caller says what failed).
 */
int skies_script_call(lua_State *L, int arguments, int results);

/*
 * Calls `watcher` each time a Lua function (not a C one) is called, with the line it is
 * defined on, until it is set to NULL. The watcher may raise a Lua error to stop the
 * script. The path checker uses it to know which step function the Lua has entered.
 */
typedef void (*SkiesScriptCallWatcher)(void *context, lua_State *L, int line_defined);
void skies_script_watch_calls(lua_State *L, SkiesScriptCallWatcher watcher, void *context);

/* Compiles and runs a file; reports and returns 0 on any error. */
int skies_script_run_file(lua_State *L, const char *path, const char *name);

/*
 * The strict constant tables. A constant's name is lower case letters, digits and
 * underscores (not starting with a digit, not a Lua keyword). Reading a name that does
 * not exist, or writing any, is an error naming the closest names that do exist.
 */
typedef struct SkiesScriptConstant {
    const char *name;
    long long value;
} SkiesScriptConstant;

/* Adds `count` constants to the strict table `table` ("moves", "spells"). */
void skies_script_set_constants(lua_State *L, const char *table, const SkiesScriptConstant *constants, int count);

/*
 * A function of this state that takes only certain numbers (the enemy API's chance(11) to
 * chance(91)): `object` is the table it is reached through ("battle", or "" for a global),
 * `values` the numbers it takes, `none` whether it takes no argument too, and `accepted`
 * the list for messages ("11, 21, 31"). skies_script_compile then refuses a call written
 * with a plain number (26, -1, 1/3) or no argument that the function does not take, as it
 * refuses a misspelt constant: a call with a variable or an expression is left to run.
 */
void skies_script_set_call_arguments(lua_State *L, const char *object, const char *method, const double *values,
                                     int count, int none, const char *accepted);

/* Runs a names file (`return { name = number, ... }`) and adds its entries to `table`. */
int skies_script_load_constants(lua_State *L, const char *table, const char *path, const char *name);

/* The constant tables every state starts with (moves, spells, plays). The load-time
 * check covers these and every other strict table the state has. */
extern const char *const skies_script_constant_tables[];

/*
 * Turns a game text (an enemy move's name) into a constant name: lower case, letters
 * and digits kept, anything else a single underscore, trimmed. Writes "" when nothing
 * is left. `out` holds at least 64 bytes.
 */
void skies_script_constant_name(const char *text, char *out, size_t size);

/* Whether `name` is a Lua keyword (and so cannot be a field name after a dot). */
int skies_script_is_keyword(const char *name);

/* Calls `visit` for every file under `folder` (recursively) whose name ends in `suffix`,
 * in sorted order, with its path and its path relative to `folder` ('/' separated). */
int skies_script_list_files(const char *folder, const char *suffix,
                            void (*visit)(void *context, const char *path, const char *relative),
                            void *context);

/* Makes `folder` and its parents; returns 0 when it cannot. */
int skies_script_make_folders(const char *folder);
/* Calls `visit` with the name of each folder directly under `folder`, in sorted order. */
int skies_script_list_folders(const char *folder, void (*visit)(void *context, const char *name), void *context);
int skies_script_is_folder(const char *path);
/* Removes a folder and everything under it (0 on failure; a missing one is not one). */
int skies_script_remove_tree(const char *path);
/* Renames a file or folder; 0 when it cannot (the target exists and is not empty, say). */
int skies_script_rename(const char *from, const char *to);

/*
 * The mods to load from <dir>/mods, in load order (docs/modding/enemy-scripts.md): the
 * names listed in <dir>/mods/load_order.txt, one a line (blank lines and lines starting
 * with # are skipped; a name with no folder is reported and skipped), or, without that
 * file, every folder under <dir>/mods whose name does not start with '.' or '_' and whose
 * mod.txt does not say `starts: off` (the bundled mods, bundled_mods.c), in sorted order.
 * A later mod wins over an earlier one. A language mod (skies_script_mod_language) is not in
 * the list, whether load_order.txt names it or not, unless its language is the one chosen
 * (skies_script_choose_language); it then comes last, so its files win. Writes at most `max` names (each under 64 bytes)
 * and returns the count; a mod past `max`, or whose name is 64 bytes or longer, is
 * reported and skipped.
 */
#define SKIES_SCRIPT_MODS_MAX 64
int skies_script_mods(const char *dir, char (*names)[64], int max);
/* Whether a mod folder's mod.txt has the line `starts: off`: it loads only when
 * load_order.txt names it. */
int skies_script_mod_starts_off(const char *folder);

/*
 * Whether a mod folder is a language mod (docs/modding/languages.md): its mod.txt has a line
 * `language: <code> <name>`, the code for --language (small letters, digits and hyphens, 2 to
 * 15 of them) and the name the language list shows, which is the code when left out. Writes
 * both (either may be NULL) and returns 1, or 0.
 */
int skies_script_mod_language(const char *folder, char *code, size_t code_size, char *name, size_t name_size);
/* The folder in <dir>/mods whose language is the one chosen; NULL or "" for none. */
void skies_script_choose_language(const char *mod);

/*
 * Adds a scripts file's path ("battle/ecinit013", a folder and a name without ".lua")
 * to the strict table `files`, as files.battle.ecinit013, whose value is the path: the
 * name a patch uses for a disc file, without a quoted string. A path whose parts are not
 * constant names (scripting.h) is left out.
 */
void skies_script_add_file_constant(lua_State *L, const char *path);

/*
 * Progress on the first start's conversion (progress.c). skies_progress_next_walk goes
 * before each walk of the disc but the first, and skies_progress before each file, with
 * how much of the walk is behind it. That returns 0 when the player closed the window:
 * the walk stops, and the conversion is thrown away. Outside begin and end, and with
 * nothing to draw on, they do nothing and it returns 1.
 */
void skies_progress_begin(void);
void skies_progress_end(void);
void skies_progress_next_walk(void);
int skies_progress(unsigned int entry, unsigned int entries);

#ifdef __cplusplus
}
#endif

#endif
