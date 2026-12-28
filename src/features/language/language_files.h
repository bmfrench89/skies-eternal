/*
 * The text files of a language mod as text: how --export-language and --share-language write
 * them and what --check-language says about a line (language_tools.c, decision 0058). All in
 * UTF-8, with the field scripts' codes (\n, \e) as the disc has them. Needs nothing from the
 * game (tests/language/language_mod_tests.c).
 */

#ifndef SKIES_LANGUAGE_FILES_H
#define SKIES_LANGUAGE_FILES_H

#include "../../formats/field_script.h"

#include <stddef.h>

#define SKIES_DIALOGUE_LETTERS 49 /* the longest line of the four languages' dialogue */
#define SKIES_DIALOGUE_LINES 4    /* and the most lines of one box (three in English) */

/* `text` as a Lua string that reads as the text does: [[...]], or quoted where that cannot be. */
void skies_language_put_string(FsBuffer *out, const char *text);
/* The same always quoted, for a table's key: [ and [[ would run together. */
void skies_language_put_quoted(FsBuffer *out, const char *text);

/* A dialogue message's speaker and its text: "\h(<<Name>>)Text" gives the name, with its
 * spaces, in `speaker` ("" for none) and returns where the text starts. */
const char *skies_language_split(const char *message, char *speaker, size_t size);

/* What is wrong with a translated line of dialogue, in `out`; 0 when nothing is. */
int skies_language_line_problem(const char *text, char *out, size_t size);

#endif
