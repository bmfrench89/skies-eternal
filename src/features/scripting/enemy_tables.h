/*
 * The enemy files' tables around the enemies, as Lua (docs/enemy-scripts.md, decision
 * 0023): a field map's formations (.enp, at +0x2A0), its eight encounter routes (.ect)
 * and the event battles' rows (battle/epevent.evp, at +0x640). The layouts are
 * config/game_tables.json's "formation", "encounter_route" and "event_battle", read and
 * written by the tables codec (decision 0025); the calls that carry them are enemy_api.h's.
 *
 * Each table is found by the fingerprint of the bytes it sits in, as the disc holds them
 * (big-endian), from the start of its block:
 *
 *   formations       an .enp block (a whole .enp, or one block of the world map's
 *                    archive): its {id, offset} table and the formations, up to the
 *                    first enemy record; one formation per 10 bytes
 *   encounter_rates  an .ect body (a whole .ect, or one block of the world map's
 *                    container): eight 0x84-byte routes, numbered 1 to 8; a body that
 *                    starts with "DM" has none
 *   event_battles    epevent.evp's {id, offset} table and its rows of 0x25 bytes, up to the
 *                    first enemy record (256 on the disc), numbered by the battle's stage,
 *                    from 0
 *
 * Each list reaches every byte between its table and the next thing in the block (the
 * formations and event rows the first record, the routes the body's end), so no entry
 * the game reads is out of a mod's reach: tests/scripting checks it on made-up blocks and
 * tests/modding/mod_coverage_check on the player's disc (docs/modding/coverage.md).
 *
 * A list names entries by number ([0] = { ... }); an entry or field it leaves out keeps
 * the disc's. Extraction leaves out the trailing entries that are all 0xFF (unused
 * space), which a mod may still fill. Needs nothing from the game: tests/scripting uses it under units-only.
 */

#ifndef SKIES_ENEMY_TABLES_H
#define SKIES_ENEMY_TABLES_H

#include "enemy_api.h"
#include "tables.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkiesEnemyBlock {
    int kind;                    /* SKIES_ENEMY_FORMATIONS, _RATES or _EVENTS */
    const SkiesTableDef *layout; /* one entry's layout */
    unsigned int offset;         /* the first entry's offset in the block */
    int count;                   /* entries */
    int written;                 /* entries up to the last one the Lua holds (blank ones are left out:
                                    all 0xFF, or a route without encounters) */
    int first;                   /* the first entry's number in Lua */
    size_t extent;               /* the bytes the fingerprint covers, from the block's start */
    uint64_t fingerprint;
} SkiesEnemyBlock;

/* Finds the table of `kind` in a block in the disc's byte order. Returns 0 when the block
 * holds none (too short, no enemy records, a "DM" body) or the layout is missing. */
int skies_enemy_block_find(int kind, const unsigned char *block, size_t length, SkiesEnemyBlock *out);

/* The whole call (`formations { source = ..., formations = { ... } }\n`), or NULL. The
 * caller frees it. */
char *skies_enemy_block_to_lua(const SkiesEnemyBlock *table, const unsigned char *block);

/* Writes the list at `index` over `block` (at least table->extent bytes). Returns 1, or 0
 * with the reason; on failure the block may be partly written, so write to a copy. */
int skies_enemy_block_apply(lua_State *L, int index, const SkiesEnemyBlock *table, unsigned char *block, char *error,
                            size_t size);

/* The proof: scrambles every byte the entries hold in a copy of the block, writes the
 * list at `index` over it, and requires the disc's bytes back. Returns 1, or 0 with the
 * first difference. */
int skies_enemy_block_round_trip(lua_State *L, int index, const SkiesEnemyBlock *table, const unsigned char *block,
                                 char *error, size_t size);

/*
 * What the game does as it loads a record or a block (enemy_hook.c): writes the stats
 * registered for the record (its fingerprint taken from `record` as given), then each
 * patch for its scope (the fingerprint and `in`, an SKIES_ENEMY_IN_*), then each patch for
 * that scope at `place` (a field map's block, patch.enemy's `here`; 0 for none), over
 * `record`; or the block's list and its patches over `block` (table from
 * skies_enemy_block_find). Returns 1 when something was registered and written, 0 when
 * nothing was, and -1 with the reason when a table could not be written (the bytes may
 * be partly written: write to a copy). *where names the file for messages.
 */
int skies_enemy_stats_write(lua_State *L, const SkiesTableDef *layout, unsigned char *record, int in, uint64_t place,
                            const char **where, char *error, size_t size);
int skies_enemy_block_write(lua_State *L, const SkiesEnemyBlock *table, unsigned char *block, const char **where,
                            char *error, size_t size);

/*
 * (fork, docs/twin-dragon-pagoda.md slice 2) A patch's row may be a function of `game`,
 * called each time the block is written, whose table is written; nil leaves the row as it
 * is. A function that fails or returns something else leaves its row, and the message goes
 * to skies_enemy_tables_warn when it is set (the game logs it; tools and tests may leave it
 * NULL). A story-battle row may also carry `summons_fill_fallen = true`, an option of the
 * row and not one of its fields: skies_enemy_event_row_fills_fallen says whether the mods'
 * patches wrote row `row` with it at the last skies_enemy_block_write of an event_battles
 * block (epevent.evp is written each time a story battle loads it). Another option,
 * `summon_instead = { [summoned id] = id, ... }` (enemy ids 0 to 254, at most 8 pairs a row),
 * makes a summon of the first enemy in that battle bring the second (the mod's own copy of
 * it, say): skies_enemy_event_row_summon_instead gives the enemy for `kind` in row `row` at
 * the last such write, or `kind` itself. And `summons_hp = N` (1 to 100) has an enemy that is
 * summoned in that battle come with N in a hundred of its HP:
 * skies_enemy_event_row_summons_hp, 100 for a row without it.
 */
extern void (*skies_enemy_tables_warn)(const char *message);
int skies_enemy_event_row_fills_fallen(int row);
int skies_enemy_event_row_summon_instead(int row, int kind);
int skies_enemy_event_row_summons_hp(int row);

/*
 * (fork, docs/crewless-ship.md) The disc's file has 256 story-battle rows, and its own
 * battles use all but the last nine. A mod's patch may also name rows 256 to 319, which are
 * in no file: skies_enemy_event_row_added gives such a row's bytes, in the disc's layout, as
 * the last write left them, and in *written whether a patch wrote it (NULL for any other
 * row). A row no patch wrote is all 0xFF. The disc's own list (event_battles { ... })
 * cannot name them, so a file is still written and read back byte for byte.
 */
#define SKIES_EVENT_ROW_SIZE 0x25
#define SKIES_EVENT_ROWS_DISC 256
#define SKIES_EVENT_ROWS_ADDED 64
#define SKIES_EVENT_ROWS_ALL (SKIES_EVENT_ROWS_DISC + SKIES_EVENT_ROWS_ADDED)
unsigned char *skies_enemy_event_row_added(int row, int *written);

#ifdef __cplusplus
}
#endif

#endif
