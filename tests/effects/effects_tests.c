/*
 * Tests of the battle effect files and their Lua form (decision 0028,
 * docs/effect-scripts.md), on made-up tables only. tools/checks.sh builds and
 * runs them under the units-only preset:
 *
 *     cmake --build --preset units-only --target effects_tests
 *     build/units-only/effects_tests [-v]
 *
 * -v prints the Lua the writer writes for the made-up files.
 */

#include "effect_files.h"
#include "effect_lua.h"
#include "effect_script.h"
#include "scripting.h"

#include "lua.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int verbose;

#define CHECK(condition, ...)                                                                                          \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            failures++;                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                                \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static char last_report[2048];

static void quiet(int level, const char *message) {
    (void)level;
    snprintf(last_report, sizeof(last_report), "%s", message);
    if (verbose) {
        printf("  [report] %s\n", message);
    }
}

/* A small generator of our own, so every machine makes the same tables. */
static uint32_t seed = 12345;
static uint32_t next(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

/* A made-up payload of `type`: about half its fields zero, the rest anything their type
 * holds (floats any bit pattern: NaN, infinities and denormals included). */
static uint8_t *made_up_payload(const SkiesEffectType *type, int kind, int sub) {
    uint8_t *payload = calloc(1, type->size);
    for (int i = 0; i < type->fields; i++) {
        const SkiesEffectField *field = skies_effect_field(type, i);
        for (int k = 0; k < field->count; k++) {
            for (int half = 0; half < (field->type == SKIES_EFFECT_KEYFRAME ? 2 : 1); half++) {
                uint32_t value = next();
                if (next() % 2) {
                    continue;
                }
                if (next() % 4 == 0) {
                    value &= 0xFF;
                }
                skies_effect_set(payload, field, k, half, (int64_t)value);
            }
        }
    }
    if (kind >= 0) {
        payload[0] = (uint8_t)(kind >> 8), payload[1] = (uint8_t)kind;
        payload[4] = (uint8_t)(sub >> 8), payload[5] = (uint8_t)sub;
    }
    return payload;
}

/* Every command type once, in scenes of the four kinds of key. */
static void made_up_commands(SkiesEffectFile *file) {
    static const int keys[][2] = {{0x18, 3}, {0x18, 4}, {0x1D, 300}, {0x1E, 2}, {0x05, 0}, {0x05, 7}, {0x02, 0}};
    int n = skies_effect_type_count(0);
    memset(file, 0, sizeof(*file));
    file->format = SKIES_EFFECT_COMMANDS;
    file->count = n;
    file->items = calloc((size_t)n, sizeof(*file->items));
    for (int i = 0; i < n; i++) {
        const int *key = keys[i * 7 / n];
        file->items[i].type = i;
        file->items[i].bytes = made_up_payload(skies_effect_type(0, i), key[0], key[1]);
    }
}

static void made_up_actions(SkiesEffectFile *file) {
    memset(file, 0, sizeof(*file));
    file->format = SKIES_EFFECT_ACTIONS;
    file->count = 5;
    file->items = calloc(5, sizeof(*file->items));
    for (int i = 0; i < 5; i++) {
        file->items[i].type = -1;
        file->items[i].bytes = made_up_payload(skies_effect_record(), -1, 0);
    }
}

/* Two entries: every stage type, the board and the bytes after it; and a last UV_FLIPBOOK
 * the entry ends two bytes into. */
static void made_up_stage(SkiesEffectFile *file) {
    int n = skies_effect_type_count(1);
    int flipbook = skies_effect_find_stage(8);
    memset(file, 0, sizeof(*file));
    file->format = SKIES_EFFECT_STAGE;
    file->entries = 2;
    file->entry = calloc(2, sizeof(*file->entry));
    file->entry[0].key = 0;
    file->entry[0].count = n;
    file->entry[0].items = calloc((size_t)n, sizeof(SkiesEffectItem));
    for (int i = 0; i < n; i++) {
        file->entry[0].items[i].type = i;
        file->entry[0].items[i].bytes = made_up_payload(skies_effect_type(1, i), -1, 0);
    }
    file->entry[0].tail_size = SKIES_EFFECT_BOARD_SIZE + 6;
    file->entry[0].tail = calloc(1, file->entry[0].tail_size);
    for (uint32_t k = 0; k < file->entry[0].tail_size; k++) {
        file->entry[0].tail[k] = (uint8_t)(next() % 5);
    }
    file->entry[1].key = 7;
    file->entry[1].count = 2;
    file->entry[1].items = calloc(2, sizeof(SkiesEffectItem));
    file->entry[1].items[0].type = 0;
    file->entry[1].items[0].bytes = made_up_payload(skies_effect_type(1, 0), -1, 0);
    file->entry[1].items[1].type = flipbook;
    file->entry[1].items[1].bytes = made_up_payload(skies_effect_type(1, flipbook), -1, 0);
    {
        const SkiesEffectType *type = skies_effect_type(1, flipbook);
        file->entry[1].items[1].bytes[type->size - 1] = 0;
        file->entry[1].items[1].bytes[type->size - 2] = 0;
    }
    file->entry[1].trim = 2;
}

/* Writes, reads back and builds; checks the build is the same as the original's. */
static void round_trip(lua_State *L, const SkiesEffectFile *file, const char *relative) {
    char error[512];
    uint8_t *a, *b;
    size_t al = 0, bl = 0;
    SkiesEffectFile back;
    uint64_t fingerprint;
    char *text = skies_effect_to_lua(file, relative, "made up", error, sizeof(error));
    CHECK(text != NULL, "%s does not write: %s", relative, error);
    if (text == NULL) {
        return;
    }
    if (verbose) {
        printf("%s", text);
    }
    {
        /* No quoted text outside the comments. */
        const char *line = text;
        int quoted = 0;
        while (*line) {
            const char *end = strchr(line, '\n'), *comment = strstr(line, "--");
            if (end == NULL) {
                end = line + strlen(line);
            }
            if (comment == NULL || comment > end) {
                comment = end;
            }
            for (const char *p = line; p < comment; p++) {
                quoted |= *p == '"' || *p == '\'' || (*p == '[' && p[1] == '[');
            }
            line = *end ? end + 1 : end;
        }
        CHECK(!quoted, "%s: the Lua holds a quoted string", relative);
    }
    a = skies_effect_build(file, &al, error, sizeof(error));
    CHECK(a != NULL, "%s does not build: %s", relative, error);
    skies_script_add_file_constant(L, relative);
    if (!skies_effect_from_lua(L, text, strlen(text), relative, &back, &fingerprint, error, sizeof(error))) {
        CHECK(0, "%s does not read back: %s", relative, error);
        free(text);
        free(a);
        return;
    }
    CHECK(fingerprint == skies_effect_fingerprint(file), "%s: the fingerprint does not read back", relative);
    b = skies_effect_build(&back, &bl, error, sizeof(error));
    CHECK(b != NULL && al == bl && memcmp(a, b, al) == 0, "%s: the Lua builds to other bytes", relative);
    /* And the built bytes read back to the same build. */
    {
        SkiesEffectFile again;
        CHECK(skies_effect_parse(file->format, a, al, &again, error, sizeof(error)), "%s: the build does not read: %s",
              relative, error);
        CHECK(skies_effect_fingerprint(&again) == fingerprint, "%s: the build reads back differently", relative);
        CHECK(skies_effect_same_reads(file->format, a, al, b, bl, error, sizeof(error)), "%s: %s", relative, error);
        skies_effect_free(&again);
    }
    skies_effect_free(&back);
    free(text);
    free(a);
    free(b);
}

static void test_round_trips(lua_State *L) {
    SkiesEffectFile file;
    for (int pass = 0; pass < 20; pass++) {
        made_up_commands(&file);
        round_trip(L, &file, "bchara/made_up_std");
        skies_effect_free(&file);
        made_up_actions(&file);
        round_trip(L, &file, "bchara/made_up_records_std");
        skies_effect_free(&file);
        made_up_stage(&file);
        round_trip(L, &file, "battle/made_up_sst");
        skies_effect_free(&file);
        if (pass == 0) {
            verbose = 0;
        }
    }
}

/* What the game does not read may differ; what it reads may not. */
static void test_same_reads(void) {
    SkiesEffectFile file;
    uint8_t *a, *b;
    size_t al, bl;
    char where[256];

    made_up_commands(&file);
    a = skies_effect_build(&file, &al, where, sizeof(where));
    b = malloc(al);
    memcpy(b, a, al);
    /* The first payload whose size leaves a pad: garbage there is fine. */
    for (int i = 0; i < file.count; i++) {
        uint32_t size = skies_effect_type(0, file.items[i].type)->size;
        if (size % 8 != 0) {
            const uint8_t *entry = a + 0x10 + (size_t)i * 0x10;
            uint32_t offset = (uint32_t)entry[12] << 24 | (uint32_t)entry[13] << 16 | (uint32_t)entry[14] << 8 | entry[15];
            b[0x10 + offset + size] ^= 0x5A;
            break;
        }
    }
    CHECK(skies_effect_same_reads(SKIES_EFFECT_COMMANDS, a, al, b, bl = al, where, sizeof(where)),
          "a pad byte counted: %s", where);
    b[al - 1 - 4] ^= 1; /* inside the last payload, or its pad */
    b[0x10 + (size_t)(file.count + 1) * 0x10 + 3] ^= 1; /* inside the first payload */
    CHECK(!skies_effect_same_reads(SKIES_EFFECT_COMMANDS, a, al, b, bl, where, sizeof(where)),
          "a payload byte did not count");
    free(a);
    free(b);
    skies_effect_free(&file);

    made_up_actions(&file);
    a = skies_effect_build(&file, &al, where, sizeof(where));
    b = malloc(al);
    memcpy(b, a, al);
    b[5] = 0x80, b[13] = 0x12; /* the two stale words */
    CHECK(skies_effect_same_reads(SKIES_EFFECT_ACTIONS, a, al, b, al, where, sizeof(where)), "a stale word counted");
    b[0x10 + 0x18 + 0x11] ^= 1;
    CHECK(!skies_effect_same_reads(SKIES_EFFECT_ACTIONS, a, al, b, al, where, sizeof(where)), "a record byte did not");
    free(a);
    free(b);
    b = NULL;
    skies_effect_free(&file);

    /* A stage archive laid out otherwise (entries further apart, garbage between them,
     * stale record words) reads to the same build. */
    made_up_stage(&file);
    a = skies_effect_build(&file, &al, where, sizeof(where));
    {
        size_t spread = al + 0x100;
        SkiesEffectFile back;
        uint8_t *c = malloc(spread);
        memset(c, 0xCD, spread);
        memcpy(c, a, 8 + 2 * 0x10);
        for (int e = 0; e < 2; e++) {
            uint8_t *entry = c + 8 + e * 0x10;
            uint32_t offset = (uint32_t)entry[4] << 24 | (uint32_t)entry[5] << 16 | (uint32_t)entry[6] << 8 | entry[7];
            uint32_t size = (uint32_t)entry[8] << 24 | (uint32_t)entry[9] << 16 | (uint32_t)entry[10] << 8 | entry[11];
            uint32_t moved = offset + 0x44 + (uint32_t)e * 0x40;
            memcpy(c + moved, a + offset, size);
            entry[4] = (uint8_t)(moved >> 24), entry[5] = (uint8_t)(moved >> 16), entry[6] = (uint8_t)(moved >> 8),
            entry[7] = (uint8_t)moved;
            c[moved + 4 + 0x0C] = 0x81; /* the first record's stale word */
        }
        c[0] = 0x12; /* the unread header halfword */
        CHECK(skies_effect_parse(SKIES_EFFECT_STAGE, c, spread, &back, where, sizeof(where)), "spread: %s", where);
        free(b);
        b = skies_effect_build(&back, &bl, where, sizeof(where));
        CHECK(skies_effect_same_reads(SKIES_EFFECT_STAGE, c, spread, b, bl, where, sizeof(where)), "spread: %s", where);
        CHECK(bl == al && memcmp(a, b, al) == 0, "spread: builds to other bytes");
        skies_effect_free(&back);
        free(c);
    }
    free(a);
    free(b);
    skies_effect_free(&file);
}

/* Runs `source` and expects it to fail with `expect` in the message. */
static void expect_error(lua_State *L, const char *source, const char *expect) {
    SkiesEffectFile file;
    uint64_t fingerprint;
    char error[600];
    int ok;
    last_report[0] = 0;
    ok = skies_effect_from_lua(L, source, strlen(source), "test.lua", &file, &fingerprint, error, sizeof(error));
    CHECK(!ok, "accepted: %s", source);
    if (ok) {
        skies_effect_free(&file);
        return;
    }
    CHECK(strstr(error, expect) != NULL || strstr(last_report, expect) != NULL, "for %s\n  wanted \"%s\" in \"%s\"",
          source, expect, error);
}

static void test_errors(lua_State *L) {
    expect_error(L, "return effects { scene(move(1)) { upsmoke { strat_frame = 3 } } }",
                 "test.lua:1: upsmoke has no field 'strat_frame' (closest: start_frame)");
    expect_error(L, "return effects {\n scene(move(1)) {\n  upsmoke { start_frame = 40000 } } }",
                 "test.lua:3: start_frame = 40000 is outside -32768..32767");
    expect_error(L, "return effects { scene(move(1)) { upsmoke { start_frame = 1.5 } } }", "must be a whole number");
    expect_error(L, "return effects { scene(move(1)) { upsmoke { y_accel = 1/0 } } }", "not a finite 32-bit float");
    expect_error(L, "return effects { scene(move(1)) { upsmoke { kind = 3 } } }", "the scene gives the kind");
    expect_error(L, "return effects { scene(move(1)) { upsmoke { sub = 2 } } }", "sub = 2, but the scene's is 1");
    expect_error(L, "return effects { scene(action(0x18)) { } }", "use move(n)");
    expect_error(L, "return effects { scene(5) { } }", "scene takes a key");
    expect_error(L, "return effects { upsmoke { } }", "is not a scene");
    expect_error(L, "return effects { scene(move(1)) { record { } } }", "is not a command");
    expect_error(L, "return effects { scene(move(1)) { upsmoke { position = {1, 2, 3, 4} } } }",
                 "position has 4 values; it holds 3");
    expect_error(L, "return effects { scene(move(1)) { upsmoke { control = control.abortible } } }",
                 "no constant named 'abortible'");
    expect_error(L, "return { }", "returns effects { ... }");
    expect_error(L, "return effects { sorce = 1 }", "has no field 'sorce'");
    expect_error(L, "return stage { entry(0) { board = { {1} } } }", "board must be nine rows");
    expect_error(L, "return stage { entry(0) { tail = { 256 } } }", "must be a number from 0 to 255");
    expect_error(L, "return stage { entry(0) { upsmoke { } } }", "is not a stage command");
    expect_error(L, "return actions { record { speed = bits(-1) } }", "is not a 32-bit word");
    expect_error(L, "local t = upsmoke { }\nt.start_frame = 1000000\nreturn effects { scene(move(1)) { t } }",
                 "scene 1, command 1: start_frame = 1000000");
    {
        /* A trim over bytes that are not zero builds to nothing. */
        const char *source = "return stage { entry(0) { uv_flipbook { field_12 = 5 }, trim = 2 } }";
        SkiesEffectFile file;
        uint64_t fingerprint;
        char error[300];
        size_t length;
        CHECK(skies_effect_from_lua(L, source, strlen(source), "trim.lua", &file, &fingerprint, error, sizeof(error)),
              "%s", error);
        CHECK(skies_effect_build(&file, &length, error, sizeof(error)) == NULL && strstr(error, "not zero") != NULL,
              "a trim over a non-zero byte built");
        skies_effect_free(&file);
    }
}

static int made_up_slot(const char *name) { return strcmp(name, "acting") == 0 ? 18 : -1; }

/* A record's slot by the name of the game's routine: its number where the game gives one. */
static void test_named_slots(lua_State *L) {
    static const char source[] = "return actions { record { action = 2, slot = \"acting\" }, "
                                 "record { action = 3, slot = 7 } }";
    SkiesEffectFile file = {0};
    uint64_t fingerprint;
    char error[256];
    expect_error(L, source, "slot: 'acting' can only be looked up in the game");
    skies_effect_lua_set_slot_lookup(made_up_slot);
    expect_error(L, "return actions { record { slot = \"actin\" } }", "slot: the battle has no routine 'actin'");
    expect_error(L, "return actions { record { motion = \"acting\" } }", "motion");
    expect_error(L, "return effects { scene(move(1)) { putmodel_minus { slot = \"acting\" } } }", "slot");
    CHECK(skies_effect_from_lua(L, source, strlen(source), "slots", &file, &fingerprint, error, sizeof(error)),
          "named slots: %s", error);
    CHECK(file.count == 2, "named slots: %d records", file.count);
    for (int i = 0; i < file.count; i++) {
        const SkiesEffectType *type = skies_effect_record();
        for (int f = 0; f < type->fields; f++) {
            const SkiesEffectField *one = skies_effect_field(type, f);
            if (strcmp(one->name, "slot") == 0) {
                CHECK(skies_effect_get(file.items[i].bytes, one, 0, 0) == (i == 0 ? 18 : 7), "named slots: record %d", i);
            }
        }
    }
    skies_effect_free(&file);
    skies_effect_lua_set_slot_lookup(NULL);
}

/* The constructors' values: a float field takes integers and bits(), control its names. */
static void test_values(lua_State *L) {
    const char *source = "return effects { scene(system(2)) {\n"
                         "  upsmoke { control = control.abortable | 0x40, y_accel = 2, step = bits(0x7FC00001),\n"
                         "            position = { -0.0, 0.1 } },\n"
                         "} }";
    SkiesEffectFile file;
    uint64_t fingerprint;
    char error[300];
    CHECK(skies_effect_from_lua(L, source, strlen(source), "values.lua", &file, &fingerprint, error, sizeof(error)),
          "%s", error);
    if (file.count == 1) {
        const uint8_t *p = file.items[0].bytes;
        const SkiesEffectType *type = skies_effect_type(0, file.items[0].type);
        float two = 2.0f, tenth = 0.1f;
        uint32_t two_bits, tenth_bits;
        memcpy(&two_bits, &two, 4);
        memcpy(&tenth_bits, &tenth, 4);
        CHECK(p[0] == 0 && p[1] == 0x1E && p[4] == 0 && p[5] == 2, "the scene's key is not in the payload");
        CHECK(p[6] == 0x20 && p[7] == 0x40, "control is not 0x2040");
        for (int i = 0; i < type->fields; i++) {
            const SkiesEffectField *f = skies_effect_field(type, i);
            if (strcmp(f->name, "y_accel") == 0) {
                CHECK(skies_effect_get(p, f, 0, 0) == two_bits, "y_accel = 2 is not 2.0f");
            } else if (strcmp(f->name, "step") == 0) {
                CHECK(skies_effect_get(p, f, 0, 0) == 0x7FC00001, "bits() did not keep its bits");
            } else if (strcmp(f->name, "position") == 0) {
                CHECK(skies_effect_get(p, f, 0, 0) == 0x80000000u && skies_effect_get(p, f, 1, 0) == tenth_bits &&
                          skies_effect_get(p, f, 2, 0) == 0,
                      "position is not {-0.0, 0.1, 0}");
            }
        }
        {
            char *text = skies_effect_to_lua(&file, "bchara/values_std", "values", error, sizeof(error));
            CHECK(text != NULL && strstr(text, "control = control.abortable | 0x40") != NULL &&
                      strstr(text, "step = bits(0x7FC00001)") != NULL && strstr(text, "position = {-0.0, 0.1}") != NULL &&
                      strstr(text, "scene(system(2))") != NULL,
                  "the writer wrote:\n%s", text ? text : error);
            free(text);
        }
    }
    skies_effect_free(&file);
}

/* AKLZ: literals and a back reference into the window. */
static void test_unpack(void) {
    static const uint8_t packed[] = {'A', 'K', 'L', 'Z', 0x7E, 0x3F, 0x00, 0x00, 0, 0, 0, 0, 0, 0, 0, 10,
                                     /* flags: three literals, then a reference */
                                     0x07, 'a', 'b', 'c',
                                     /* offset 0xFEE (where "abc" went), length 7 */
                                     0xEE, 0xF4};
    size_t length = 0;
    uint8_t *out = skies_effect_unpack(packed, sizeof(packed), &length);
    CHECK(out != NULL && length == 10 && memcmp(out, "abcabcabca", 10) == 0, "AKLZ did not unpack");
    free(out);
    out = skies_effect_unpack((const uint8_t *)"plain", 5, &length);
    CHECK(out != NULL && length == 5 && memcmp(out, "plain", 5) == 0, "a plain file was not copied");
    free(out);
}

static void test_paths(void) {
    char out[64];
    CHECK(skies_effect_script_path("/bchara/MA0010.STD", out, sizeof(out)) && strcmp(out, "bchara/ma0010_std") == 0,
          "bchara path: %s", out);
    CHECK(skies_effect_script_path("/battle/s012.sst", out, sizeof(out)) && strcmp(out, "battle/s012_sst") == 0,
          "battle path: %s", out);
    CHECK(!skies_effect_script_path("/battle/s012.sml", out, sizeof(out)), "a model archive is not an effect file");
    CHECK(!skies_effect_script_path("/bchara/0ma.std", out, sizeof(out)), "a name starting with a digit");
}

int main(int argc, char **argv) {
    lua_State *L;
    verbose = argc > 1 && strcmp(argv[1], "-v") == 0;
    skies_script_set_reporter(quiet);
    L = skies_effect_open();
    if (L == NULL) {
        printf("FAIL: Lua does not start\n");
        return 1;
    }
    test_paths();
    test_unpack();
    test_values(L);
    test_named_slots(L);
    test_errors(L);
    test_same_reads();
    test_round_trips(L);
    skies_script_close(L);
    if (failures) {
        printf("effects_tests: %d failures\n", failures);
        return 1;
    }
    printf("effects_tests: every made-up command, record and stage type round-trips through Lua; "
           "errors name their line\n");
    return 0;
}
