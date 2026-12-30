/* src/features/saves/save_files.c on made-up saves. --import-card: the US game's and the
 * European one's go into the folder, another game's does not. The automatic saves: which of
 * their files the next one takes, and when the load list has their page. Aurora's card is
 * stood in for by the few calls below. */
#include "platform.h"

#include "../../src/features/saves/auto_save.h"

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
/* The card's directory, for the pages: these numbers' saves, each with a date in its order. */
static int listed[8];
static int listed_count;

s32 CARDGetStatus(s32 channel, s32 file, CARDStat *stat) {
    (void)channel;
    if (file >= listed_count) {
        return CARD_RESULT_NOFILE;
    }
    memset(stat, 0, sizeof(*stat));
    snprintf(stat->fileName, sizeof(stat->fileName), "SA_LEGENDS.%03d", listed[file]);
    memcpy(stat->gameName, "GEAE", 4);
    memcpy(stat->company, "8P", 2);
    return CARD_RESULT_READY;
}

static bool card_full;
static int remounts;
bool aurora_card_remount(s32 channel) {
    (void)channel;
    remounts++;
    return !card_full;
}

static int logs_forgotten;
void skies_dialogue_log_forget(const uint8_t *image) {
    (void)image;
    logs_forgotten++;
}

static bool rename_fails;
int skies_script_rename(const char *from, const char *to) {
    if (rename_fails) {
        return 0;
    }
    remove(to);
    return rename(from, to) == 0;
}

const char *skies_state_scene_place(int route, char letter, const uint32_t *flags) {
    return route == 2 && letter == 'a' ? flags[11] != 0 ? "Another name" : "Pirate Isle" : NULL;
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

/* An automatic save of the year `year`, full of `fill`. */
static int automatic(int year, int fill) {
    static uint8_t file[0x6000];

    memset(file, fill, sizeof(file));
    memset(file + 0x1440 + 0x31F2, 0, 7);
    file[0x1440 + 0x31F2] = (uint8_t)(year >> 8);
    file[0x1440 + 0x31F2 + 1] = (uint8_t)year;
    return skies_save_files_write_automatic(file);
}

/* File `number`'s fill, or -1 for no file. */
static int automatic_fill(int number) {
    char path[1200], header[0x40];
    int fill = -1;
    FILE *file;

    path_of(number, path, sizeof(path));
    file = fopen(path, "rb");
    if (file != NULL) {
        CHECK(fread(header, 1, sizeof(header), file) == sizeof(header) && memcmp(header, "GEAE8P", 6) == 0);
        fill = fgetc(file);
        fclose(file);
    }
    return fill;
}

/* Which file a menu's first row is, having opened and turned `turns` pages with R (or L, below 0). */
static unsigned int first_row(int loading, int turns) {
    static uint32_t record[8];

    skies_save_files_menu_opened(loading);
    skies_save_files_choose_page(0);
    pad_record_table[0] = record;
    for (; turns != 0; turns += turns < 0 ? 1 : -1) {
        record[2] = turns < 0 ? 0x40 : 0x20;
        CHECK(skies_save_files_flip());
    }
    return skies_save_files_number(0);
}

static void automatic_saves(void) {
    char path[1200];
    static uint8_t image[0x3200];
    const int route = 2;

    for (int number = 98; number < 101; number++) {
        path_of(number, path, sizeof(path));
        remove(path);
    }

    /* The three files fill up, then the oldest goes, whichever it is. */
    CHECK(automatic(2001, 11) && automatic(2003, 12) && automatic(2002, 13));
    CHECK(automatic_fill(98) == 11 && automatic_fill(99) == 12 && automatic_fill(100) == 13);
    CHECK(logs_forgotten == 0 && remounts == 3);
    CHECK(automatic(2004, 14) && automatic_fill(98) == 14 && logs_forgotten == 1);
    CHECK(automatic(2005, 15) && automatic_fill(100) == 15 && automatic_fill(99) == 12);
    /* A missing one first. */
    path_of(98, path, sizeof(path));
    remove(path);
    CHECK(automatic(2006, 16) && automatic_fill(98) == 16 && automatic_fill(99) == 12);
    /* The player's own were not touched. */
    CHECK(holds(0, 1) && holds(1, 2) && holds(2, 5) && holds(3, -1));
    /* A folder that can take no more keeps none. */
    card_full = true;
    CHECK(!automatic(2007, 17) && automatic_fill(99) == -1);
    card_full = false;
    /* One that can't be written leaves the old file and its log. */
    CHECK(automatic(2008, 18) && automatic_fill(99) == 18);
    logs_forgotten = 0;
    rename_fails = true;
    CHECK(!automatic(2009, 19) && automatic_fill(98) == 16 && automatic_fill(99) == 18 && automatic_fill(100) == 15);
    CHECK(logs_forgotten == 0);
    rename_fails = false;

    /* Continue has their page, between the last and the first; saving does not. */
    skies_save_files_enable(1);
    listed[0] = 9, listed[1] = 98, listed_count = 2; /* equal dates: the later number is the newest */
    CHECK(first_row(1, 0) == 98 && strcmp(skies_save_files_page_label(), "Automatic") == 0);
    CHECK(skies_save_files_row_number(0) == 1);
    CHECK(first_row(1, 1) == 0 && first_row(1, -1) == 13 * 7 && first_row(1, 15) == 98);
    CHECK(first_row(0, 0) == 7 && skies_save_files_row_number(0) == 8);
    CHECK(first_row(0, -2) == 13 * 7);
    listed_count = 1;
    CHECK(first_row(1, 0) == 7 && first_row(1, -2) == 13 * 7);

    /* A row there shows its scene's name, and the game's own where the port has none. */
    static const signed char point[] = "Inn";
    listed_count = 2;
    memcpy(image + 0x16B0, &route, 4);
    image[0x16B4] = 'a';
    skies_save_files_note_slot(0, image);
    first_row(1, 0);
    CHECK(strcmp((const char *)skies_save_files_place(0, point), "Pirate Isle") == 0);
    CHECK(skies_save_files_place(1, point) == point);
    image[0x2370 + 11 * 4] = 1; /* a flag of the story's */
    skies_save_files_note_slot(0, image);
    CHECK(strcmp((const char *)skies_save_files_place(0, point), "Another name") == 0);
    first_row(0, 0);
    CHECK(skies_save_files_place(0, point) == point);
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

    automatic_saves();

    printf("save_import_tests: %s\n", failures == 0 ? "ok" : "FAILED");
    return failures != 0;
}
