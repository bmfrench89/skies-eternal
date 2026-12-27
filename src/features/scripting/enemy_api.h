/*
 * The on-foot enemy scripts' Lua API and registry (docs/enemy-scripts.md, decision 0023;
 * the names are config/script_api.json's, docs/modding/enemy-api.md lists them).
 *
 * A script file calls `enemy { source = { id = N, program = F }, ai = function(self,
 * battle, party, enemies) ... end }` once for each enemy record. `program` is the
 * fingerprint of the record's disc program (skies_enemy_program_fingerprint); the
 * battle looks the ai up by it when an enemy decides (enemy_hook.c), so every record
 * with that program, in any file, plays the script. (A copy of an .enp block that the
 * game moves to encounter_data_copy keeps its fingerprint, which an address would not.)
 *
 * `ai` answers with one action: attack(t), guard([t]), run([t]), magic(spell, t) or
 * move(move, t), where t is a picker such as target.random_party(), applied after the
 * decision as the game applies it. The questions (self.hp_at_most(1/4), chance(51),
 * battle.round_is(1), ...) call the backend, which in the game calls the retail test
 * functions and in the checker answers from a list.
 *
 * The same call may give the enemy's stats: `enemy { source = { id = N, program = F,
 * record = R }, stats = { name = "...", hp = 120, ... }, ai = ... }`. `record` is the
 * fingerprint of the whole 0x20C-byte record (skies_enemy_record_fingerprint), and the
 * stats are the "enemy" layout of config/game_tables.json (the first 0x8A bytes), which
 * the game writes over the record when it loads it (enemy_hook.c); a field the table
 * leaves out keeps the disc's value. Either ai or stats may be left out.
 *
 * Needs nothing from the game: the checker and tests/scripting use it under units-only.
 */

#ifndef SKIES_ENEMY_API_H
#define SKIES_ENEMY_API_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

/*
 * Answers a question: the retail test `index` (canonical, script_api_generated.h) as 1
 * or 0, or -1 to stop the script (the checker's depth limit).
 */
typedef struct SkiesEnemyAiBackend {
    int (*test)(void *context, int index);
    void *context;
    /* Fork additions (docs/modding/enemy-scripts.md, "Phases"); NULL where a backend has
     * no battle behind it (the program checks, the tests). self.hp_percent(): the deciding
     * enemy's HP as a whole percent of its maximum, 0 to 100 (100 when NULL). */
    int (*hp_percent)(void *context);
    /* self.set_elements(...): the deciding enemy's six element ratings, green first, 10
     * normal (ignored when NULL). */
    void (*set_elements)(void *context, const int ratings[6]);
    /* self.show_part(number, shown): whether part `number` of the deciding enemy's model is
     * drawn (ignored when NULL). */
    void (*show_part)(void *context, int number, int shown);
    /* party.count_with_status(bits): how many of the party stand with any of these status
     * bits (0 when NULL). */
    int (*party_with_status)(void *context, unsigned int bits);
} SkiesEnemyAiBackend;

/* target.random_party_with_status(bit) (fork): the pickers of the scripts' own, numbered past
 * the disc's table by the bit's place, 0 to 30 (skies_enemy_script_pick, enemy_hook.c). The
 * game keeps a picker in a byte, where 0xFF is the enemy itself. */
#define SKIES_ENEMY_PICK_WITH_STATUS 64
#define SKIES_ENEMY_PICK_END (SKIES_ENEMY_PICK_WITH_STATUS + 31)

/*
 * What the scripts may read of the game's state, through the global `game` table (fork;
 * docs/modding/enemy-scripts.md, "Stats that follow the story"): a story flag, a byte of the
 * scripts' byte table, a member's level and who stands in the party. The game gives its
 * readers (enemy_hook.c); the checker and the tests give none or their own. With none, or a
 * NULL member, a flag, byte and level read 0 and the party is empty.
 */
typedef struct SkiesEnemyGame {
    int (*flag)(int number);  /* event flag `number`, 0 or 1 */
    int (*byte)(int index);   /* the scripts' byte `index` (byte.bN in a field script) */
    int (*level)(int member); /* member.vyse (0) to member.gilder (5): the member's level */
    int (*party)(int slot);   /* the member in party slot 0 to 3, or -1 */
} SkiesEnemyGame;
void skies_enemy_game_set(const SkiesEnemyGame *game);

/* Installs the API in a state from skies_script_open. */
void skies_enemy_api_install(lua_State *L);

/*
 * Loads a scripts folder: names/moves.lua and names/spells.lua first (the constant
 * tables), then every other .lua below it except under names/, ships/ (the ship
 * battles', ship_api.h) and tables/, each registering its enemies. A file that
 * fails is reported and skipped. Returns the number of programs, stats and tables registered.
 */
int skies_enemy_scripts_load(lua_State *L, const char *folder);

/*
 * Loads <dir>/retail and the mods of <dir>/mods (docs/modding/enemy-scripts.md), in load
 * order (skies_script_mods): a mod's file at the same path as a retail file replaces it
 * (the last mod's wins); its other files load after the retail ones, and what they
 * define replaces what the retail files defined for the same fingerprint. Then the
 * patches (patch.enemy, patch.formations, ...) apply in order. `files.<folder>.<name>`
 * names each retail file for the patches. Returns what skies_enemy_scripts_load does.
 */
int skies_enemy_scripts_load_with_mods(lua_State *L, const char *dir);

/*
 * Patches. A mod changes single fields without copying a file:
 *
 *   patch.enemy(files.battle.ecinit013, 0, { stats = { hp = 400 }, ai = function ... end })
 *   patch.formations(files.field.a000a_ep, { [3] = { enemies = { 0, 0 } } })
 *   patch.encounter_rates(files.field.a000a_rates, { [1] = { rate = 0 } })
 *   patch.event_battles(files.battle.epevent, { [5] = { ... } })
 *
 * An enemy is named by its file and its source.id there, and the patch reaches every
 * record that file defines with that id (each block of the world map's); its ai replaces
 * the ai of the record's program, so every enemy with that program plays it, and its
 * own_ai is that record's alone (a round_begins beside it is played as each round begins:
 * skies_enemy_round_play). Stats and own_ai are kept under the record's scope
 * (skies_enemy_record_scope: its fingerprint and the kind of file it sits in), so they
 * also reach a record the disc holds byte for byte the same in another file of that
 * kind, and no other. A table patch reaches each of the file's blocks of that kind.
 * Stats and tables patches are written after the base table, in order: a field they
 * leave out keeps what was there. Pushes an entry's patches (a list of tables; stats by
 * the record's scope, tables by the block's fingerprint) and returns how many; nothing
 * and 0 when there are none.
 */
int skies_enemy_stats_patches_push(lua_State *L, uint64_t record);
int skies_enemy_block_patches_push(lua_State *L, uint64_t block);

/* The enemies the mods add to epevent.evp (patch.enemy's copy_of), from the last load:
 * up to `max` pairs {id, the id it copies}; returns how many. Each copy's own patches are
 * kept for its place (skies_enemy_added_place). */
int skies_enemy_event_additions(int pairs[][2], int max);
/* The numbers a mod's own enemy model may have (patch.enemy's model): its files are
 * bchara/mg<number>.mld, .std and 0.std. The disc's end at 126 (ids to 254). */
#define SKIES_ENEMY_MODEL_FIRST 200
#define SKIES_ENEMY_MODEL_LAST 999
/* The own model of the added enemy `id`, or 0 when it wears its source's. */
int skies_enemy_event_addition_model(int id);
/* Every id a copy_of names, whether it was added or refused (up to `max`); returns how
 * many. */
int skies_enemy_event_wanted(int ids[], int max);

/* Whether a script is registered for the program with this fingerprint, or (own_ai) for the
 * record with this scope. */
int skies_enemy_ai_has(lua_State *L, uint64_t fingerprint);

enum {
    SKIES_AI_NONE = 0,     /* no script for this program */
    SKIES_AI_DECIDED = 1,  /* command and picker are set */
    SKIES_AI_STUCK = 2,    /* the script reached the disc program's error loop (stuck()) */
    SKIES_AI_STOPPED = 3,  /* the backend stopped it (-1 from test) */
    SKIES_AI_FAILED = -1   /* an error, a non-action result or a limit; message in `error` */
};

/*
 * Runs the ai registered for `fingerprint` (or, with fingerprint 0, the function on top
 * of the stack, which it pops) with the backend answering its questions. On
 * SKIES_AI_DECIDED, *command is the command number and *picker the target picker (-1
 * for the enemy itself; never 22, which does the same).
 */
int skies_enemy_ai_decide(lua_State *L, uint64_t fingerprint, const SkiesEnemyAiBackend *backend, int *command,
                          int *picker, char *error, size_t error_size);

/*
 * Plays the round_begins (patch.enemy, fork) beside the own_ai of the record with this scope,
 * its questions answered as an ai's are; what it returns is not looked at. SKIES_AI_NONE when
 * there is none, SKIES_AI_DECIDED, or SKIES_AI_FAILED.
 */
int skies_enemy_round_play(lua_State *L, uint64_t scope, const SkiesEnemyAiBackend *backend, char *error,
                           size_t error_size);

/*
 * The enemy files' other tables (enemy_tables.h): a field map's formations (.enp), its
 * encounter routes (.ect) and the event battles' rows (epevent.evp), each a call of its
 * own in the file's script, `formations { source = { block = B }, formations = { [0] =
 * { ... }, ... } }`, `encounter_rates { source = ..., routes = { [1] = ... } }` and
 * `event_battles { source = ..., rows = { [0] = ... } }`. `block` is the fingerprint of
 * the bytes the tables are in (enemy_tables.h says which).
 */
enum { SKIES_ENEMY_FORMATIONS, SKIES_ENEMY_RATES, SKIES_ENEMY_EVENTS, SKIES_ENEMY_BLOCK_KINDS };
/* The Lua call of a kind ("formations", ...), and the name of its list. */
const char *skies_enemy_block_call(int kind);
const char *skies_enemy_block_list(int kind);

/* Pushes the list registered for the block with this fingerprint, when it is of `kind`,
 * and returns 1 (with *where naming the file, when not NULL); otherwise pushes nothing
 * and returns 0. */
int skies_enemy_block_push(lua_State *L, uint64_t block, int kind, const char **where);

/* Pushes the stats table registered for the record with this fingerprint and returns 1
 * (with *where, when not NULL, naming the file and enemy for messages), or pushes nothing
 * and returns 0. */
int skies_enemy_stats_push(lua_State *L, uint64_t record, const char **where);

/* Pushes the ai registered for `fingerprint` and returns 1, or pushes nothing and
 * returns 0. */
int skies_enemy_ai_push(lua_State *L, uint64_t fingerprint);

/* Stops the running ai as a backend's -1 does (skies_enemy_ai_decide returns
 * SKIES_AI_STOPPED); for the checker's call watcher. Does not return. */
void skies_enemy_ai_stop(lua_State *L);

#ifdef __cplusplus
}
#endif

#endif
