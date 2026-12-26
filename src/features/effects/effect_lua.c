/*
 * The battle effect files as Lua tables: the constructors, the writer and the compiler
 * (effect_lua.h; docs/effect-scripts.md).
 */

#include "effect_lua.h"
#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_WIDTH 100

/* What a constructor's table is, kept in its metatable's __effect field. */
enum {
    TAG_COMMANDS = 1, /* effects { ... } */
    TAG_ACTIONS,      /* actions { ... } */
    TAG_STAGE,        /* stage { ... } */
    TAG_SCENE,        /* scene(key) { ... } */
    TAG_ENTRY,        /* entry(key) { ... } */
    TAG_KEY,          /* move(n), enemy_move(n), system(n), action(kind) */
    TAG_COMMAND,      /* a command of a scene; __type its index */
    TAG_STAGE_COMMAND,/* a command of a stage entry; __type its index */
    TAG_RECORD,       /* record { ... } */
    TAG_BITS          /* bits(0x...) */
};

#define META_REGISTRY "skies.effects.meta"

/* ---- Field values -------------------------------------------------------------- */

static const SkiesEffectType *type_of(int tag, int index) {
    if (tag == TAG_RECORD) {
        return skies_effect_record();
    }
    return skies_effect_type(tag == TAG_STAGE_COMMAND, index);
}

/* Pushes the metatable for (tag, type), making it the first time. */
static void push_meta(lua_State *L, int tag, int type) {
    int key = tag * 1000 + type;
    lua_getfield(L, LUA_REGISTRYINDEX, META_REGISTRY);
    if (lua_rawgeti(L, -1, key) != LUA_TTABLE) {
        lua_pop(L, 1);
        lua_createtable(L, 0, 2);
        lua_pushinteger(L, tag);
        lua_setfield(L, -2, "__effect");
        lua_pushinteger(L, type);
        lua_setfield(L, -2, "__type");
        lua_pushvalue(L, -1);
        lua_rawseti(L, -3, key);
    }
    lua_remove(L, -2);
}

/* The tag of the value at `index` (0 when it is not a constructor's table), and its type. */
static int tag_of(lua_State *L, int index, int *type) {
    int tag = 0;
    if (lua_type(L, index) != LUA_TTABLE || !lua_getmetatable(L, index)) {
        return 0;
    }
    if (lua_getfield(L, -1, "__effect") == LUA_TNUMBER) {
        tag = (int)lua_tointeger(L, -1);
    }
    lua_pop(L, 1);
    if (type != NULL) {
        lua_getfield(L, -1, "__type");
        *type = (int)lua_tointeger(L, -1);
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    return tag;
}

/* An integer field's range. */
static void range_of(int type, long long *low, long long *high) {
    switch (type) {
    case SKIES_EFFECT_U8:
        *low = 0, *high = 0xFF;
        break;
    case SKIES_EFFECT_S8:
        *low = -0x80, *high = 0x7F;
        break;
    case SKIES_EFFECT_U16:
        *low = 0, *high = 0xFFFF;
        break;
    case SKIES_EFFECT_S16:
    case SKIES_EFFECT_KEYFRAME:
        *low = -0x8000, *high = 0x7FFF;
        break;
    case SKIES_EFFECT_S32:
        *low = -0x80000000LL, *high = 0x7FFFFFFF;
        break;
    default:
        *low = 0, *high = 0xFFFFFFFFLL;
        break;
    }
}

typedef struct Problem {
    char text[300];
} Problem;

static int problem(Problem *p, const char *format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;
static int problem(Problem *p, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(p->text, sizeof(p->text), format, args);
    va_end(args);
    return 0;
}

/* The value at `index` as one element of `field` (an f32's bits for a float field). */
static int element_value(lua_State *L, int index, const SkiesEffectField *field, const char *what, int64_t *out,
                         Problem *p) {
    if (field->type == SKIES_EFFECT_F32) {
        int bits_type;
        if (tag_of(L, index, &bits_type) == TAG_BITS) {
            lua_getfield(L, index, "bits");
            *out = (int64_t)(uint32_t)lua_tointeger(L, -1);
            lua_pop(L, 1);
            return 1;
        }
        if (lua_type(L, index) != LUA_TNUMBER) {
            return problem(p, "%s must be a number, not %s", what, luaL_typename(L, index));
        }
        {
            float value = (float)lua_tonumber(L, index);
            uint32_t bits;
            if (!isfinite(value)) {
                return problem(p, "%s is not a finite 32-bit float (use bits(0x...) for its exact bits)", what);
            }
            memcpy(&bits, &value, sizeof(bits));
            *out = bits;
        }
        return 1;
    }
    if (!lua_isinteger(L, index)) {
        return problem(p, "%s must be a whole number, not %s", what,
                       lua_type(L, index) == LUA_TNUMBER ? "a fraction" : luaL_typename(L, index));
    }
    {
        long long low, high, value = (long long)lua_tointeger(L, index);
        range_of(field->type, &low, &high);
        if (value < low || value > high) {
            return problem(p, "%s = %lld is outside %lld..%lld", what, value, low, high);
        }
        *out = value;
    }
    return 1;
}

/* Writes the value at `index` (a field's value in a constructor's table) into `payload`. */
static int read_field(lua_State *L, int index, const SkiesEffectField *field, uint8_t *payload, Problem *p) {
    char what[96];
    index = lua_absindex(L, index);
    if (field->type == SKIES_EFFECT_KEYFRAME) {
        lua_Integer n;
        if (!lua_istable(L, index)) {
            return problem(p, "%s must be a list of {value, frames} pairs", field->name);
        }
        n = (lua_Integer)lua_rawlen(L, index);
        if (n > field->count) {
            return problem(p, "%s has %lld pairs; it holds %d", field->name, (long long)n, field->count);
        }
        for (lua_Integer k = 1; k <= n; k++) {
            lua_rawgeti(L, index, k);
            if (!lua_istable(L, -1) || lua_rawlen(L, -1) != 2) {
                lua_pop(L, 1);
                return problem(p, "%s[%lld] must be a pair {value, frames}", field->name, (long long)k);
            }
            for (int half = 0; half < 2; half++) {
                int64_t value;
                lua_rawgeti(L, -1, half + 1);
                snprintf(what, sizeof(what), "%s[%lld][%d]", field->name, (long long)k, half + 1);
                if (!element_value(L, -1, field, what, &value, p)) {
                    lua_pop(L, 2);
                    return 0;
                }
                skies_effect_set(payload, field, (int)k - 1, half, value);
                lua_pop(L, 1);
            }
            lua_pop(L, 1);
        }
        return 1;
    }
    if (field->count > 1) {
        lua_Integer n;
        if (!lua_istable(L, index) || tag_of(L, index, NULL) == TAG_BITS) {
            return problem(p, "%s must be a list of up to %d numbers", field->name, field->count);
        }
        n = (lua_Integer)lua_rawlen(L, index);
        if (n > field->count) {
            return problem(p, "%s has %lld values; it holds %d", field->name, (long long)n, field->count);
        }
        for (lua_Integer k = 1; k <= n; k++) {
            int64_t value;
            lua_rawgeti(L, index, k);
            snprintf(what, sizeof(what), "%s[%lld]", field->name, (long long)k);
            if (!element_value(L, -1, field, what, &value, p)) {
                lua_pop(L, 1);
                return 0;
            }
            skies_effect_set(payload, field, (int)k - 1, 0, value);
            lua_pop(L, 1);
        }
        return 1;
    }
    {
        int64_t value;
        if (!element_value(L, index, field, field->name, &value, p)) {
            return 0;
        }
        skies_effect_set(payload, field, 0, 0, value);
    }
    return 1;
}

static const SkiesEffectField *field_named(const SkiesEffectType *type, const char *name) {
    for (int i = 0; i < type->fields; i++) {
        if (strcmp(skies_effect_field(type, i)->name, name) == 0) {
            return skies_effect_field(type, i);
        }
    }
    return NULL;
}

static int distance(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    int row[65];
    if (lb > 64) {
        return 99;
    }
    for (size_t j = 0; j <= lb; j++) {
        row[j] = (int)j;
    }
    for (size_t i = 1; i <= la; i++) {
        int previous = row[0];
        row[0] = (int)i;
        for (size_t j = 1; j <= lb; j++) {
            int here = row[j], best = previous + (a[i - 1] != b[j - 1]);
            if (row[j] + 1 < best) {
                best = row[j] + 1;
            }
            if (row[j - 1] + 1 < best) {
                best = row[j - 1] + 1;
            }
            row[j] = best;
            previous = here;
        }
    }
    return row[lb];
}

static int unknown_field(Problem *p, const SkiesEffectType *type, const char *name) {
    const char *best = NULL;
    int score = (int)strlen(name) / 3 + 2;
    for (int i = 0; i < type->fields; i++) {
        const char *candidate = skies_effect_field(type, i)->name;
        int d = distance(name, candidate);
        if (d < score) {
            score = d;
            best = candidate;
        }
    }
    if (best != NULL) {
        return problem(p, "%s has no field '%s' (closest: %s)", type->lua, name, best);
    }
    return problem(p, "%s has no field '%s'", type->lua, name);
}

static SkiesEffectSlotLookup slot_lookup;

void skies_effect_lua_set_slot_lookup(SkiesEffectSlotLookup lookup) { slot_lookup = lookup; }

/* The routine an action record names as its slot, at the top of the stack, as its number there. */
static int name_to_slot(lua_State *L, Problem *p) {
    const char *name = lua_tostring(L, -1);
    int slot = slot_lookup != NULL ? slot_lookup(name) : -1;
    if (slot < 0) {
        return problem(p, slot_lookup != NULL ? "slot: the battle has no routine '%s'"
                                              : "slot: '%s' can only be looked up in the game", name);
    }
    lua_pop(L, 1);
    lua_pushinteger(L, slot);
    return 1;
}

/*
 * Fills `payload` (the type's size, zeroed by the caller) from the table at `index`. For
 * a scene's command the scene gives kind and sub (`kind` >= 0): the table may not name
 * the kind, nor a sub other than the scene's when the kind picks scenes by sub.
 */
static int encode(lua_State *L, int index, const SkiesEffectType *type, uint8_t *payload, int kind, int sub,
                  Problem *p) {
    index = lua_absindex(L, index);
    lua_pushnil(L);
    while (lua_next(L, index) != 0) {
        const SkiesEffectField *field;
        const char *name;
        if (lua_type(L, -2) != LUA_TSTRING) {
            lua_pop(L, 2);
            return problem(p, "%s takes fields by name (%s = value), not a list", type->lua, type->lua);
        }
        name = lua_tostring(L, -2);
        field = field_named(type, name);
        if (field == NULL) {
            lua_pop(L, 2);
            return unknown_field(p, type, name);
        }
        if (kind >= 0 && strcmp(name, "kind") == 0) {
            lua_pop(L, 2);
            return problem(p, "%s: the scene gives the kind", type->lua);
        }
        if (type == skies_effect_record() && strcmp(name, "slot") == 0 && lua_type(L, -1) == LUA_TSTRING &&
            !name_to_slot(L, p)) {
            lua_pop(L, 2);
            return 0;
        }
        if (!read_field(L, -1, field, payload, p)) {
            lua_pop(L, 2);
            return 0;
        }
        lua_pop(L, 1);
    }
    if (kind >= 0) {
        /* The common header's kind and sub (+0x00, +0x04), which the match tree reads
         * whatever the type's own fields call those bytes (FLAIREWING's are words). */
        const SkiesEffectField *s = field_named(type, "sub");
        if (sub != SKIES_EFFECT_NO_SUB && s != NULL) {
            int64_t given = skies_effect_get(payload, s, 0, 0);
            lua_getfield(L, index, "sub");
            if (!lua_isnil(L, -1) && given != sub) {
                lua_pop(L, 1);
                return problem(p, "%s: sub = %lld, but the scene's is %d", type->lua, (long long)given, sub);
            }
            lua_pop(L, 1);
        }
        payload[0] = (uint8_t)(kind >> 8);
        payload[1] = (uint8_t)kind;
        if (sub != SKIES_EFFECT_NO_SUB) {
            payload[4] = (uint8_t)(sub >> 8);
            payload[5] = (uint8_t)sub;
        }
    }
    return 1;
}

/* ---- The constructors ---------------------------------------------------------- */

/* upsmoke { ... }: upvalue 1 the type's index, 2 whether it is a stage command. */
static int make_command(lua_State *L) {
    int index = (int)lua_tointeger(L, lua_upvalueindex(1));
    int stage = lua_toboolean(L, lua_upvalueindex(2));
    const SkiesEffectType *type = skies_effect_type(stage, index);
    uint8_t payload[SKIES_EFFECT_PAYLOAD_MAX];
    Problem p;
    luaL_checktype(L, 1, LUA_TTABLE);
    memset(payload, 0, sizeof(payload));
    if (type->size > sizeof(payload)) {
        return luaL_error(L, "%s: its type is larger than a payload holds", type->lua);
    }
    if (!encode(L, 1, type, payload, stage ? -1 : 0, SKIES_EFFECT_NO_SUB, &p)) {
        return luaL_error(L, "%s", p.text);
    }
    lua_settop(L, 1);
    push_meta(L, stage ? TAG_STAGE_COMMAND : TAG_COMMAND, index);
    lua_setmetatable(L, 1);
    return 1;
}

static int make_record(lua_State *L) {
    uint8_t payload[SKIES_EFFECT_RECORD_SIZE] = {0};
    Problem p;
    luaL_checktype(L, 1, LUA_TTABLE);
    if (!encode(L, 1, skies_effect_record(), payload, -1, SKIES_EFFECT_NO_SUB, &p)) {
        return luaL_error(L, "%s", p.text);
    }
    lua_settop(L, 1);
    push_meta(L, TAG_RECORD, 0);
    lua_setmetatable(L, 1);
    return 1;
}

static int make_bits(lua_State *L) {
    lua_Integer bits = luaL_checkinteger(L, 1);
    if (bits < 0 || bits > 0xFFFFFFFFLL) {
        return luaL_error(L, "bits(%I) is not a 32-bit word", bits);
    }
    lua_createtable(L, 0, 1);
    lua_pushinteger(L, bits);
    lua_setfield(L, -2, "bits");
    push_meta(L, TAG_BITS, 0);
    lua_setmetatable(L, -2);
    return 1;
}

/* move(n), enemy_move(n), system(n): upvalue 1 the kind. action(kind). */
static int make_key(lua_State *L) {
    int kind;
    lua_Integer sub = SKIES_EFFECT_NO_SUB;
    if (lua_isnone(L, lua_upvalueindex(1))) {
        lua_Integer k = luaL_checkinteger(L, 1);
        if (k < -0x8000 || k > 0x7FFF) {
            return luaL_error(L, "action(%I) is not a 16-bit kind", k);
        }
        if (skies_effect_kind_has_sub((int)k)) {
            return luaL_error(L, "kind %d picks its scenes by sub: use %s(n)", (int)k,
                              k == 0x18 ? "move" : k == 0x1D ? "enemy_move" : "system");
        }
        kind = (int)k;
    } else {
        kind = (int)lua_tointeger(L, lua_upvalueindex(1));
        sub = luaL_checkinteger(L, 1);
        if (sub < -0x8000 || sub > 0x7FFF) {
            return luaL_error(L, "%I is not a 16-bit sub", sub);
        }
    }
    lua_createtable(L, 0, 2);
    lua_pushinteger(L, kind);
    lua_setfield(L, -2, "kind");
    if (sub != SKIES_EFFECT_NO_SUB) {
        lua_pushinteger(L, sub);
        lua_setfield(L, -2, "sub");
    }
    push_meta(L, TAG_KEY, 0);
    lua_setmetatable(L, -2);
    return 1;
}

/* The function scene(key) and entry(key) return: upvalue 1 the key, 2 the tag. */
static int make_group(lua_State *L) {
    int tag = (int)lua_tointeger(L, lua_upvalueindex(2));
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_settop(L, 1);
    lua_pushvalue(L, lua_upvalueindex(1));
    lua_setfield(L, 1, "key");
    push_meta(L, tag, 0);
    lua_setmetatable(L, 1);
    return 1;
}

static int make_scene(lua_State *L) {
    if (tag_of(L, 1, NULL) != TAG_KEY) {
        return luaL_error(L, "scene takes a key: move(n), enemy_move(n), system(n) or action(kind)");
    }
    lua_settop(L, 1);
    lua_pushinteger(L, TAG_SCENE);
    lua_pushcclosure(L, make_group, 2);
    return 1;
}

static int make_entry(lua_State *L) {
    lua_Integer key = luaL_checkinteger(L, 1);
    if (key < -0x80000000LL || key > 0x7FFFFFFF) {
        return luaL_error(L, "entry(%I): a key is a 32-bit number", key);
    }
    lua_settop(L, 1);
    lua_pushinteger(L, TAG_ENTRY);
    lua_pushcclosure(L, make_group, 2);
    return 1;
}

/* effects { }, actions { }, stage { }: upvalue 1 the tag. */
static int make_file(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_settop(L, 1);
    push_meta(L, (int)lua_tointeger(L, lua_upvalueindex(1)), 0);
    lua_setmetatable(L, 1);
    return 1;
}

void skies_effect_lua_install(lua_State *L) {
    static const struct {
        const char *name;
        int kind;
    } keys[] = {{"move", 0x18}, {"enemy_move", 0x1D}, {"system", 0x1E}};
    static const struct {
        const char *name;
        int tag;
    } files[] = {{"effects", TAG_COMMANDS}, {"actions", TAG_ACTIONS}, {"stage", TAG_STAGE}};
    SkiesScriptConstant constants[16];
    const SkiesEffectConstant *bits;
    int n = skies_effect_control_bits(&bits);

    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, META_REGISTRY);
    for (int stage = 0; stage < 2; stage++) {
        for (int i = 0; i < skies_effect_type_count(stage); i++) {
            lua_pushinteger(L, i);
            lua_pushboolean(L, stage);
            lua_pushcclosure(L, make_command, 2);
            lua_setglobal(L, skies_effect_type(stage, i)->lua);
        }
    }
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        lua_pushinteger(L, keys[i].kind);
        lua_pushcclosure(L, make_key, 1);
        lua_setglobal(L, keys[i].name);
    }
    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        lua_pushinteger(L, files[i].tag);
        lua_pushcclosure(L, make_file, 1);
        lua_setglobal(L, files[i].name);
    }
    lua_pushcfunction(L, make_key);
    lua_setglobal(L, "action");
    lua_pushcfunction(L, make_scene);
    lua_setglobal(L, "scene");
    lua_pushcfunction(L, make_entry);
    lua_setglobal(L, "entry");
    lua_pushcfunction(L, make_record);
    lua_setglobal(L, "record");
    lua_pushcfunction(L, make_bits);
    lua_setglobal(L, "bits");
    for (int i = 0; i < n && i < 16; i++) {
        constants[i].name = bits[i].name;
        constants[i].value = bits[i].value;
    }
    skies_script_set_constants(L, "control", constants, n < 16 ? n : 16);
}

/* ---- Writing ------------------------------------------------------------------- */

typedef struct Text {
    char *data;
    size_t length, capacity;
    size_t line_start;
} Text;

static void put(Text *text, const char *format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;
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
            for (int i = 0; i < needed; i++) {
                if (text->data[text->length + (size_t)i] == '\n') {
                    text->line_start = text->length + (size_t)i + 1;
                }
            }
            text->length += (size_t)needed;
            return;
        }
        text->capacity = text->capacity * 2 + (size_t)needed + 64;
        text->data = realloc(text->data, text->capacity);
        if (text->data == NULL) {
            abort();
        }
    }
}

/* Puts `item` after a separator, starting a new line at `indent` when the line is full. */
static void put_item(Text *text, int *first, int indent, const char *item) {
    size_t column = text->length - text->line_start;
    if (!*first) {
        if (column + 2 + strlen(item) > LINE_WIDTH) {
            put(text, ",\n%*s", indent, "");
        } else {
            put(text, ", ");
        }
    }
    put(text, "%s", item);
    *first = 0;
}

static int reads_back(const char *text, uint32_t bits) {
    float back = (float)strtod(text, NULL);
    uint32_t check;
    memcpy(&check, &back, sizeof(check));
    return check == bits;
}

/* An f32 as the shortest decimal that reads back to the same bits, with a point or an
 * exponent so that Lua reads a float; bits(0x...) for a word that is not an ordinary
 * float (infinity, NaN, a denormal). */
static void format_float(uint32_t bits, char *out, size_t size) {
    float value;
    unsigned exponent = bits >> 23 & 0xFF;
    memcpy(&value, &bits, sizeof(value));
    if (exponent == 0xFF || (exponent == 0 && (bits & 0x7FFFFF) != 0)) {
        snprintf(out, size, "bits(0x%08X)", bits);
        return;
    }
    if (value == 0.0f || (fabsf(value) >= 1e-4f && fabsf(value) < 1e9f)) {
        for (int decimals = 1; decimals <= 14; decimals++) {
            size_t n;
            snprintf(out, size, "%.*f", decimals, (double)value);
            if (!reads_back(out, bits)) {
                continue;
            }
            n = strlen(out);
            while (n > 2 && out[n - 1] == '0' && out[n - 2] != '.') {
                out[--n] = 0;
            }
            return;
        }
    }
    for (int digits = 1; digits <= 9; digits++) {
        snprintf(out, size, "%.*g", digits, (double)value);
        if (reads_back(out, bits)) {
            break;
        }
    }
    if (!reads_back(out, bits)) {
        snprintf(out, size, "bits(0x%08X)", bits);
    } else if (strpbrk(out, ".e") == NULL) {
        strncat(out, ".0", size - strlen(out) - 1);
    }
}

static void format_element(const SkiesEffectField *field, int64_t value, char *out, size_t size) {
    const SkiesEffectConstant *bits;
    int n;
    if (field->type == SKIES_EFFECT_F32) {
        format_float((uint32_t)value, out, size);
    } else if (field->flags & SKIES_EFFECT_CONTROL) {
        uint64_t rest = (uint64_t)value;
        size_t length = 0;
        out[0] = 0;
        n = skies_effect_control_bits(&bits);
        for (int i = 0; i < n; i++) {
            if ((rest & (uint64_t)bits[i].value) == (uint64_t)bits[i].value && bits[i].value != 0) {
                length += (size_t)snprintf(out + length, size - length, "%scontrol.%s", length ? " | " : "", bits[i].name);
                rest &= ~(uint64_t)bits[i].value;
            }
        }
        if (rest != 0 || length == 0) {
            snprintf(out + length, size - length, "%s0x%llX", length ? " | " : "", (unsigned long long)rest);
        }
    } else if (field->flags & SKIES_EFFECT_HEX) {
        snprintf(out, size, value < 0 ? "-0x%llX" : "0x%llX", (unsigned long long)(value < 0 ? -value : value));
    } else {
        snprintf(out, size, "%lld", (long long)value);
    }
}

/* Whether element `k` of `field` is zero (both halves of a keyframe). */
static int element_zero(const uint8_t *payload, const SkiesEffectField *field, int k) {
    return skies_effect_get(payload, field, k, 0) == 0 &&
           (field->type != SKIES_EFFECT_KEYFRAME || skies_effect_get(payload, field, k, 1) == 0);
}

/* Puts "name = value" for a field after a separator (nothing when the field is zero); a
 * list wraps inside its braces. */
static void write_field(Text *text, int *first, int indent, const uint8_t *payload, const SkiesEffectField *field) {
    char item[160], a[48], b[48];
    int last = -1, inner = 1;
    for (int k = 0; k < field->count; k++) {
        if (!element_zero(payload, field, k)) {
            last = k;
        }
    }
    if (last < 0) {
        return;
    }
    if (field->count == 1 && field->type != SKIES_EFFECT_KEYFRAME) {
        format_element(field, skies_effect_get(payload, field, 0, 0), a, sizeof(a));
        snprintf(item, sizeof(item), "%s = %s", field->name, a);
        put_item(text, first, indent, item);
        return;
    }
    snprintf(item, sizeof(item), "%s = {", field->name);
    put_item(text, first, indent, item);
    for (int k = 0; k <= last; k++) {
        format_element(field, skies_effect_get(payload, field, k, 0), a, sizeof(a));
        if (field->type == SKIES_EFFECT_KEYFRAME) {
            format_element(field, skies_effect_get(payload, field, k, 1), b, sizeof(b));
            snprintf(item, sizeof(item), "{%s, %s}", a, b);
        } else {
            snprintf(item, sizeof(item), "%s", a);
        }
        if (k == last) {
            strncat(item, "}", sizeof(item) - strlen(item) - 1);
        }
        put_item(text, &inner, indent + 2, item);
    }
}

/* `lua { fields }` at `indent`: every field that is not zero, but kind (the scene's) and
 * sub when the scene gives it. */
static void put_payload(Text *text, int indent, const SkiesEffectType *type, const uint8_t *payload, int scene) {
    int first = 1, kind = 0, sub = SKIES_EFFECT_NO_SUB;
    size_t before;
    if (scene) {
        skies_effect_scene_key(payload, &kind, &sub);
    }
    put(text, "%*s%s { ", indent, "", type->lua);
    before = text->length;
    for (int i = 0; i < type->fields; i++) {
        const SkiesEffectField *field = skies_effect_field(type, i);
        if (scene && (strcmp(field->name, "kind") == 0 || (sub != SKIES_EFFECT_NO_SUB && strcmp(field->name, "sub") == 0))) {
            continue;
        }
        write_field(text, &first, indent + 4, payload, field);
    }
    if (text->length == before) {
        text->length--; /* "upsmoke {}" */
        put(text, "},\n");
    } else {
        put(text, " },\n");
    }
}

static void put_key(Text *text, int kind, int sub) {
    switch (kind) {
    case 0x18:
        put(text, "move(%d)", sub);
        break;
    case 0x1D:
        put(text, "enemy_move(%d)", sub);
        break;
    case 0x1E:
        put(text, "system(%d)", sub);
        break;
    default:
        put(text, kind < 0 ? "action(%d)" : "action(0x%02X)", kind);
        break;
    }
}

static void put_bytes(Text *text, const char *name, const uint8_t *bytes, uint32_t count, int indent) {
    int first = 1;
    put(text, "%*s%s = { ", indent, "", name);
    for (uint32_t k = 0; k < count; k++) {
        char item[8];
        snprintf(item, sizeof(item), "%u", bytes[k]);
        put_item(text, &first, indent + 4, item);
    }
    put(text, " },\n");
}

char *skies_effect_to_lua(const SkiesEffectFile *file, const char *relative, const char *disc_path, char *error,
                          size_t error_size) {
    Text text = {NULL, 0, 0, 0};
    const char *slash = strchr(relative, '/');
    static const char *const what[] = {"", "effect scenes", "action records", "stage"};
    (void)error;
    (void)error_size;
    if (file->format < SKIES_EFFECT_COMMANDS || file->format > SKIES_EFFECT_STAGE) {
        snprintf(error, error_size, "not an effect file");
        return NULL;
    }
    put(&text,
        "-- The %s of %s on your disc, converted to Lua by --extract-scripts (converter %d).\n"
        "-- Edit a copy in a mod folder, not this file: a new extraction replaces it. The fields\n"
        "-- are config/effect_commands.json's; a field left out is zero (docs/modding/effect-api.md).\n",
        what[file->format], disc_path, SKIES_EFFECT_CONVERTER_VERSION);
    put(&text, "return %s {\n", file->format == SKIES_EFFECT_COMMANDS ? "effects"
                                : file->format == SKIES_EFFECT_ACTIONS ? "actions"
                                                                       : "stage");
    if (slash != NULL && strchr(slash + 1, '/') == NULL) {
        put(&text, "  source = { file = files.%.*s.%s, fingerprint = 0x%016llX },\n", (int)(slash - relative), relative,
            slash + 1, (unsigned long long)skies_effect_fingerprint(file));
    } else {
        put(&text, "  source = { fingerprint = 0x%016llX },\n", (unsigned long long)skies_effect_fingerprint(file));
    }
    if (file->format == SKIES_EFFECT_COMMANDS) {
        int i = 0;
        while (i < file->count) {
            int kind, sub, k2, s2, j = i;
            skies_effect_scene_key(file->items[i].bytes, &kind, &sub);
            put(&text, "\n  scene(");
            put_key(&text, kind, sub);
            put(&text, ") {\n");
            for (; j < file->count; j++) {
                skies_effect_scene_key(file->items[j].bytes, &k2, &s2);
                if (k2 != kind || s2 != sub) {
                    break;
                }
                put_payload(&text, 4, skies_effect_type(0, file->items[j].type), file->items[j].bytes, 1);
            }
            put(&text, "  },\n");
            i = j;
        }
    } else if (file->format == SKIES_EFFECT_ACTIONS) {
        for (int i = 0; i < file->count; i++) {
            put_payload(&text, 2, skies_effect_record(), file->items[i].bytes, 0);
        }
    } else {
        for (int e = 0; e < file->entries; e++) {
            const SkiesEffectEntry *entry = &file->entry[e];
            uint32_t board = e == 0 && entry->tail_size >= SKIES_EFFECT_BOARD_SIZE ? SKIES_EFFECT_BOARD_SIZE : 0;
            put(&text, "\n  entry(%d) {\n", (int)entry->key);
            for (int i = 0; i < entry->count; i++) {
                put_payload(&text, 4, skies_effect_type(1, entry->items[i].type), entry->items[i].bytes, 0);
            }
            if (board) {
                put(&text, "    board = {  -- the battle board's cells, a row a line\n");
                for (int row = 0; row < 9; row++) {
                    put(&text, "      {");
                    for (int col = 0; col < 9; col++) {
                        put(&text, "%s%u", col ? ", " : " ", entry->tail[row * 9 + col]);
                    }
                    put(&text, " },\n");
                }
                put(&text, "    },\n");
            }
            if (entry->tail_size > board) {
                put_bytes(&text, "tail", entry->tail + board, entry->tail_size - board, 4);
            }
            if (entry->trim) {
                put(&text, "    trim = %u,  -- the disc's entry ends %u bytes into its last command (bytes no reader takes)\n",
                    entry->trim, entry->trim);
            }
            put(&text, "  },\n");
        }
    }
    put(&text, "}\n");
    return text.data;
}

/* ---- Compiling ----------------------------------------------------------------- */

typedef struct Reader {
    lua_State *L;
    const char *name;
    char *error;
    size_t error_size;
} Reader;

static int fail(Reader *r, const char *format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;
static int fail(Reader *r, const char *format, ...) {
    char message[400];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    snprintf(r->error, r->error_size, "%s: %s", r->name, message);
    return 0;
}

/* The payload of the constructor's table at the top of the stack, which must carry `tag`. */
static int read_payload(Reader *r, int tag, int kind, int sub, SkiesEffectItem *item, const char *where) {
    lua_State *L = r->L;
    int type = 0;
    const SkiesEffectType *t;
    Problem p;
    if (tag_of(L, -1, &type) != tag) {
        return fail(r, "%s is not a %s", where,
                    tag == TAG_COMMAND ? "command (upsmoke { ... })"
                    : tag == TAG_STAGE_COMMAND ? "stage command (model_record { ... })"
                                               : "record { ... }");
    }
    t = type_of(tag, type);
    if (t == NULL) {
        return fail(r, "%s has no type", where);
    }
    item->type = tag == TAG_RECORD ? -1 : type;
    item->bytes = calloc(1, t->size);
    if (item->bytes == NULL) {
        return fail(r, "out of memory");
    }
    if (!encode(L, -1, t, item->bytes, kind, sub, &p)) {
        return fail(r, "%s: %s", where, p.text);
    }
    return 1;
}

/* Grows `items` to hold `count`. */
static int reserve(SkiesEffectItem **items, int *capacity, int count) {
    if (count <= *capacity) {
        return 1;
    }
    {
        int grown = *capacity ? *capacity * 2 : 16;
        SkiesEffectItem *more;
        while (grown < count) {
            grown *= 2;
        }
        more = realloc(*items, (size_t)grown * sizeof(**items));
        if (more == NULL) {
            return 0;
        }
        memset(more + *capacity, 0, (size_t)(grown - *capacity) * sizeof(**items));
        *items = more;
        *capacity = grown;
    }
    return 1;
}

/* Checks that the table at `index` holds only the list and the names in `allowed`. */
static int only_names(Reader *r, int index, const char *const *allowed, const char *what) {
    lua_State *L = r->L;
    index = lua_absindex(L, index);
    lua_pushnil(L);
    while (lua_next(L, index) != 0) {
        lua_pop(L, 1);
        if (lua_type(L, -1) == LUA_TSTRING) {
            const char *name = lua_tostring(L, -1);
            int ok = 0;
            for (int k = 0; allowed[k] != NULL; k++) {
                ok |= strcmp(allowed[k], name) == 0;
            }
            if (!ok) {
                lua_pop(L, 1);
                return fail(r, "%s has no field '%s'", what, name);
            }
        } else if (!lua_isinteger(L, -1) || lua_tointeger(L, -1) < 1 ||
                   lua_tointeger(L, -1) > (lua_Integer)lua_rawlen(L, index)) {
            lua_pop(L, 1);
            return fail(r, "%s holds a value that is neither a named field nor in its list", what);
        }
    }
    return 1;
}

static int read_scenes(Reader *r, SkiesEffectFile *out) {
    lua_State *L = r->L;
    lua_Integer n = (lua_Integer)lua_rawlen(L, -1);
    int capacity = 0;
    for (lua_Integer s = 1; s <= n; s++) {
        int kind, sub = SKIES_EFFECT_NO_SUB;
        lua_Integer m;
        static const char *const allowed[] = {"key", NULL};
        char where[96];
        lua_rawgeti(L, -1, s);
        if (tag_of(L, -1, NULL) != TAG_SCENE) {
            return fail(r, "item %lld of effects { } is not a scene(key) { ... }", (long long)s);
        }
        snprintf(where, sizeof(where), "scene %lld", (long long)s);
        if (!only_names(r, -1, allowed, where)) {
            return 0;
        }
        lua_getfield(L, -1, "key");
        if (tag_of(L, -1, NULL) != TAG_KEY) {
            return fail(r, "scene %lld has no key", (long long)s);
        }
        lua_getfield(L, -1, "kind");
        kind = (int)lua_tointeger(L, -1);
        lua_getfield(L, -2, "sub");
        if (lua_isinteger(L, -1)) {
            sub = (int)lua_tointeger(L, -1);
        }
        lua_pop(L, 3);
        m = (lua_Integer)lua_rawlen(L, -1);
        for (lua_Integer c = 1; c <= m; c++) {
            if (!reserve(&out->items, &capacity, out->count + 1)) {
                return fail(r, "out of memory");
            }
            lua_rawgeti(L, -1, c);
            snprintf(where, sizeof(where), "scene %lld, command %lld", (long long)s, (long long)c);
            if (!read_payload(r, TAG_COMMAND, kind, sub, &out->items[out->count++], where)) {
                return 0;
            }
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    return 1;
}

static int read_records(Reader *r, SkiesEffectFile *out) {
    lua_State *L = r->L;
    lua_Integer n = (lua_Integer)lua_rawlen(L, -1);
    int capacity = 0;
    for (lua_Integer i = 1; i <= n; i++) {
        char where[64];
        if (!reserve(&out->items, &capacity, out->count + 1)) {
            return fail(r, "out of memory");
        }
        lua_rawgeti(L, -1, i);
        snprintf(where, sizeof(where), "record %lld", (long long)i);
        if (!read_payload(r, TAG_RECORD, -1, SKIES_EFFECT_NO_SUB, &out->items[out->count++], where)) {
            return 0;
        }
        lua_pop(L, 1);
    }
    return 1;
}

/* Appends the integers 0..255 of the list at the top of the stack to `bytes`. */
static int read_byte_list(Reader *r, uint8_t **bytes, uint32_t *size, lua_Integer expect, const char *what) {
    lua_State *L = r->L;
    lua_Integer n;
    if (!lua_istable(L, -1)) {
        return fail(r, "%s must be a list of numbers from 0 to 255", what);
    }
    n = (lua_Integer)lua_rawlen(L, -1);
    if (expect >= 0 && n != expect) {
        return fail(r, "%s has %lld values, not %lld", what, (long long)n, (long long)expect);
    }
    if (n > 0x10000) {
        return fail(r, "%s is longer than 65536", what);
    }
    {
        uint8_t *more = realloc(*bytes, *size + (size_t)n + 1);
        if (more == NULL) {
            return fail(r, "out of memory");
        }
        *bytes = more;
    }
    for (lua_Integer k = 1; k <= n; k++) {
        lua_rawgeti(L, -1, k);
        if (!lua_isinteger(L, -1) || lua_tointeger(L, -1) < 0 || lua_tointeger(L, -1) > 255) {
            lua_pop(L, 1);
            return fail(r, "%s[%lld] must be a number from 0 to 255", what, (long long)k);
        }
        (*bytes)[(*size)++] = (uint8_t)lua_tointeger(L, -1);
        lua_pop(L, 1);
    }
    return 1;
}

static int read_entries(Reader *r, SkiesEffectFile *out) {
    lua_State *L = r->L;
    lua_Integer n = (lua_Integer)lua_rawlen(L, -1);
    static const char *const allowed[] = {"key", "board", "tail", "trim", NULL};
    if (n > 0x7FFF) {
        return fail(r, "more than 32767 entries");
    }
    out->entry = calloc(n ? (size_t)n : 1, sizeof(*out->entry));
    if (out->entry == NULL) {
        return fail(r, "out of memory");
    }
    for (lua_Integer e = 1; e <= n; e++) {
        SkiesEffectEntry *entry = &out->entry[e - 1];
        int capacity = 0;
        lua_Integer m;
        char where[96];
        out->entries = (int)e;
        lua_rawgeti(L, -1, e);
        if (tag_of(L, -1, NULL) != TAG_ENTRY) {
            return fail(r, "item %lld of stage { } is not an entry(key) { ... }", (long long)e);
        }
        snprintf(where, sizeof(where), "entry %lld", (long long)e);
        if (!only_names(r, -1, allowed, where)) {
            return 0;
        }
        lua_getfield(L, -1, "key");
        entry->key = (int32_t)lua_tointeger(L, -1);
        lua_pop(L, 1);
        m = (lua_Integer)lua_rawlen(L, -1);
        for (lua_Integer c = 1; c <= m; c++) {
            if (!reserve(&entry->items, &capacity, entry->count + 1)) {
                return fail(r, "out of memory");
            }
            lua_rawgeti(L, -1, c);
            snprintf(where, sizeof(where), "entry %lld, command %lld", (long long)e, (long long)c);
            if (!read_payload(r, TAG_STAGE_COMMAND, -1, SKIES_EFFECT_NO_SUB, &entry->items[entry->count++], where)) {
                return 0;
            }
            lua_pop(L, 1);
        }
        if (lua_getfield(L, -1, "board") != LUA_TNIL) {
            lua_Integer rows = lua_istable(L, -1) ? (lua_Integer)lua_rawlen(L, -1) : -1;
            if (rows != 9) {
                return fail(r, "entry %lld: board must be nine rows of nine numbers", (long long)e);
            }
            for (lua_Integer row = 1; row <= 9; row++) {
                char what[64];
                lua_rawgeti(L, -1, row);
                snprintf(what, sizeof(what), "entry %lld: board row %lld", (long long)e, (long long)row);
                if (!read_byte_list(r, &entry->tail, &entry->tail_size, 9, what)) {
                    return 0;
                }
                lua_pop(L, 1);
            }
        }
        lua_pop(L, 1);
        if (lua_getfield(L, -1, "tail") != LUA_TNIL) {
            snprintf(where, sizeof(where), "entry %lld: tail", (long long)e);
            if (!read_byte_list(r, &entry->tail, &entry->tail_size, -1, where)) {
                return 0;
            }
        }
        lua_pop(L, 1);
        if (lua_getfield(L, -1, "trim") != LUA_TNIL) {
            if (!lua_isinteger(L, -1) || lua_tointeger(L, -1) < 0 || lua_tointeger(L, -1) > 0x100) {
                return fail(r, "entry %lld: trim must be a small whole number", (long long)e);
            }
            entry->trim = (uint32_t)lua_tointeger(L, -1);
        }
        lua_pop(L, 2);
    }
    return 1;
}

int skies_effect_from_table(lua_State *L, const char *name, SkiesEffectFile *out, uint64_t *fingerprint, char *error,
                            size_t error_size) {
    Reader r = {L, name, error, error_size};
    int top = lua_gettop(L), tag, ok;
    static const char *const allowed[] = {"source", NULL};
    memset(out, 0, sizeof(*out));
    *fingerprint = 0;
    tag = tag_of(L, -1, NULL);
    if (tag != TAG_COMMANDS && tag != TAG_ACTIONS && tag != TAG_STAGE) {
        return fail(&r, "an effect file returns effects { ... }, actions { ... } or stage { ... }");
    }
    out->format = tag == TAG_COMMANDS ? SKIES_EFFECT_COMMANDS : tag == TAG_ACTIONS ? SKIES_EFFECT_ACTIONS : SKIES_EFFECT_STAGE;
    if (!only_names(&r, -1, allowed, tag == TAG_COMMANDS ? "effects { }" : tag == TAG_ACTIONS ? "actions { }" : "stage { }")) {
        lua_settop(L, top);
        return 0;
    }
    if (lua_getfield(L, -1, "source") == LUA_TTABLE) {
        if (lua_getfield(L, -1, "fingerprint") == LUA_TNUMBER && lua_isinteger(L, -1)) {
            *fingerprint = (uint64_t)lua_tointeger(L, -1);
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    ok = tag == TAG_COMMANDS ? read_scenes(&r, out) : tag == TAG_ACTIONS ? read_records(&r, out) : read_entries(&r, out);
    lua_settop(L, top);
    if (!ok) {
        skies_effect_free(out);
    }
    return ok;
}

int skies_effect_from_lua(lua_State *L, const char *text, size_t length, const char *name, SkiesEffectFile *out,
                          uint64_t *fingerprint, char *error, size_t error_size) {
    Reader r = {L, name, error, error_size};
    int top = lua_gettop(L), ok;
    memset(out, 0, sizeof(*out));
    *fingerprint = 0;
    if (!skies_script_compile(L, text, length, name)) {
        return fail(&r, "does not compile (the log has the error)");
    }
    if (!skies_script_call(L, 0, 1)) {
        snprintf(error, error_size, "%s", lua_tostring(L, -1));
        lua_settop(L, top);
        return 0;
    }
    ok = skies_effect_from_table(L, name, out, fingerprint, error, error_size);
    lua_settop(L, top);
    return ok;
}
