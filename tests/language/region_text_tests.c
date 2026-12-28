/*
 * Tests of text nobody checked over the US executable (decision 0058, src/formats/region_text.c):
 * a language mod's strings on a made-up DOL and a made-up strings map. What fits goes in place,
 * what does not moves only when something finds it, and nothing is longer than its readers hold.
 */

#include "region_dol.h"
#include "text_page.h"

#include "platform.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures, checks;

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        checks++;                                                                                                      \
        if (!(condition)) {                                                                                            \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition);                                                     \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

/* What region_text.c and region_dol.c ask of the port. */
static char said[8192];

void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    va_list arguments;
    const size_t n = strlen(said);
    (void)level;
    (void)module;
    va_start(arguments, format);
    vsnprintf(said + n, sizeof(said) - n - 2, format, arguments);
    va_end(arguments);
    strcat(said, "\n");
}

int DVDConvertPathToEntrynum(const char *path) {
    (void)path;
    return -1;
}

unsigned char *skies_disc_read_whole(int entry, size_t *length) {
    (void)entry;
    (void)length;
    return NULL;
}

/* ---- The made-up executable: one data section at BASE ---- */

#define BASE 0x80001000u
#define SECTION 0x200u
#define EXTENSION 0x80002000u

enum { PLAIN = 0, SHORT_ROOM = 0x20, POINTED = 0x40, DIRECT = 0x60, FORMAT = 0x80, NAME = 0xA0, POOLED = 0xC0, CODES = 0xE0,
       OWN = 0x100, WORDS = 0x180 };

static const char *const tables[] = {"FooMessageDataTable", "Menu", "Names"};
static const uint16_t texts[][3] = {
    {1, 0, SKIES_TEXT_NEWLINES}, {1, 1, SKIES_TEXT_NEWLINES}, {1, 2, SKIES_TEXT_NEWLINES}, {1, 3, SKIES_TEXT_NEWLINES},
    {1, 4, SKIES_TEXT_NEWLINES}, {2, 0, SKIES_TEXT_NO_PADDING}, {1, 5, SKIES_TEXT_NEWLINES}, {1, 6, SKIES_TEXT_NEWLINES},
    {1, 7, 0}, {SKIES_TEXT_IN_EXECUTABLE, 0, 0}, {0, 0, SKIES_TEXT_NEWLINES},
};
static const uint32_t pieces[][4] = {{0}};
static const uint32_t strings[][3] = {
    {BASE + PLAIN, 0x20, 0}, {BASE + SHORT_ROOM, 8, 1}, {BASE + POINTED, 8, 2}, {BASE + DIRECT, 8, 3},
    {BASE + FORMAT, 0x20, 4}, {BASE + NAME, 8, 5}, {BASE + POOLED, 0x10, 6}, {BASE + CODES, 0x20, 8}, {BASE + OWN, 0x10, 9},
};
static const uint32_t pointers[][2] = {{BASE + WORDS, 2}, {BASE + WORDS + 4, 6}, {BASE + WORDS + 8, 7}};
static const SkiesStringsFormat formats[] = {{4, "%s%d"}};
static uint16_t longest[] = {20, 20, 20, 20, 20, 10, 20, 20, 20, 10, 40};
static const SkiesStringsResult results[] = {{"fr", "french.sot", "", ""}};

const SkiesStringsMap skies_strings_maps[] = {{"MADEUP", "us", "us", "us", EXTENSION, results, 1, tables, texts, 11, pieces, 0,
                                               strings, 9, pointers, 3, formats, 1, longest, "retail"}};
const uint32_t skies_strings_map_count = 1;
const SkiesTextMap skies_text_maps[] = {{0}};
const uint32_t skies_text_map_count = 0;
const SkiesRegionMap skies_region_maps[] = {{0}};
const uint32_t skies_region_map_count = 0;

static uint8_t dol[0x100 + SECTION];

static void word(uint32_t at, uint32_t value) {
    dol[at] = (uint8_t)(value >> 24);
    dol[at + 1] = (uint8_t)(value >> 16);
    dol[at + 2] = (uint8_t)(value >> 8);
    dol[at + 3] = (uint8_t)value;
}

static uint32_t read_word(uint32_t at) {
    return (uint32_t)dol[at] << 24 | (uint32_t)dol[at + 1] << 16 | (uint32_t)dol[at + 2] << 8 | dol[at + 3];
}

static void make_dol(void) {
    memset(dol, 0, sizeof(dol));
    word(4 * 7, 0x100);
    word(0x48 + 4 * 7, BASE);
    word(0x90 + 4 * 7, SECTION);
    strcpy((char *)dol + 0x100 + PLAIN, "Wait\x81\x63");
    strcpy((char *)dol + 0x100 + SHORT_ROOM, "Short");
    strcpy((char *)dol + 0x100 + POINTED, "Pointed");
    strcpy((char *)dol + 0x100 + DIRECT, "Direct");
    strcpy((char *)dol + 0x100 + FORMAT, "%s gave %d");
    strcpy((char *)dol + 0x100 + NAME, "Cutlass");
    strcpy((char *)dol + 0x100 + POOLED, "Weapons");
    strcpy((char *)dol + 0x100 + CODES, "One\\nTwo");
    strcpy((char *)dol + 0x100 + OWN, "Bounty\x81\x48");
    word(0x100 + WORDS, BASE + POINTED);
    word(0x100 + WORDS + 4, BASE + POOLED);
    word(0x100 + WORDS + 8, BASE + POOLED);
}

static int retail_tables; /* the string table file is the disc's own */
static void sha1_hex(const uint8_t *data, size_t size, char out[41]) {
    (void)data;
    strcpy(out, retail_tables && size != sizeof(dol) ? "retail" : "us");
}

/* ---- The mod ---- */

static const char *mod[3][8];
static const char *own;

static const uint8_t *lookup(const char *table, long index, size_t *length) {
    const char *text = NULL;
    int i;
    if (strcmp(table, "Executable") == 0) {
        text = index == (long)(BASE + OWN) ? own : NULL;
    }
    for (i = 0; i < 3; i++) {
        if (strcmp(table, tables[i]) == 0 && index < 8) {
            text = mod[i][index];
        }
    }
    *length = text != NULL ? strlen(text) : 0;
    return (const uint8_t *)text;
}

/* The string at guest address `address`, in the DOL or the block. */
static const char *at(uint32_t address) {
    return address >= EXTENSION ? (const char *)skies_text_extension + (address - EXTENSION)
                                : (const char *)dol + 0x100 + (address - BASE);
}

/* The string the code finds for the US string at `offset`. */
static const char *seen(uint32_t offset) {
    const uint32_t moved = skies_text_moved(BASE + offset);
    return at(moved != 0 ? moved : BASE + offset);
}

static int apply(void) {
    make_dol();
    said[0] = 0;
    free(skies_text_extension);
    skies_text_extension = NULL;
    skies_text_page_begin();
    skies_text_page_build(NULL, NULL);
    return skies_region_strings_apply_mod("MADEUP", "mods/test", dol, sizeof(dol), 0, lookup, sha1_hex);
}

static void clear_mod(void) {
    memset(mod, 0, sizeof(mod));
    own = NULL;
}

static uint32_t visited, visited_limit;
static void visit(void *context, const SkiesStringsText *string) {
    (void)context;
    visited++;
    CHECK(string->english_length != 0 && string->english[0] != 0 && string->limit >= 7 && string->other == NULL);
    if (strcmp(string->table, "Menu") == 0 && string->index == 1) {
        visited_limit = string->limit;
    }
    if (strcmp(string->table, "Menu") == 0 && string->index == 4) {
        CHECK(skies_region_strings_convert_alike(string, (const uint8_t *)"%s i %d", 7));
        CHECK(!skies_region_strings_convert_alike(string, (const uint8_t *)"%s i", 4));
    }
}

/* A string table file with one table, Menu, whose strings are `strings`, each with its NUL. */
static size_t make_sot(uint8_t *out, const char *text, size_t size, unsigned int count) {
    memset(out, 0, 64);
    out[0] = 1;
    strcpy((char *)out + 16, "Menu");
    out[16 + 32] = 64;
    out[16 + 40] = (uint8_t)count;
    out[16 + 44] = (uint8_t)size;
    memcpy(out + 64, text, size);
    return 64 + size;
}

int main(void) {
    /* An empty mod: English in the page's bytes, and nothing else changes. */
    clear_mod();
    CHECK(apply() && skies_text_applied() && skies_text_unchecked());
    CHECK(strcmp(seen(PLAIN), "Wait\x85") == 0 && strcmp(seen(OWN), "Bounty?") == 0);
    CHECK(strcmp(seen(FORMAT), "%s gave %d") == 0 && strcmp(seen(CODES), "One\\nTwo") == 0);
    CHECK(read_word(0x100 + WORDS) == BASE + POINTED && read_word(0x100 + WORDS + 8) == BASE + POOLED);

    /* In place, moved because a word points there, moved because every reader asks. */
    mod[1][0] = "Espera";
    mod[1][2] = "Assenyalada";
    mod[1][3] = "Directament";
    mod[1][7] = "U\ndos";
    own = "Preu";
    CHECK(apply());
    CHECK(strcmp(seen(PLAIN), "Espera") == 0 && strcmp(seen(OWN), "Preu") == 0);
    CHECK(strcmp(at(read_word(0x100 + WORDS)), "Assenyalada") == 0 && strcmp(seen(DIRECT), "Directament") == 0);
    CHECK(strcmp(seen(CODES), "U\\ndos") == 0);
    CHECK(strcmp(seen(SHORT_ROOM), "Short") == 0);

    /* No pointer finds this one: the text drawing asks for it by its place, which keeps what fits
     * for code that copies it. A name may take 31 letters, and this text 24 more than the disc's
     * longest, 20; the log names what is longer. */
    clear_mod();
    mod[1][1] = "Massa llarga";
    mod[2][0] = "Sabre massa llarg";
    CHECK(apply() && strstr(said, "cut off") == NULL);
    CHECK(strcmp(seen(SHORT_ROOM), "Massa llarga") == 0 && strcmp(at(BASE + SHORT_ROOM), "Massa l") == 0);
    CHECK(strcmp(seen(NAME), "Sabre massa llarg") == 0 && strcmp(at(BASE + NAME), "Sabre m") == 0);
    mod[1][1] = "Una frase que no s'acaba mai, i mai, i mai de la vida";
    mod[2][0] = "El sabre mes llarg de tot el cel blau";
    CHECK(apply());
    CHECK(strstr(said, "Menu[1] has 53 letters and there is room for 44") != NULL && strlen(seen(SHORT_ROOM)) == 44);
    CHECK(strstr(said, "Names[0] has 37 letters and there is room for 31") != NULL && strlen(seen(NAME)) == 31);

    /* A format that moves leaves its English in place: half of one would lose its arguments. */
    clear_mod();
    mod[1][4] = "%s va donar-ne exactament %d, ni un mes";
    longest[4] = 40;
    CHECK(apply() && strcmp(seen(FORMAT), mod[1][4]) == 0 && strcmp(at(BASE + FORMAT), "%s gave %d") == 0);
    longest[4] = 20;

    /* The conversions must be the English ones, in order. */
    clear_mod();
    mod[1][4] = "%d de %s";
    CHECK(apply() && strcmp(seen(FORMAT), "%s gave %d") == 0 && strstr(said, "Menu[4] needs") != NULL);
    mod[1][4] = "%s: 100% i %d";
    CHECK(apply() && strcmp(seen(FORMAT), "%s: 100% i %d") == 0);
    mod[1][4] = "%s %ld";
    CHECK(apply() && strcmp(seen(FORMAT), "%s gave %d") == 0);

    /* Two words share one English string and have texts of their own. */
    clear_mod();
    mod[1][5] = "Armes";
    CHECK(apply());
    CHECK(strcmp(at(read_word(0x100 + WORDS + 4)), "Armes") == 0 &&
          strcmp(at(read_word(0x100 + WORDS + 8)), "Weapons") == 0);
    clear_mod();
    mod[1][6] = "Objectes";
    CHECK(apply());
    CHECK(strcmp(at(read_word(0x100 + WORDS + 4)), "Weapons") == 0 &&
          strcmp(at(read_word(0x100 + WORDS + 8)), "Objectes") == 0);

    /* The European disc's English, replaced: every text of the tables goes in, and one the tables
     * do not hold stays as the disc's program has it. */
    {
        static const char words[] = "Espera\0Curto\0Apontado\0Diretamente\0%s deu %d";
        uint8_t file[256];
        SkiesStringTable table = {file, make_sot(file, words, sizeof(words), 5)};
        make_dol();
        said[0] = 0;
        free(skies_text_extension);
        skies_text_extension = NULL;
        CHECK(strcmp(skies_region_strings_file("MADEUP", "en"), "english.sot") == 0);
        CHECK(skies_region_strings_apply("MADEUP", "en", dol, sizeof(dol), 1, dol, sizeof(dol), &table, sha1_hex));
        CHECK(strcmp(seen(PLAIN), "Espera") == 0 && strcmp(seen(SHORT_ROOM), "Curto") == 0);
        CHECK(strcmp(at(read_word(0x100 + WORDS)), "Apontado") == 0 && strcmp(seen(DIRECT), "Diretamente") == 0);
        CHECK(strcmp(seen(FORMAT), "%s deu %d") == 0 && strncmp(seen(OWN), "Bounty", 6) == 0);
        CHECK(strcmp(seen(NAME), "Cutlass") == 0);

        /* A patch that moved its strings in the disc's program: the US words point anywhere, and
         * what is left in the strings' places says nothing about their arguments. */
        make_dol();
        said[0] = 0;
        free(skies_text_extension);
        skies_text_extension = NULL;
        strcpy((char *)dol + 0x100 + POINTED, "e %s %d");
        memset(dol + 0x100 + FORMAT, 0, 0x20);
        strcpy((char *)dol + 0x100 + FORMAT, "de um");
        word(0x100 + WORDS, BASE + PLAIN + 3);
        CHECK(skies_region_strings_apply("MADEUP", "en", dol, sizeof(dol), 1, dol, sizeof(dol), &table, sha1_hex));
        CHECK(strcmp(at(read_word(0x100 + WORDS)), "Apontado") == 0 && strcmp(seen(POINTED), "Apontado") == 0);
        CHECK(strcmp(seen(FORMAT), "%s deu %d") == 0 && strstr(said, "needs") == NULL);

        /* The retail file: nothing to do, and nothing said. */
        make_dol();
        said[0] = 0;
        free(skies_text_extension);
        skies_text_extension = NULL;
        retail_tables = 1;
        CHECK(!skies_region_strings_apply("MADEUP", "en", dol, sizeof(dol), 1, dol, sizeof(dol), &table, sha1_hex));
        CHECK(!skies_text_applied() && said[0] == 0 && strcmp(at(BASE + PLAIN), "Wait\x81\x63") == 0);
        retail_tables = 0;
    }

    make_dol();
    CHECK(skies_region_strings_each("MADEUP", dol, sizeof(dol), NULL, visit, NULL) && visited == 10 && visited_limit == 44);

    printf("region_text_tests: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
