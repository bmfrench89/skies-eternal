/*
 * The Chinese disc: a fan translation of Eternal Arcadia Legends into Simplified Chinese, written
 * over the Japanese disc in its own places (docs/language.md, "Chinese"). The GameCube version is
 * by 鸿辉社, from SGGG's translation of the Dreamcast game.
 *
 * It is still GEAJ8P, and its text is still two-byte codes; what the codes from 0x8890 on draw is
 * what changed, since FontData.jp holds Chinese characters there in an order of its own. So the
 * font is what tells the disc from the Japanese one, and the only place that says what a code
 * means.
 *
 * Works on a font file's bytes as the disc holds them (big-endian), and needs no disc itself.
 */
#ifndef SKIES_CHINESE_DISC_H
#define SKIES_CHINESE_DISC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The font's glyphs are 24 by 24, four bits a pixel, in tiles of 8 by 8. */
#define SKIES_CHINESE_GLYPH_SIDE 24
#define SKIES_CHINESE_GLYPH_BYTES 0x120

/* A character the port writes itself: the code the disc's font draws it at, and the CRC-32 of
 * that glyph, which says the font at hand has it there. */
typedef struct SkiesChineseLetter {
    uint16_t unicode;
    uint16_t code;
    uint32_t glyph_crc;
} SkiesChineseLetter;

#define SKIES_CHINESE_WORD_LETTERS 6

/* A word the translation left in Japanese: where the Japanese executable has it, its length and
 * CRC-32, and the Chinese for it (Unicode, ending with a 0 where shorter). */
typedef struct SkiesChineseWord {
    uint32_t address;
    uint32_t length;
    uint32_t crc;
    uint16_t chinese[SKIES_CHINESE_WORD_LETTERS];
} SkiesChineseWord;

extern const SkiesChineseLetter skies_chinese_letters[];
extern const int skies_chinese_letter_count;
extern const SkiesChineseWord skies_chinese_words[];
extern const int skies_chinese_word_count;

/* The CRC-32 (IEEE) of `length` bytes. */
uint32_t skies_chinese_crc(const uint8_t *data, size_t length);

/* Where the font keeps the character of `code` among its kanji, counted over tables 2 to 7; -1
 * for a code that is not one (kana, letters and marks, which the translation left alone). */
int skies_chinese_slot(unsigned int code);

/* The glyph at `slot` of the font file, unpacked. Returns 0 when the font has none there. */
int skies_chinese_glyph(const uint8_t *font, size_t length, int slot, uint8_t glyph[SKIES_CHINESE_GLYPH_BYTES]);

/* Whether the font draws Chinese where the Japanese one draws kanji: three quarters of `letters`
 * at least are the glyphs they should be. */
int skies_chinese_font(const uint8_t *font, size_t length, const SkiesChineseLetter *letters, int letter_count);

/* Writes `words` over the Japanese ones in the Japanese executable `dol`, each only where the
 * retail word still stands, the font has every character of the new one, and it fits. Returns how
 * many it wrote. */
int skies_chinese_words_apply(uint8_t *dol, size_t dol_length, const uint8_t *font, size_t font_length,
                              const SkiesChineseWord *words, int word_count, const SkiesChineseLetter *letters,
                              int letter_count);

#ifdef __cplusplus
}
#endif

#endif
