/*
 * The on-foot enemy scripts' Lua API and registry (enemy_api.h).
 */

#include "enemy_api.h"
#include "../../formats/enemy_program.h"

#include "script_api_generated.h"
#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <stdio.h>
#include <string.h>

#define REGISTRY_ENEMIES "skies.enemies"
#define REGISTRY_STATS "skies.enemy_stats"
#define REGISTRY_STAT_PATCHES "skies.enemy_stat_patches" /* record scope -> {patches = {...}} */
#define REGISTRY_OWN_AI "skies.enemy_own_ai"          /* record scope -> {ai, name[, round_begins]} (patch.enemy own_ai) */
#define REGISTRY_BLOCKS "skies.enemy_blocks"
#define REGISTRY_FILE "skies.current_file"
#define REGISTRY_PATH "skies.current_path"   /* the running file's disc path, "battle/ecinit013" */
#define REGISTRY_OVERRIDE "skies.override"   /* true while a mod's files load: they replace */
#define REGISTRY_INDEX "skies.enemy_index"   /* "path#id" and "path@kind" -> fingerprints */
#define REGISTRY_PATCHES "skies.patches"     /* patch.* calls, resolved after loading */
#define REGISTRY_OBJECTS "skies.api_objects"
#define TARGET_TYPE "skies.target"
#define ACTION_TYPE "skies.action"

static const char *const object_names[] = {"", "self", "battle", "party", "enemies", "target"};

/* The backend answering the running script's questions; NULL outside a decision. */
static const SkiesEnemyAiBackend *current;

/* Error values that are not messages: the script reached stuck(), or the backend stopped it. */
static char stuck_marker;
static char stopped_marker;

/* --------------------------------------------------------------------------- */
/* Arguments */

static int argument_matches(lua_State *L, const SkiesApiEntry *entry) {
    switch (entry->arg_kind) {
    case SKIES_API_ARG_NONE:
        return lua_gettop(L) == 0;
    case SKIES_API_ARG_INT:
        if (lua_gettop(L) != 1 || !lua_isnumber(L, 1)) {
            return 0;
        }
        if (lua_isinteger(L, 1)) {
            return lua_tointeger(L, 1) == entry->arg;
        }
        return lua_tonumber(L, 1) == (lua_Number)entry->arg;
    case SKIES_API_ARG_FRACTION:
        return lua_gettop(L) == 1 && lua_isnumber(L, 1) &&
               lua_tonumber(L, 1) == (lua_Number)entry->arg / (lua_Number)entry->denominator;
    default:
        return 0;
    }
}

/* "takes 1/2, 1/4 or 1/10" for the error of a call with another argument. */
static void accepted(const SkiesApiEntry *table, int count, unsigned char object, const char *method, char *out,
                     size_t size) {
    size_t n = 0;
    int listed = 0;
    out[0] = 0;
    for (int i = 0; i < count && n + 32 < size; i++) {
        const SkiesApiEntry *entry = &table[i];
        if (entry->object != object || strcmp(entry->method, method) != 0 || entry->index != entry->canonical) {
            continue;
        }
        const char *open = strchr(entry->lua, '(');
        n += (size_t)snprintf(out + n, size - n, "%s%.*s", listed ? ", " : "",
                              (int)(strlen(open) - 2), open + 1);
        listed++;
    }
    if (listed == 1 && out[0] == 0) {
        snprintf(out, size, "no argument");
    }
}

/* --------------------------------------------------------------------------- */
/* Questions */

static int ask(lua_State *L) {
    unsigned char object = (unsigned char)lua_tointeger(L, lua_upvalueindex(1));
    const char *method = lua_tostring(L, lua_upvalueindex(2));
    int answer;

    for (int i = 0; i < SKIES_API_TEST_COUNT; i++) {
        const SkiesApiEntry *entry = &skies_api_tests[i];
        if (entry->index != entry->canonical || entry->object != object || strcmp(entry->method, method) != 0 ||
            !argument_matches(L, entry)) {
            continue;
        }
        if (current == NULL) {
            return luaL_error(L, "%s can only be asked while an enemy decides (inside ai)", entry->lua);
        }
        answer = current->test(current->context, entry->index);
        if (answer < 0) {
            lua_pushlightuserdata(L, &stopped_marker);
            return lua_error(L);
        }
        lua_pushboolean(L, answer);
        return 1;
    }
    /* An old name of a renamed question asks the same test. */
    for (int i = 0; i < SKIES_API_TEST_ALIAS_COUNT; i++) {
        const SkiesApiEntry *entry = &skies_api_test_aliases[i];
        if (entry->object != object || strcmp(entry->method, method) != 0 || !argument_matches(L, entry)) {
            continue;
        }
        if (current == NULL) {
            return luaL_error(L, "%s can only be asked while an enemy decides (inside ai)", entry->lua);
        }
        answer = current->test(current->context, entry->index);
        if (answer < 0) {
            lua_pushlightuserdata(L, &stopped_marker);
            return lua_error(L);
        }
        lua_pushboolean(L, answer);
        return 1;
    }
    {
        char list[256];
        accepted(skies_api_tests, SKIES_API_TEST_COUNT, object, method, list, sizeof(list));
        return luaL_error(L, "%s%s%s takes %s", object_names[object], object ? "." : "", method, list);
    }
}

void skies_enemy_ai_stop(lua_State *L) {
    lua_pushlightuserdata(L, &stopped_marker);
    lua_error(L);
}

/* self.hp_percent() (fork): the deciding enemy's HP as a whole percent of its maximum, for
 * phases at any HP the retail tests (1/2, 1/4, 1/10) do not ask. */
static int self_hp_percent(lua_State *L) {
    if (current == NULL) {
        return luaL_error(L, "self.hp_percent() can only be asked while an enemy decides (inside ai)");
    }
    lua_pushinteger(L, current->hp_percent != NULL ? current->hp_percent(current->context) : 100);
    return 1;
}

/* self.set_elements(green, red, purple, blue, yellow, silver) or self.set_elements({ ... })
 * (fork): the deciding enemy's six element ratings from now on (10 is normal, as in
 * stats.elements), so a boss can shift its weaknesses by phase. */
static int self_set_elements(lua_State *L) {
    int ratings[6];
    int table = lua_istable(L, 1);
    for (int i = 0; i < 6; i++) {
        lua_Integer value;
        int ok;
        if (table) {
            lua_rawgeti(L, 1, i + 1);
            value = lua_tointegerx(L, -1, &ok);
            lua_pop(L, 1);
        } else {
            value = lua_tointegerx(L, i + 1, &ok);
        }
        if (!ok || value < -1000 || value > 1000) {
            return luaL_error(L, "self.set_elements takes six whole ratings, green first (10 is normal); "
                                 "rating %d is not one",
                              i + 1);
        }
        ratings[i] = (int)value;
    }
    if (current == NULL) {
        return luaL_error(L, "self.set_elements can only be called while an enemy decides (inside ai)");
    }
    if (current->set_elements != NULL) {
        current->set_elements(current->context, ratings);
    }
    return 0;
}

/* self.show_part(number, shown) (fork): draws a part of the deciding enemy's model from now on, or
 * leaves it out, so that what is seen of it can follow what it does. The parts are counted from 0,
 * the root, in the order of the tree; a model has at most 128. */
static int self_show_part(lua_State *L) {
    int ok;
    const lua_Integer number = lua_tointegerx(L, 1, &ok);
    if (!ok || number < 0 || number > 127 || !lua_isboolean(L, 2)) {
        return luaL_error(L, "self.show_part takes a part's number, 0 to 127, and true or false");
    }
    if (current == NULL) {
        return luaL_error(L, "self.show_part can only be called while an enemy decides (inside ai)");
    }
    if (current->show_part != NULL) {
        current->show_part(current->context, (int)number, lua_toboolean(L, 2));
    }
    return 0;
}

/* A status argument: bits of the member's status word, as party.any_has_status takes them. */
static unsigned int status_bits(lua_State *L, const char *call) {
    int ok;
    const lua_Integer bits = lua_tointegerx(L, 1, &ok);
    if (!ok || bits <= 0 || bits > 0x7FFFFFFF) {
        luaL_error(L, "%s takes a status bit, such as 0x400 (asleep)", call);
    }
    return (unsigned int)bits;
}

/* party.count_with_status(bits) (fork): how many of the party stand with any of these status bits. The
 * disc's tests ask about three bits alone, none of them sleep or confusion. */
static int party_count_with_status(lua_State *L) {
    const unsigned int bits = status_bits(L, "party.count_with_status");
    if (current == NULL) {
        return luaL_error(L, "party.count_with_status() can only be asked while an enemy decides (inside ai)");
    }
    lua_pushinteger(L, current->party_with_status != NULL ? current->party_with_status(current->context, bits) : 0);
    return 1;
}

/* --------------------------------------------------------------------------- */
/* The game's state (fork): the global `game` table, for stats functions and ai alike */

static const SkiesEnemyGame *game_reader;

void skies_enemy_game_set(const SkiesEnemyGame *game) { game_reader = game; }

/* game.flag(n): story flag n (flags.fNNNN's number), 0 or 1. */
static int game_flag(lua_State *L) {
    lua_Integer n = luaL_checkinteger(L, 1);
    luaL_argcheck(L, n >= 0 && n <= 0xFFFF, 1, "a flag number is 0 to 0xFFFF");
    lua_pushinteger(L, game_reader != NULL && game_reader->flag != NULL ? game_reader->flag((int)n) != 0 : 0);
    return 1;
}

/* game.byte(n): the scripts' byte n (byte.bN in a field script). */
static int game_byte(lua_State *L) {
    lua_Integer n = luaL_checkinteger(L, 1);
    luaL_argcheck(L, n >= 0 && n < 0x120, 1, "a byte of the scripts' table is 0 to 0x11F");
    lua_pushinteger(L, game_reader != NULL && game_reader->byte != NULL ? game_reader->byte((int)n) : 0);
    return 1;
}

/* game.level(member): that member's level (member.vyse 0 to member.gilder 5). */
static int game_level(lua_State *L) {
    lua_Integer n = luaL_checkinteger(L, 1);
    luaL_argcheck(L, n >= 0 && n <= 5, 1, "a member is 0 (Vyse) to 5 (Gilder)");
    lua_pushinteger(L, game_reader != NULL && game_reader->level != NULL ? game_reader->level((int)n) : 0);
    return 1;
}

/* The members in the party's slots, in order, into `members`; returns how many. */
static int party_members(int members[4]) {
    int count = 0;
    for (int slot = 0; slot < 4 && game_reader != NULL && game_reader->party != NULL; slot++) {
        int member = game_reader->party(slot);
        if (member >= 0 && member <= 5) {
            members[count++] = member;
        }
    }
    return count;
}

/* game.party(): the members in the party, in slot order ({ 0, 1, 2, 5 } for Vyse, Aika,
 * Fina and Gilder). */
static int game_party(lua_State *L) {
    int members[4];
    int count = party_members(members);
    lua_createtable(L, count, 0);
    for (int i = 0; i < count; i++) {
        lua_pushinteger(L, members[i]);
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}

/* game.party_level(): the party members' average level, rounded down (0 with nobody). */
static int game_party_level(lua_State *L) {
    int members[4];
    int count = party_members(members), sum = 0;
    for (int i = 0; i < count; i++) {
        sum += game_reader->level != NULL ? game_reader->level(members[i]) : 0;
    }
    lua_pushinteger(L, count > 0 ? sum / count : 0);
    return 1;
}

/* always(): test 30, which asks nothing and is always true. */
static int always(lua_State *L) {
    lua_pushboolean(L, 1);
    return 1;
}

/* stuck(): the disc program's error loop (a step that is neither a test nor a choice). */
static int stuck(lua_State *L) {
    lua_pushlightuserdata(L, &stuck_marker);
    return lua_error(L);
}

/* --------------------------------------------------------------------------- */
/* Targets and actions */

static void push_target(lua_State *L, int picker) {
    lua_getfield(L, LUA_REGISTRYINDEX, TARGET_TYPE ".cache");
    if (lua_rawgeti(L, -1, picker + 2) == LUA_TNIL) {
        lua_pop(L, 1);
        lua_createtable(L, 0, 1);
        lua_pushinteger(L, picker);
        lua_setfield(L, -2, "picker");
        luaL_setmetatable(L, TARGET_TYPE);
        lua_pushvalue(L, -1);
        lua_rawseti(L, -3, picker + 2);
    }
    lua_remove(L, -2);
}

static int pick(lua_State *L) {
    const char *method = lua_tostring(L, lua_upvalueindex(1));
    for (int i = 0; i <= SKIES_API_PICKER_COUNT; i++) {
        const SkiesApiEntry *entry = &skies_api_pickers[i];
        if (entry->index == entry->canonical && strcmp(entry->method, method) == 0 && argument_matches(L, entry)) {
            push_target(L, entry->index);
            return 1;
        }
    }
    {
        char list[256];
        accepted(skies_api_pickers, SKIES_API_PICKER_COUNT + 1, SKIES_API_TARGET, method, list, sizeof(list));
        return luaL_error(L, "target.%s takes %s", method, list);
    }
}

/* target.random_party_with_status(bit) (fork): a random party member with this status; with nobody under
 * it, any of the party, as the disc's own pickers do. */
static int pick_with_status(lua_State *L) {
    const unsigned int bit = status_bits(L, "target.random_party_with_status");
    int place = 0;
    if ((bit & (bit - 1)) != 0) {
        return luaL_error(L, "target.random_party_with_status takes one status bit, such as 0x400 (asleep)");
    }
    while ((bit >> place) != 1) {
        place++;
    }
    push_target(L, SKIES_ENEMY_PICK_WITH_STATUS + place);
    return 1;
}

static int target_tostring(lua_State *L) {
    int picker;
    lua_getfield(L, 1, "picker");
    picker = (int)lua_tointeger(L, -1);
    if (picker >= SKIES_ENEMY_PICK_WITH_STATUS && picker < SKIES_ENEMY_PICK_END) {
        lua_pushfstring(L, "target.random_party_with_status(1 << %d)", picker - SKIES_ENEMY_PICK_WITH_STATUS);
        return 1;
    }
    lua_pushstring(L, picker >= -1 && picker < SKIES_API_PICKER_COUNT ? skies_api_pickers[picker + 1].lua : "target?");
    return 1;
}

/* Whether the value at `index` is a table with the metatable registered as `type`. */
static int has_type(lua_State *L, int index, const char *type) {
    int same;
    if (!lua_istable(L, index) || !lua_getmetatable(L, index)) {
        return 0;
    }
    luaL_getmetatable(L, type);
    same = lua_rawequal(L, -1, -2);
    lua_pop(L, 2);
    return same;
}

/* The picker of the target at `index`; nil or nothing is the enemy itself. */
static int target_picker(lua_State *L, int index, const char *action) {
    int picker;
    if (lua_isnoneornil(L, index)) {
        return -1;
    }
    if (!has_type(L, index, TARGET_TYPE)) {
        luaL_error(L, "%s: the target is a picker such as target.random_party()", action);
    }
    lua_getfield(L, index, "picker");
    picker = (int)lua_tointeger(L, -1);
    lua_pop(L, 1);
    return picker;
}

static int push_action(lua_State *L, int command, int picker) {
    lua_createtable(L, 0, 2);
    lua_pushinteger(L, command);
    lua_setfield(L, -2, "command");
    lua_pushinteger(L, picker);
    lua_setfield(L, -2, "picker");
    luaL_setmetatable(L, ACTION_TYPE);
    return 1;
}

static int action_attack(lua_State *L) {
    if (lua_isnoneornil(L, 1)) {
        return luaL_error(L, "attack(target): say whom, such as attack(target.random_party())");
    }
    return push_action(L, 550, target_picker(L, 1, "attack"));
}

static int action_guard(lua_State *L) { return push_action(L, 551, target_picker(L, 1, "guard")); }

static int action_run(lua_State *L) { return push_action(L, 552, target_picker(L, 1, "run")); }

static int action_magic(lua_State *L) {
    lua_Integer spell = luaL_checkinteger(L, 1);
    if (spell < 0 || spell > 0x7FFF - 500 || (spell >= 50 && spell <= 52)) {
        return luaL_error(L, "magic: %d is not a spell number (use spells.<name>)", (int)spell);
    }
    return push_action(L, 500 + (int)spell, target_picker(L, 2, "magic"));
}

static int action_move(lua_State *L) {
    lua_Integer move = luaL_checkinteger(L, 1);
    if (move < -0x8000 || move >= 500) {
        return luaL_error(L, "move: %d is not an enemy move (use moves.<name>)", (int)move);
    }
    return push_action(L, (int)move, target_picker(L, 2, "move"));
}

static int action_tostring(lua_State *L) {
    lua_getfield(L, 1, "command");
    lua_getfield(L, 1, "picker");
    lua_pushfstring(L, "action(command %d, picker %d)", (int)lua_tointeger(L, -2), (int)lua_tointeger(L, -1));
    return 1;
}

/* --------------------------------------------------------------------------- */
/* enemy { ... } */

/* Pushes the `patches` list of a registry entry and returns its length; nothing and 0
 * when there is none. */
static int push_patches(lua_State *L, const char *registry, uint64_t key) {
    int top = lua_gettop(L), count;
    lua_getfield(L, LUA_REGISTRYINDEX, registry);
    if (lua_rawgeti(L, -1, (lua_Integer)key) != LUA_TTABLE || lua_getfield(L, -1, "patches") != LUA_TTABLE) {
        lua_settop(L, top);
        return 0;
    }
    count = (int)lua_rawlen(L, -1);
    lua_replace(L, top + 1);
    lua_settop(L, top + 1);
    return count;
}

static int overriding(lua_State *L) {
    int on = lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_OVERRIDE) == LUA_TBOOLEAN && lua_toboolean(L, -1);
    lua_pop(L, 1);
    return on;
}

/* Adds `fingerprint` to the list `list` of the index entry for the running file's path
 * and `suffix` ("#12", "@0"), for patch.* (resolve_patches). */
static void index_add(lua_State *L, const char *suffix, const char *list, lua_Integer fingerprint) {
    const char *path;
    if (lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_PATH) != LUA_TSTRING) {
        lua_pop(L, 1);
        return;
    }
    path = lua_tostring(L, -1);
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_INDEX);
    lua_pushfstring(L, "%s%s", path, suffix);
    if (lua_rawget(L, -2) != LUA_TTABLE) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushfstring(L, "%s%s", path, suffix);
        lua_pushvalue(L, -2);
        lua_rawset(L, -4);
    }
    if (lua_getfield(L, -1, list) != LUA_TTABLE) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_setfield(L, -3, list);
    }
    lua_pushinteger(L, fingerprint);
    lua_rawseti(L, -2, (lua_Integer)lua_rawlen(L, -2) + 1);
    lua_pop(L, 4);
}

/* Registers the value at `value` under `key` in the registry table `registry`, as
 * {<field> = value, name = "<file>, enemy <id>"}; a key registered first stands. */
static void register_entry(lua_State *L, const char *registry, lua_Integer key, int value, const char *field,
                           lua_Integer id) {
    const char *file;
    value = lua_absindex(L, value);
    lua_getfield(L, LUA_REGISTRYINDEX, registry);
    if (lua_rawgeti(L, -1, key) != LUA_TNIL && !overriding(L)) {
        /* Another record with the same key registered first; the scripts agree when
         * they were converted, and the first one stands. A mod's replaces it. */
        lua_pop(L, 2);
        return;
    }
    lua_pop(L, 1);
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_FILE);
    file = lua_tostring(L, -1);
    lua_createtable(L, 0, 2);
    lua_pushvalue(L, value);
    lua_setfield(L, -2, field);
    lua_pushfstring(L, "%s, enemy %d", file != NULL ? file : "?", (int)id);
    lua_setfield(L, -2, "name");
    lua_remove(L, -2);
    lua_rawseti(L, -2, key);
    lua_pop(L, 1);
}

static int define_enemy(lua_State *L) {
    lua_Integer id, program, record = 0;
    int has_record, ai, stats;

    luaL_checktype(L, 1, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, 1) != 0) {
        const char *key = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
        if (key == NULL || (strcmp(key, "source") != 0 && strcmp(key, "stats") != 0 && strcmp(key, "ai") != 0)) {
            return luaL_error(L, "enemy: takes source, stats and ai, not '%s'", key != NULL ? key : "?");
        }
        lua_pop(L, 1);
    }
    if (lua_getfield(L, 1, "source") != LUA_TTABLE) {
        return luaL_error(L, "enemy: needs source = { id = <number>, program = <fingerprint> }");
    }
    lua_getfield(L, -1, "id");
    lua_getfield(L, -2, "program");
    lua_getfield(L, -3, "record");
    if (!lua_isinteger(L, -3) || !lua_isinteger(L, -2)) {
        return luaL_error(L, "enemy: source.id and source.program are integers");
    }
    has_record = !lua_isnil(L, -1);
    if (has_record && !lua_isinteger(L, -1)) {
        return luaL_error(L, "enemy: source.record is an integer (the record's fingerprint)");
    }
    id = lua_tointeger(L, -3);
    program = lua_tointeger(L, -2);
    record = has_record ? lua_tointeger(L, -1) : 0;
    lua_pop(L, 4);

    ai = lua_getfield(L, 1, "ai");
    stats = lua_getfield(L, 1, "stats");
    if (ai != LUA_TNIL && ai != LUA_TFUNCTION) {
        return luaL_error(L, "enemy %d: ai is a function(self, battle, party, enemies) ... end", (int)id);
    }
    if (stats != LUA_TNIL && stats != LUA_TTABLE) {
        return luaL_error(L, "enemy %d: stats is a table { name = ..., hp = ..., ... }", (int)id);
    }
    if (ai == LUA_TNIL && stats == LUA_TNIL) {
        return luaL_error(L, "enemy %d: needs ai = function(self, battle, party, enemies) ... end, stats = { ... }, "
                             "or both", (int)id);
    }
    if (stats != LUA_TNIL && !has_record) {
        return luaL_error(L, "enemy %d: stats needs source.record, the fingerprint of the record they replace",
                          (int)id);
    }
    if (ai != LUA_TNIL) {
        register_entry(L, REGISTRY_ENEMIES, program, -2, "ai", id);
    }
    if (stats != LUA_TNIL) {
        register_entry(L, REGISTRY_STATS, record, -1, "stats", id);
    }
    lua_pop(L, 2);
    {
        char suffix[32];
        snprintf(suffix, sizeof(suffix), "#%lld", (long long)id);
        index_add(L, suffix, "programs", program);
        if (has_record) {
            index_add(L, suffix, "records", record);
        }
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* formations { ... }, encounter_rates { ... }, event_battles { ... } */

static const char *const block_calls[SKIES_ENEMY_BLOCK_KINDS] = {"formations", "encounter_rates", "event_battles"};
static const char *const block_lists[SKIES_ENEMY_BLOCK_KINDS] = {"formations", "routes", "rows"};

const char *skies_enemy_block_call(int kind) {
    return kind >= 0 && kind < SKIES_ENEMY_BLOCK_KINDS ? block_calls[kind] : "?";
}

const char *skies_enemy_block_list(int kind) {
    return kind >= 0 && kind < SKIES_ENEMY_BLOCK_KINDS ? block_lists[kind] : "?";
}

static int define_block(lua_State *L) {
    int kind = (int)lua_tointeger(L, lua_upvalueindex(1));
    const char *call = block_calls[kind], *list = block_lists[kind], *file;
    lua_Integer block;

    luaL_checktype(L, 1, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, 1) != 0) {
        const char *key = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
        if (key == NULL || (strcmp(key, "source") != 0 && strcmp(key, list) != 0)) {
            return luaL_error(L, "%s: takes source and %s, not '%s'", call, list, key != NULL ? key : "?");
        }
        lua_pop(L, 1);
    }
    if (lua_getfield(L, 1, "source") != LUA_TTABLE || lua_getfield(L, -1, "block") != LUA_TNUMBER ||
        !lua_isinteger(L, -1)) {
        return luaL_error(L, "%s: needs source = { block = <fingerprint> }", call);
    }
    block = lua_tointeger(L, -1);
    lua_pop(L, 2);
    if (lua_getfield(L, 1, list) != LUA_TTABLE) {
        return luaL_error(L, "%s: needs %s = { ... }", call, list);
    }
    {
        char suffix[16];
        snprintf(suffix, sizeof(suffix), "@%d", kind);
        index_add(L, suffix, "blocks", block);
    }
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_BLOCKS);
    if (lua_rawgeti(L, -1, block) != LUA_TNIL && !overriding(L)) {
        lua_pop(L, 3); /* registered first by another file: it stands (a mod's replaces it) */
        return 0;
    }
    lua_pop(L, 1);
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_FILE);
    file = lua_tostring(L, -1);
    lua_createtable(L, 0, 3);
    lua_pushvalue(L, -4);
    lua_setfield(L, -2, "list");
    lua_pushinteger(L, kind);
    lua_setfield(L, -2, "kind");
    lua_pushfstring(L, "%s, %s", file != NULL ? file : "?", call);
    lua_setfield(L, -2, "name");
    lua_remove(L, -2);
    lua_rawseti(L, -2, block);
    lua_pop(L, 2);
    return 0;
}

int skies_enemy_block_push(lua_State *L, uint64_t block, int kind, const char **where) {
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_BLOCKS);
    if (lua_rawgeti(L, -1, (lua_Integer)block) == LUA_TNIL) {
        lua_pop(L, 2);
        return 0;
    }
    lua_getfield(L, -1, "kind");
    if (lua_tointeger(L, -1) != kind) {
        lua_pop(L, 3);
        return 0;
    }
    lua_pop(L, 1);
    lua_getfield(L, -1, "name");
    if (where != NULL) {
        *where = lua_tostring(L, -1); /* kept alive by the registry */
    }
    lua_pop(L, 1);
    lua_getfield(L, -1, "list");
    lua_replace(L, -3);
    lua_pop(L, 1);
    return 1;
}

/* --------------------------------------------------------------------------- */
/* patch.enemy(file, id, { stats = ..., ai = ... }), patch.formations(file, { ... }), ... */

/* Records a patch, resolved when every file has loaded (resolve_patches). */
/* A patch's options (its last argument, or 0 for none): `here` (patch.enemy: only this
 * file's copies) and `block` (the file's nth encounter block, from 1; a world-map file has
 * several). */
static void read_options(lua_State *L, int options, const char *call, int enemy, int *here, lua_Integer *block) {
    *here = 0;
    *block = 0;
    if (options == 0 || lua_isnoneornil(L, options)) {
        return;
    }
    luaL_checktype(L, options, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, options) != 0) {
        const char *key = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : "?";
        if (enemy && strcmp(key, "here") == 0 && lua_isboolean(L, -1)) {
            *here = lua_toboolean(L, -1);
        } else if (strcmp(key, "block") == 0 && lua_isinteger(L, -1) && lua_tointeger(L, -1) >= 1) {
            *block = lua_tointeger(L, -1);
            *here = 1;
        } else {
            luaL_error(L, "patch.%s: its options are %s, not '%s'", call,
                       enemy ? "{ here = true } and { block = n } (n from 1)" : "{ block = n } (n from 1)", key);
        }
        lua_pop(L, 1);
    }
}

static void add_patch(lua_State *L, int kind, int path, lua_Integer id, int value, int here, lua_Integer block) {
    lua_Debug where;
    char name[600];
    const char *file;

    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_FILE);
    file = lua_tostring(L, -1);
    if (lua_getstack(L, 1, &where) && lua_getinfo(L, "l", &where) && where.currentline > 0) {
        snprintf(name, sizeof(name), "%s:%d", file != NULL ? file : "?", where.currentline);
    } else {
        snprintf(name, sizeof(name), "%s", file != NULL ? file : "?");
    }
    lua_pop(L, 1);
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_PATCHES);
    lua_createtable(L, 0, 5);
    lua_pushinteger(L, kind);
    lua_setfield(L, -2, "kind");
    lua_pushvalue(L, path);
    lua_setfield(L, -2, "path");
    lua_pushinteger(L, id);
    lua_setfield(L, -2, "id");
    lua_pushvalue(L, value);
    lua_setfield(L, -2, "value");
    lua_pushstring(L, name);
    lua_setfield(L, -2, "name");
    lua_pushboolean(L, here);
    lua_setfield(L, -2, "here");
    lua_pushinteger(L, block);
    lua_setfield(L, -2, "block");
    lua_rawseti(L, -2, (lua_Integer)lua_rawlen(L, -2) + 1);
    lua_pop(L, 1);
}

#define PATCH_ENEMY (-1)

static int patch_enemy(lua_State *L) {
    int here, options = lua_gettop(L) >= 4 ? 4 : 0;
    lua_Integer block;
    read_options(L, options, "enemy", 1, &here, &block);
    luaL_checktype(L, 1, LUA_TSTRING);
    luaL_checkinteger(L, 2);
    luaL_checktype(L, 3, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, 3) != 0) {
        const char *key = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
        if (key == NULL || (strcmp(key, "stats") != 0 && strcmp(key, "ai") != 0 && strcmp(key, "own_ai") != 0 &&
                            strcmp(key, "round_begins") != 0 && strcmp(key, "copy_of") != 0 &&
                            strcmp(key, "model") != 0)) {
            return luaL_error(L,
                              "patch.enemy: takes { stats = { ... }, ai = function ... end } (or own_ai instead of ai, "
                              "with round_begins beside it, and copy_of = id for a new story-battle enemy, with "
                              "model = number for one of its own), not '%s'",
                              key != NULL ? key : "?");
        }
        if (strcmp(key, "copy_of") == 0) {
            if (!lua_isinteger(L, -1) || lua_tointeger(L, -1) < 0) {
                return luaL_error(L, "patch.enemy: copy_of is the id of the enemy to copy");
            }
        } else if (strcmp(key, "model") == 0) {
            if (!lua_isinteger(L, -1) || lua_tointeger(L, -1) < SKIES_ENEMY_MODEL_FIRST ||
                lua_tointeger(L, -1) > SKIES_ENEMY_MODEL_LAST) {
                return luaL_error(L, "patch.enemy: model is the number of the mod's own model, %d to %d: "
                                     "files/bchara/mg%d.mld, mg%d.std and mg%d0.std for %d",
                                  SKIES_ENEMY_MODEL_FIRST, SKIES_ENEMY_MODEL_LAST, SKIES_ENEMY_MODEL_FIRST,
                                  SKIES_ENEMY_MODEL_FIRST, SKIES_ENEMY_MODEL_FIRST, SKIES_ENEMY_MODEL_FIRST);
            }
        } else if ((strcmp(key, "stats") == 0 && !lua_istable(L, -1) && !lua_isfunction(L, -1)) ||
                   (strcmp(key, "stats") != 0 && !lua_isfunction(L, -1))) {
            return luaL_error(L, "patch.enemy: stats is a table (or a function that returns one), and ai, "
                                 "own_ai and round_begins are functions");
        }
        lua_pop(L, 1);
    }
    if (lua_getfield(L, 3, "ai") != LUA_TNIL && lua_getfield(L, 3, "own_ai") != LUA_TNIL) {
        return luaL_error(L, "patch.enemy: ai (for every enemy with this program) or own_ai (for this enemy alone), "
                             "not both");
    }
    if (lua_getfield(L, 3, "round_begins") != LUA_TNIL && lua_getfield(L, 3, "own_ai") == LUA_TNIL) {
        return luaL_error(L, "patch.enemy: round_begins goes with own_ai, in the same patch");
    }
    if (lua_getfield(L, 3, "model") != LUA_TNIL && lua_getfield(L, 3, "copy_of") == LUA_TNIL) {
        return luaL_error(L, "patch.enemy: model goes with copy_of, in the same patch");
    }
    if (here && lua_getfield(L, 3, "ai") != LUA_TNIL) {
        return luaL_error(L, "patch.enemy: ai reaches every enemy with the program; with here or block, give own_ai");
    }
    if (lua_getfield(L, 3, "copy_of") != LUA_TNIL) {
        if (strncmp(lua_tostring(L, 1), "battle/epevent", 14) != 0) {
            return luaL_error(L, "patch.enemy: copy_of adds an enemy to the story battles' file, files.battle.epevent");
        }
        if (here) {
            return luaL_error(L, "patch.enemy: an enemy made with copy_of is its own already; leave out here and block");
        }
        if (lua_getfield(L, 3, "ai") != LUA_TNIL) {
            return luaL_error(L, "patch.enemy: ai reaches every enemy with the program; for a copy, give own_ai");
        }
        if (lua_tointeger(L, 2) < 0 || lua_tointeger(L, 2) > 254) {
            return luaL_error(L, "patch.enemy: a new story-battle enemy's id is 0 to 254 (a battle row names it in a byte)");
        }
    }
    lua_settop(L, 3);
    add_patch(L, PATCH_ENEMY, 1, lua_tointeger(L, 2), 3, here, block);
    return 0;
}

static int patch_block(lua_State *L) {
    int kind = (int)lua_tointeger(L, lua_upvalueindex(1)), here;
    lua_Integer block;
    luaL_checktype(L, 1, LUA_TSTRING);
    luaL_checktype(L, 2, LUA_TTABLE);
    read_options(L, lua_gettop(L) >= 3 ? 3 : 0, skies_enemy_block_call(kind), 0, &here, &block);
    add_patch(L, kind, 1, 0, 2, 0, block);
    return 0;
}

/* Appends the table at `value` to the `patches` list of the registry entry for `key`,
 * making the entry (with an empty base `field`) when there is none. */
static void append_patch(lua_State *L, const char *registry, lua_Integer key, const char *field, int kind,
                         int value, const char *name) {
    value = lua_absindex(L, value);
    lua_getfield(L, LUA_REGISTRYINDEX, registry);
    if (lua_rawgeti(L, -1, key) != LUA_TTABLE) {
        lua_pop(L, 1);
        lua_createtable(L, 0, 4);
        lua_newtable(L);
        lua_setfield(L, -2, field);
        lua_pushinteger(L, kind);
        lua_setfield(L, -2, "kind");
        lua_pushstring(L, name);
        lua_setfield(L, -2, "name");
        lua_pushvalue(L, -1);
        lua_rawseti(L, -3, key);
    }
    if (lua_getfield(L, -1, "patches") != LUA_TTABLE) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_setfield(L, -3, "patches");
    }
    lua_pushvalue(L, value);
    lua_rawseti(L, -2, (lua_Integer)lua_rawlen(L, -2) + 1);
    lua_pop(L, 3);
}

/* Applies the recorded patches to the registries, in the order they were made. Returns
 * the number applied; a patch naming nothing is reported. */
#define PLACES_MAX 64

/* The enemies the mods add to epevent.evp (patch.enemy's copy_of): each id and the id
 * whose record it copies, in the order the patches name them. */
#define ADDITIONS_MAX 32

static struct {
    int id, copy_of, model; /* model: the mod's own (0: the source's) */
} additions[ADDITIONS_MAX];
static int additions_count;

/* Every id a copy_of names, added or refused: a story battle's row that names one the file
 * then lacks loses that enemy (skies_enemy_events_drop_missing). */
static int wanted[ADDITIONS_MAX * 2];
static int wanted_count;

static void want(lua_Integer id) {
    for (int i = 0; i < wanted_count; i++) {
        if (wanted[i] == id) {
            return;
        }
    }
    if (wanted_count < (int)(sizeof(wanted) / sizeof(wanted[0]))) {
        wanted[wanted_count++] = (int)id;
    }
}

int skies_enemy_event_wanted(int ids[], int max) {
    int n = wanted_count < max ? wanted_count : max;
    memcpy(ids, wanted, (size_t)n * sizeof(ids[0]));
    return n;
}

int skies_enemy_event_additions(int pairs[][2], int max) {
    int n = additions_count < max ? additions_count : max;
    for (int i = 0; i < n; i++) {
        pairs[i][0] = additions[i].id;
        pairs[i][1] = additions[i].copy_of;
    }
    return n;
}

int skies_enemy_event_addition_model(int id) {
    for (int i = 0; i < additions_count; i++) {
        if (additions[i].id == id) {
            return additions[i].model;
        }
    }
    return 0;
}

/* The epevent id a patch.enemy names: a record the disc holds, or one copy_of adds, which
 * is then recorded. Returns the id whose index entry the patch reads (the copied one for
 * an addition), with *added set, or -1 after reporting a conflict. */
static lua_Integer event_enemy(lua_State *L, int value, const char *path, lua_Integer id, const char *name,
                               int *added) {
    lua_Integer copy_of = -1, model = 0;
    int found = -1;
    char key[600];

    *added = 0;
    if (skies_enemy_record_where(path) != SKIES_ENEMY_IN_EVENTS) {
        return id;
    }
    if (lua_getfield(L, value, "copy_of") == LUA_TNUMBER) {
        copy_of = lua_tointeger(L, -1);
    }
    lua_pop(L, 1);
    if (lua_getfield(L, value, "model") == LUA_TNUMBER) {
        model = lua_tointeger(L, -1);
    }
    lua_pop(L, 1);
    for (int i = 0; i < additions_count; i++) {
        if (additions[i].id == id) {
            found = i;
        }
    }
    if (copy_of < 0) {
        if (found < 0) {
            return id;
        }
        *added = 1;
        return additions[found].copy_of;
    }
    want(id);
    snprintf(key, sizeof(key), "%s#%lld", path, (long long)id);
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_INDEX);
    if (lua_getfield(L, -1, key) != LUA_TNIL) {
        lua_pop(L, 2);
        skies_script_report(SKIES_SCRIPT_ERROR,
                            "%s: patch.enemy: %s has an enemy %lld already; a copy_of needs an id it does not use; "
                            "the patch is skipped",
                            name, path, (long long)id);
        return -1;
    }
    lua_pop(L, 2);
    /* The source must be the disc's own (a copy of a copy is not one): checked before the
     * copy is listed, so a missing source adds nothing to the file. */
    snprintf(key, sizeof(key), "%s#%lld", path, (long long)copy_of);
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_INDEX);
    if (lua_getfield(L, -1, key) == LUA_TNIL) {
        lua_pop(L, 2);
        skies_script_report(SKIES_SCRIPT_ERROR,
                            "%s: patch.enemy: copy_of = %lld, but %s has no enemy %lld to copy; the patch is skipped",
                            name, (long long)copy_of, path, (long long)copy_of);
        return -1;
    }
    lua_pop(L, 2);
    if (found >= 0 && additions[found].copy_of != copy_of) {
        skies_script_report(SKIES_SCRIPT_ERROR,
                            "%s: patch.enemy: enemy %lld is a copy of %d already (another patch made it); the patch is "
                            "skipped",
                            name, (long long)id, additions[found].copy_of);
        return -1;
    }
    if (found < 0) {
        if (additions_count == ADDITIONS_MAX) {
            skies_script_report(SKIES_SCRIPT_ERROR, "%s: patch.enemy: the mods add %d enemies already, the most there "
                                "can be; the patch is skipped", name, ADDITIONS_MAX);
            return -1;
        }
        additions[additions_count].id = (int)id;
        additions[additions_count].copy_of = (int)copy_of;
        additions[additions_count].model = 0;
        found = additions_count++;
    }
    if (model != 0) {
        additions[found].model = (int)model;
    }
    *added = 1;
    return copy_of;
}

static int resolve_patches(lua_State *L) {
    int applied = 0;
    lua_Integer count;

    additions_count = 0;
    wanted_count = 0;
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_PATCHES);
    count = (lua_Integer)lua_rawlen(L, -1);
    for (lua_Integer i = 1; i <= count; i++) {
        int kind, top, here, places;
        lua_Integer id, block;
        uint64_t place[PLACES_MAX];
        const char *path, *name;
        char key[600];

        lua_rawgeti(L, -1, i);
        top = lua_gettop(L);
        lua_getfield(L, top, "kind");
        lua_getfield(L, top, "path");
        lua_getfield(L, top, "id");
        lua_getfield(L, top, "name");
        lua_getfield(L, top, "value");
        kind = (int)lua_tointeger(L, top + 1);
        path = lua_tostring(L, top + 2);
        id = lua_tointeger(L, top + 3);
        name = lua_tostring(L, top + 4);
        lua_getfield(L, top, "here");
        here = lua_toboolean(L, -1);
        lua_getfield(L, top, "block");
        block = lua_tointeger(L, -1);
        lua_pop(L, 2);
        /* The places a patch with options reaches: the file's encounter blocks (each
         * named by its formations' fingerprint), or the one `block` names. */
        places = 0;
        if (here && block == 0 && skies_enemy_record_where(path) == SKIES_ENEMY_IN_CONFIG) {
            /* A battle file holds one record: its place is the file. */
            place[places++] = skies_enemy_file_place(path);
        } else if (here || block > 0) {
            char blocks_key[600];
            snprintf(blocks_key, sizeof(blocks_key), "%s@%d", path, SKIES_ENEMY_FORMATIONS);
            lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_INDEX);
            if (lua_getfield(L, -1, blocks_key) == LUA_TTABLE && lua_getfield(L, -1, "blocks") == LUA_TTABLE) {
                lua_Integer n = (lua_Integer)lua_rawlen(L, -1);
                for (lua_Integer k = 1; k <= n && places < PLACES_MAX; k++) {
                    if (block == 0 || block == k) {
                        lua_rawgeti(L, -1, k);
                        place[places++] = (uint64_t)lua_tointeger(L, -1);
                        lua_pop(L, 1);
                    }
                }
            }
            lua_settop(L, top + 5);
            if (places == 0) {
                if (block > 0) {
                    skies_script_report(SKIES_SCRIPT_ERROR, "%s: %s has no encounter block %lld; the patch is skipped",
                                        name, path, (long long)block);
                } else {
                    skies_script_report(SKIES_SCRIPT_ERROR,
                                        "%s: here is for a field map's or a battle file's enemies, and %s is neither; the patch is skipped",
                                        name, path);
                }
                lua_settop(L, top - 1);
                continue;
            }
        }
        if (kind == PATCH_ENEMY) {
            int added;
            lua_Integer source = event_enemy(L, top + 5, path, id, name, &added);
            if (source < 0) {
                lua_settop(L, top - 1);
                continue;
            }
            if (added) {
                /* The copy's stats and own_ai are its own: the source's record, in the
                 * copy's place alone. */
                places = 1;
                place[0] = skies_enemy_added_place((int)id);
            }
            snprintf(key, sizeof(key), "%s#%lld", path, (long long)source);
        } else {
            snprintf(key, sizeof(key), "%s@%d", path, kind);
        }
        lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_INDEX);
        if (lua_getfield(L, -1, key) != LUA_TTABLE) {
            if (kind == PATCH_ENEMY) {
                skies_script_report(SKIES_SCRIPT_ERROR, "%s: patch.enemy: no enemy %lld in %s; the patch is skipped",
                                    name, (long long)id, path);
            } else {
                skies_script_report(SKIES_SCRIPT_ERROR, "%s: patch.%s: %s has no %s; the patch is skipped", name,
                                    skies_enemy_block_call(kind), path, skies_enemy_block_list(kind));
            }
            lua_settop(L, top - 1);
            continue;
        }
        if (kind == PATCH_ENEMY) {
            /* Stats and own_ai reach the records by fingerprint and where they sit, so a
             * story battle's enemy and its field-map copy, the same bytes on the disc, are
             * patched apart (skies_enemy_record_scope). */
            int where = skies_enemy_record_where(path);
            int stats = lua_getfield(L, top + 5, "stats");
            /* A function (fork) is kept as it is and called each time the record loads
             * (enemy_tables.c), so its stats can follow the story (`game`). */
            if ((stats == LUA_TTABLE || stats == LUA_TFUNCTION) && lua_getfield(L, -2, "records") == LUA_TTABLE) {
                for (lua_Integer k = 1; k <= (lua_Integer)lua_rawlen(L, -1); k++) {
                    lua_rawgeti(L, -1, k);
                    for (int p = 0; p < (places > 0 ? places : 1); p++) {
                        uint64_t record = (uint64_t)lua_tointeger(L, -1);
                        uint64_t scope = places > 0 ? skies_enemy_record_scope_at(record, where, place[p])
                                                    : skies_enemy_record_scope(record, where);
                        append_patch(L, REGISTRY_STAT_PATCHES, (lua_Integer)scope, "stats", 0, -3, name);
                    }
                    lua_pop(L, 1);
                }
            }
            lua_settop(L, top + 7);
            if (lua_getfield(L, top + 5, "own_ai") == LUA_TFUNCTION && lua_getfield(L, top + 7, "records") == LUA_TTABLE) {
                lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_OWN_AI);
                for (lua_Integer k = 1; k <= (lua_Integer)lua_rawlen(L, -2); k++) {
                    for (int p = 0; p < (places > 0 ? places : 1); p++) {
                        uint64_t record;
                        lua_rawgeti(L, -2, k);
                        record = (uint64_t)lua_tointeger(L, -1);
                        lua_pop(L, 1);
                        lua_pushinteger(L, (lua_Integer)(places > 0 ? skies_enemy_record_scope_at(record, where, place[p])
                                                                    : skies_enemy_record_scope(record, where)));
                        lua_createtable(L, 0, 3);
                        lua_pushvalue(L, top + 8);
                        lua_setfield(L, -2, "ai");
                        lua_getfield(L, top + 5, "round_begins"); /* or nil */
                        lua_setfield(L, -2, "round_begins");
                        lua_pushfstring(L, "%s, own ai of %s enemy %d", name, path, (int)id);
                        lua_setfield(L, -2, "name");
                        lua_rawset(L, -3);
                    }
                }
            }
            lua_settop(L, top + 7);
            if (lua_getfield(L, top + 5, "ai") == LUA_TFUNCTION && lua_getfield(L, top + 7, "programs") == LUA_TTABLE) {
                lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_ENEMIES);
                for (lua_Integer k = 1; k <= (lua_Integer)lua_rawlen(L, -2); k++) {
                    lua_rawgeti(L, -2, k);
                    lua_createtable(L, 0, 2);
                    lua_pushvalue(L, top + 8);
                    lua_setfield(L, -2, "ai");
                    lua_pushfstring(L, "%s, patch of %s enemy %d", name, path, (int)id);
                    lua_setfield(L, -2, "name");
                    lua_rawset(L, -3);
                }
            }
        } else if (lua_getfield(L, -1, "blocks") == LUA_TTABLE) {
            lua_Integer n = (lua_Integer)lua_rawlen(L, -1);
            if (block > n) {
                skies_script_report(SKIES_SCRIPT_ERROR, "%s: %s has no block %lld (it has %lld); the patch is skipped",
                                    name, path, (long long)block, (long long)n);
                lua_settop(L, top - 1);
                continue;
            }
            for (lua_Integer k = 1; k <= n; k++) {
                if (block == 0 || block == k) {
                    lua_rawgeti(L, -1, k);
                    append_patch(L, REGISTRY_BLOCKS, lua_tointeger(L, -1), "list", kind, top + 5, name);
                    lua_pop(L, 1);
                }
            }
        }
        applied++;
        lua_settop(L, top - 1);
    }
    lua_pop(L, 1);
    return applied;
}

int skies_enemy_stats_patches_push(lua_State *L, uint64_t scope) {
    return push_patches(L, REGISTRY_STAT_PATCHES, scope);
}

int skies_enemy_block_patches_push(lua_State *L, uint64_t block) {
    return push_patches(L, REGISTRY_BLOCKS, block);
}

/* --------------------------------------------------------------------------- */
/* Installing */

/* Whether table entry i is one a call can reach: ask and pick match canonical entries
 * (and every alias); always() is not installed. */
static int reachable(int table, int i) {
    static const SkiesApiEntry *const tables[3] = {skies_api_tests, skies_api_test_aliases, skies_api_pickers};
    const SkiesApiEntry *entry = &tables[table][i];
    return (table == 1 || entry->index == entry->canonical) && !(table == 0 && i == SKIES_API_TEST_ALWAYS);
}

/*
 * The numbers each question and picker takes, for the load-time check of calls written
 * with a plain number (skies_script_set_call_arguments): chance(26) is refused when the
 * file loads instead of failing when its line first runs.
 */
static void register_call_arguments(lua_State *L) {
    static const SkiesApiEntry *const tables[3] = {skies_api_tests, skies_api_test_aliases, skies_api_pickers};
    const int counts[3] = {SKIES_API_TEST_COUNT, SKIES_API_TEST_ALIAS_COUNT, SKIES_API_PICKER_COUNT + 1};

    for (int t = 0; t < 3; t++) {
        for (int i = 0; i < counts[t]; i++) {
            const SkiesApiEntry *entry = &tables[t][i];
            double values[40];
            char accepted[400];
            size_t length = 0;
            int count = 0, none = 0, seen = 0;

            if (!reachable(t, i)) {
                continue;
            }
            /* Each object and method once: at its first reachable entry. */
            for (int u = 0; u <= t && !seen; u++) {
                for (int k = 0; k < (u == t ? i : counts[u]) && !seen; k++) {
                    seen = reachable(u, k) && tables[u][k].object == entry->object &&
                           strcmp(tables[u][k].method, entry->method) == 0;
                }
            }
            if (seen) {
                continue;
            }
            accepted[0] = 0;
            for (int u = 0; u < 3; u++) {
                for (int k = 0; k < counts[u]; k++) {
                    const SkiesApiEntry *other = &tables[u][k];
                    const char *open;
                    if (!reachable(u, k) || other->object != entry->object || strcmp(other->method, entry->method) != 0) {
                        continue;
                    }
                    if (other->arg_kind == SKIES_API_ARG_NONE) {
                        none = 1;
                        continue;
                    }
                    if (count < (int)(sizeof(values) / sizeof(values[0]))) {
                        values[count++] = (double)other->arg / (double)other->denominator;
                    }
                    open = strchr(other->lua, '(');
                    if (open != NULL && length + 32 < sizeof(accepted)) {
                        length += (size_t)snprintf(accepted + length, sizeof(accepted) - length, "%s%.*s",
                                                   length ? ", " : "", (int)(strlen(open) - 2), open + 1);
                    }
                }
            }
            if (none) {
                snprintf(accepted + length, sizeof(accepted) - length, "%sno argument", length ? " or " : "");
            }
            skies_script_set_call_arguments(L, object_names[entry->object], entry->method, values, count, none,
                                            accepted);
        }
    }
}

static void method_table(lua_State *L, int object) {
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_OBJECTS);
    if (lua_rawgeti(L, -1, object) == LUA_TNIL) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_rawseti(L, -3, object);
    }
    lua_remove(L, -2);
}

void skies_enemy_api_install(lua_State *L) {
    static const luaL_Reg actions[] = {{"attack", action_attack}, {"guard", action_guard}, {"run", action_run},
                                       {"magic", action_magic},   {"move", action_move},   {"stuck", stuck},
                                       {"always", always},        {"enemy", define_enemy}, {NULL, NULL}};

    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_ENEMIES);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_STATS);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_STAT_PATCHES);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_OWN_AI);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_BLOCKS);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_INDEX);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_PATCHES);
    lua_createtable(L, 0, 4);
    lua_pushcfunction(L, patch_enemy);
    lua_setfield(L, -2, "enemy");
    for (int kind = 0; kind < SKIES_ENEMY_BLOCK_KINDS; kind++) {
        lua_pushinteger(L, kind);
        lua_pushcclosure(L, patch_block, 1);
        lua_setfield(L, -2, block_calls[kind]);
    }
    lua_setglobal(L, "patch");
    for (int kind = 0; kind < SKIES_ENEMY_BLOCK_KINDS; kind++) {
        lua_pushinteger(L, kind);
        lua_pushcclosure(L, define_block, 1);
        lua_setglobal(L, block_calls[kind]);
    }
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_OBJECTS);
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, TARGET_TYPE ".cache");
    luaL_newmetatable(L, TARGET_TYPE);
    lua_pushcfunction(L, target_tostring);
    lua_setfield(L, -2, "__tostring");
    lua_pop(L, 1);
    luaL_newmetatable(L, ACTION_TYPE);
    lua_pushcfunction(L, action_tostring);
    lua_setfield(L, -2, "__tostring");
    lua_pop(L, 1);

    for (int i = 0; i < SKIES_API_TEST_COUNT; i++) {
        const SkiesApiEntry *entry = &skies_api_tests[i];
        if (entry->index != entry->canonical || i == SKIES_API_TEST_ALWAYS) {
            continue;
        }
        if (entry->object == SKIES_API_GLOBAL) {
            lua_pushglobaltable(L);
        } else {
            method_table(L, entry->object);
        }
        lua_pushinteger(L, entry->object);
        lua_pushstring(L, entry->method);
        lua_pushcclosure(L, ask, 2);
        lua_setfield(L, -2, entry->method);
        lua_pop(L, 1);
    }
    for (int i = 0; i < SKIES_API_TEST_ALIAS_COUNT; i++) {
        const SkiesApiEntry *entry = &skies_api_test_aliases[i];
        if (entry->object == SKIES_API_GLOBAL) {
            lua_pushglobaltable(L);
        } else {
            method_table(L, entry->object);
        }
        lua_pushinteger(L, entry->object);
        lua_pushstring(L, entry->method);
        lua_pushcclosure(L, ask, 2);
        lua_setfield(L, -2, entry->method);
        lua_pop(L, 1);
    }
    /* The fork's own: no retail test behind them (the backend answers). */
    method_table(L, SKIES_API_SELF);
    lua_pushcfunction(L, self_hp_percent);
    lua_setfield(L, -2, "hp_percent");
    lua_pushcfunction(L, self_set_elements);
    lua_setfield(L, -2, "set_elements");
    lua_pushcfunction(L, self_show_part);
    lua_setfield(L, -2, "show_part");
    lua_pop(L, 1);
    method_table(L, SKIES_API_PARTY);
    lua_pushcfunction(L, party_count_with_status);
    lua_setfield(L, -2, "count_with_status");
    lua_pop(L, 1);
    method_table(L, SKIES_API_TARGET);
    for (int i = 0; i <= SKIES_API_PICKER_COUNT; i++) {
        const SkiesApiEntry *entry = &skies_api_pickers[i];
        if (entry->index == entry->canonical) {
            lua_pushstring(L, entry->method);
            lua_pushcclosure(L, pick, 1);
            lua_setfield(L, -2, entry->method);
        }
    }
    lua_pushcfunction(L, pick_with_status);
    lua_setfield(L, -2, "random_party_with_status");
    lua_setglobal(L, "target");
    for (const luaL_Reg *r = actions; r->name != NULL; r++) {
        lua_pushcfunction(L, r->func);
        lua_setglobal(L, r->name);
    }
    {
        static const luaL_Reg game[] = {{"flag", game_flag},   {"byte", game_byte},
                                        {"level", game_level}, {"party", game_party},
                                        {"party_level", game_party_level}, {NULL, NULL}};
        luaL_newlib(L, game);
        lua_setglobal(L, "game");
    }
    register_call_arguments(L);
}

/* --------------------------------------------------------------------------- */
/* Loading a folder */

typedef struct LoadContext {
    lua_State *L;
    int files;
    int providers;      /* stack index of { relative path = mod number } (with mods), or 0 */
    int mod;            /* the mod being loaded (from 1), or 0 for retail */
    const char *prefix; /* "mods/<name>/" for messages, or "" */
} LoadContext;

/* Whether a scripts file is for this loader. */
static int is_enemy_script(const char *relative) {
    /* The constant tables, the ship battles' scripts (ship_api.c), the data tables, the
     * map object lists (map_files.c), the field scripts with their text (field_hook.c),
     * the battle effect files (effect_extract.c), a mod's rules.lua (mod_rules.c) and its
     * islands.lua (mod_islands.c) have loaders of their own. */
    return strncmp(relative, "names/", 6) != 0 && strncmp(relative, "ships/", 6) != 0 &&
           strncmp(relative, "tables/", 7) != 0 && strncmp(relative, "maps/", 5) != 0 &&
           strncmp(relative, "events/", 7) != 0 && strncmp(relative, "text/", 5) != 0 &&
           strncmp(relative, "effects/", 8) != 0 && strcmp(relative, "rules.lua") != 0 &&
           strcmp(relative, "islands.lua") != 0;
}

static void load_one(void *context, const char *path, const char *relative) {
    LoadContext *load = context;
    size_t length = strlen(relative);
    char name[1200];

    if (!is_enemy_script(relative)) {
        return;
    }
    if (load->providers != 0) {
        /* A retail file that mods also have: the last mod's copy loads, and only it. A
         * mod's file no retail file shares a path with always loads. */
        lua_getfield(load->L, load->providers, relative);
        int provider = lua_isinteger(load->L, -1) ? (int)lua_tointeger(load->L, -1) : -1;
        lua_pop(load->L, 1);
        if (provider >= 0 && provider != load->mod) {
            return;
        }
    }
    snprintf(name, sizeof(name), "%s%s", load->prefix, relative);
    lua_pushstring(load->L, name);
    lua_setfield(load->L, LUA_REGISTRYINDEX, REGISTRY_FILE);
    lua_pushlstring(load->L, relative, length > 4 && strcmp(relative + length - 4, ".lua") == 0 ? length - 4 : length);
    lua_setfield(load->L, LUA_REGISTRYINDEX, REGISTRY_PATH);
    lua_pushboolean(load->L, load->mod != 0);
    lua_setfield(load->L, LUA_REGISTRYINDEX, REGISTRY_OVERRIDE);
    if (skies_script_run_file(load->L, path, name)) {
        load->files++;
    }
    lua_pushnil(load->L);
    lua_setfield(load->L, LUA_REGISTRYINDEX, REGISTRY_PATH);
}

static int registry_count(lua_State *L, const char *registry) {
    int count = 0;
    lua_getfield(L, LUA_REGISTRYINDEX, registry);
    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
        lua_pop(L, 1);
        count++;
    }
    lua_pop(L, 1);
    return count;
}

static void load_names(lua_State *L, const char *folder) {
    static const char *const names[] = {"moves", "spells", NULL};
    char path[1200], name[64];
    for (int i = 0; names[i] != NULL; i++) {
        snprintf(path, sizeof(path), "%s/names/%s.lua", folder, names[i]);
        snprintf(name, sizeof(name), "names/%s.lua", names[i]);
        FILE *probe = fopen(path, "rb");
        if (probe != NULL) {
            fclose(probe);
            skies_script_load_constants(L, names[i], path, name);
        }
    }
}

static int report_loaded(lua_State *L, int files, const char *folder, int mods, int patches) {
    int enemies = registry_count(L, REGISTRY_ENEMIES);
    int stats = registry_count(L, REGISTRY_STATS);
    int blocks = registry_count(L, REGISTRY_BLOCKS);
    skies_script_report(SKIES_SCRIPT_INFO,
                        "%d script files from %s%s: %d enemy programs, %d enemy stats, %d formation, rate and event "
                        "tables; %d mods, %d patches",
                        files, folder, mods ? " and its mods" : "", enemies, stats, blocks, mods, patches);
    return enemies + stats + blocks;
}

int skies_enemy_scripts_load(lua_State *L, const char *folder) {
    LoadContext load = {L, 0, 0, 0, ""};
    load_names(L, folder);
    if (!skies_script_list_files(folder, ".lua", load_one, &load)) {
        skies_script_report(SKIES_SCRIPT_ERROR, "no scripts folder at %s", folder);
        return 0;
    }
    return report_loaded(L, load.files, folder, 0, resolve_patches(L));
}

/* The `files` constants: every enemy script's path in the retail folder. */
static void add_file_constant(void *context, const char *path, const char *relative) {
    char name[600];
    size_t length = strlen(relative);
    (void)path;
    if (!is_enemy_script(relative) || length <= 4 || length - 4 >= sizeof(name)) {
        return;
    }
    snprintf(name, sizeof(name), "%.*s", (int)(length - 4), relative);
    skies_script_add_file_constant((lua_State *)context, name);
}

typedef struct ProviderContext {
    lua_State *L;
    int providers;
    int mod;
} ProviderContext;

static void note_provider(void *context, const char *path, const char *relative) {
    ProviderContext *note = context;
    (void)path;
    /* Only paths a retail file has (seeded 0 by seed_retail): two mods' own files of one
     * name (each mod's patches.lua) both load. */
    if (!is_enemy_script(relative)) {
        return;
    }
    if (lua_getfield(note->L, note->providers, relative) == LUA_TNUMBER) {
        lua_pushinteger(note->L, note->mod);
        lua_setfield(note->L, note->providers, relative);
    }
    lua_pop(note->L, 1);
}

static void seed_retail(void *context, const char *path, const char *relative) {
    ProviderContext *note = context;
    (void)path;
    lua_pushinteger(note->L, 0);
    lua_setfield(note->L, note->providers, relative);
}

int skies_enemy_scripts_load_with_mods(lua_State *L, const char *dir) {
    static char mods[SKIES_SCRIPT_MODS_MAX][64];
    char retail[1100], folder[1200], prefix[96];
    int count = skies_script_mods(dir, mods, SKIES_SCRIPT_MODS_MAX);
    LoadContext load = {L, 0, 0, 0, ""};
    int base = lua_gettop(L), result;

    snprintf(retail, sizeof(retail), "%s/retail", dir);
    load_names(L, retail);
    if (!skies_script_list_files(retail, ".lua", add_file_constant, L)) {
        skies_script_report(SKIES_SCRIPT_ERROR, "no scripts folder at %s", retail);
        return 0;
    }
    lua_newtable(L);
    load.providers = lua_gettop(L);
    {
        ProviderContext seed = {L, load.providers, 0};
        skies_script_list_files(retail, ".lua", seed_retail, &seed);
    }
    for (int m = 0; m < count; m++) {
        ProviderContext note = {L, load.providers, m + 1};
        snprintf(folder, sizeof(folder), "%s/mods/%s", dir, mods[m]);
        skies_script_list_files(folder, ".lua", note_provider, &note);
    }
    skies_script_list_files(retail, ".lua", load_one, &load);
    for (int m = 0; m < count; m++) {
        snprintf(folder, sizeof(folder), "%s/mods/%s", dir, mods[m]);
        snprintf(prefix, sizeof(prefix), "mods/%s/", mods[m]);
        load.mod = m + 1;
        load.prefix = prefix;
        skies_script_report(SKIES_SCRIPT_INFO, "mod %d of %d: %s", m + 1, count, mods[m]);
        skies_script_list_files(folder, ".lua", load_one, &load);
    }
    lua_pushboolean(L, 0);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_OVERRIDE);
    lua_settop(L, base);
    result = report_loaded(L, load.files, retail, count, resolve_patches(L));
    return result;
}

/* --------------------------------------------------------------------------- */
/* Deciding */

/* Pushes the {ai, name} entry for a program's fingerprint, or else for a record's scope
 * (own_ai); returns 0 with nothing pushed when there is neither. */
static int ai_entry_push(lua_State *L, uint64_t key) {
    static const char *const registries[] = {REGISTRY_ENEMIES, REGISTRY_OWN_AI};
    for (int i = 0; i < 2; i++) {
        lua_getfield(L, LUA_REGISTRYINDEX, registries[i]);
        if (lua_rawgeti(L, -1, (lua_Integer)key) != LUA_TNIL) {
            lua_remove(L, -2);
            return 1;
        }
        lua_pop(L, 2);
    }
    return 0;
}

int skies_enemy_ai_has(lua_State *L, uint64_t fingerprint) {
    if (!ai_entry_push(L, fingerprint)) {
        return 0;
    }
    lua_pop(L, 1);
    return 1;
}

int skies_enemy_stats_push(lua_State *L, uint64_t record, const char **where) {
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_STATS);
    if (lua_rawgeti(L, -1, (lua_Integer)record) == LUA_TNIL) {
        lua_pop(L, 2);
        return 0;
    }
    lua_getfield(L, -1, "name");
    if (where != NULL) {
        *where = lua_tostring(L, -1); /* kept alive by the registry */
    }
    lua_pop(L, 1);
    lua_getfield(L, -1, "stats");
    lua_replace(L, -3);
    lua_pop(L, 1);
    return 1;
}

int skies_enemy_ai_push(lua_State *L, uint64_t fingerprint) {
    if (!ai_entry_push(L, fingerprint)) {
        return 0;
    }
    lua_getfield(L, -1, "ai");
    lua_remove(L, -2);
    return 1;
}

int skies_enemy_ai_decide(lua_State *L, uint64_t fingerprint, const SkiesEnemyAiBackend *backend, int *command,
                          int *picker, char *error, size_t error_size) {
    int top = lua_gettop(L);
    const char *name = "the script";
    int result;

    if (fingerprint != 0) {
        if (!ai_entry_push(L, fingerprint)) {
            lua_settop(L, top);
            return SKIES_AI_NONE;
        }
        lua_getfield(L, -1, "name");
        name = lua_tostring(L, -1); /* kept alive by the registry */
        lua_pop(L, 1);
        lua_getfield(L, -1, "ai");
        lua_remove(L, -2);
    } else {
        top--;
    }
    for (int object = SKIES_API_SELF; object <= SKIES_API_ENEMIES; object++) {
        method_table(L, object);
    }
    current = backend;
    if (!skies_script_call(L, 4, 1)) {
        current = NULL;
        if (lua_touserdata(L, -1) == &stuck_marker) {
            result = SKIES_AI_STUCK;
        } else if (lua_touserdata(L, -1) == &stopped_marker) {
            result = SKIES_AI_STOPPED;
        } else {
            snprintf(error, error_size, "%s: %s", name, lua_tostring(L, -1) ? lua_tostring(L, -1) : "an error");
            result = SKIES_AI_FAILED;
        }
        lua_settop(L, top);
        return result;
    }
    current = NULL;
    if (!has_type(L, -1, ACTION_TYPE)) {
        snprintf(error, error_size, "%s: ai returned %s, not an action (attack, guard, run, magic or move)", name,
                 luaL_typename(L, top + 1));
        lua_settop(L, top);
        return SKIES_AI_FAILED;
    }
    lua_settop(L, top + 1);
    lua_getfield(L, -1, "command");
    lua_getfield(L, -2, "picker");
    *command = (int)lua_tointeger(L, -2);
    *picker = (int)lua_tointeger(L, -1);
    lua_settop(L, top);
    return SKIES_AI_DECIDED;
}

int skies_enemy_round_play(lua_State *L, uint64_t scope, const SkiesEnemyAiBackend *backend, char *error,
                           size_t error_size) {
    const int top = lua_gettop(L);
    int result = SKIES_AI_DECIDED;

    if (!ai_entry_push(L, scope) || lua_getfield(L, top + 1, "round_begins") != LUA_TFUNCTION) {
        lua_settop(L, top);
        return SKIES_AI_NONE;
    }
    for (int object = SKIES_API_SELF; object <= SKIES_API_ENEMIES; object++) {
        method_table(L, object);
    }
    current = backend;
    if (!skies_script_call(L, 4, 0)) {
        const char *message = lua_tostring(L, -1); /* NULL: stuck()'s marker */
        lua_getfield(L, top + 1, "name");
        snprintf(error, error_size, "%s: round_begins: %s", lua_tostring(L, -1),
                 message != NULL ? message : "stuck() is for an ai");
        result = SKIES_AI_FAILED;
    }
    current = NULL;
    lua_settop(L, top);
    return result;
}
