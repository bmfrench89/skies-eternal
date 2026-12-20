/*
 * A mod's effect patch merged into a disc effect file (effect_merge.h; fork,
 * docs/new-moves.md part 1).
 */

#include "effect_merge.h"
#include "effect_lua.h"
#include "scripting.h"

#include "lua.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(char *error, size_t error_size, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(error, error_size, format, args);
    va_end(args);
    return 0;
}

/* An item's key: a command's scene key, or a record's action and (for the kinds with a sub)
 * its value at +0x0C. */
static void key_of(int format, const SkiesEffectItem *item, int *kind, int *sub) {
    if (format == SKIES_EFFECT_COMMANDS) {
        skies_effect_scene_key(item->bytes, kind, sub);
        return;
    }
    *kind = (int16_t)(item->bytes[0] << 8 | item->bytes[1]);
    *sub = skies_effect_kind_has_sub(*kind) ? (int16_t)(item->bytes[0x0C] << 8 | item->bytes[0x0D]) : SKIES_EFFECT_NO_SUB;
}

static size_t size_of(int format, const SkiesEffectItem *item) {
    return format == SKIES_EFFECT_COMMANDS ? skies_effect_type(0, item->type)->size : SKIES_EFFECT_RECORD_SIZE;
}

typedef struct Key {
    int kind, sub;
    int used; /* already put in the result */
} Key;

static int find_key(const Key *keys, int count, int kind, int sub) {
    for (int i = 0; i < count; i++) {
        if (keys[i].kind == kind && keys[i].sub == sub) {
            return i;
        }
    }
    return -1;
}

/* Appends copies of every item of `patch` with key `key` to `out`. */
static int put_patch_items(SkiesEffectItem *out, int *n, const SkiesEffectFile *patch, const Key *key) {
    for (int i = 0; i < patch->count; i++) {
        int kind, sub;
        size_t size;
        key_of(patch->format, &patch->items[i], &kind, &sub);
        if (kind != key->kind || sub != key->sub) {
            continue;
        }
        size = size_of(patch->format, &patch->items[i]);
        out[*n].type = patch->items[i].type;
        out[*n].bytes = malloc(size);
        if (out[*n].bytes == NULL) {
            return 0;
        }
        memcpy(out[*n].bytes, patch->items[i].bytes, size);
        (*n)++;
    }
    return 1;
}

int skies_effect_merge(SkiesEffectFile *base, const SkiesEffectFile *patch, int *replaced, int *added, char *error,
                       size_t error_size) {
    Key *keys;
    SkiesEffectItem *out;
    int key_count = 0, n = 0, i;

    *replaced = *added = 0;
    if (base->format != patch->format) {
        return fail(error, error_size, "the patch is %s and the file %s",
                    patch->format == SKIES_EFFECT_COMMANDS ? "effects { }" : "actions { }",
                    base->format == SKIES_EFFECT_COMMANDS   ? "a command table"
                    : base->format == SKIES_EFFECT_ACTIONS ? "an action record table"
                                                           : "a stage archive");
    }
    if (base->format != SKIES_EFFECT_COMMANDS && base->format != SKIES_EFFECT_ACTIONS) {
        return fail(error, error_size, "a stage archive takes no patch");
    }
    keys = calloc(patch->count ? (size_t)patch->count : 1, sizeof(*keys));
    out = calloc((size_t)base->count + (size_t)patch->count + 1, sizeof(*out));
    if (keys == NULL || out == NULL) {
        free(keys);
        free(out);
        return fail(error, error_size, "out of memory");
    }
    for (i = 0; i < patch->count; i++) {
        int kind, sub;
        key_of(patch->format, &patch->items[i], &kind, &sub);
        if (find_key(keys, key_count, kind, sub) < 0) {
            keys[key_count].kind = kind;
            keys[key_count].sub = sub;
            key_count++;
        }
    }
    /* The file's items in order; the first of a patched key brings the patch's in. */
    for (i = 0; i < base->count; i++) {
        int kind, sub, k;
        key_of(base->format, &base->items[i], &kind, &sub);
        k = find_key(keys, key_count, kind, sub);
        if (k < 0) {
            out[n++] = base->items[i];
            continue;
        }
        if (!keys[k].used) {
            keys[k].used = 1;
            (*replaced)++;
            if (!put_patch_items(out, &n, patch, &keys[k])) {
                goto out_of_memory;
            }
        }
    }
    for (int k = 0; k < key_count; k++) {
        if (!keys[k].used) {
            keys[k].used = 1;
            (*added)++;
            if (!put_patch_items(out, &n, patch, &keys[k])) {
                goto out_of_memory;
            }
        }
    }
    /* Only now is the file changed: free the items the patch took the place of. */
    for (i = 0; i < base->count; i++) {
        int kind, sub;
        key_of(base->format, &base->items[i], &kind, &sub);
        if (find_key(keys, key_count, kind, sub) >= 0) {
            free(base->items[i].bytes);
        }
    }
    free(base->items);
    base->items = out;
    base->count = n;
    free(keys);
    return 1;

out_of_memory:
    /* Free only the copies made here; the file's own items are still the file's. */
    for (i = 0; i < n; i++) {
        int owned = 0;
        for (int b = 0; b < base->count && !owned; b++) {
            owned = out[i].bytes == base->items[b].bytes;
        }
        if (!owned) {
            free(out[i].bytes);
        }
    }
    free(out);
    free(keys);
    *replaced = *added = 0;
    return fail(error, error_size, "out of memory");
}

int skies_effect_mod_file_from_lua(lua_State *L, const char *text, size_t length, const char *name,
                                   SkiesEffectFile *out, int *patch, char *target, size_t target_size, char *error,
                                   size_t error_size) {
    int top = lua_gettop(L), ok;
    uint64_t fingerprint;

    memset(out, 0, sizeof(*out));
    *patch = 0;
    if (target_size > 0) {
        target[0] = 0;
    }
    if (!skies_script_compile(L, text, length, name)) {
        return fail(error, error_size, "%s does not compile (the log has the error)", name);
    }
    if (!skies_script_call(L, 0, 1)) {
        fail(error, error_size, "%s", lua_tostring(L, -1));
        lua_settop(L, top);
        return 0;
    }
    /* `patch` is this reader's: taken off before the table goes to the converter's reader,
     * which knows only `source`. */
    if (lua_istable(L, -1)) {
        int type;
        lua_pushliteral(L, "patch");
        type = lua_rawget(L, -2);
        if (type != LUA_TNIL) {
            if (type != LUA_TSTRING) {
                lua_settop(L, top);
                return fail(error, error_size, "%s: patch names a file: patch = files.<folder>.<name>", name);
            }
            lua_pushliteral(L, "source");
            if (lua_rawget(L, -3) != LUA_TNIL) {
                lua_settop(L, top);
                return fail(error, error_size, "%s: a patch has no source (it is not a whole file)", name);
            }
            lua_pop(L, 1);
            *patch = 1;
            snprintf(target, target_size, "%s", lua_tostring(L, -1));
            lua_pushliteral(L, "patch");
            lua_pushnil(L);
            lua_rawset(L, -4);
        }
        lua_pop(L, 1);
    }
    ok = skies_effect_from_table(L, name, out, &fingerprint, error, error_size);
    lua_settop(L, top);
    if (ok && *patch && out->format == SKIES_EFFECT_STAGE) {
        skies_effect_free(out);
        return fail(error, error_size, "%s: a stage archive takes no patch", name);
    }
    return ok;
}
