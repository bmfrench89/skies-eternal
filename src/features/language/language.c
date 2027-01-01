/*
 * Languages from a second disc layered over the US one (language.h, decision 0046,
 * docs/language.md).
 *
 * The list of languages: English from the US disc, the European disc's French, Spanish and
 * German, the Japanese disc's Japanese, and Chinese from a fan translation of that disc
 * (chinese_disc.h). A language a player made joins it from a mod (language_mod.c, decision 0058):
 * the one --language names, once its folder is read. Each entry names the disc it needs and which
 * of that disc's files it takes; the disc itself is opened and lent by disc_source.c, which
 * the voices (voices.c) share.
 */

#include "language.h"

#include "chinese_disc.h"
#include "disc_source.h"
#include "language_mod.h"
#include "letters.h"
#include "platform.h"
#include "../scripting/scripting.h"

#include "../../formats/region_dol.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::language"

/* A picture with words drawn into it (a texture or sprite sheet) that the language's disc
 * holds in its own version: the file `from` on that disc is served as `as`, the path the US
 * code opens (docs/language.md, "Pictures with words"). In `from`, %c stands for the
 * language's letter and %d for its script byte 87. */
typedef struct Swap {
    const char *as;
    const char *from;
} Swap;

typedef struct Language {
    const char *code;
    const char *name;         /* as the language writes it */
    const char *disc_id;      /* the disc it needs beside the US one; NULL for none */
    SkiesDiscWanted lends;    /* which of that disc's files it takes, at their own paths */
    const Swap *swaps;        /* and its pictures with words, ending with a NULL `as` */
    int letter;               /* the European disc's file-name letter: 'f', 's', 'g' */
    int script_value;         /* script byte 87 in the European scripts */
    int encoding;
    const char *font_file;
} Language;

/* Which of the European disc's files a European language takes at their own paths: the
 * field scripts, which carry all four languages behind byte 87, the font, and the models of
 * the two maps whose European scripts choose a model by language: ME090A.sct (the game-over
 * screen: a090a0.mld to a090a3.mld, by byte 87, with a090a.mld left a stub) and ME297A.sct
 * (the title's attract scene: a297ae.mld, a297af.mld, a297as.mld, a297ag.mld). The US disc has
 * neither set, so a European script without them asks for files that are not there. Also the
 * European sprite layouts that go with the pictures below: the battle menus' (hrsbincw.bin)
 * and the field menu's (HrsBin_Status.mll; with the US one the French and German labels were
 * cut off, "Vo" for "Volonté", 2026-12-15). The executable's strings come from the disc's
 * string tables (decision 0049, region_text.c). */
static int european_file(const char *path) {
    size_t n = strlen(path);
    if (skies_disc_same_text(path, "/FontData.EU", sizeof("/FontData.EU")) ||
        skies_disc_same_text(path, "/battle/hrsbincw.bin", sizeof("/battle/hrsbincw.bin")) ||
        skies_disc_same_text(path, "/field/HrsBin_Status.mll", sizeof("/field/HrsBin_Status.mll")) ||
        skies_disc_same_text(path, "/field/a090a", 12) || skies_disc_same_text(path, "/field/a297a", 12)) {
        return 1;
    }
    return n > 11 && skies_disc_same_text(path, "/field/", 7) && strchr(path + 7, '/') == NULL &&
           skies_disc_same_text(path + n - 4, ".sct", 4);
}

/* The European pictures with words, as the European executable picks them by the console's
 * language (its getter at 0x801DD188: 2 German, 3 French, 4 Spanish, anything else English)
 * or by script byte 87 (the ending and the capture texture). The English file keeps the US
 * name, except save_hrse.mll for the US save_hrs.mll; the label the US code reads holds
 * either name, depending on the disc the data came from, so both are served. Read from the
 * European executable, 2026-12-15 (the function each comes from in the comment). */
static const Swap european_swaps[] = {
    {"/title/ts900000.mld", "/title/ts900000%c.mld"},      /* title_screen_setup: Press Start, the menu */
    {"/title/warning.mld", "/title/warning%c.mld"},        /* title_state2_load_boot_models */
    {"/battle/command.mld", "/battle/command%c.mld"},      /* aram_cache_fill_step: the command ring */
    {"/battle/pcwindow.mld", "/battle/pcwindow%c.mld"},    /* aram_cache_fill_step: the party window */
    {"/battle/stsicon.mld", "/battle/stsicon%c.mld"},      /* battle_shared_model_load */
    {"/field/stsicon.mld", "/field/stsicon%c.mld"},        /* ship_shared_model_load */
    {"/field/HrsBin_sbp.mll", "/field/HrsBin_sbp%c.mll"},  /* ship_gauge_group_load_resources */
    {"/field/Sprite00.mld", "/field/Sprite00%c.mld"},      /* menu_sprite_model_load */
    {"/field/save_hrs.mll", "/field/save_hrs%c.mll"},      /* save_menu_load_shared_resources */
    {"/field/save_hrse.mll", "/field/save_hrs%c.mll"},
    {"/field/shop_hrse.mll", "/field/shop_hrs%c.mll"},     /* shop_screen_task_step */
    {"/field/ts000110.gvr", "/field/ts000110%c.gvr"},      /* capture_reload_texture, by byte 87 */
    {"/ending/sr.mll", "/ending/sr%d.mll"},                /* ending_task_step, by byte 87 */
    {"/ending/srok.mll", "/ending/srok%d.mll"},
    {NULL, NULL},
};

/* Which of the Japanese disc's files Japanese takes at their own paths: the font,
 * FontData.jp, which draws JIS level 1 kanji as well as the US font's kana and symbols. The
 * field scripts are not lent whole: their text is spliced into the US scripts as they load
 * (field_hook.c), so the US scripts' fixes stay (decision 0048). The executable's strings
 * come from the region map config/regions/GEAJ8P-text.json (region_text.c). */
static int japanese_file(const char *path) {
    return skies_disc_same_text(path, "/FontData.jp", sizeof("/FontData.jp"));
}

/* The Japanese pictures with words: the Japanese disc's versions of the files the European
 * executable picks by language, with the sprite layouts that go with them (hrsbincw.bin,
 * hrsbinpcwin.bin, HrsBin_Status.mll) and the battle cursor's labels. Compared on the two
 * discs, 2026-12-15. The shop's needs nothing: the Japanese code opens shop_hrs.mll where the
 * US code opens shop_hrse.mll, the text map already gives the US code that name, and the US
 * disc's shop_hrs.mll is the Japanese one, unused by the US game. */
static const Swap japanese_swaps[] = {
    {"/title/ts900000.mld", "/title/ts900000.mld"},
    {"/title/warning.mld", "/title/warning.mld"},
    {"/battle/command.mld", "/battle/command.mld"},
    {"/battle/hrsbincw.bin", "/battle/hrsbincw.bin"},
    {"/battle/pcwindow.mld", "/battle/pcwindow.mld"},
    {"/battle/hrsbinpcwin.bin", "/battle/hrsbinpcwin.bin"},
    {"/battle/btlcursor.mld", "/battle/btlcursor.mld"},
    {"/battle/stsicon.mld", "/battle/stsicon.mld"},
    {"/field/HrsBin_sbp.mll", "/field/HrsBin_sbp.mll"},
    {"/field/HrsBin_Status.mll", "/field/HrsBin_Status.mll"},
    {"/field/Sprite00.mld", "/field/Sprite00.mld"},
    {"/field/ts000110.gvr", "/field/ts000110.gvr"},
    {"/ending/sr.mll", "/ending/sr.mll"},
    {"/ending/srok.mll", "/ending/srok.mll"},
    {NULL, NULL},
};

/* Which files Chinese takes from the translated Japanese disc (chinese_disc.h) at their own
 * paths: the font, and the models that are nothing but pictures the translation redrew and the
 * Japanese and US discs hold alike, so that Japanese and English need neither: the shop's
 * (shop_hrs.mll, which the text map has the US code open), the discovery message's, the name tags
 * of a scene's people (a102?.mld, b??.mld, default.mld), and the title demonstration's captions
 * (a297a.mld: the US disc has English pictures in a file otherwise the same). Compared over the
 * three discs and the US one, 2026-12-31. Its other pictures are the ones Japanese takes. */
static int chinese_file(const char *path) {
    static const char *const files[] = {
        "/field/shop_hrs.mll", "/field/HrsBin_Hakken.mll", "/field/HRSBin.mld",  "/field/KKenGet.mld",
        "/field/sbp_hrs1.mld", "/field/sbp_hrs2.mld",      "/field/ts900000.mld", "/field/a297a.mld",
        "/field/default.mld",
    };
    size_t i;
    if (japanese_file(path)) {
        return 1;
    }
    for (i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        if (skies_disc_same_text(path, files[i], strlen(files[i]) + 1)) {
            return 1;
        }
    }
    return (strlen(path) == strlen("/field/a102a.mld") && skies_disc_same_text(path, "/field/a102", 11) &&
            skies_disc_same_text(path + 12, ".mld", 5)) ||
           (strlen(path) == strlen("/field/b00.mld") && skies_disc_same_text(path, "/field/b", 8) &&
            path[8] >= '0' && path[8] <= '9' && path[9] >= '0' && path[9] <= '9' &&
            skies_disc_same_text(path + 10, ".mld", 5));
}

/* The European executable pairs the console's language setting with ENGLISH.SOT,
 * GERMAN.SOT, FRENCH.SOT and SPANISH.SOT; its scripts test byte 87 for 0 English, 1 French,
 * 2 Spanish and 3 German (the research thread's measurements, 2026-12-14). */
static const Language languages[] = {
    {"en", "English", NULL, NULL, NULL, 0, 0, SKIES_TEXT_SHIFT_JIS, "FontData.US"},
    {"fr", "Fran\xC3\xA7" "ais", SKIES_DISC_EU, european_file, european_swaps, 'f', 1, SKIES_TEXT_WINDOWS_1252,
     "FontData.EU"},
    {"es", "Espa\xC3\xB1ol", SKIES_DISC_EU, european_file, european_swaps, 's', 2, SKIES_TEXT_WINDOWS_1252,
     "FontData.EU"},
    {"de", "Deutsch", SKIES_DISC_EU, european_file, european_swaps, 'g', 3, SKIES_TEXT_WINDOWS_1252,
     "FontData.EU"},
    {"ja", "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E", SKIES_DISC_JP, japanese_file, japanese_swaps, 0, 0,
     SKIES_TEXT_SHIFT_JIS, "FontData.jp"},
    {"zh", "\xE4\xB8\xAD\xE6\x96\x87", SKIES_DISC_JP, chinese_file, japanese_swaps, 0, 0, SKIES_TEXT_SHIFT_JIS,
     "FontData.jp"},
};
#define LANGUAGE_COUNT ((int)(sizeof(languages) / sizeof(languages[0])))

/* English from the European disc alone: the US code opens save_hrs.mll, the US file, which
 * that disc keeps but its own code never opens; it draws the European English save_hrse.mll
 * (0x801A7DD8), served here under the US name. */
static const Swap european_english_swaps[] = {
    {"/field/save_hrs.mll", "/field/save_hrse.mll"},
    {NULL, NULL},
};

/* The language mod --language names, once the retail data loader has read it. */
static Language mod_language = {NULL, NULL, NULL, NULL, NULL, 0, 0, SKIES_TEXT_MOD, "FontData.US"};

static const Language *chosen = &languages[0];
static int eu_primary; /* the disc the game runs from is the European one (decision 0047) */
static char primary[1024]; /* the disc the game runs from (--disc) */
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

void skies_language_primary_disc(const char *path) { snprintf(primary, sizeof(primary), "%s", path ? path : ""); }

int skies_language_active(void) { return chosen != &languages[0]; }

int skies_language_is_mod(void) { return chosen == &mod_language; }

/*
 * skies_language_open_mod (port).
 * Game: a language made by a player, chosen with --language.
 * In: the wanted language and the scripts folder.
 * Out: its folder's name under mods/, or NULL when --language names no mod.
 * Side effects: reads the mod (skies_language_mod_open), which makes the text's page.
 * Confirmed: tests/language/language_mod_tests.c for the reading; a Catalan and a Russian mod
 *   over the US disc and from the European disc alone (docs/language.md, "Language mods").
 */
const char *skies_language_open_mod(void) {
    const char *scripts = skies_scripts_folder();
    const SkiesLanguageMod *mod;
    int i;
    for (i = 0; i < LANGUAGE_COUNT; i++) {
        if (strcmp(languages[i].code, wanted) == 0) {
            return NULL;
        }
    }
    if (wanted[0] == 0) {
        return NULL;
    }
    if (scripts == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--language %s: a language mod needs the scripts folder, which --no-scripts "
                  "turns off", wanted);
        return NULL;
    }
    mod = skies_language_mod_open(scripts, wanted);
    return mod != NULL ? mod->folder : NULL;
}

void skies_language_mod_text(int applied) {
    const SkiesLanguageMod *mod = skies_language_mod();
    if (!applied || mod == NULL) {
        skies_language_mod_close();
        return;
    }
    mod_language.code = mod->code;
    mod_language.name = mod->name;
    mod_language.font_file = eu_primary ? "FontData.EU" : "FontData.US";
    /* Its files/ and tables win over the other mods', which load after this. */
    skies_script_choose_language(mod->folder);
}

int skies_language_glyph(int code, unsigned char *glyph) {
    unsigned int unicode;
    if (!skies_language_is_mod() || code < 0x80 || code >= 0x100) {
        return 0;
    }
    unicode = skies_text_page_unicode((unsigned int)code);
    if (eu_primary && unicode == skies_windows_1252_unicode((unsigned int)code)) {
        return 0; /* FontData.EU has it */
    }
    skies_letter_glyph(unicode, code & 1, glyph);
    return 1;
}

int skies_language_european(void) {
    return eu_primary || (chosen->disc_id != NULL && strcmp(chosen->disc_id, SKIES_DISC_EU) == 0);
}

/* The Chinese disc's font, once --jp-disc is known to be one; kept for the dialogue log. */
static unsigned char *chinese_font;
static size_t chinese_font_length;

/* `disc`'s FontData.jp when it draws Chinese, for the caller to free; else NULL. */
static unsigned char *read_chinese_font(SkiesDisc *disc, size_t *length) {
    unsigned char *font = disc != NULL ? skies_disc_read(disc, "/FontData.jp", length) : NULL;
    if (font != NULL && !skies_chinese_font(font, *length, skies_chinese_letters, skies_chinese_letter_count)) {
        free(font);
        font = NULL;
    }
    return font;
}

/*
 * skies_language_chinese_disc (port).
 * Game: whether the Japanese disc given is the fan translation into Chinese (docs/language.md).
 * In: the disc --jp-disc names. Out: 1 when its font draws Chinese.
 * Side effects: opens the disc, the first time.
 * Confirmed: 1 for the translation and 0 for the Japanese disc, in zh and ja runs, 2026-12-31.
 */
static int skies_language_chinese_disc(void) {
    static int asked;
    if (!asked && skies_disc_path(SKIES_DISC_JP)[0] != 0) {
        asked = 1;
        chinese_font = read_chinese_font(skies_disc_get(SKIES_DISC_JP), &chinese_font_length);
    }
    return chinese_font != NULL;
}

int skies_language_chinese_check(const char *path) {
    SkiesDisc *disc = skies_disc_open(path);
    size_t length = 0;
    unsigned char *font = read_chinese_font(disc, &length);
    const int chinese = font != NULL;
    free(font);
    skies_disc_close(disc);
    return chinese;
}

int skies_language_wants_japanese(void) {
    if (skies_disc_path(SKIES_DISC_JP)[0] == 0) {
        return 0;
    }
    if (strcmp(wanted, "ja") == 0 && skies_language_chinese_disc()) {
        skies_log(SKIES_LOG_INFO, MODULE, "--language ja: %s is its Chinese translation: Chinese plays",
                  skies_disc_path(SKIES_DISC_JP));
        snprintf(wanted, sizeof(wanted), "zh");
    }
    return strcmp(wanted, "ja") == 0 || (strcmp(wanted, "zh") == 0 && skies_language_chinese_disc());
}

/*
 * skies_language_japanese_dol (port).
 * Game: menu words the Chinese translation left in Japanese, which its font draws as nonsense
 *     (the crew's posts, ship parts), in Chinese.
 * In: the Japanese disc's executable, just read. Out: none.
 * Side effects: with the Chinese disc, writes the words over it (chinese_disc.c); logs the count.
 * Confirmed: all 27 places in zh runs; the crew menu's posts, 2026-12-31.
 */
void skies_language_japanese_dol(unsigned char *dol, size_t length) {
    if (strcmp(wanted, "zh") == 0 && skies_language_chinese_disc()) {
        const int written = skies_chinese_words_apply(dol, length, chinese_font, chinese_font_length,
                                                      skies_chinese_words, skies_chinese_word_count,
                                                      skies_chinese_letters, skies_chinese_letter_count);
        skies_log(SKIES_LOG_INFO, MODULE, "%d of %d words the translation left in Japanese are in Chinese", written,
                  skies_chinese_word_count);
    }
}

int skies_language_chinese(void) { return strcmp(chosen->code, "zh") == 0; }

unsigned int skies_language_unicode(unsigned int code) {
    const int slot = skies_language_chinese() ? skies_chinese_slot(code) : -1;
    return slot >= 0 ? SKIES_CHINESE_UNICODE + (unsigned int)slot : skies_shift_jis_unicode(code);
}

int skies_language_chinese_glyph(int slot, unsigned char glyph[24 * 24]) {
    uint8_t packed[SKIES_CHINESE_GLYPH_BYTES];
    int i, drawn = 0;
    if (!skies_language_chinese() || !skies_chinese_glyph(chinese_font, chinese_font_length, slot, packed)) {
        return 0;
    }
    /* Tiles of 8 by 8, two pixels a byte. */
    for (i = 0; i < SKIES_CHINESE_GLYPH_BYTES; i++) {
        const int tile = i / 32, x = tile % 3 * 8 + i % 4 * 2, y = tile / 3 * 8 + i % 32 / 4;
        glyph[y * 24 + x] = (unsigned char)((packed[i] >> 4) * 17);
        glyph[y * 24 + x + 1] = (unsigned char)((packed[i] & 15) * 17);
        drawn |= packed[i];
    }
    return drawn != 0;
}

/*
 * Game: which European language's string tables the executable's text takes (decision 0049).
 * In: the wanted language and the discs. Out: its code, with *disc the European disc, or NULL
 *     for English, Japanese or a disc that cannot be used.
 * Side effects: opens the disc; from the European disc alone, names it as that disc.
 * Confirmed: fr, es and de over the US disc and from the European disc alone.
 */
const char *skies_language_strings(SkiesDisc **disc) {
    int i;
    if (eu_primary && skies_disc_path(SKIES_DISC_EU)[0] == 0) {
        /* From the European disc alone, its pictures with words are served from it as a
         * second disc under the US names (european_swaps, european_english_swaps). */
        skies_disc_configure(SKIES_DISC_EU, primary);
    }
    for (i = 0; i < LANGUAGE_COUNT; i++) {
        if (strcmp(languages[i].code, wanted) == 0 && languages[i].disc_id != NULL &&
            strcmp(languages[i].disc_id, SKIES_DISC_EU) == 0 && skies_disc_path(SKIES_DISC_EU)[0] != 0) {
            *disc = skies_disc_get(SKIES_DISC_EU);
            return *disc != NULL ? languages[i].code : NULL;
        }
    }
    return NULL;
}

void skies_language_executable_text(int applied) { executable_text = applied; }

/*
 * Game: a string the US code reads by its label, in the language's version when the
 * executable text moved it (decisions 0048 and 0049).
 * In: a host pointer to a US string in the retail image. Out: the moved string's host
 *     pointer, or us. Side effects: none.
 * Confirmed: read from the maps, whose "code" lists name the strings; the Japanese ones' six
 *     read sites (shop panels, puzzle, script messages, node command list, save menu) in ja runs.
 */
const char *skies_language_string(const char *us) {
    uint32_t moved;
    if (us == NULL || !skies_text_applied()) { /* also English, from a disc whose English was replaced */
        return us;
    }
    moved = skies_text_moved(skies_guest_address_lookup(us));
    return moved != 0 ? (const char *)skies_host_address(moved) : us;
}

/*
 * Game: a full-width digit or letter the US code has as a Shift-JIS pair ("\x82\x51", 2), where the
 * text is read a byte at a time: the European font would draw the two bytes as two characters.
 * In: a literal of one such pair. Out: its plain character, or `us` for other text or where
 *     the text path reads pairs. Side effects: none.
 * Confirmed: on the European disc in English the results screen had ",S LEVEL UP!!" and ",w 1" (2.3.0)
 *     and has "4 LEVEL UP!!" and "X 1" with this; the US disc's pictures are the same (Mac, 2027-01-01).
 */
const char *skies_language_wide_character(const char *us) {
    static char plain[0x5B][2];
    const unsigned char *pair = (const unsigned char *)us;
    int letter = 0;
    if (skies_language_text_encoding() == 0 || pair[0] != 0x82 || pair[1] == 0 || pair[2] != 0) {
        return us;
    }
    if (pair[1] >= 0x4F && pair[1] <= 0x58) {
        letter = '0' + (pair[1] - 0x4F);
    } else if (pair[1] >= 0x60 && pair[1] <= 0x79) {
        letter = 'A' + (pair[1] - 0x60);
    } else {
        return us;
    }
    plain[letter][0] = (char)letter; /* the text queue keeps the pointer until the frame is drawn */
    return plain[letter];
}

/*
 * Game: a string the port's code holds as a literal where the US executable had it in its
 * data (the game-over prompt, the battle's command names), in the language's version
 * (decision 0049).
 * In: the string's US address and its English text. Out: the language's text there, or `us`.
 * Side effects: none.
 * Confirmed: read from the maps (test_maps.py checks that each address holds that text);
 *     the game-over prompt and the battle's command names in fr, de and es runs.
 */
const char *skies_language_text_at(unsigned int address, const char *us) {
    uint32_t moved;
    if (!skies_text_applied()) {
        return skies_language_wide_character(us); /* the European disc in English */
    }
    moved = skies_text_moved(address);
    return (const char *)skies_host_address(moved != 0 ? moved : address);
}

/*
 * Game: whether the text is Japanese, so the text drawing, message window and heap take the
 * Japanese executable's sizes (decision 0048).
 * In: the chosen language and the --eu-disc primary flag. Out: 1 for ja, or zh, over a US disc.
 * Side effects: none. Confirmed: ja and en runs of the opening.
 */
int skies_language_japanese(void) {
    return !eu_primary && chosen->disc_id != NULL && strcmp(chosen->disc_id, SKIES_DISC_JP) == 0;
}

const char *skies_language_code(void) { return chosen->code; }

int skies_language_fan_text(void) { return skies_text_unchecked(); }

int skies_language_script_value(void) { return chosen->script_value; }

int skies_language_text_encoding(void) {
    return eu_primary && !skies_language_is_mod() ? SKIES_TEXT_WINDOWS_1252 : chosen->encoding;
}

const char *skies_language_font_file(void) { return eu_primary ? "FontData.EU" : chosen->font_file; }

/* The game runs from the disc a language would borrow from: its own files are the
 * language's, and nothing is lent. */
static int runs_from(const Language *language) {
    return language->disc_id != NULL && eu_primary && strcmp(language->disc_id, SKIES_DISC_EU) == 0;
}

int skies_language_runs_from_its_disc(void) { return runs_from(chosen); }

int skies_language_european_main_disc(void) { return eu_primary; }

int skies_language_open(void) {
    const Language *found = NULL;
    int i;

    if (eu_primary && skies_disc_path(SKIES_DISC_EU)[0] == 0) {
        /* From the European disc alone, its pictures with words are served from it as a
         * second disc under the US names (european_swaps, european_english_swaps). */
        skies_disc_configure(SKIES_DISC_EU, primary);
    }
    if (wanted[0] == 0) {
        return 1;
    }
    for (i = 0; i < LANGUAGE_COUNT; i++) {
        if (strcmp(languages[i].code, wanted) == 0) {
            found = &languages[i];
        }
    }
    if (found == NULL && mod_language.code != NULL) {
        found = &mod_language;
    }
    if (found == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--language %s: no such language, and no mod in the scripts folder with "
                  "it: English plays", wanted);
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
    if (strcmp(found->code, "zh") == 0 && !skies_language_chinese_disc()) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--language zh needs the Japanese disc's Chinese translation, and %s is "
                  "not that: English plays", skies_disc_path(SKIES_DISC_JP));
        return 1;
    }
    if (strcmp(found->disc_id != NULL ? found->disc_id : "", SKIES_DISC_JP) == 0 && executable_text == 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--language %s: the Japanese executable's text could not be laid over "
                  "the US one (above): English plays", found->code);
        return 1;
    }
    chosen = found;
    skies_log(SKIES_LOG_INFO, MODULE, "language: %s (%s)%s%s", chosen->name, chosen->code,
              chosen->disc_id ? ", from " : "", chosen->disc_id ? skies_disc_path(chosen->disc_id) : "");
    return 1;
}

/* `swap`'s file on `language`'s disc: its %c the language's letter, its %d its script byte. */
static void swap_source(const Language *language, const Swap *swap, char *out, size_t size) {
    const char *in = swap->from;
    size_t n = 0;
    while (*in != 0 && n + 1 < size) {
        if (in[0] == '%' && (in[1] == 'c' || in[1] == 'd')) {
            out[n++] = in[1] == 'c' ? (char)language->letter : (char)('0' + language->script_value);
            in += 2;
        } else {
            out[n++] = *in++;
        }
    }
    out[n] = 0;
}

/*
 * Game: the files the chosen language lends the DVD overlay: its disc's files at their own
 * paths (scripts, font), then its pictures with words under the US names (decision 0046).
 * In: the overlay's visitor. Out: none. Side effects: opens the language's disc; logs what
 *     was lent and any picture the disc lacks (the US one then stays).
 * Confirmed: French, German and Spanish over the US disc and from the European disc alone,
 *     and Japanese, in runs of the title, the opening's battles and the menus (2026-12-15).
 */
void skies_language_files(SkiesLanguageFileVisitor visit, void *context) {
    SkiesDisc *disc;
    char from[256];
    int lent = 0, pictures = 0;
    const Swap *swap;

    if ((!skies_language_active() || skies_language_is_mod()) && eu_primary) {
        disc = skies_disc_get(SKIES_DISC_EU);
        for (swap = european_english_swaps; disc != NULL && swap->as != NULL; swap++) {
            skies_disc_lend(disc, swap->from, swap->as, visit, context);
        }
        return;
    }
    if (!skies_language_active() || chosen->disc_id == NULL) {
        return;
    }
    disc = skies_disc_get(chosen->disc_id);
    if (!runs_from(chosen)) {
        /* From the European disc alone its own files are already the disc's. */
        lent = skies_disc_files(disc, chosen->lends, visit, context);
    }
    for (swap = chosen->swaps; swap != NULL && swap->as != NULL; swap++) {
        swap_source(chosen, swap, from, sizeof(from));
        if (skies_disc_lend(disc, from, swap->as, visit, context)) {
            pictures++;
        } else {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s has no %s: %s stays the US one", skies_disc_name(chosen->disc_id),
                      from, swap->as);
        }
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%s: %d files and %d pictures with words from %s", chosen->name, lent, pictures,
              skies_disc_name(chosen->disc_id));
}

static int ends_with(const char *path, const char *end) {
    const size_t n = strlen(path), m = strlen(end);
    return n > m && skies_disc_same_text(path + n - m, end, m + 1);
}

int skies_language_borrows(const char *id, const char *path) {
    char from[256];
    int i;
    for (i = 0; i < LANGUAGE_COUNT; i++) {
        const Language *language = &languages[i];
        const Swap *swap;
        if (language->disc_id == NULL || strcmp(language->disc_id, id) != 0) {
            continue;
        }
        if (language->lends(path)) {
            return 1;
        }
        for (swap = language->swaps; swap != NULL && swap->as != NULL; swap++) {
            swap_source(language, swap, from, sizeof(from));
            if (skies_disc_same_text(path, from, sizeof(from))) {
                return 1;
            }
        }
    }
    /* The European string tables (region_text.c), and the Japanese scripts, whose text is
     * spliced into the US ones (skies_field_script_language). */
    if (strcmp(id, SKIES_DISC_EU) == 0 && strchr(path + 1, '/') == NULL && ends_with(path, ".sot")) {
        return 1;
    }
    if (strcmp(id, SKIES_DISC_JP) == 0 && skies_disc_same_text(path, "/field/", 7) && ends_with(path, ".sct")) {
        return 1;
    }
    return skies_language_picture_file(path);
}
