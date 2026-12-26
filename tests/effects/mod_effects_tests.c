/*
 * The files the mods' effect scripts build at start-up (fork; src/features/modfiles/mod_effects.h),
 * over a made-up disc with one file: a patch of it, a new file, a patch of the new file by a later
 * mod, and what is left out.
 *
 *     cmake --build --preset units-only --target mod_effects_tests
 *     build/units-only/mod_effects_tests
 */

#include "platform.h"
#include "mod_effects.h"
#include "effect_script.h"
#include "scripting.h"
#include "../../src/features/language/disc_source.h"

#include <stdarg.h>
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

static char logged[8192];

void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    size_t n = strlen(logged);
    va_list args;
    (void)level, (void)module;
    va_start(args, format);
    vsnprintf(logged + n, sizeof(logged) - n, format, args);
    va_end(args);
    n = strlen(logged);
    snprintf(logged + n, sizeof(logged) - n, "\n");
}

static void quiet(int level, const char *message) { (void)level, (void)message; }

/* The made-up disc: bchara/ma001.std, two action records (actions 1 and 5). */
static unsigned char records[0x10 + 2 * SKIES_EFFECT_RECORD_SIZE] = {0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 2};
static int asked;

unsigned char *skies_disc_read(SkiesDisc *disc, const char *path, size_t *length) {
    unsigned char *copy;
    (void)disc;
    asked++;
    if (strcmp(path, "bchara/ma001.std") != 0 || (copy = malloc(sizeof(records))) == NULL) {
        return NULL;
    }
    memcpy(copy, records, sizeof(records));
    *length = sizeof(records);
    return copy;
}

static SkiesDisc *the_disc(void) { return (SkiesDisc *)records; }

typedef struct Built {
    char path[4][64];
    SkiesEffectFile file[4];
    int mod[4], count;
} Built;

static void take(void *context, int mod, const char *disc_path, uint8_t *data, size_t length) {
    Built *built = context;
    char error[256] = "";
    int n = built->count++;
    if (n < 4) {
        int format = skies_effect_classify(data, length, disc_path);
        snprintf(built->path[n], sizeof(built->path[n]), "%s", disc_path);
        built->mod[n] = mod;
        CHECK(skies_effect_parse(format, data, length, &built->file[n], error, sizeof(error)), "%s does not read: %s",
              disc_path, error);
    }
    free(data);
}

static void put(const char *mod, const char *name, const char *text) {
    char path[1200];
    FILE *file;
    snprintf(path, sizeof(path), "%s/mods/%s/effects/bchara", SKIES_MOD_EFFECTS_TEST_OUT, mod);
    skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/mods/%s/effects/bchara/%s.lua", SKIES_MOD_EFFECTS_TEST_OUT, mod, name);
    file = fopen(path, "wb");
    CHECK(file != NULL && fputs(text, file) >= 0, "cannot write %s", path);
    if (file != NULL) {
        fclose(file);
    }
}

/* The motions of a built record file, "1:9 5:0" (action:motion). */
static const char *motions(const Built *built, const char *path) {
    static char out[256];
    size_t n = 0;
    out[0] = 0;
    for (int i = 0; i < built->count && i < 4; i++) {
        for (int k = 0; strcmp(built->path[i], path) == 0 && k < built->file[i].count; k++) {
            const uint8_t *b = built->file[i].items[k].bytes;
            n += (size_t)snprintf(out + n, sizeof(out) - n, "%s%d:%d", n ? " " : "", b[0] << 8 | b[1], b[6] << 8 | b[7]);
        }
    }
    return out;
}

int main(void) {
    char mods[2][64] = {"first", "second"};
    Built built;
    int failed;

    records[0x10 + 1] = 1;
    records[0x10 + SKIES_EFFECT_RECORD_SIZE + 1] = 5;
    skies_script_set_reporter(quiet);
    skies_script_remove_tree(SKIES_MOD_EFFECTS_TEST_OUT);
    put("first", "ma001_std", "return actions { patch = files.bchara.ma001_std, record { action = 1, motion = 9 } }\n");
    put("first", "mg300_std",
        "return actions { record { action = 1, motion = 2 }, record { action = 7, motion = 3 } }\n");
    put("first", "mg3000_std", "return effects { scene(move(3)) { allhit { start = 4 } } }\n");
    put("second", "mg300_std", "return actions { patch = files.bchara.mg300_std, record { action = 7, motion = 6 } }\n");

    memset(&built, 0, sizeof(built));
    logged[0] = 0;
    failed = skies_mod_effects_build(SKIES_MOD_EFFECTS_TEST_OUT, mods, 2, the_disc, take, &built);
    CHECK(failed == 0 && built.count == 3, "%d left out, %d built: %s", failed, built.count, logged);
    CHECK(strcmp(motions(&built, "/bchara/ma001.std"), "1:9 5:0") == 0, "the patched file: %s",
          motions(&built, "/bchara/ma001.std"));
    CHECK(strcmp(motions(&built, "/bchara/mg300.std"), "1:2 7:6") == 0, "the new file, patched: %s",
          motions(&built, "/bchara/mg300.std"));
    CHECK(strstr(logged, "mod first: effects/bchara/mg300_std.lua makes a file the disc lacks") != NULL,
          "the new file is not told: %s", logged);
    for (int i = 0; i < built.count; i++) {
        CHECK(strcmp(built.path[i], "/bchara/mg3000.std") != 0 ||
                  (built.file[i].format == SKIES_EFFECT_COMMANDS && built.file[i].count == 1 && built.mod[i] == 0),
              "the new scenes: format %d, %d commands", built.file[i].format, built.file[i].count);
        skies_effect_free(&built.file[i]);
    }

    /* A patch of a file nobody has, and a stage archive for a new name. */
    skies_script_remove_tree(SKIES_MOD_EFFECTS_TEST_OUT);
    put("first", "mg301_std", "return actions { patch = files.bchara.mg301_std, record { action = 1 } }\n");
    memset(&built, 0, sizeof(built));
    logged[0] = 0;
    failed = skies_mod_effects_build(SKIES_MOD_EFFECTS_TEST_OUT, mods, 2, the_disc, take, &built);
    CHECK(failed == 1 && built.count == 0 && strstr(logged, "neither the disc nor a mod before this one has the file")
              != NULL,
          "a patch of a file nobody has: %d left out, %d built: %s", failed, built.count, logged);

    skies_script_remove_tree(SKIES_MOD_EFFECTS_TEST_OUT);
    put("first", "mg302_std", "return stage { entry(0) { } }\n");
    memset(&built, 0, sizeof(built));
    logged[0] = 0;
    failed = skies_mod_effects_build(SKIES_MOD_EFFECTS_TEST_OUT, mods, 2, the_disc, take, &built);
    CHECK(failed == 1 && built.count == 0 && strstr(logged, "is a stage archive, which takes no new file") != NULL,
          "a stage archive for a new name: %d left out, %d built: %s", failed, built.count, logged);

    skies_script_remove_tree(SKIES_MOD_EFFECTS_TEST_OUT);
    asked = 0;
    CHECK(skies_mod_effects_build(SKIES_MOD_EFFECTS_TEST_OUT, mods, 2, the_disc, take, &built) == 0 && asked == 0,
          "with no effect scripts the disc is read");

    printf(failures ? "%d failures\n" : "mod effects tests passed\n", failures);
    return failures != 0;
}
