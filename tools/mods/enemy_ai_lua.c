/*
 * enemy_ai_lua: enemy programs (as a mod's files hold them) to the Lua the port's
 * converter writes, each proven against its program on every path, for
 * tools/mods/disc_mod.py. Built by the units-only preset (cmake/SkiesScripting.cmake).
 *
 *     enemy_ai_lua <retail folder>   (a scripts folder's retail/, for names/moves.lua
 *                                     and names/spells.lua)
 *
 * Reads lines `<label> <hex>` on standard input, the hex being a program's 0x182 bytes as
 * an enemy record holds them from +0x8A (the 64 steps and the end marker, big-endian
 * halfwords). Writes, for each:
 *
 *     @@ <label> ok
 *     function(self, battle, party, enemies)
 *       ...
 *     end
 *     @@ end
 *
 * or `@@ <label> refused <reason>` (the converter does not write it) or `@@ <label>
 * failed <reason>` (the Lua does not play as the program), then `@@ end`. Exits 1 when any
 * program was refused or failed. Reads and writes nothing else.
 *
 * A line `ship <label> <hex>` is a ship battle's rule file instead (field/r%03d%c.tec,
 * all its bytes): the answer is the `turns` table the port's converter writes for it
 * (ship_rules.h), checked by converting it back to the same rules (ship_api.h).
 */

#include "enemy_api.h"
#include "ship_api.h"
#include "enemy_program.h"
#include "program_check.h"
#include "scripting.h"
#include "tables.h"

#include "lua.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROGRAM_BYTES (SKIES_PROGRAM_VALUES * 2)
#define NAME_SLOTS 1024

static char move_names[NAME_SLOTS][64];
static char spell_names[NAME_SLOTS][64];

/* Inverts a names file (`return { name = number, ... }`) into `names` by number. */
static void load_names(lua_State *L, const char *root, const char *set, char (*names)[64]) {
    char path[1200], name[64];
    snprintf(path, sizeof(path), "%s/names/%s.lua", root, set);
    snprintf(name, sizeof(name), "names/%s.lua", set);
    if (!skies_script_compile_file(L, path, name) || !skies_script_call(L, 0, 1) || !lua_istable(L, -1)) {
        fprintf(stderr, "enemy_ai_lua: cannot read %s\n", path);
        lua_settop(L, 0);
        return;
    }
    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
        if (lua_type(L, -2) == LUA_TSTRING && lua_isinteger(L, -1)) {
            lua_Integer number = lua_tointeger(L, -1);
            if (number >= 0 && number < NAME_SLOTS && names[number][0] == 0) {
                snprintf(names[number], sizeof(names[number]), "%s", lua_tostring(L, -2));
            }
        }
        lua_pop(L, 1);
    }
    lua_settop(L, 0);
}

static int lookup_name(void *context, int is_spell, int number, char *out, size_t size) {
    char (*names)[64] = is_spell ? spell_names : move_names;
    (void)context;
    if (number < 0 || number >= NAME_SLOTS || names[number][0] == 0) {
        return 0;
    }
    snprintf(out, size, "%s.%s", is_spell ? "spells" : "moves", names[number]);
    return 1;
}

static int hex_value(int c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

/* A rule file's bytes (big-endian halfwords, ending in {-2, -2}) as rules; -1 when they
 * are not one. */
static int ship_rules_of(const unsigned char *data, size_t length, SkiesShipRule *rules, int max) {
    int count;
    if (length < 4 || length % (SKIES_SHIP_RULE_VALUES * 2) != 4 || (data[length - 4] << 8 | data[length - 3]) != 0xFFFE ||
        (data[length - 2] << 8 | data[length - 1]) != 0xFFFE) {
        return -1;
    }
    count = (int)(length / (SKIES_SHIP_RULE_VALUES * 2));
    if (count > max) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        short *v = &rules[i].test;
        for (int k = 0; k < SKIES_SHIP_RULE_VALUES; k++) {
            const unsigned char *at = data + (size_t)i * SKIES_SHIP_RULE_VALUES * 2 + (size_t)k * 2;
            v[k] = (short)(unsigned short)(at[0] << 8 | at[1]);
        }
    }
    return count;
}

static int spell_name(void *context, int is_spell, int number, char *out, size_t size) {
    return is_spell ? lookup_name(context, 1, number, out, size) : 0;
}

/* One ship rule file's line: its turns as Lua, proven by converting them back. */
static int convert_ship(lua_State *ships, const char *label, const char *hex) {
    static unsigned char bytes[SKIES_SHIP_RULES_MAX * SKIES_SHIP_RULE_VALUES * 2 + 4];
    static SkiesShipRule rules[SKIES_SHIP_RULES_MAX], back[SKIES_SHIP_RULES_MAX];
    size_t length = strlen(hex) / 2;
    char reason[512], *lua, *chunk;
    uint64_t fingerprint;
    int count, n, ok = 0;

    if (strlen(hex) % 2 != 0 || length > sizeof(bytes)) {
        printf("@@ %s refused the line has no rule file\n@@ end\n", label);
        return 0;
    }
    for (size_t i = 0; i < length; i++) {
        int hi = hex_value(hex[i * 2]), lo = hex_value(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) {
            printf("@@ %s refused the rule file is not hex\n@@ end\n", label);
            return 0;
        }
        bytes[i] = (unsigned char)(hi << 4 | lo);
    }
    count = ship_rules_of(bytes, length, rules, SKIES_SHIP_RULES_MAX);
    if (count < 0) {
        printf("@@ %s refused not whole rules ending in {-2, -2}\n@@ end\n", label);
        return 0;
    }
    lua = skies_ship_rules_to_lua(rules, count, spell_name, NULL, 2, reason, sizeof(reason));
    if (lua == NULL) {
        printf("@@ %s refused %s\n@@ end\n", label, reason);
        return 0;
    }
    fingerprint = skies_ship_rules_fingerprint(rules, count);
    chunk = malloc(strlen(lua) + 128);
    sprintf(chunk, "ship_ai {\n  source = { program = 0x%016llX },\n  turns = %s,\n}\n",
            (unsigned long long)fingerprint, lua);
    if (!skies_script_compile(ships, chunk, strlen(chunk), label) || !skies_script_call(ships, 0, 0)) {
        printf("@@ %s failed %s\n@@ end\n", label, lua_isstring(ships, -1) ? lua_tostring(ships, -1) : "?");
    } else if ((n = skies_ship_rules_from_lua(ships, fingerprint, back, SKIES_SHIP_RULES_MAX, reason,
                                              sizeof(reason))) < 0) {
        printf("@@ %s failed %s\n@@ end\n", label, reason);
    } else if (n != count || memcmp(back, rules, sizeof(SkiesShipRule) * (size_t)count) != 0) {
        printf("@@ %s failed the Lua converts back to other rules\n@@ end\n", label);
    } else {
        printf("@@ %s ok\n%s\n@@ end\n", label, lua);
        ok = 1;
    }
    lua_settop(ships, 0);
    free(chunk);
    free(lua);
    return ok;
}

static void report(int level, const char *message) {
    (void)level;
    fprintf(stderr, "%s\n", message);
}

int main(int argc, char **argv) {
    static char line[65536];
    lua_State *L, *ships;
    int bad = 0;

    if (argc != 2) {
        fprintf(stderr, "usage: enemy_ai_lua <retail folder> < programs\n");
        return 2;
    }
    skies_script_set_reporter(report);
    L = skies_script_open(argv[1]);
    if (L == NULL) {
        fprintf(stderr, "enemy_ai_lua: Lua could not start\n");
        return 2;
    }
    skies_enemy_api_install(L);
    skies_tables_install_constants(L, argv[1]);
    load_names(L, argv[1], "moves", move_names);
    load_names(L, argv[1], "spells", spell_names);
    ships = skies_script_open(argv[1]);
    if (ships == NULL) {
        fprintf(stderr, "enemy_ai_lua: Lua could not start\n");
        return 2;
    }
    skies_ship_api_install(ships);
    skies_tables_install_constants(ships, argv[1]);

    while (fgets(line, sizeof(line), stdin) != NULL) {
        char *label = strtok(line, " \t\r\n"), *hex = strtok(NULL, " \t\r\n");
        short program[SKIES_PROGRAM_VALUES];
        char reason[512];
        char *lua, *chunk;
        size_t size;
        SkiesProgramCheck check;
        int i;

        if (label == NULL) {
            continue;
        }
        if (strcmp(label, "ship") == 0) {
            char *ship_hex;
            label = hex;
            ship_hex = strtok(NULL, " \t\r\n");
            if (label == NULL || ship_hex == NULL || !convert_ship(ships, label, ship_hex)) {
                if (label == NULL || ship_hex == NULL) {
                    printf("@@ %s refused the line has no rule file\n@@ end\n", label ? label : "?");
                }
                bad = 1;
            }
            continue;
        }
        if (hex == NULL || strlen(hex) != PROGRAM_BYTES * 2) {
            printf("@@ %s refused the line has no program of %d bytes\n@@ end\n", label, PROGRAM_BYTES);
            bad = 1;
            continue;
        }
        for (i = 0; i < SKIES_PROGRAM_VALUES; i++) {
            int b[4];
            for (int k = 0; k < 4; k++) {
                b[k] = hex_value(hex[i * 4 + k]);
            }
            if (b[0] < 0 || b[1] < 0 || b[2] < 0 || b[3] < 0) {
                break;
            }
            program[i] = (short)(unsigned short)(b[0] << 12 | b[1] << 8 | b[2] << 4 | b[3]);
        }
        if (i < SKIES_PROGRAM_VALUES) {
            printf("@@ %s refused the program is not hex\n@@ end\n", label);
            bad = 1;
            continue;
        }
        lua = skies_enemy_program_to_lua(program, lookup_name, NULL, 2, reason, sizeof(reason));
        if (lua == NULL) {
            printf("@@ %s refused %s\n@@ end\n", label, reason);
            bad = 1;
            continue;
        }
        size = strlen(lua) + 16;
        chunk = malloc(size);
        snprintf(chunk, size, "return %s", lua);
        if (!skies_script_compile(L, chunk, strlen(chunk), label) || !skies_script_call(L, 0, 1)) {
            printf("@@ %s failed %s\n@@ end\n", label, lua_isstring(L, -1) ? lua_tostring(L, -1) : "?");
            bad = 1;
        } else if (!skies_enemy_program_check(L, program, &check) || !check.complete) {
            printf("@@ %s failed %s\n@@ end\n", label,
                   check.message[0] ? check.message : "the walk did not finish");
            bad = 1;
        } else {
            printf("@@ %s ok\n%s\n@@ end\n", label, lua);
        }
        lua_settop(L, 0);
        free(chunk);
        free(lua);
    }
    skies_script_close(ships);
    skies_script_close(L);
    return bad;
}
