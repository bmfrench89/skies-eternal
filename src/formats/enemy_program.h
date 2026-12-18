/*
 * The on-foot enemy AI program as Lua (docs/enemy-scripts.md, decision 0023).
 *
 * An enemy config record (SkiesEnemyConfig, battle_data.h) ends in 64 steps of
 * {kind, index, next} at +0x8A and an end marker at +0x20A, which
 * battle_ai_assign_enemy_command (0x8008A424) walks from step 1: kind 0 calls test
 * `index` of ai_tests and goes to step `next` when it passes, else to the following
 * step; kind 1 chooses command `index` with target picker `next` (ai_target_pickers, 0xFF the
 * enemy itself) and ends; anything else is the retail error loop.
 *
 * The converter writes that program as one Lua function, by the rules in the design: a
 * test becomes `if <question> then <where it jumps> end` followed by where it falls
 * through; a step reached from more than one place becomes a local function named
 * after its step number (stepN, numbered from 1), called as a tail call so that a loop
 * does not grow the stack; test 30 (always) disappears into its jump; a choice becomes
 * `return <action>`. The names come from config/script_api.json
 * (script_api_generated.h). No game or Lua needed: the units-only preset builds it.
 */

#ifndef SKIES_ENEMY_PROGRAM_H
#define SKIES_ENEMY_PROGRAM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_PROGRAM_STEPS 64
/* The 64 steps' values, then the end marker (+0x20A), which a walk past step 64 reads as
 * a step's kind. */
#define SKIES_PROGRAM_VALUES (SKIES_PROGRAM_STEPS * 3 + 1)

/* The converter's version, written into every converted file; a new version means a
 * fresh extraction. 2 (2026-11-18): the ship-battle rules too (ships/, ship_rules.h).
 * 3 (2026-11-18): each enemy's stats (stats = { ... }, keyed by source.record).
 * 4 (2026-11-18): the drop rows' count and item (items.x, names/items.lua).
 * 5 (2026-11-18): routes without encounters and trailing weight-0 choices left out.
 * 6 (2026-11-18): the questions about the actor's +0x10 word named (self.hurt_this_round(), ...).
 * 7 (2026-12-13): epevent's event_battles hold all 256 rows, not the first 72. */
#define SKIES_ENEMY_CONVERTER_VERSION 7

/* An enemy record: 0x20C bytes, the first 0x8A its stats (config/game_tables.json's
 * "enemy" layout), the rest its program (src/formats/battle_data.c). */
#define SKIES_ENEMY_RECORD_SIZE 0x20C
#define SKIES_ENEMY_STATS_SIZE 0x8A

/* FNV-1a 64 of the record's 0x20C bytes as the disc holds them (big-endian). An enemy's
 * stats = { ... } is looked up by it (source.record). */
uint64_t skies_enemy_record_fingerprint(const unsigned char record[SKIES_ENEMY_RECORD_SIZE]);

/* Where an enemy record sits, which a patch.enemy's reach is scoped by: an ecinit or
 * ebinit config (one record a file), epevent.evp's table, or a field map's .enp (or a
 * block of the world map's archive of them). Records the disc holds byte for byte the same
 * in two of these (a story battle's enemy and its field-map copy) are patched apart. */
enum { SKIES_ENEMY_IN_CONFIG, SKIES_ENEMY_IN_EVENTS, SKIES_ENEMY_IN_FIELD };

/* Which of those a converted file's path names ("battle/ecinit001", "battle/epevent",
 * "field/a000a_ep"). */
int skies_enemy_record_where(const char *path);

/* The key a record's patches (patch.enemy's stats and own_ai) are kept under: its
 * fingerprint mixed with where it sits. */
uint64_t skies_enemy_record_scope(uint64_t record, int where);

/* The key of the patches for a record in one place only (patch.enemy's `here`): a field
 * map's encounter block, named by its formations' fingerprint (enemy_tables.h). Place 0
 * is skies_enemy_record_scope. */
uint64_t skies_enemy_record_scope_at(uint64_t record, int where, uint64_t place);

/* The place of a battle file's record (patch.enemy's `here` in battle/): FNV-1a 64 of
 * the file's path without a leading "../" or "/" and without its extension, lower case
 * ("battle/ecinit078"), so the game's path and a script's name agree. */
uint64_t skies_enemy_file_place(const char *path);

/* The place of an enemy a mod adds to epevent.evp (patch.enemy's copy_of) as `id`: its
 * own, so the copy's stats and own_ai reach it and not the record it copies. */
uint64_t skies_enemy_added_place(int id);

/* FNV-1a 64 of the program's values as big-endian halfwords (the disc's bytes from
 * +0x8A to the record's end), whatever the host's byte order. The Lua is looked up by
 * it. */
uint64_t skies_enemy_program_fingerprint(const short program[SKIES_PROGRAM_VALUES]);

/*
 * The Lua constant naming spell `number` (is_spell) or enemy move `number` (the command
 * number, below 500), such as "moves.rock_toss", into `out`. Returns 0 when it has
 * none, and the converter writes the number.
 */
typedef int (*SkiesProgramNames)(void *context, int is_spell, int number, char *out, size_t size);

/*
 * The program as a Lua function expression ("function(self, battle, party, enemies)
 * ... end"), its lines after the first indented by `indent` spaces. Returns a block the
 * caller frees, or NULL with the reason in `reason` when the program cannot be written
 * as Lua that plays the same: a test or picker number outside the tables, a jump
 * outside the record, or a loop that asks nothing. Such a record keeps its disc program.
 */
char *skies_enemy_program_to_lua(const short program[SKIES_PROGRAM_VALUES], SkiesProgramNames names, void *context,
                                 int indent, char *reason, size_t reason_size);

#ifdef __cplusplus
}
#endif

#endif
