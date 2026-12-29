/*
 * What the tests of the bundled mods' fights share (pagoda_fights_tests.c, crewless_fights_tests.c): the
 * checks, the made-up disc's bytes and files, the dice and the reports. Each test is one file and includes
 * this once, so all of it is static. The stand-in battle and the rules are each test's own.
 */

#ifndef SKIES_TESTS_FIGHT_HARNESS_H
#define SKIES_TESTS_FIGHT_HARNESS_H

#include "enemy_api.h"
#include "enemy_program.h"
#include "enemy_tables.h"
#include "script_api_generated.h"
#include "scripting.h"
#include "tables.h"

#include "lauxlib.h"
#include "lua.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int verbose;
static char reports[16384];

#define CHECK(condition, ...)                                                                                          \
    do {                                                                                                               \
        static int seen; /* a broken rule breaks in many battles: the first two of each check */                       \
        if (!(condition)) {                                                                                            \
            failures++;                                                                                                \
            if (seen++ < 2) {                                                                                          \
                printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                            \
                printf(__VA_ARGS__);                                                                                   \
                printf("\n");                                                                                          \
            }                                                                                                          \
        }                                                                                                              \
    } while (0)

static void put32(unsigned char *p, uint32_t value) {
    p[0] = (unsigned char)(value >> 24);
    p[1] = (unsigned char)(value >> 16);
    p[2] = (unsigned char)(value >> 8);
    p[3] = (unsigned char)value;
}
static int get16(const unsigned char *p) { return (short)(p[0] << 8 | p[1]); }
static int get32(const unsigned char *p) { return (int)((uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]); }

static int write_file(const char *dir, const char *folder, const char *name, const char *text) {
    char path[1300];
    FILE *file;
    snprintf(path, sizeof(path), "%s/%s", dir, folder);
    if (text == NULL || !skies_script_make_folders(path)) {
        return 0;
    }
    snprintf(path, sizeof(path), "%s/%s/%s", dir, folder, name);
    file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    fputs(text, file);
    return fclose(file) == 0;
}

/* The made-up epevent.evp itself, for tools/bench (docs/offline-bench.md), whose fights load it. */
static int write_epevent(const char *dir, const unsigned char *data, size_t size) {
    char path[1300];
    FILE *file;
    size_t written;
    snprintf(path, sizeof(path), "%s/epevent.evp", dir);
    file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    written = fwrite(data, 1, size, file);
    return fclose(file) == 0 && written == size;
}

static char *read_file(const char *path) {
    FILE *file = fopen(path, "rb");
    char *text = NULL;
    long length;
    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    length = ftell(file);
    fseek(file, 0, SEEK_SET);
    text = calloc(1, (size_t)length + 1);
    if (text != NULL && fread(text, 1, (size_t)length, file) != (size_t)length) {
        free(text);
        text = NULL;
    }
    fclose(file);
    return text;
}

static int write_names(const char *dir, const char *file, const char *const *names) {
    char text[2048];
    size_t used = (size_t)snprintf(text, sizeof(text), "return {\n");
    for (int i = 0; names[i] != NULL; i++) {
        used += (size_t)snprintf(text + used, sizeof(text) - used, "  %s = %d,\n", names[i], i + 1);
    }
    snprintf(text + used, sizeof(text) - used, "}\n");
    return write_file(dir, "retail/names", file, text);
}

/* The same numbers every run, on every system. */
static uint32_t random_state = 20261224;
static int roll(int below) {
    random_state = random_state * 1664525u + 1013904223u;
    return (int)((random_state >> 16) % (uint32_t)below);
}

enum { SILENCE = 0x200, ASLEEP = 0x400 }; /* bits of a fighter's status word */

static void capture(int level, const char *message) {
    (void)level;
    if (strlen(reports) + strlen(message) + 2 < sizeof(reports)) {
        strcat(reports, message);
        strcat(reports, "\n");
    }
}

static void row_warning(const char *message) { CHECK(0, "a row's function: %s", message); }

#endif
