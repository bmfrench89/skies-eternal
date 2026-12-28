/*
 * The enemy files' formations, encounter rates and event battles as Lua (enemy_tables.h).
 */

#include "enemy_tables.h"

#include "enemy_program.h"
#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FORMATION_OFFSET 0x2A0u
#define ENCOUNTER_ENTRIES 0x54u
#define ENEMY_RECORD_SIZE 0x20Cu
#define ROUTE_COUNT 8
#define EVENT_ENTRIES 0xC8u
#define EVENT_OFFSET 0x640u

static uint32_t be32(const unsigned char *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static uint64_t fnv(const unsigned char *p, size_t length) {
    uint64_t hash = 0xCBF29CE484222325ull;
    for (size_t i = 0; i < length; i++) {
        hash = (hash ^ p[i]) * 0x100000001B3ull;
    }
    return hash;
}

/* The offset of a block's first enemy record, from its table of `entries` {id, offset}
 * pairs (the records follow the space at `after`), or 0 when it has none. */
static size_t first_record(const unsigned char *block, size_t length, unsigned entries, size_t after) {
    size_t first = 0;
    for (unsigned i = 0; i < entries; i++) {
        int32_t id = (int32_t)be32(block + i * 8);
        uint32_t offset = be32(block + i * 8 + 4);
        if (id == -1 || offset < after || offset > length || length - offset < ENEMY_RECORD_SIZE) {
            continue;
        }
        if (first == 0 || offset < first) {
            first = offset;
        }
    }
    return first;
}

/* An entry the Lua leaves out: unused space (all 0xFF), or a route without encounters as
 * the disc writes one (stage 0, rate 0, and choice n being formation n with weight 0).
 * The Lua is applied over the disc's own block (its fingerprint says so), so an entry
 * left out keeps exactly those bytes; the round trip leaves it out of the scramble too. */
static int entry_blank(const SkiesEnemyBlock *table, const unsigned char *p) {
    unsigned size = table->layout->record_size, i = 0;
    while (i < size && p[i] == 0xFF) {
        i++;
    }
    if (i == size) {
        return 1;
    }
    if (table->kind != SKIES_ENEMY_RATES || ((p[0] | p[1] | p[2] | p[3]) != 0)) {
        return 0;
    }
    for (i = 4; i + 4 <= size; i += 4) {
        unsigned n = (i - 4) / 4;
        if (p[i] != (n >> 8) || p[i + 1] != (n & 0xFF) || p[i + 2] != 0 || p[i + 3] != 0) {
            return 0;
        }
    }
    return 1;
}

int skies_enemy_block_find(int kind, const unsigned char *block, size_t length, SkiesEnemyBlock *out) {
    static const char *const layouts[SKIES_ENEMY_BLOCK_KINDS] = {"formation", "encounter_route", "event_battle"};
    size_t first;

    memset(out, 0, sizeof(*out));
    if (kind < 0 || kind >= SKIES_ENEMY_BLOCK_KINDS || block == NULL) {
        return 0;
    }
    out->kind = kind;
    out->layout = skies_tables_layout(layouts[kind]);
    if (out->layout == NULL) {
        return 0;
    }
    switch (kind) {
    case SKIES_ENEMY_FORMATIONS:
        if (length < FORMATION_OFFSET) {
            return 0;
        }
        first = first_record(block, length, ENCOUNTER_ENTRIES, FORMATION_OFFSET);
        if (first < FORMATION_OFFSET + out->layout->record_size) {
            return 0;
        }
        out->offset = FORMATION_OFFSET;
        out->count = (int)((first - FORMATION_OFFSET) / out->layout->record_size);
        out->first = 0;
        out->extent = first;
        break;
    case SKIES_ENEMY_RATES:
        out->extent = (size_t)ROUTE_COUNT * out->layout->record_size;
        if (length < out->extent || (block[0] == 'D' && block[1] == 'M')) {
            return 0;
        }
        out->offset = 0;
        out->count = ROUTE_COUNT;
        out->first = 1;
        break;
    default:
        /* The rows fill the space up to the first record, as the formations do: 256 on the
         * disc (0x640 + 256 * 0x25 = 0x2B40). The field scripts' request_battle asks for rows
         * 0 to 246; a count written here once stopped at 72, the rows the ship-stage remap in
         * battle_setup_members_and_formation reaches, and mods could not touch the rest. */
        if (length < EVENT_OFFSET) {
            return 0;
        }
        first = first_record(block, length, EVENT_ENTRIES, EVENT_OFFSET);
        if (first < EVENT_OFFSET + out->layout->record_size) {
            return 0;
        }
        out->offset = EVENT_OFFSET;
        out->count = (int)((first - EVENT_OFFSET) / out->layout->record_size);
        out->first = 0;
        out->extent = first;
        break;
    }
    out->fingerprint = fnv(block, out->extent);
    out->written = out->count;
    while (out->written > 0 && entry_blank(out, block + out->offset +
                                                    (size_t)(out->written - 1) * out->layout->record_size)) {
        out->written--;
    }
    return 1;
}

static unsigned char *entry_at(const SkiesEnemyBlock *table, unsigned char *block, int number) {
    return block + table->offset + (size_t)(number - table->first) * table->layout->record_size;
}

/* --------------------------------------------------------------------------- */
/* Writing */

typedef struct Text {
    char *data;
    size_t length, capacity;
} Text;

static void put(Text *text, const char *format, ...) {
    va_list args;
    for (;;) {
        size_t room = text->capacity - text->length;
        int needed;
        va_start(args, format);
        needed = vsnprintf(text->data + text->length, room, format, args);
        va_end(args);
        if (needed < 0) {
            return;
        }
        if ((size_t)needed < room) {
            text->length += (size_t)needed;
            return;
        }
        text->capacity = text->capacity * 2 + (size_t)needed + 64;
        text->data = realloc(text->data, text->capacity);
    }
}

char *skies_enemy_block_to_lua(const SkiesEnemyBlock *table, const unsigned char *block) {
    Text text = {NULL, 0, 0};
    text.capacity = 16384;
    text.data = malloc(text.capacity);
    text.data[0] = 0;
    put(&text, "%s {\n  source = { block = 0x%016llX },\n  %s = {\n", skies_enemy_block_call(table->kind),
        (unsigned long long)table->fingerprint, skies_enemy_block_list(table->kind));
    for (int n = table->first; n < table->first + table->written; n++) {
        char *fields;
        if (entry_blank(table, entry_at(table, (unsigned char *)block, n))) {
            continue;
        }
        fields = skies_tables_record_to_lua(table->layout, entry_at(table, (unsigned char *)block, n), NULL, 6);
        if (fields == NULL) {
            free(text.data);
            return NULL;
        }
        put(&text, "    [%d] = {\n%s    },\n", n, fields);
        free(fields);
    }
    put(&text, "  },\n}\n");
    return text.data;
}

/* --------------------------------------------------------------------------- */
/* Reading back */

void (*skies_enemy_tables_warn)(const char *message);

/* The story-battle rows the mods' patches wrote with summons_fill_fallen = true at the last
 * load of epevent.evp (fork). */
static unsigned char fill_rows[(SKIES_EVENT_ROWS_ALL + 7) / 8];
static int marking_rows;

int skies_enemy_event_row_fills_fallen(int row) {
    return row >= 0 && row < SKIES_EVENT_ROWS_ALL && (fill_rows[row >> 3] & (1u << (row & 7))) != 0;
}

/* The summons_hp the mods' patches wrote at that load, by row: the percentage of its HP that a
 * summoned enemy comes with, 0 where a row has none (fork). */
static unsigned char summons_hp[SKIES_EVENT_ROWS_ALL];

int skies_enemy_event_row_summons_hp(int row) {
    return row >= 0 && row < SKIES_EVENT_ROWS_ALL && summons_hp[row] != 0 ? summons_hp[row] : 100;
}

/* The rows past the file's (fork, enemy_tables.h), in the layout of the file's own, as the
 * mods' patches wrote them at that load: all 0xFF, the disc's empty row, where none did. */
static unsigned char added_rows[SKIES_EVENT_ROWS_ADDED][SKIES_EVENT_ROW_SIZE];
static unsigned char added_written[SKIES_EVENT_ROWS_ADDED];

unsigned char *skies_enemy_event_row_added(int row, int *written) {
    const int n = row - SKIES_EVENT_ROWS_DISC;
    if (n < 0 || n >= SKIES_EVENT_ROWS_ADDED) {
        return NULL;
    }
    if (written != NULL) {
        *written = added_written[n];
    }
    return added_rows[n];
}

/* Whether a patch being written as the game loads may name row `n`, past the file's. */
static int is_added_row(const SkiesEnemyBlock *table, lua_Integer n) {
    return marking_rows && table->kind == SKIES_ENEMY_EVENTS && table->layout->record_size == SKIES_EVENT_ROW_SIZE &&
           n >= table->first + table->count && n >= SKIES_EVENT_ROWS_DISC && n < SKIES_EVENT_ROWS_ALL;
}

/* The summon_instead pairs the mods' patches wrote at the last load of epevent.evp: in story
 * battle `row`, a summon of enemy `from` brings enemy `to` (fork). */
#define SUMMON_PAIRS_PER_ROW 8
#define SUMMON_PAIRS_MAX 64
static struct {
    int row, from, to;
} summon_pairs[SUMMON_PAIRS_MAX];
static int summon_pair_count;

int skies_enemy_event_row_summon_instead(int row, int kind) {
    for (int i = 0; i < summon_pair_count; i++) {
        if (summon_pairs[i].row == row && summon_pairs[i].from == kind) {
            return summon_pairs[i].to;
        }
    }
    return kind;
}

typedef struct {
    int fill;
    int hp;
    int count;
    int from[SUMMON_PAIRS_PER_ROW];
    int to[SUMMON_PAIRS_PER_ROW];
} RowOptions;

/* Reads summon_instead = { [summoned] = instead, ... } into `options`. Returns 0 with a
 * message when it is not a table of enemy ids (0 to 254), or has more than 8 pairs. */
static int read_summon_instead(lua_State *L, int at, RowOptions *options, char *error, size_t size) {
    if (!lua_istable(L, at)) {
        snprintf(error, size, "summon_instead is a table { [summoned id] = id }, not %s", luaL_typename(L, at));
        return 0;
    }
    lua_pushnil(L);
    while (lua_next(L, at) != 0) {
        int key_ok, value_ok;
        lua_Integer from = lua_tointegerx(L, -2, &key_ok);
        lua_Integer to = lua_tointegerx(L, -1, &value_ok);
        if (lua_type(L, -2) != LUA_TNUMBER || !key_ok || from < 0 || from > 254) {
            snprintf(error, size, "summon_instead [%s]: enemy ids are 0 to 254",
                     lua_type(L, -2) == LUA_TNUMBER || lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2)
                                                                                      : luaL_typename(L, -2));
            lua_pop(L, 2);
            return 0;
        }
        if (lua_type(L, -1) != LUA_TNUMBER || !value_ok || to < 0 || to > 254) {
            snprintf(error, size, "summon_instead [%d] = %s: enemy ids are 0 to 254", (int)from,
                     lua_type(L, -1) == LUA_TNUMBER || lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1)
                                                                                      : luaL_typename(L, -1));
            lua_pop(L, 2);
            return 0;
        }
        if (options->count >= SUMMON_PAIRS_PER_ROW) {
            snprintf(error, size, "summon_instead has more than %d pairs", SUMMON_PAIRS_PER_ROW);
            lua_pop(L, 2);
            return 0;
        }
        options->from[options->count] = (int)from;
        options->to[options->count] = (int)to;
        options->count++;
        lua_pop(L, 1);
    }
    return 1;
}

static int is_row_option(lua_State *L, int key) {
    return lua_type(L, key) == LUA_TSTRING &&
           (strcmp(lua_tostring(L, key), "summons_fill_fallen") == 0 ||
            strcmp(lua_tostring(L, key), "summons_hp") == 0 ||
            strcmp(lua_tostring(L, key), "summon_instead") == 0);
}

/* (fork) A story-battle row's own options, not fields of the row: summons_fill_fallen = true
 * lets a summon in its battle take a fallen enemy's slot, summons_hp = N has an enemy that is
 * summoned come with N in a hundred of its HP, and summon_instead = { [id] = id } makes a
 * summon of the first enemy bring the second. Reads them into *options and, when the row has
 * any, puts a copy of the row without them in place of the row at `row`, so the row's fields
 * are written as before and the mod's own table is not changed (a plain table is written
 * again at each load). Returns 0 with a message when an option is malformed. */
static int take_row_option(lua_State *L, int row, const SkiesEnemyBlock *table, RowOptions *options, char *error,
                           size_t size) {
    int found = 0;
    memset(options, 0, sizeof(*options));
    if (table->kind != SKIES_ENEMY_EVENTS || !lua_istable(L, row)) {
        return 1;
    }
    lua_getfield(L, row, "summons_fill_fallen");
    if (!lua_isnil(L, -1)) {
        if (!lua_isboolean(L, -1)) {
            snprintf(error, size, "summons_fill_fallen is true or false, not %s", luaL_typename(L, -1));
            lua_pop(L, 1);
            return 0;
        }
        options->fill = lua_toboolean(L, -1);
        found = 1;
    }
    lua_pop(L, 1);
    lua_getfield(L, row, "summons_hp");
    if (!lua_isnil(L, -1)) {
        int is_whole;
        const lua_Integer percent = lua_tointegerx(L, -1, &is_whole);
        if (lua_type(L, -1) != LUA_TNUMBER || !is_whole || percent < 1 || percent > 100) {
            snprintf(error, size, "summons_hp is a whole number from 1 to 100, not %s",
                     lua_type(L, -1) == LUA_TNUMBER ? lua_tostring(L, -1) : luaL_typename(L, -1));
            lua_pop(L, 1);
            return 0;
        }
        options->hp = (int)percent;
        found = 1;
    }
    lua_pop(L, 1);
    lua_getfield(L, row, "summon_instead");
    if (!lua_isnil(L, -1)) {
        if (!read_summon_instead(L, lua_gettop(L), options, error, size)) {
            lua_pop(L, 1);
            return 0;
        }
        found = 1;
    }
    lua_pop(L, 1);
    if (!found) {
        return 1;
    }
    lua_newtable(L);
    lua_pushnil(L);
    while (lua_next(L, row) != 0) {
        if (is_row_option(L, -2)) {
            lua_pop(L, 1);
            continue;
        }
        lua_pushvalue(L, -2);
        lua_insert(L, -2);
        lua_rawset(L, -4);
    }
    lua_replace(L, row);
    return 1;
}

/* (fork) A row of a patch may be a function of `game`, called each time the file loads; the
 * table it returns is written, and nil leaves the row as it is. Leaves the table to write on
 * top of the stack in place of the function and returns 1, or returns 0 with the function
 * still there when the row is to be left: nil, or an error or a value that is not a table,
 * which go to skies_enemy_tables_warn. One mod's mistake leaves its row, not every row. */
static int row_from_function(lua_State *L, int row, const SkiesEnemyBlock *table, lua_Integer n) {
    char message[512];
    const char *what = NULL;
    lua_pushvalue(L, row);
    lua_getglobal(L, "game");
    if (!skies_script_call(L, 1, 1)) {
        what = lua_tostring(L, -1) != NULL ? lua_tostring(L, -1) : "an error";
    } else if (lua_istable(L, -1)) {
        lua_replace(L, row);
        return 1;
    } else if (!lua_isnil(L, -1)) {
        what = luaL_typename(L, -1);
        snprintf(message, sizeof(message), "%s [%lld]: its function returned %s, not a table; the row is left as it was",
                 skies_enemy_block_list(table->kind), (long long)n, what);
        what = NULL;
        if (skies_enemy_tables_warn != NULL) {
            skies_enemy_tables_warn(message);
        }
    }
    if (what != NULL) {
        snprintf(message, sizeof(message), "%s [%lld]: its function: %s; the row is left as it was",
                 skies_enemy_block_list(table->kind), (long long)n, what);
        if (skies_enemy_tables_warn != NULL) {
            skies_enemy_tables_warn(message);
        }
    }
    lua_pop(L, 1);
    return 0;
}

int skies_enemy_block_apply(lua_State *L, int index, const SkiesEnemyBlock *table, unsigned char *block, char *error,
                            size_t size) {
    int ok = 1;
    index = lua_absindex(L, index);
    if (!lua_istable(L, index)) {
        snprintf(error, size, "%s: %s is a table", skies_enemy_block_call(table->kind),
                 skies_enemy_block_list(table->kind));
        return 0;
    }
    lua_pushnil(L);
    while (ok && lua_next(L, index) != 0) {
        int is_integer;
        lua_Integer n = lua_tointegerx(L, -2, &is_integer);
        const int added = is_integer && is_added_row(table, n);
        if (lua_type(L, -2) != LUA_TNUMBER || !is_integer || n < table->first ||
            (n >= table->first + table->count && !added)) {
            int last = table->first + table->count - 1;
            if (last < SKIES_EVENT_ROWS_ALL - 1 && is_added_row(table, SKIES_EVENT_ROWS_ALL - 1)) {
                last = SKIES_EVENT_ROWS_ALL - 1;
            }
            snprintf(error, size, "%s: %s has entries [%d] to [%d], not [%s]", skies_enemy_block_call(table->kind),
                     skies_enemy_block_list(table->kind), table->first, last,
                     lua_type(L, -2) == LUA_TNUMBER || lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : "?");
            ok = 0;
        } else if (!lua_isfunction(L, -1) || row_from_function(L, lua_gettop(L), table, n)) {
            char inner[512];
            RowOptions options;
            unsigned char *entry = added ? added_rows[n - SKIES_EVENT_ROWS_DISC] : entry_at(table, block, (int)n);
            if (!take_row_option(L, lua_gettop(L), table, &options, inner, sizeof(inner)) ||
                !skies_tables_record_apply(L, -1, table->layout, entry, inner, sizeof(inner))) {
                snprintf(error, size, "%s [%lld]: %s", skies_enemy_block_list(table->kind), (long long)n, inner);
                ok = 0;
            } else if (marking_rows && n < SKIES_EVENT_ROWS_ALL) {
                if (added) {
                    added_written[n - SKIES_EVENT_ROWS_DISC] = 1;
                }
                if (options.fill) {
                    fill_rows[n >> 3] |= (unsigned char)(1u << (n & 7));
                }
                if (options.hp != 0) {
                    summons_hp[n] = (unsigned char)options.hp;
                }
                for (int i = 0; i < options.count; i++) {
                    if (summon_pair_count >= SUMMON_PAIRS_MAX) {
                        snprintf(inner, sizeof(inner), "%s [%lld]: more than %d summon_instead pairs in all; the rest are left out",
                                 skies_enemy_block_list(table->kind), (long long)n, SUMMON_PAIRS_MAX);
                        if (skies_enemy_tables_warn != NULL) {
                            skies_enemy_tables_warn(inner);
                        }
                        break;
                    }
                    summon_pairs[summon_pair_count].row = (int)n;
                    summon_pairs[summon_pair_count].from = options.from[i];
                    summon_pairs[summon_pair_count].to = options.to[i];
                    summon_pair_count++;
                }
            }
        }
        lua_pop(L, 1);
    }
    if (!ok) {
        lua_pop(L, 1); /* the key */
    }
    return ok;
}

int skies_enemy_block_round_trip(lua_State *L, int index, const SkiesEnemyBlock *table, const unsigned char *block,
                                 char *error, size_t size) {
    unsigned char *copy = malloc(table->extent);
    size_t at;
    int ok;

    if (copy == NULL) {
        snprintf(error, size, "out of memory");
        return 0;
    }
    memcpy(copy, block, table->extent);
    for (int n = table->first; n < table->first + table->written; n++) {
        if (!entry_blank(table, entry_at(table, copy, n))) {
            skies_tables_record_scramble(table->layout, entry_at(table, copy, n));
        }
    }
    ok = skies_enemy_block_apply(L, index, table, copy, error, size);
    if (ok) {
        for (at = 0; at < table->extent && copy[at] == block[at]; at++) {
        }
        if (at < table->extent) {
            snprintf(error, size, "read back, byte +0x%zX is 0x%02X; the disc has 0x%02X", at, copy[at], block[at]);
            ok = 0;
        }
    }
    free(copy);
    return ok;
}

/* --------------------------------------------------------------------------- */
/* As the game loads */

/* Writes each patch on top of the stack's list (popped) with `write`. */
static int write_patches(lua_State *L, int count, const char *what, int (*write)(lua_State *, int, const void *,
                                                                                unsigned char *, char *, size_t),
                         const void *layout, unsigned char *bytes, char *error, size_t size) {
    char inner[512];
    for (int i = 1; i <= count; i++) {
        lua_rawgeti(L, -1, i);
        if (!write(L, -1, layout, bytes, inner, sizeof(inner))) {
            snprintf(error, size, "patch %d of its %s: %s", i, what, inner);
            lua_pop(L, 2);
            return 0;
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    return 1;
}

/* A stats patch is a table, or (fork) a function called with `game` each time the record
 * loads, whose table is written (docs/modding/enemy-scripts.md, "Stats that follow the
 * story"). */
static int write_record(lua_State *L, int index, const void *layout, unsigned char *bytes, char *error, size_t size) {
    int ok;
    if (!lua_isfunction(L, index)) {
        return skies_tables_record_apply(L, index, layout, bytes, error, size);
    }
    lua_pushvalue(L, index);
    lua_getglobal(L, "game");
    if (!skies_script_call(L, 1, 1)) {
        snprintf(error, size, "its stats function: %s", lua_tostring(L, -1) ? lua_tostring(L, -1) : "an error");
        lua_pop(L, 1);
        return 0;
    }
    if (!lua_istable(L, -1)) {
        snprintf(error, size, "its stats function returned %s, not a table of stats", luaL_typename(L, -1));
        lua_pop(L, 1);
        return 0;
    }
    ok = skies_tables_record_apply(L, -1, layout, bytes, error, size);
    lua_pop(L, 1);
    return ok;
}

/* Before the patches of an event_battles block are written, or after one failed: no row has
 * an option, and the rows past the file's are empty. */
static void forget_rows(void) {
    memset(fill_rows, 0, sizeof(fill_rows));
    memset(summons_hp, 0, sizeof(summons_hp));
    summon_pair_count = 0;
    memset(added_rows, 0xFF, sizeof(added_rows));
    memset(added_written, 0, sizeof(added_written));
}

static int write_block(lua_State *L, int index, const void *table, unsigned char *bytes, char *error, size_t size) {
    return skies_enemy_block_apply(L, index, table, bytes, error, size);
}

int skies_enemy_stats_write(lua_State *L, const SkiesTableDef *layout, unsigned char *record, int in, uint64_t place,
                            const char **where, char *error, size_t size) {
    uint64_t fingerprint = skies_enemy_record_fingerprint(record);
    int ok, count;
    if (!skies_enemy_stats_push(L, fingerprint, where)) {
        return 0;
    }
    ok = skies_tables_record_apply(L, -1, layout, record, error, size);
    lua_pop(L, 1);
    if (!ok) {
        return -1;
    }
    count = skies_enemy_stats_patches_push(L, skies_enemy_record_scope(fingerprint, in));
    if (count > 0 && !write_patches(L, count, "stats", write_record, layout, record, error, size)) {
        return -1;
    }
    /* Then the patches for this place alone (patch.enemy's `here`), over those. */
    count = place != 0 ? skies_enemy_stats_patches_push(L, skies_enemy_record_scope_at(fingerprint, in, place)) : 0;
    if (count > 0 && !write_patches(L, count, "stats", write_record, layout, record, error, size)) {
        return -1;
    }
    return 1;
}

int skies_enemy_block_write(lua_State *L, const SkiesEnemyBlock *table, unsigned char *block, const char **where,
                            char *error, size_t size) {
    int ok, count;
    if (!skies_enemy_block_push(L, table->fingerprint, table->kind, where)) {
        return 0;
    }
    ok = skies_enemy_block_apply(L, -1, table, block, error, size);
    lua_pop(L, 1);
    if (!ok) {
        return -1;
    }
    count = skies_enemy_block_patches_push(L, table->fingerprint);
    if (table->kind == SKIES_ENEMY_EVENTS) {
        forget_rows();
        marking_rows = 1;
    }
    if (count > 0 &&
        !write_patches(L, count, skies_enemy_block_list(table->kind), write_block, table, block, error, size)) {
        marking_rows = 0;
        forget_rows();
        return -1;
    }
    marking_rows = 0;
    return 1;
}
