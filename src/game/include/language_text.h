/*
 * What the game's code asks of the port's languages (src/features/language/language.h has the
 * rest): which language plays, where it places a text by that, and the text itself where the
 * executable's map moved it (decisions 0046, 0048 and 0049). Each use says so with a
 * "skies: language" comment.
 */

#ifndef LANGUAGE_TEXT_H
#define LANGUAGE_TEXT_H

/* skies_language_script_value's answers. The European executable asks its language getter
 * (0x801DD188: 1 English, 2 German, 3 French, 4 Spanish) where the port tests these. */
enum {
    SKIES_SCRIPT_ENGLISH = 0, /* and Japanese */
    SKIES_SCRIPT_FRENCH = 1,
    SKIES_SCRIPT_SPANISH = 2,
    SKIES_SCRIPT_GERMAN = 3
};

extern int skies_language_european(void);
extern int skies_language_script_value(void);
extern int skies_language_fan_text(void); /* a player's words, of any length (decision 0058) */
extern const char *skies_language_string(const char *us);
extern const char *skies_language_text_at(unsigned int address, const char *us);
extern const char *skies_language_wide_character(const char *us);

#endif
