/* --import-card (src/features/saves/save_files.c) on made-up saves: the US game's and the
 * European one's go into the folder, another game's does not. Aurora's card is stood in for
 * by the few calls below. */
#include "platform.h"

#include <aurora/card.h>
#include <dolphin/card.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define GCI_BYTES 0x6040

static int failures;

#define CHECK(what)                                                                                                    \
    do {                                                                                                               \
        if (!(what)) {                                                                                                 \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #what);                                                          \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

void *pad_record_table[6];

typedef struct Save {
    const char *game;
    const char *name;
    int fill;
} Save;

/* The card image: a US save, two European ones (one the same save as the US one), and a Japanese one. */
static const Save on_card[] = {
    {"GEAE", "SA_LEGENDS.000", 1},
    {"GEAP", "SA_LEGENDS.000", 2},
    {"GEAP", "SA_LEGENDS.003", 1},
    {"GEAJ", "SA_LEGENDS.000", 4},
};

static void make_save(const Save *save, uint8_t *gci) {
    memset(gci, save->fill, GCI_BYTES);
    memset(gci, 0, 0x40);
    memcpy(gci, save->game, 4);
    memcpy(gci + 4, "8P", 2);
    strcpy((char *)gci + 8, save->name);
}

size_t aurora_card_get_path(const char *game, AuroraCardType type, s32 channel, char *buffer, size_t capacity) {
    (void)game, (void)type, (void)channel;
    return (size_t)snprintf(buffer, capacity, "%s", SKIES_SAVE_TEST_OUT) + 1;
}

size_t aurora_card_gci_filename(const char *game, const char *maker, const char *name, char *buffer,
                                size_t capacity) {
    return (size_t)snprintf(buffer, capacity, "%s-%s-%s.gci", maker, game, name) + 1;
}

bool aurora_card_raw_list(const char *image, const char *game, const char *maker, void (*visit)(const char *, void *),
                          void *user) {
    (void)maker;
    for (size_t i = 0; i < sizeof(on_card) / sizeof(on_card[0]); i++) {
        if (strcmp(on_card[i].game, game) == 0) {
            visit(on_card[i].name, user);
        }
    }
    return strcmp(image, "card.raw") == 0;
}

size_t aurora_card_raw_extract(const char *image, const char *game, const char *maker, const char *name, void *out,
                               size_t capacity) {
    (void)image, (void)maker;
    for (size_t i = 0; i < sizeof(on_card) / sizeof(on_card[0]); i++) {
        if (strcmp(on_card[i].game, game) == 0 && strcmp(on_card[i].name, name) == 0 && capacity >= GCI_BYTES) {
            make_save(&on_card[i], out);
            return GCI_BYTES;
        }
    }
    return 0;
}

s32 CARDFastOpen(s32 channel, s32 file, CARDFileInfo *info) {
    (void)channel, (void)file, (void)info;
    return CARD_RESULT_NOFILE;
}
s32 CARDRead(const CARDFileInfo *info, void *to, s32 length, s32 offset) {
    (void)info, (void)to, (void)length, (void)offset;
    return CARD_RESULT_NOFILE;
}
s32 CARDClose(CARDFileInfo *info) {
    (void)info;
    return CARD_RESULT_READY;
}
s32 CARDGetStatus(s32 channel, s32 file, CARDStat *stat) {
    (void)channel, (void)file, (void)stat;
    return CARD_RESULT_NOFILE;
}
unsigned int skies_vi_frames(void) { return 0; }
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    (void)level, (void)module, (void)format;
}

static void path_of(int number, char *path, size_t capacity) {
    snprintf(path, capacity, "%s/8P-GEAE-SA_LEGENDS.%03d.gci", SKIES_SAVE_TEST_OUT, number);
}

/* File `number` is a US save under its own number, with `fill` for its bytes; -1 for no file. */
static int holds(int number, int fill) {
    uint8_t gci[GCI_BYTES];
    char path[1200], name[32];
    FILE *file;
    size_t size;

    path_of(number, path, sizeof(path));
    file = fopen(path, "rb");
    if (file == NULL) {
        return fill == -1;
    }
    size = fread(gci, 1, sizeof(gci), file);
    fclose(file);
    snprintf(name, sizeof(name), "SA_LEGENDS.%03d", number);
    for (size_t i = 0x40; i < size; i++) {
        if (gci[i] != fill) {
            return 0;
        }
    }
    return size == GCI_BYTES && memcmp(gci, "GEAE8P", 6) == 0 && strcmp((char *)gci + 8, name) == 0;
}

static void write_gci(const char *path, const Save *save) {
    uint8_t gci[GCI_BYTES];
    FILE *file = fopen(path, "wb");

    make_save(save, gci);
    CHECK(file != NULL && fwrite(gci, 1, sizeof(gci), file) == sizeof(gci));
    if (file != NULL) {
        fclose(file);
    }
}

int main(void) {
    static const Save european = {"GEAP", "SA_LEGENDS.001", 5};
    static const Save japanese = {"GEAJ", "SA_LEGENDS.001", 6};
    char path[1200];

    for (int number = 0; number < 5; number++) {
        path_of(number, path, sizeof(path));
        remove(path);
    }

    /* A card image: both games' saves, once each, and never twice. */
    skies_save_files_import_from("card.raw");
    CHECK(skies_save_files_import() == 2);
    CHECK(holds(0, 1) && holds(1, 2) && holds(2, -1));
    CHECK(skies_save_files_import() == 0);
    CHECK(holds(2, -1));

    /* One .gci. */
    write_gci(SKIES_SAVE_TEST_OUT "/european.gci", &european);
    skies_save_files_import_from(SKIES_SAVE_TEST_OUT "/european.gci");
    CHECK(skies_save_files_import() == 1);
    CHECK(holds(0, 1) && holds(1, 2) && holds(2, 5));
    CHECK(skies_save_files_import() == 0);

    write_gci(SKIES_SAVE_TEST_OUT "/japanese.gci", &japanese);
    skies_save_files_import_from(SKIES_SAVE_TEST_OUT "/japanese.gci");
    CHECK(skies_save_files_import() == 0);
    CHECK(holds(3, -1));

    /* A file that is no card image. */
    skies_save_files_import_from("other.bin");
    CHECK(skies_save_files_import() == 0);

    printf("save_import_tests: %s\n", failures == 0 ? "ok" : "FAILED");
    return failures != 0;
}
