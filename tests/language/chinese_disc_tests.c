/*
 * Tests of the Chinese disc's font and words (src/features/language/chinese_disc.c) on a made-up
 * font and a made-up executable: which code is which glyph, a font told by its glyphs, and a word
 * written only where it belongs and fits. Needs no disc.
 */

#include "chinese_disc.h"

#include <stdio.h>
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

static void put32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

/* ---- The font: tables 0 and 1 empty, 2 with two glyphs and 3 with two, one of them packed ---- */

enum { LIST = 0x10, GLYPHS_2 = 0x30, GLYPHS_3 = 0x40, BITMAPS = 0x50, FONT_SIZE = BITMAPS + 3 * 0x120 + 6 };

static uint8_t font[FONT_SIZE];

static void make_font(void) {
    int i;
    memset(font, 0, sizeof(font));
    memcpy(font, "AFNT", 4);
    put32(font + 8, LIST);
    put32(font + 12, 4);
    put32(font + LIST + 16, GLYPHS_2);
    put32(font + LIST + 20, 2);
    put32(font + LIST + 24, GLYPHS_3);
    put32(font + LIST + 28, 2);
    for (i = 0; i < 3; i++) {
        put32(font + (i < 2 ? GLYPHS_2 + i * 8 : GLYPHS_3) + 4, (uint32_t)(BITMAPS + i * 0x120));
        memset(font + BITMAPS + i * 0x120, 0x11 * (i + 1), 0x120);
    }
    font[GLYPHS_3 + 8 + 1] = 1; /* packed: 0xFF bytes of 7, then more than is left of 9 */
    put32(font + GLYPHS_3 + 12, BITMAPS + 3 * 0x120);
    memcpy(font + BITMAPS + 3 * 0x120, "\x07\xFF\x09\xFF", 4);
}

static uint32_t crc_of(int slot) {
    uint8_t glyph[SKIES_CHINESE_GLYPH_BYTES];
    return skies_chinese_glyph(font, sizeof(font), slot, glyph) ? skies_chinese_crc(glyph, sizeof(glyph)) : 0;
}

static void test_codes(void) {
    CHECK(skies_chinese_slot(0x8890) == 0);
    CHECK(skies_chinese_slot(0x88FF) == 111);
    CHECK(skies_chinese_slot(0x8940) == 112);
    CHECK(skies_chinese_slot(0x8A40) == 112 + 192);
    CHECK(skies_chinese_slot(0x888F) == -1);
    CHECK(skies_chinese_slot(0x82A0) == -1); /* a kana */
    CHECK(skies_chinese_slot(0x8920) == -1);
    CHECK(skies_chinese_slot(0x9873) == -1);
    CHECK(skies_chinese_slot('A') == -1);
}

static void test_glyphs(void) {
    uint8_t glyph[SKIES_CHINESE_GLYPH_BYTES];
    CHECK(skies_chinese_crc((const uint8_t *)"123456789", 9) == 0xCBF43926u);
    CHECK(skies_chinese_glyph(font, sizeof(font), 1, glyph) && glyph[0] == 0x22 && glyph[0x11F] == 0x22);
    CHECK(skies_chinese_glyph(font, sizeof(font), 2, glyph) && glyph[0] == 0x33); /* the next table's first */
    CHECK(skies_chinese_glyph(font, sizeof(font), 3, glyph) && glyph[0xFE] == 7 && glyph[0xFF] == 9 &&
          glyph[0x11F] == 9);
    CHECK(!skies_chinese_glyph(font, sizeof(font), 4, glyph));
    CHECK(!skies_chinese_glyph(font, sizeof(font), -1, glyph));
    /* Cut short, or not a font: nothing is read past the end. */
    CHECK(!skies_chinese_glyph(font, BITMAPS + 3 * 0x120 + 1, 3, glyph));
    CHECK(!skies_chinese_glyph(font, BITMAPS + 0x100, 0, glyph));
    CHECK(!skies_chinese_glyph(font, 0x20, 0, glyph));
    CHECK(!skies_chinese_glyph(NULL, 0, 0, glyph));
    font[0] = 'B';
    CHECK(!skies_chinese_glyph(font, sizeof(font), 0, glyph));
    make_font();
}

/* ---- The executable: one section at BASE ---- */

#define BASE 0x80001000u
enum { SECTION = 0x100, SECTION_SIZE = 0x60, DOL_SIZE = SECTION + SECTION_SIZE };

static uint8_t dol[DOL_SIZE];

static void make_dol(void) {
    memset(dol, 0, sizeof(dol));
    put32(dol, SECTION);
    put32(dol + 0x48, BASE);
    put32(dol + 0x90, SECTION_SIZE);
    memcpy(dol + SECTION, "old!", 4);           /* room after it */
    memcpy(dol + SECTION + 0x20, "old!\0x", 6); /* none: a neighbour follows */
    memcpy(dol + SECTION + 0x30, "new?", 4);    /* the translation has it already */
}

static void test_words(void) {
    const SkiesChineseLetter letters[] = {
        {0x4E00, 0x8890, crc_of(0)}, {0x4E8C, 0x8891, crc_of(1)}, {0x4E09, 0x8892, crc_of(2)},
        {0x56DB, 0x8893, crc_of(3)}, {0xFF38, 0x8277, 0},
    };
    const SkiesChineseLetter other[] = {
        {0x4E00, 0x8890, crc_of(0)}, {0x4E8C, 0x8891, 1}, {0x4E09, 0x8892, 2}, {0x56DB, 0x8893, crc_of(3)},
    };
    const uint32_t old = skies_chinese_crc((const uint8_t *)"old!", 4);
    const SkiesChineseWord words[] = {
        {BASE, 4, old, {0xFF38, 0x4E00, 0x56DB}},      /* longer than the old one, and there is room */
        {BASE + 0x20, 4, old, {0x4E00, 0x4E8C, 0x4E09}}, /* no room */
        {BASE + 0x20, 4, old, {0x4E8C}},               /* shorter: fits */
        {BASE + 0x30, 4, old, {0x4E00}},               /* not the retail word */
        {BASE + SECTION_SIZE - 2, 4, old, {0x4E00}},   /* past the section */
        {0x90000000u, 4, old, {0x4E00}},               /* nowhere */
    };
    const uint8_t first[] = {0x82, 0x77, 0x88, 0x90, 0x88, 0x93, 0}, second[] = {0x88, 0x91, 0, 0, 0, 'x'};

    CHECK(skies_chinese_font(font, sizeof(font), letters, 5));
    CHECK(!skies_chinese_font(font, sizeof(font), other, 4)); /* half of them */
    CHECK(!skies_chinese_font(font, sizeof(font), letters + 4, 1));
    CHECK(!skies_chinese_font(NULL, 0, letters, 5));

    make_dol();
    CHECK(skies_chinese_words_apply(dol, sizeof(dol), font, sizeof(font), words, 6, letters, 5) == 2);
    CHECK(memcmp(dol + SECTION, first, sizeof(first)) == 0);
    CHECK(memcmp(dol + SECTION + 0x20, second, sizeof(second)) == 0);
    CHECK(memcmp(dol + SECTION + 0x30, "new?", 5) == 0);
    /* A font without a word's character leaves the word. */
    make_dol();
    CHECK(skies_chinese_words_apply(dol, sizeof(dol), font, sizeof(font), words + 2, 1, other, 4) == 0);
    CHECK(memcmp(dol + SECTION + 0x20, "old!", 5) == 0);
}

/* Every character of the port's own words is in its table of characters. */
static void test_tables(void) {
    int i, n, k;
    for (i = 0; i < skies_chinese_word_count; i++) {
        for (n = 0; n < SKIES_CHINESE_WORD_LETTERS && skies_chinese_words[i].chinese[n] != 0; n++) {
            for (k = 0; k < skies_chinese_letter_count &&
                        skies_chinese_letters[k].unicode != skies_chinese_words[i].chinese[n]; k++) {
            }
            CHECK(k < skies_chinese_letter_count);
        }
        CHECK(n > 0);
    }
}

int main(void) {
    make_font();
    test_codes();
    test_glyphs();
    test_words();
    test_tables();
    printf("chinese disc: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
