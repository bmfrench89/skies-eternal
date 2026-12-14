/*
 * Languages from a second disc layered over the US one (language.h, decision 0046,
 * docs/language.md).
 *
 * The list of languages: English from the US disc, and the European disc's French, Spanish
 * and German. Nothing here assumes the list's length; a community translation is meant to
 * join it from a mod (decision 0046, step 8). Each entry names the disc it needs and which
 * of that disc's files it takes; the disc itself is opened and lent by disc_source.c, which
 * the voices (voices.c) share.
 */

#include "language.h"

#include "disc_source.h"
#include "platform.h"

#include "../../formats/region_dol.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MODULE "skies::language"

typedef struct Language {
    const char *code;
    const char *name;         /* as the language writes it */
    const char *disc_id;      /* the disc it needs beside the US one; NULL for none */
    SkiesDiscWanted lends;    /* which of that disc's files it takes */
    int script_value;         /* script byte 87 in the European scripts */
    int encoding;
    const char *font_file;
} Language;

/* Which of the European disc's files a European language takes: the field scripts, which
 * carry all four languages behind byte 87, and the font. The menus' string tables and the
 * translated artwork come in step 3 (decision 0046). */
static int european_file(const char *path) {
    size_t n = strlen(path);
    if (skies_disc_same_text(path, "/FontData.EU", sizeof("/FontData.EU"))) {
        return 1;
    }
    return n > 11 && skies_disc_same_text(path, "/field/", 7) && strchr(path + 7, '/') == NULL &&
           skies_disc_same_text(path + n - 4, ".sct", 4);
}

/* Which of the Japanese disc's files Japanese takes: the font, FontData.jp, which draws JIS
 * level 1 kanji as well as the US font's kana and symbols. The field scripts are not lent
 * whole: their text is spliced into the US scripts as they load (field_hook.c), so the US
 * scripts' fixes stay (decision 0048). The executable's strings come from the region map
 * config/regions/GEAJ8P-text.json (region_text.c). */
static int japanese_file(const char *path) {
    return skies_disc_same_text(path, "/FontData.jp", sizeof("/FontData.jp"));
}

/* The European executable pairs the console's language setting with ENGLISH.SOT,
 * GERMAN.SOT, FRENCH.SOT and SPANISH.SOT; its scripts test byte 87 for 0 English, 1 French,
 * 2 Spanish and 3 German (the research thread's measurements, 2026-12-14). */
static const Language languages[] = {
    {"en", "English", NULL, NULL, 0, SKIES_TEXT_SHIFT_JIS, "FontData.US"},
    {"fr", "Fran\xC3\xA7" "ais", SKIES_DISC_EU, european_file, 1, SKIES_TEXT_WINDOWS_1252, "FontData.EU"},
    {"es", "Espa\xC3\xB1ol", SKIES_DISC_EU, european_file, 2, SKIES_TEXT_WINDOWS_1252, "FontData.EU"},
    {"de", "Deutsch", SKIES_DISC_EU, european_file, 3, SKIES_TEXT_WINDOWS_1252, "FontData.EU"},
    {"ja", "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E", SKIES_DISC_JP, japanese_file, 0, SKIES_TEXT_SHIFT_JIS,
     "FontData.jp"},
};
#define LANGUAGE_COUNT ((int)(sizeof(languages) / sizeof(languages[0])))

static const Language *chosen = &languages[0];
static int eu_primary; /* the disc the game runs from is the European one (decision 0047) */
static char wanted[32];
static int executable_text = -1; /* the retail data loader's answer for Japanese; -1 not asked */

const char *skies_language_list(int index, const char **name) {
    if (index < 0 || index >= LANGUAGE_COUNT) {
        return NULL;
    }
    if (name != NULL) {
        *name = languages[index].name;
    }
    return languages[index].code;
}

void skies_language_configure(const char *code, const char *eu) {
    snprintf(wanted, sizeof(wanted), "%s", code != NULL ? code : "");
    if (eu != NULL) {
        skies_disc_configure(SKIES_DISC_EU, eu);
    }
}

void skies_language_use_eu_disc_as_primary(void) { eu_primary = 1; }

int skies_language_active(void) { return chosen != &languages[0]; }

int skies_language_european(void) {
    return eu_primary || (chosen->disc_id != NULL && strcmp(chosen->disc_id, SKIES_DISC_EU) == 0);
}

int skies_language_wants_japanese(void) {
    return strcmp(wanted, "ja") == 0 && skies_disc_path(SKIES_DISC_JP)[0] != 0;
}

void skies_language_executable_text(int applied) { executable_text = applied; }

/*
 * Game: a string the US code reads by its label, in the language's version when the
 * executable text moved it (decision 0048).
 * In: a host pointer to a US string in the retail image. Out: the moved string's host
 *     pointer, or us. Side effects: none.
 * Confirmed: read from the map; the six read sites (shop panels, puzzle, script messages,
 *     node command list, save menu) in ja runs.
 */
const char *skies_language_string(const char *us) {
    uint32_t moved;
    if (us == NULL || !skies_language_japanese()) {
        return us;
    }
    moved = skies_text_moved(skies_guest_address_lookup(us));
    return moved != 0 ? (const char *)skies_host_address(moved) : us;
}

/*
 * Game: whether the text is Japanese, so the text drawing, message window and heap take the
 * Japanese executable's sizes (decision 0048).
 * In: the chosen language and the --eu-disc primary flag. Out: 1 for ja over a US disc.
 * Side effects: none. Confirmed: ja and en runs of the opening.
 */
int skies_language_japanese(void) {
    return !eu_primary && chosen->disc_id != NULL && strcmp(chosen->disc_id, SKIES_DISC_JP) == 0;
}

const char *skies_language_code(void) { return chosen->code; }

int skies_language_script_value(void) { return chosen->script_value; }

int skies_language_text_encoding(void) { return eu_primary ? SKIES_TEXT_WINDOWS_1252 : chosen->encoding; }

const char *skies_language_font_file(void) { return eu_primary ? "FontData.EU" : chosen->font_file; }

/* The game runs from the disc a language would borrow from: its own files are the
 * language's, and nothing is lent. */
static int runs_from(const Language *language) {
    return language->disc_id != NULL && eu_primary && strcmp(language->disc_id, SKIES_DISC_EU) == 0;
}

int skies_language_open(void) {
    const Language *found = NULL;
    int i;

    if (wanted[0] == 0) {
        return 1;
    }
    for (i = 0; i < LANGUAGE_COUNT; i++) {
        if (strcmp(languages[i].code, wanted) == 0) {
            found = &languages[i];
        }
    }
    if (found == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--language %s: no such language: English plays", wanted);
        return 1;
    }
    if (found->disc_id != NULL && !runs_from(found)) {
        if (skies_disc_path(found->disc_id)[0] == 0) {
            skies_log(SKIES_LOG_WARNING, MODULE, "--language %s needs %s (%s <image>): English plays", found->code,
                      skies_disc_name(found->disc_id),
                      strcmp(found->disc_id, SKIES_DISC_EU) == 0 ? "--eu-disc" : "--jp-disc");
            return 1;
        }
        if (skies_disc_get(found->disc_id) == NULL) {
            skies_log(SKIES_LOG_WARNING, MODULE, "--language %s: %s could not be used: English plays", found->code,
                      skies_disc_name(found->disc_id));
            return 1;
        }
    }
    if (strcmp(found->code, "ja") == 0 && executable_text == 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--language ja: the Japanese executable's text could not be laid over "
                  "the US one (above): English plays");
        return 1;
    }
    chosen = found;
    skies_log(SKIES_LOG_INFO, MODULE, "language: %s (%s)%s%s", chosen->name, chosen->code,
              chosen->disc_id ? ", from " : "", chosen->disc_id ? skies_disc_path(chosen->disc_id) : "");
    return 1;
}

void skies_language_files(SkiesLanguageFileVisitor visit, void *context) {
    int lent;
    if (!skies_language_active() || chosen->disc_id == NULL || runs_from(chosen)) {
        return;
    }
    lent = skies_disc_files(skies_disc_get(chosen->disc_id), chosen->lends, visit, context);
    skies_log(SKIES_LOG_INFO, MODULE, "%s: %d files from %s", chosen->name, lent, skies_disc_name(chosen->disc_id));
}
