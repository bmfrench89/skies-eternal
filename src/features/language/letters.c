/*
 * The letters of assets/language/letters.bin as the game's glyphs (letters.h). The file's
 * layout is letters.py's: "SKL1", a count, the letters' codes rising, and 24 rows of 12
 * four-bit pixels for each.
 */

#include "letters.h"

#include <stddef.h>
#include <string.h>

/* The file, compiled in by cmake/EmbedFile.cmake. */
extern const unsigned char skies_language_letters_bin[];

#define COUNT ((unsigned int)skies_language_letters_bin[4] | (unsigned int)skies_language_letters_bin[5] << 8)
#define CODES (skies_language_letters_bin + 6)
#define PICTURE_BYTES 144
#define ROW_BYTES 6

/* The letter's picture, or NULL. */
static const unsigned char *picture(unsigned int unicode) {
    const unsigned int count = COUNT;
    unsigned int low = 0, high = count;
    while (low < high) {
        const unsigned int middle = low + (high - low) / 2;
        const unsigned int code = (unsigned int)CODES[2 * middle] | (unsigned int)CODES[2 * middle + 1] << 8;
        if (code == unicode) {
            return CODES + 2 * (size_t)count + (size_t)middle * PICTURE_BYTES;
        }
        if (code < unicode) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return NULL;
}

int skies_letter_known(unsigned int unicode) { return picture(unicode) != NULL; }

/*
 * skies_letter_glyph (port).
 * Game: a letter of a language mod, where the game's font has none.
 * In: unicode, the letter; half, which half of the pair glyph it goes in.
 * Out: glyph, 24x24 I4: nine blocks of 8x8 pixels, 32 bytes each, the left pixel of a byte in
 *   its high half, as the game's font holds its own.
 * Side effects: none.
 * Confirmed: tests/language/language_mod_tests.c.
 */
int skies_letter_glyph(unsigned int unicode, int half, unsigned char glyph[SKIES_GLYPH_BYTES]) {
    const unsigned char *rows = picture(unicode);
    int x, y;
    memset(glyph, 0, SKIES_GLYPH_BYTES);
    if (rows == NULL) {
        return 0;
    }
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 12; x += 2) {
            const int at = x + (half ? 12 : 0);
            const int block = (y / 8) * 3 + at / 8;
            glyph[block * 32 + (y % 8) * 4 + (at % 8) / 2] = rows[y * ROW_BYTES + x / 2];
        }
    }
    return 1;
}
