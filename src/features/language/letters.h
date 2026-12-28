/*
 * The letters the port draws for a language mod (docs/modding/languages.md): the ones the
 * game's own font lacks, from assets/language/letters.bin (Noto Sans Mono, drawn at the game
 * font's size by tools/language/letters.py). Needs nothing from the game.
 */

#ifndef SKIES_LETTERS_H
#define SKIES_LETTERS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Whether there is a picture of the letter. */
int skies_letter_known(unsigned int unicode);

/* A glyph of the game's font is 24x24 pixels of I4 texture, two characters side by side. */
#define SKIES_GLYPH_BYTES 0x120

/* Draws `unicode` in the left (`half` 0) or right (1) half of a glyph, the other half blank.
 * Returns 0, with the glyph blank, for a letter there is no picture of. */
int skies_letter_glyph(unsigned int unicode, int half, unsigned char glyph[SKIES_GLYPH_BYTES]);

#ifdef __cplusplus
}
#endif

#endif
