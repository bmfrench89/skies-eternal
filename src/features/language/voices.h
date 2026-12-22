/*
 * The voices: English, the US disc's cast, or Japanese, the Japanese disc's (docs/language.md).
 *
 * The voices are a setting of their own, apart from the text's language: the Japanese
 * Legends disc (GEAJ8P, --jp-disc) carries the same game with Japanese voice clips, and the
 * same scenes ask for them by the same names, so its voice files are lent to the DVD overlay
 * in place of the US disc's and nothing else changes. Game thread only.
 */

#ifndef SKIES_VOICES_H
#define SKIES_VOICES_H

#include "disc_source.h"

/* --voices <code> ("en" or "ja"), before skies_voices_open. */
void skies_voices_configure(const char *code);

/* Opens the disc the chosen voices need, after skies_language_open. A missing or wrong
 * disc is reported and the English voices play. */
void skies_voices_open(void);

/* The voice files lent, for the DVD overlay (mod_files.c); nothing for English. */
void skies_voices_files(SkiesLanguageFileVisitor visit, void *context);

/* Whether the Japanese voices take the Japanese disc's file at `path` ("/sound/141_l.dsp"). */
int skies_voices_borrows(const char *path);

/* The voices playing: "en" or "ja". */
const char *skies_voices_code(void);

#endif
