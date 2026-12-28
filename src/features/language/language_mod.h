/*
 * Languages made by players (docs/modding/languages.md, decision 0058): a mod folder whose
 * mod.txt has a line `language: <code> <name>` is a language of its own in the language list,
 * chosen with --language <code>. It holds only what its translator wrote:
 *
 *   text/<script>.lua   the dialogue of one field script, by message name, in the form
 *                       --extract-scripts writes the disc's
 *   speakers.lua        the names over the dialogue box: English = translated
 *   menus.lua           the menus', items' and battles' text, by string table and place
 *   files/              pictures, as in any mod
 *
 * all in UTF-8. What it leaves out stays English. The characters get their bytes from
 * text_page.h and are drawn from the game's font or letters.h.
 *
 * This part reads the folder and puts the text in; it needs only Lua, so the units-only
 * preset builds it with its tests. Game thread only.
 */

#ifndef SKIES_LANGUAGE_MOD_H
#define SKIES_LANGUAGE_MOD_H

#include "text_page.h"

#include "../../formats/field_script.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_LANGUAGE_MODS_MAX 32

typedef struct SkiesLanguageMod {
    char code[16];
    char name[64]; /* as the language writes it, UTF-8 */
    char folder[64]; /* in <scripts>/mods */
} SkiesLanguageMod;

/* The language mods in `scripts`/mods, by folder name; the count written, at most `max`. Of
 * two with one code, the first. */
int skies_language_mods(const char *scripts, SkiesLanguageMod *out, int max);

/* Reads the mod whose language is `code`: its characters, its menus and its speakers. NULL
 * after saying why when there is none, or its files cannot be read. */
const SkiesLanguageMod *skies_language_mod_open(const char *scripts, const char *code);
/* The one opened, or NULL. */
const SkiesLanguageMod *skies_language_mod(void);
void skies_language_mod_close(void);

/* Text `index` of string table `table` in the page's bytes, NULL when the mod has none; and
 * the text it gives the US string at `address` by itself (the table "Executable"). */
const unsigned char *skies_language_mod_menu(const char *table, long index, size_t *length);
const unsigned char *skies_language_mod_string(unsigned int address, size_t *length);

/* What skies_language_mod_messages did. */
typedef struct SkiesLanguageModCount {
    unsigned int translated; /* messages with the mod's text */
    unsigned int kept;       /* and those left in English */
} SkiesLanguageModCount;

/*
 * Puts the mod's text for the field script `script` ("me013a") into its messages, by name
 * (or by the key of text a command takes inline), and turns the rest into the page's bytes;
 * `reading` is the disc's own encoding. 0 with `error` when the mod's file does not load; the
 * messages are then in the page's bytes, in English.
 */
int skies_language_mod_messages(const char *script, FsMessages *messages, SkiesTextReading reading,
                                SkiesLanguageModCount *count, char *error, size_t size);

/*
 * What the mod's files say, as they say it (UTF-8), for the translators' tools
 * (language_tools.c): each entry of text/<script>.lua, each of menus.lua, and each of
 * speakers.lua (`key` the English name, `text` the mod's).
 */
typedef struct SkiesLanguageEntry {
    const char *key;     /* a message's name; NULL for a menu's text */
    const char *table;   /* and the menu's table and place */
    long index;
    const char *text;    /* NULL for none; a line's end is the \n the game's text has */
    const char *speaker; /* NULL for none said */
    int no_speaker;      /* speaker = false */
} SkiesLanguageEntry;
typedef void (*SkiesLanguageVisitor)(void *context, const SkiesLanguageEntry *entry);
/* 1; 0 when the mod has no such file; -1 with `error` when it does not load. */
int skies_language_mod_script_entries(const char *script, SkiesLanguageVisitor visit, void *context, char *error,
                                      size_t size);
int skies_language_mod_menu_entries(SkiesLanguageVisitor visit, void *context, char *error, size_t size);
int skies_language_mod_speaker_entries(SkiesLanguageVisitor visit, void *context, char *error, size_t size);
/* The characters drawn as others, "x=y " each, and how many there are. */
const char *skies_language_mod_dropped(int *count);

/* The English name of the speaker the box shows as `shown` (page bytes, `length` of them,
 * without the brackets), or NULL when it is not one the mod renamed. */
const char *skies_language_mod_speaker(const char *shown, size_t length);

#ifdef __cplusplus
}
#endif

#endif
