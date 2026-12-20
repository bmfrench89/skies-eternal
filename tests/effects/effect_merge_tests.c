/*
 * Tests of a mod's effect patches (fork; src/features/effects/effect_merge.h,
 * docs/new-moves.md part 1), on made-up tables only. tools/checks.sh builds and runs them
 * under the units-only preset:
 *
 *     cmake --build --preset units-only --target effect_merge_tests
 *     build/units-only/effect_merge_tests
 */

#include "effect_files.h"
#include "effect_lua.h"
#include "effect_merge.h"
#include "effect_script.h"
#include "scripting.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition, ...)                                                                                          \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            failures++;                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                                \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static void quiet(int level, const char *message) {
    (void)level;
    (void)message;
}

/* The value of field `name` of `item` (a command of the table, or a record). */
static long long field(const SkiesEffectFile *file, int index, const char *name) {
    const SkiesEffectItem *item = &file->items[index];
    const SkiesEffectType *type = item->type < 0 ? skies_effect_record() : skies_effect_type(0, item->type);
    for (int i = 0; i < type->fields; i++) {
        const SkiesEffectField *f = skies_effect_field(type, i);
        if (strcmp(f->name, name) == 0) {
            return (long long)skies_effect_get(item->bytes, f, 0, 0);
        }
    }
    return -999999;
}

/* The items' keys and one field, as text: "5:-:1 18:40:2 ..." (kind:sub:value). */
static void describe(const SkiesEffectFile *file, const char *name, char *out, size_t size) {
    size_t n = 0;
    out[0] = 0;
    for (int i = 0; i < file->count && n < size; i++) {
        int kind, sub;
        if (file->format == SKIES_EFFECT_COMMANDS) {
            skies_effect_scene_key(file->items[i].bytes, &kind, &sub);
        } else {
            kind = (int)field(file, i, "action");
            sub = skies_effect_kind_has_sub(kind) ? (int)field(file, i, "value") : SKIES_EFFECT_NO_SUB;
        }
        if (sub == SKIES_EFFECT_NO_SUB) {
            n += (size_t)snprintf(out + n, size - n, "%s%x:-:%lld", i ? " " : "", kind, field(file, i, name));
        } else {
            n += (size_t)snprintf(out + n, size - n, "%s%x:%d:%lld", i ? " " : "", kind, sub, field(file, i, name));
        }
    }
}

static int read_base(lua_State *L, const char *source, SkiesEffectFile *file) {
    char error[400];
    uint64_t fingerprint;
    int ok = skies_effect_from_lua(L, source, strlen(source), "base.lua", file, &fingerprint, error, sizeof(error));
    CHECK(ok, "the made-up file does not read: %s", error);
    return ok;
}

static int read_patch(lua_State *L, const char *source, SkiesEffectFile *file, int *patch, char *target,
                      size_t target_size, char *error, size_t error_size) {
    return skies_effect_mod_file_from_lua(L, source, strlen(source), "patch.lua", file, patch, target, target_size,
                                          error, error_size);
}

/* Builds `file`, reads the build back and checks it is the same file. */
static void check_builds(const SkiesEffectFile *file, const char *what) {
    char error[400];
    size_t length = 0;
    uint8_t *built = skies_effect_build(file, &length, error, sizeof(error));
    SkiesEffectFile back;
    CHECK(built != NULL, "%s does not build: %s", what, error);
    if (built == NULL) {
        return;
    }
    CHECK(skies_effect_parse(file->format, built, length, &back, error, sizeof(error)), "%s: the build does not read: %s",
          what, error);
    CHECK(skies_effect_fingerprint(&back) == skies_effect_fingerprint(file), "%s: the build reads back differently",
          what);
    skies_effect_free(&back);
    free(built);
}

static void test_scenes(lua_State *L) {
    SkiesEffectFile base, patch;
    int is_patch, replaced, added;
    char target[64], error[400], text[512];
    if (!read_base(L, "return effects {\n"
                      "  scene(action(0x05)) { upsmoke { start_frame = 1 } },\n"
                      "  scene(move(40)) { upsmoke { start_frame = 2 }, upsmoke { start_frame = 3 } },\n"
                      "  scene(move(41)) { upsmoke { start_frame = 4 } },\n"
                      "  scene(move(40)) { upsmoke { start_frame = 5 } },\n"
                      "}",
                   &base)) {
        return;
    }
    CHECK(read_patch(L,
                     "local moons = {}\n"
                     "for i = 1, 2 do moons[#moons + 1] = upsmoke { start_frame = 59 + i } end\n"
                     "return effects {\n"
                     "  patch = files.bchara.ma0010_std,\n"
                     "  scene(move(40)) { upsmoke { start_frame = 20 } },\n"
                     "  scene(move(62))(moons),\n"
                     "}",
                     &patch, &is_patch, target, sizeof(target), error, sizeof(error)),
          "the patch does not read: %s", error);
    CHECK(is_patch && strcmp(target, "bchara/ma0010_std") == 0, "the patch names '%s' (patch %d)", target, is_patch);
    CHECK(skies_effect_merge(&base, &patch, &replaced, &added, error, sizeof(error)), "the merge failed: %s", error);
    CHECK(replaced == 1 && added == 1, "replaced %d and added %d scenes, not 1 and 1", replaced, added);
    /* move(40)'s two runs go; the patch's stands where the first stood; move(62) goes last. */
    describe(&base, "start_frame", text, sizeof(text));
    CHECK(strcmp(text, "5:-:1 18:40:20 18:41:4 18:62:60 18:62:61") == 0, "merged: %s", text);
    check_builds(&base, "the merged table");
    skies_effect_free(&patch);
    skies_effect_free(&base);
}

static void test_records(lua_State *L) {
    SkiesEffectFile base, patch;
    int is_patch, replaced, added;
    char target[64], error[400], text[512];
    if (!read_base(L, "return actions {\n"
                      "  record { action = 0x05, motion = 1 },\n"
                      "  record { action = 0x18, value = 40, motion = 2 },\n"
                      "  record { action = 0x18, value = 41, motion = 3 },\n"
                      "}",
                   &base)) {
        return;
    }
    CHECK(read_patch(L,
                     "return actions { patch = files.bchara.ma001_std,\n"
                     "  record { action = 0x18, value = 62, motion = 9 },\n"
                     "  record { action = 0x05, motion = 7 } }",
                     &patch, &is_patch, target, sizeof(target), error, sizeof(error)),
          "the record patch does not read: %s", error);
    CHECK(is_patch && strcmp(target, "bchara/ma001_std") == 0, "the record patch names '%s'", target);
    CHECK(skies_effect_merge(&base, &patch, &replaced, &added, error, sizeof(error)), "the merge failed: %s", error);
    CHECK(replaced == 1 && added == 1, "replaced %d and added %d records, not 1 and 1", replaced, added);
    describe(&base, "motion", text, sizeof(text));
    CHECK(strcmp(text, "5:-:7 18:40:2 18:41:3 18:62:9") == 0, "merged: %s", text);
    check_builds(&base, "the merged records");
    skies_effect_free(&patch);
    skies_effect_free(&base);
}

static void expect_refused(lua_State *L, const char *source, const char *words) {
    SkiesEffectFile file;
    int is_patch;
    char target[64], error[400];
    int ok = read_patch(L, source, &file, &is_patch, target, sizeof(target), error, sizeof(error));
    CHECK(!ok && strstr(error, words) != NULL, "'%s' was not refused with '%s' (%s)", source, words,
          ok ? "it read" : error);
    if (ok) {
        skies_effect_free(&file);
    }
}

static void test_refusals(lua_State *L) {
    SkiesEffectFile base, patch;
    int is_patch, replaced, added;
    char target[64], error[400];

    expect_refused(L, "return effects { patch = 5 }", "patch names a file");
    expect_refused(L, "return effects { patch = files.bchara.ma0010_std, source = { fingerprint = 1 } }",
                   "a patch has no source");
    expect_refused(L, "return stage { patch = files.bchara.ma0010_std }", "a stage archive takes no patch");
    expect_refused(L, "return effects { patch = files.bchara.ma0010_std, scene(move(1)) { upsmoke { strat = 1 } } }",
                   "has no field 'strat'");
    expect_refused(L, "return effects { patch = files.bchara.no_such_std }", "no_such_std");

    /* A whole file is not a patch. */
    CHECK(read_patch(L, "return effects { scene(move(1)) { upsmoke { } } }", &patch, &is_patch, target, sizeof(target),
                     error, sizeof(error)),
          "a whole file does not read: %s", error);
    CHECK(!is_patch && target[0] == 0, "a whole file read as a patch of '%s'", target);
    skies_effect_free(&patch);

    /* A record patch on a command table is refused, and the table is left as it was. */
    if (read_base(L, "return effects { scene(move(40)) { upsmoke { start_frame = 2 } } }", &base)) {
        uint64_t before = skies_effect_fingerprint(&base);
        CHECK(read_patch(L, "return actions { patch = files.bchara.ma0010_std, record { action = 0x18, value = 40 } }",
                         &patch, &is_patch, target, sizeof(target), error, sizeof(error)),
              "the record patch does not read: %s", error);
        CHECK(!skies_effect_merge(&base, &patch, &replaced, &added, error, sizeof(error)) &&
                  strstr(error, "a command table") != NULL,
              "a record patch merged into a command table (%s)", error);
        CHECK(skies_effect_fingerprint(&base) == before, "a refused merge changed the table");
        skies_effect_free(&patch);
        skies_effect_free(&base);
    }
}

int main(void) {
    lua_State *L;
    skies_script_set_reporter(quiet);
    L = skies_effect_open();
    if (L == NULL) {
        printf("FAIL: Lua does not start\n");
        return 1;
    }
    skies_script_add_file_constant(L, "bchara/ma0010_std");
    skies_script_add_file_constant(L, "bchara/ma001_std");
    test_scenes(L);
    test_records(L);
    test_refusals(L);
    skies_script_close(L);
    if (failures) {
        printf("effect_merge_tests: %d failures\n", failures);
        return 1;
    }
    printf("effect_merge_tests: patches replace and add scenes and records in place, and bad patches are refused\n");
    return 0;
}
