/* The islands mods put on the world map, as their islands.lua files say (mod_islands.h). */

#include "mod_islands.h"

#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static SkiesModIsland islands[SKIES_MOD_ISLANDS_MAX];
static int island_count;

void skies_mod_islands_reset(void) { island_count = 0; }
int skies_mod_island_count(void) { return island_count; }

const SkiesModIsland *skies_mod_island(int index) {
    return index >= 0 && index < island_count ? &islands[index] : NULL;
}

const SkiesModLanding *skies_mod_landing(int key) {
    for (int i = 0; i < island_count; i++) {
        for (int k = 0; k < islands[i].landing_count; k++) {
            if (islands[i].landings[k].key == key) {
                return &islands[i].landings[k];
            }
        }
    }
    return NULL;
}

float skies_mod_landing_reach(int key) {
    const SkiesModLanding *landing = skies_mod_landing(key);
    return landing != NULL ? landing->reach : 0.0f;
}

const char *skies_mod_landing_name(int key) {
    const SkiesModLanding *landing = skies_mod_landing(key);
    return landing != NULL ? landing->name : NULL;
}

/* The number on top of the stack, which is what `what` says, from low to high. Takes it off. */
static double number_of(lua_State *L, const char *what, double low, double high, int whole) {
    double value = lua_type(L, -1) == LUA_TNUMBER ? lua_tonumber(L, -1) : (double)NAN;
    if (!(value >= low && value <= high) || (whole && value != floor(value))) {
        char message[200];
        snprintf(message, sizeof(message), "%s takes a %snumber from %g to %g", what, whole ? "whole " : "", low, high);
        luaL_error(L, "%s", message);
    }
    lua_pop(L, 1);
    return value;
}

/* The text on top of the stack, 1 to size - 1 printable ASCII characters. Takes it off. */
static void text_of(lua_State *L, const char *what, char *out, size_t size) {
    size_t length = 0;
    const char *text = lua_type(L, -1) == LUA_TSTRING ? lua_tolstring(L, -1, &length) : NULL;
    if (text == NULL || length == 0 || length >= size) {
        luaL_error(L, "%s takes a text of 1 to %d characters", what, (int)size - 1);
        return;
    }
    for (size_t i = 0; i < length; i++) {
        if (text[i] < 0x20 || text[i] > 0x7E) {
            luaL_error(L, "%s has a character the game's font may not have", what);
            return;
        }
    }
    memcpy(out, text, length + 1);
    lua_pop(L, 1);
}

/* Every field of the table on top of the stack is one of `known` (ended by NULL). */
static void only(lua_State *L, const char *what, const char *const *known) {
    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
        const char *name = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
        int i = 0;
        while (name != NULL && known[i] != NULL && strcmp(name, known[i]) != 0) {
            i++;
        }
        if (name == NULL || known[i] == NULL) {
            luaL_error(L, "%s has no field %s (docs/modding/islands.md)", what, name != NULL ? name : "of that kind");
        }
        lua_pop(L, 1);
    }
}

static void file_of(lua_State *L, SkiesModIsland *island) {
    size_t length;
    lua_getfield(L, 1, "file");
    text_of(L, "file", island->file, sizeof(island->file));
    length = strlen(island->file);
    for (size_t i = 0; i < length; i++) {
        char c = island->file[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.')) {
            luaL_error(L, "file = \"%s\": small letters, digits and _ only, and no folder", island->file);
        }
    }
    if (length < 5 || strcmp(island->file + length - 4, ".mld") != 0) {
        luaL_error(L, "file = \"%s\" is no .mld file", island->file);
    }
}

static void landings_of(lua_State *L, SkiesModIsland *island) {
    static const char *const known[] = {"name", "reach", NULL};
    lua_getfield(L, 1, "landings");
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        return;
    }
    if (!lua_istable(L, -1)) {
        luaL_error(L, "landings takes a table: { [4362] = { name = \"...\" } }");
    }
    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
        SkiesModLanding *landing = &island->landings[island->landing_count];
        if (island->landing_count == SKIES_MOD_ISLAND_LANDINGS_MAX) {
            luaL_error(L, "an island has %d landings at the most", SKIES_MOD_ISLAND_LANDINGS_MAX);
        }
        lua_pushvalue(L, -2);
        landing->key = (int)number_of(L, "a landing's key", 1, 9999, 1);
        if (!lua_istable(L, -1)) {
            luaL_error(L, "landing %d takes a table: { name = \"...\" }", landing->key);
        }
        only(L, "a landing", known);
        lua_getfield(L, -1, "name");
        text_of(L, "a landing's name", landing->name, sizeof(landing->name));
        landing->reach = 120.0f;
        lua_getfield(L, -1, "reach");
        if (lua_isnil(L, -1)) {
            lua_pop(L, 1);
        } else {
            landing->reach = (float)number_of(L, "a landing's reach", 10, 600, 0);
        }
        island->landing_count++;
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
}

/* island { ... }: checks every field, then adds the island. */
static int island_call(lua_State *L) {
    static const char *const known[] = {"file", "near", "at", "height", "turn", "landings", NULL};
    SkiesModIsland island = {0};
    double wide, deep;
    int place = 0;
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_settop(L, 1);
    only(L, "an island", known);
    file_of(L, &island);
    lua_getfield(L, 1, "near");
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
    } else {
        island.near = (int)number_of(L, "near", 1, 9999, 1);
    }
    wide = island.near ? SKIES_MOD_ISLAND_FURTHEST : 8400;
    deep = island.near ? SKIES_MOD_ISLAND_FURTHEST : 7200;
    lua_getfield(L, 1, "at");
    if (!lua_istable(L, -1) || lua_rawlen(L, -1) != 2) {
        luaL_error(L, "at takes two numbers: { x, z }");
    }
    lua_rawgeti(L, -1, 1);
    island.x = (float)number_of(L, "at's first", -wide, wide, 0);
    lua_rawgeti(L, -1, 2);
    island.z = (float)number_of(L, "at's second", -deep, deep, 0);
    lua_pop(L, 1);
    lua_getfield(L, 1, "height");
    island.height = (float)number_of(L, "height", -500, 500, 0);
    lua_getfield(L, 1, "turn");
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
    } else {
        island.turn = (float)number_of(L, "turn", -360, 360, 0);
    }
    landings_of(L, &island);

    while (place < island_count && strcmp(islands[place].file, island.file) != 0) {
        place++;
    }
    for (int i = 0; i < island.landing_count; i++) {
        for (int k = 0; k < island_count; k++) {
            for (int j = 0; k != place && j < islands[k].landing_count; j++) {
                if (islands[k].landings[j].key == island.landings[i].key) {
                    return luaL_error(L, "%s has the landing %d already", islands[k].file, island.landings[i].key);
                }
            }
        }
    }
    if (place == SKIES_MOD_ISLANDS_MAX) {
        return luaL_error(L, "the map has room for %d islands of mods", SKIES_MOD_ISLANDS_MAX);
    }
    islands[place] = island;
    if (place == island_count) {
        island_count++;
    }
    return 0;
}

int skies_mod_islands_run(const char *source, unsigned long length, const char *name, char *error,
                          unsigned long error_size) {
    lua_State *L = skies_script_open(NULL);
    static SkiesModIsland saved[SKIES_MOD_ISLANDS_MAX];
    int saved_count = island_count;
    char chunk[160];
    int ok;
    if (L == NULL) {
        snprintf(error, error_size, "Lua could not start");
        return 0;
    }
    memcpy(saved, islands, sizeof(islands));
    lua_pushcfunction(L, island_call);
    lua_setglobal(L, "island");
    snprintf(chunk, sizeof(chunk), "=%s", name);
    ok = luaL_loadbufferx(L, source, length, chunk, "t") == LUA_OK && lua_pcall(L, 0, 0, 0) == LUA_OK;
    if (!ok) {
        snprintf(error, error_size, "%s", lua_isstring(L, -1) ? lua_tostring(L, -1) : "?");
        memcpy(islands, saved, sizeof(islands)); /* a file that fails adds nothing */
        island_count = saved_count;
    }
    skies_script_close(L);
    return ok;
}

int skies_mod_islands_load(const char *dir) {
    static char mods[SKIES_SCRIPT_MODS_MAX][64];
    int count = dir != NULL ? skies_script_mods(dir, mods, SKIES_SCRIPT_MODS_MAX) : 0;
    skies_mod_islands_reset();
    for (int m = 0; m < count; m++) {
        char path[1200], name[128], error[512];
        static char source[1 << 16];
        size_t length;
        FILE *file;
        snprintf(path, sizeof(path), "%s/mods/%s/islands.lua", dir, mods[m]);
        file = fopen(path, "rb");
        if (file == NULL) {
            continue;
        }
        length = fread(source, 1, sizeof(source), file);
        fclose(file);
        snprintf(name, sizeof(name), "mods/%s/islands.lua", mods[m]);
        if (length == sizeof(source)) {
            skies_script_report(SKIES_SCRIPT_ERROR, "%s: larger than 64 KB; its islands are not used", name);
        } else if (!skies_mod_islands_run(source, length, name, error, sizeof(error))) {
            skies_script_report(SKIES_SCRIPT_ERROR, "%s: %s; its islands are not used", name, error);
        }
    }
    for (int i = 0; i < island_count; i++) {
        const SkiesModIsland *island = &islands[i];
        if (island->near) {
            skies_script_report(SKIES_SCRIPT_INFO, "island %s: %g, %g from landing %d, at height %g", island->file,
                                island->x, island->z, island->near, island->height);
        } else {
            skies_script_report(SKIES_SCRIPT_INFO, "island %s: at %g, %g, height %g", island->file, island->x,
                                island->z, island->height);
        }
    }
    return island_count;
}
