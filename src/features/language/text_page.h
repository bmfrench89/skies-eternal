/*
 * The characters of a language mod's text (docs/modding/languages.md): a mod is written in
 * UTF-8, and the game reads and draws one byte a character, as the European disc's text is
 * (decision 0046). This gives each character the mod uses a byte.
 *
 * ASCII stays ASCII. A character of Windows-1252 keeps the byte it has there, so the text the
 * European disc's font can draw reads as that disc's does. Any other letter (Polish, Turkish,
 * Greek, Russian) takes a byte from 0x80 to 0xFF the mod's text leaves free. When a mod uses
 * more letters than there are bytes (Vietnamese), the rarest lose an accent.
 *
 * The page is made once, from every text of the mod, before anything is converted: the same
 * mod gives the same bytes on every start, as a save state holds text already converted.
 * Needs nothing from the game (the units-only preset builds it with its tests).
 */

#ifndef SKIES_TEXT_PAGE_H
#define SKIES_TEXT_PAGE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* How bytes are read. */
typedef enum SkiesTextReading {
    SKIES_READ_UTF_8,
    SKIES_READ_SHIFT_JIS,    /* the US disc's text */
    SKIES_READ_WINDOWS_1252, /* the European disc's */
} SkiesTextReading;

/* What a file is written in: UTF-8; or, where its bytes are not, Shift-JIS (the text files
 * --extract-scripts writes hold the disc's bytes); or Windows-1252. */
SkiesTextReading skies_text_reading(const char *text, size_t length);

/* Starts a new page: only ASCII and the punctuation of the game's own text. */
void skies_text_page_begin(void);
/* The page of the European disc's own text: Windows-1252 whole. */
void skies_text_page_windows_1252(void);
/* Counts the characters of `text`. */
void skies_text_page_count(SkiesTextReading reading, const char *text, size_t length);
/* Gives the counted characters their bytes. `dropped`, when not NULL, is called with each one
 * that got none and what is drawn in its place. */
void skies_text_page_build(void (*dropped)(unsigned int unicode, unsigned int instead, void *context), void *context);

/* The character byte `byte` stands for (ASCII for itself), or 0. */
unsigned int skies_text_page_unicode(unsigned int byte);

/*
 * Text in the page's bytes: `out` takes at most `length` bytes, and the number written comes
 * back. A character without a byte loses its accent, or becomes '?'. The game's own
 * punctuation has one form in the page: the Shift-JIS brackets of a speaker's name become
 * the European text's guillemets, full-width letters and digits their ASCII, corner brackets
 * quotation marks.
 */
size_t skies_text_page_convert(SkiesTextReading reading, const char *text, size_t length, unsigned char *out);

/* The same in UTF-8, whatever characters the page has; `out` takes at most 3 * `length` bytes. */
size_t skies_text_to_utf8(SkiesTextReading reading, const char *text, size_t length, char *out);

/* What a mouth does with a character (lip_sync.c): opens for a vowel of any alphabet the port
 * draws, may for a consonant, stays for the rest. */
typedef enum SkiesLetterSound {
    SKIES_SOUND_NONE,
    SKIES_SOUND_CONSONANT,
    SKIES_SOUND_VOWEL,
} SkiesLetterSound;
SkiesLetterSound skies_letter_sound(unsigned int unicode);

/* Appends `unicode` to `out` as UTF-8; the bytes written (at most 4). */
size_t skies_utf8_put(unsigned int unicode, char *out);
/* The character of Windows-1252 byte `byte`, or 0. */
unsigned int skies_windows_1252_unicode(unsigned int byte);

#ifdef __cplusplus
}
#endif

#endif
