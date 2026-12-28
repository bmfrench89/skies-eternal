/*
 * The translators' tools: --export-language, --check-language and --share-language
 * (language_tools.c, docs/modding/languages.md, decision 0058). Each runs once the language is
 * open, without the game, and returns 0 after logging why when it could not do its work.
 */

#ifndef SKIES_LANGUAGE_TOOLS_H
#define SKIES_LANGUAGE_TOOLS_H

#include "../../formats/field_script.h"

int skies_export_language(const char *folder);
int skies_check_language(const char *report);
int skies_share_language(const char *folder);

/* Calls `visit` with each field script of the disc the game runs from, by name ("me013a"), and
 * its messages (field_hook.c); 0 when the disc's folder cannot be read. */
int skies_field_scripts_each(void (*visit)(void *context, const char *name, FsMessages *messages), void *context);
/* The messages of one field script's bytes (the caller frees them), or 0. */
int skies_field_script_messages(const char *name, const void *data, unsigned int length, FsMessages *messages);

/* The US-layout main.dol before any language's text (retail_data.c), and whether it was built
 * from the European disc's. */
const unsigned char *skies_retail_data_plain_dol(unsigned int *size, int *rebuilt);

#endif
