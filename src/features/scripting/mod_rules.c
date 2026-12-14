/* Mod rules: numbers of the game's code a mod may change (mod_rules.h, docs/modding/rules.md). */

#include "mod_rules.h"

#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

enum {
    RULE_BLUE_ROGUES_POWER,
    RULE_PROPHECY_POWER,
    RULE_SHOP_HOLD_LIMIT,
    RULE_ENCOUNTER_SCALE,
    RULE_COUNT
};

const SkiesModRuleInfo skies_mod_rules[] = {
    {"blue_rogues_power", 10, 0, 1000, 1,
     "Blue Rogues' power for each crew member aboard, times the party's spirit limit "
     "(battle_action_resolve_power and battle_action_damage, kind 3)"},
    {"prophecy_power", 100, 0, 1000, 1,
     "Prophecy's power, times the party's spirit limit (battle_action_damage, kind 2)"},
    {"shop_hold_limit", 99, 1, 99, 1,
     "the most of an item a shop sells you up to: the Buy list greys an item you hold this many of, and "
     "the count stops there (shop_build_buy_list, shop_buy_count_step)"},
    {"encounter_scale", 0.5, 0, 4, 0,
     "the factor on the chance a moving frame starts a random battle (encounter_scheduler_step); 0.05 "
     "makes random battles about ten times rarer"},
    {NULL, 0, 0, 0, 0, NULL},
};

static double values[RULE_COUNT];
static int initialised;

void skies_mod_rules_reset(void) {
    for (int i = 0; i < RULE_COUNT; i++) {
        values[i] = skies_mod_rules[i].retail;
    }
    initialised = 1;
}

static double value_of(int rule) {
    if (!initialised) {
        skies_mod_rules_reset();
    }
    return values[rule];
}

int skies_rule_blue_rogues_power(void) { return (int)value_of(RULE_BLUE_ROGUES_POWER); }
int skies_rule_prophecy_power(void) { return (int)value_of(RULE_PROPHECY_POWER); }
int skies_rule_shop_hold_limit(void) { return (int)value_of(RULE_SHOP_HOLD_LIMIT); }
float skies_rule_encounter_scale(void) { return (float)value_of(RULE_ENCOUNTER_SCALE); }

/* rules { name = value, ... }: checks every field, then sets them, so a call with one bad
 * rule changes nothing. */
static int rules_call(lua_State *L) {
    double set[RULE_COUNT];
    int given[RULE_COUNT] = {0};
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_pushnil(L);
    while (lua_next(L, 1) != 0) {
        const char *name = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
        int rule = -1;
        double value;
        for (int i = 0; name != NULL && skies_mod_rules[i].name != NULL; i++) {
            if (strcmp(name, skies_mod_rules[i].name) == 0) {
                rule = i;
            }
        }
        if (rule < 0) {
            return luaL_error(L, "no rule %s (docs/modding/rules.md lists them)", name ? name : "(not a name)");
        }
        if (!lua_isnumber(L, -1)) {
            return luaL_error(L, "%s is not a number", name);
        }
        value = lua_tonumber(L, -1);
        if (!(value >= skies_mod_rules[rule].low && value <= skies_mod_rules[rule].high) ||
            (skies_mod_rules[rule].whole && value != floor(value))) {
            char message[256];
            snprintf(message, sizeof(message), "%s = %g: the rule takes %s from %g to %g", name, value,
                     skies_mod_rules[rule].whole ? "whole numbers" : "numbers", skies_mod_rules[rule].low,
                     skies_mod_rules[rule].high);
            return luaL_error(L, "%s", message);
        }
        set[rule] = value;
        given[rule] = 1;
        lua_pop(L, 1);
    }
    for (int i = 0; i < RULE_COUNT; i++) {
        if (given[i]) {
            values[i] = set[i];
        }
    }
    return 0;
}

int skies_mod_rules_run(const char *source, unsigned long length, const char *name, char *error,
                        unsigned long error_size) {
    lua_State *L = skies_script_open(NULL);
    double saved[RULE_COUNT];
    char chunk[160];
    int ok;
    if (L == NULL) {
        snprintf(error, error_size, "Lua could not start");
        return 0;
    }
    if (!initialised) {
        skies_mod_rules_reset();
    }
    memcpy(saved, values, sizeof(values));
    lua_pushcfunction(L, rules_call);
    lua_setglobal(L, "rules");
    snprintf(chunk, sizeof(chunk), "=%s", name);
    ok = luaL_loadbufferx(L, source, length, chunk, "t") == LUA_OK && lua_pcall(L, 0, 0, 0) == LUA_OK;
    if (!ok) {
        snprintf(error, error_size, "%s", lua_isstring(L, -1) ? lua_tostring(L, -1) : "?");
        memcpy(values, saved, sizeof(values)); /* a file that fails changes nothing */
    }
    skies_script_close(L);
    return ok;
}

int skies_mod_rules_load(const char *dir) {
    static char mods[SKIES_SCRIPT_MODS_MAX][64];
    int count = skies_script_mods(dir, mods, SKIES_SCRIPT_MODS_MAX), set = 0;
    skies_mod_rules_reset();
    for (int m = 0; m < count; m++) {
        char path[1200], name[128], error[512];
        static char source[1 << 16];
        size_t length;
        FILE *file;
        snprintf(path, sizeof(path), "%s/mods/%s/rules.lua", dir, mods[m]);
        file = fopen(path, "rb");
        if (file == NULL) {
            continue;
        }
        length = fread(source, 1, sizeof(source), file);
        fclose(file);
        snprintf(name, sizeof(name), "mods/%s/rules.lua", mods[m]);
        if (length == sizeof(source)) {
            skies_script_report(SKIES_SCRIPT_ERROR, "%s: larger than 64 KB; its rules are not used", name);
            continue;
        }
        if (!skies_mod_rules_run(source, length, name, error, sizeof(error))) {
            skies_script_report(SKIES_SCRIPT_ERROR, "%s: %s; its rules are not used", name, error);
            continue;
        }
        set++;
    }
    for (int i = 0; skies_mod_rules[i].name != NULL; i++) {
        if (values[i] != skies_mod_rules[i].retail) {
            skies_script_report(SKIES_SCRIPT_INFO, "mod rule %s = %g (the console's %g)", skies_mod_rules[i].name,
                                values[i], skies_mod_rules[i].retail);
        }
    }
    return set;
}
