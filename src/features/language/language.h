/*
 * Languages from a second disc layered over the US one (decision 0046, docs/language.md).
 *
 * The port keeps a list of languages. English is the US disc alone. The European disc
 * (GEAP8P, --eu-disc) adds French, Spanish and German: its field scripts carry all four
 * languages, each line behind a test of script byte 87, its text is Windows-1252 single
 * bytes, and its font is FontData.EU. With one of those chosen (--language), the European
 * files are served in place of the US disc's through aurora's DVD overlay, beside the mods'
 * files (mod_files.c), and the game's text path reads single bytes. The other discs are
 * opened and lent by disc_source.c.
 *
 * A player can add a language too, as a mod (language_mod.h, decision 0058): it needs no disc,
 * and its text is single bytes in a page of its own.
 *
 * Only the game thread calls these.
 */

#ifndef SKIES_LANGUAGE_H
#define SKIES_LANGUAGE_H

#include <stddef.h>

#include "disc_source.h"

/* How a language's text is encoded. */
enum {
    SKIES_TEXT_SHIFT_JIS = 0,    /* the US disc: ASCII and two-byte Shift-JIS */
    SKIES_TEXT_WINDOWS_1252 = 1, /* the European disc: one byte a character */
    SKIES_TEXT_MOD = 2,          /* a language mod: one byte a character, by text_page.h */
};

/* --language <code> and --eu-disc <path> (skies_disc_configure for SKIES_DISC_EU; NULL
 * leaves it as it is), before skies_language_open. A code the list does not have is
 * reported there and English plays. */
void skies_language_configure(const char *code, const char *eu_disc);

/* The disc the game runs from is the European one (decision 0047, src/formats/region_dol.c,
 * which calls this when it finds the European main.dol): the text is single-byte, the font
 * FontData.EU, the field scripts the European ones (English with byte 87 at 0), and a
 * European language needs no second disc. Before skies_language_open. */
void skies_language_use_eu_disc_as_primary(void);

/* The disc the game runs from (--disc), before skies_language_open: from the European disc
 * alone, a European language's pictures with words are served from it under the US names. */
void skies_language_primary_disc(const char *path);

/* Opens what the chosen language needs (its disc, through skies_disc_get), once the
 * disc the game runs from is open and its main.dol read (skies_retail_data_load). Returns 0 only when the game cannot go on; a language whose source is
 * missing is reported and English plays. */
int skies_language_open(void);

/* The files the chosen language lends, for the DVD overlay (mod_files.c); nothing for
 * English. */
void skies_language_files(SkiesLanguageFileVisitor visit, void *context);

/* Whether any language takes the file at `path` ("/field/a002a.sct") from the disc with game id
 * `id`, whichever language is chosen: what an imported disc keeps (disc_import.h). A new read
 * of a language's disc is added here, with SKIES_DISC_IMPORT_VERSION raised. */
int skies_language_borrows(const char *id, const char *path);

/* Whether a picture with words is taken from the model file at `path` (word_pictures.c). */
int skies_language_picture_file(const char *path);

/* The name tag (portrait above, name below) in party member `member`'s unpacked battle model,
 * bchara/ma<member>.mld as it is on the disc: its image, from the GCIX chunk on, or NULL. Any
 * thread. */
const unsigned char *skies_language_name_tag(const unsigned char *file, size_t length, int member, size_t *size);

/* Nonzero when a language other than English plays. */
int skies_language_active(void);

/* Nonzero when the game runs from the chosen language's own disc, whose files need no
 * lending. */
int skies_language_runs_from_its_disc(void);
/* Nonzero when the disc the game runs from is the European one, whatever language plays. */
int skies_language_european_main_disc(void);

/* A model file whose texture table is in host byte order and whose images are not registered
 * yet: its pictures with words become the language's (word_pictures.c). Game thread. */
void skies_language_word_pictures(void *archive);

/* Nonzero when the field scripts are the European disc's (a European language, or the
 * European disc as the only one): script byte 87 then picks their language, and the Lua
 * converted from the US scripts does not apply. */
int skies_language_european(void);

/* Nonzero when Japanese plays, or Chinese from its fan translation (decision 0048): the Japanese disc's font, with its glyph
 * ranges and a larger text heap, the Japanese message window's spacing and speed, the
 * Japanese field scripts' text spliced into the US scripts, and the Japanese executable's
 * strings. The text stays two-byte Shift-JIS, so everything gated on the encoding stays US. */
int skies_language_japanese(void);

/* Before skies_language_open, for the retail data loader: --language ja was asked for and
 * --jp-disc given, so the executable's Japanese text is wanted (decision 0048), or --language zh
 * and a --jp-disc that is the Chinese translation. ja with that disc becomes zh here. */
int skies_language_wants_japanese(void);
/* The Japanese disc's executable, before its text is taken: the words the Chinese translation
 * left in Japanese become Chinese. Does nothing for Japanese. */
void skies_language_japanese_dol(unsigned char *dol, size_t length);

/* Nonzero when Chinese plays: skies_language_japanese holds too, and the text's codes from
 * 0x8890 on are the translation's own (chinese_disc.h). */
int skies_language_chinese(void);
/* Whether the disc image at `path` is the Chinese translation (the launcher's check; it opens and
 * closes the image, any thread). */
int skies_language_chinese_check(const char *path);

/* The first of the private-use characters that stand for the Chinese font's own, one a slot
 * (chinese_disc.h): nothing says which character each of its 2,900 glyphs is, so the port's own
 * screens draw the glyph itself. */
#define SKIES_CHINESE_UNICODE 0xE000u
#define SKIES_CHINESE_SLOTS 3056
/* The character a two-byte code of the Japanese or Chinese text stands for, or 0: code page 932's,
 * or with Chinese, from 0x8890 on, a private-use one. */
unsigned int skies_language_unicode(unsigned int code);
/* The Chinese font's glyph at `slot`, 24 by 24, a byte a pixel (0 to 255). 0 when it is blank or
 * there is none. */
int skies_language_chinese_glyph(int slot, unsigned char glyph[24 * 24]);

/* The retail data loader's answer: whether the Japanese executable text was applied. Without
 * it, skies_language_open plays English. */
void skies_language_executable_text(int applied);

/* For the retail data loader: the European language asked for, whose strings replace the
 * executable's (decision 0049), and the disc they come from; NULL when there is none. */
const char *skies_language_strings(SkiesDisc **disc);

/* For the retail data loader, after the disc's DOL is known: reads the language mod
 * --language asks for, and returns the folder's name under mods/ for the log; NULL when the
 * language asked for is not a mod's. Its text is then in language_mod.h. */
const char *skies_language_open_mod(void);
/* The loader's answer: whether the mod's menu text was applied. Without it English plays. */
void skies_language_mod_text(int applied);

/* Nonzero when a language mod plays. */
int skies_language_is_mod(void);

/* Text the code reads directly at US address `us` (the port's label for it), or the language's
 * text when the executable map moved it elsewhere (decisions 0048 and 0049). Each read site of such text says
 * so with a "skies: language" comment. */
const char *skies_language_string(const char *us);

/* The same for text the port's code holds as a literal: `us`, whose US address is `address`. */
const char *skies_language_text_at(unsigned int address, const char *us);

/* A full-width digit or capital the code holds as one Shift-JIS pair, as the plain character where
 * the text is read a byte at a time; any other text as it is. */
const char *skies_language_wide_character(const char *us);

/* Nonzero when the menus are in words a player wrote (a language mod, or a disc a fan translation
 * changed), which can be longer than any the game's screens were laid out for. */
int skies_language_fan_text(void);

/* The chosen language's code ("en", "fr", ...). */
const char *skies_language_code(void);

/* The value the European scripts test in script byte 87 (0 English, 1 French, 2 Spanish,
 * 3 German; language_text.h names them for the game's code). */
int skies_language_script_value(void);

/* SKIES_TEXT_SHIFT_JIS or SKIES_TEXT_WINDOWS_1252: how the game's text is read. */
int skies_language_text_encoding(void);

/* The game's font file in the disc's root: "FontData.US", or "FontData.EU" for a European
 * language. */
const char *skies_language_font_file(void);

/* The glyph of character `code` when the port draws it itself: a language mod's letter that
 * the game's font does not have (letters.h). `glyph` takes the font's 0x120 bytes. 0 when the
 * game's font has it. */
int skies_language_glyph(int code, unsigned char *glyph);

/* The Unicode character a two-byte Shift-JIS code (lead byte high, 0x81 to 0x98, as the text
 * decoder reads it) stands for in Microsoft's code page 932, or 0 where it stands for none
 * (src/features/language/shift_jis.c; the table is tools/language/shift_jis.py's). */
unsigned int skies_shift_jis_unicode(unsigned int code);

/* Calls `visit` with every character skies_shift_jis_unicode can return, in code order. */
void skies_shift_jis_characters(void (*visit)(unsigned int unicode, void *context), void *context);

/* The code of the language list's entry `index` (0 is English), or NULL past the end; with
 * its name as the language writes it, for the launcher and --help. */
const char *skies_language_list(int index, const char **name);

#endif
