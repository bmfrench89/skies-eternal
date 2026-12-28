/*
 * Tests of the languages made by players (decision 0058, docs/modding/languages.md), on
 * made-up mods written here: the characters' page (src/features/language/text_page.c), the
 * port's letters (letters.c), and the reading of a mod and what it does to a field script's
 * messages (language_mod.c). Needs no disc.
 */

#include "language_files.h"
#include "language_mod.h"
#include "letters.h"

#include "scripting.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OUT SKIES_LANGUAGE_TEST_OUT

static int failures, checks;

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        checks++;                                                                                                      \
        if (!(condition)) {                                                                                            \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition);                                                     \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static char said[4096]; /* what the reporter was given */

static void listen(int level, const char *message) {
    (void)level;
    snprintf(said + strlen(said), sizeof(said) - strlen(said), "%s\n", message);
}

static void write_file(const char *path, const char *text) {
    char folder[600];
    FILE *file;
    snprintf(folder, sizeof(folder), "%s/%s", OUT, path);
    *strrchr(folder, '/') = 0;
    skies_script_make_folders(folder);
    snprintf(folder, sizeof(folder), "%s/%s", OUT, path);
    file = fopen(folder, "wb");
    if (file == NULL) {
        printf("cannot write %s\n", folder);
        exit(1);
    }
    fwrite(text, 1, strlen(text), file);
    fclose(file);
}

/* Text through the page and back to UTF-8. */
static const char *round_trip(SkiesTextReading reading, const char *text) {
    static char out[512];
    unsigned char bytes[512];
    const size_t n = skies_text_page_convert(reading, text, strlen(text), bytes);
    size_t i, k = 0;
    for (i = 0; i < n; i++) {
        k += skies_utf8_put(skies_text_page_unicode(bytes[i]), out + k);
    }
    out[k] = 0;
    return out;
}

static void page_of(const char *text) {
    skies_text_page_begin();
    skies_text_page_count(SKIES_READ_UTF_8, text, strlen(text));
    skies_text_page_build(NULL, NULL);
}

static int drops;
static void count_drop(unsigned int unicode, unsigned int instead, void *context) {
    (void)unicode;
    (void)context;
    CHECK(instead != 0);
    drops++;
}

static void test_page(void) {
    static const char catalan[] = "L'aigua és profunda: això ja ho sabíem, oi? «Força» col·lecció";
    static const char polish[] = "Zażółć gęślą jaźń, ZAŻÓŁĆ GĘŚLĄ JAŹŃ";
    static const char russian[] = "Съешь ещё этих мягких французских булок, да выпей чаю";
    unsigned char bytes[256];
    size_t n;
    int i;

    /* Windows-1252's characters keep their bytes. */
    page_of(catalan);
    n = skies_text_page_convert(SKIES_READ_UTF_8, "és «ç»", strlen("és «ç»"), bytes);
    CHECK(n == 6 && memcmp(bytes, "\xE9s \xAB\xE7\xBB", 6) == 0);
    CHECK(strcmp(round_trip(SKIES_READ_UTF_8, catalan), catalan) == 0);

    /* Others take the free ones, and never the bytes the game's own text uses. */
    page_of(polish);
    CHECK(strcmp(round_trip(SKIES_READ_UTF_8, polish), polish) == 0);
    page_of(russian);
    CHECK(strcmp(round_trip(SKIES_READ_UTF_8, russian), russian) == 0);
    CHECK(skies_text_page_unicode(0xAB) == 0xAB && skies_text_page_unicode(0x85) == 0x2026);
    CHECK(strcmp(round_trip(SKIES_READ_SHIFT_JIS, "\x81\x73Vyse\x81\x74 Wait\x81\x63 \x82\x50\x81\x40\x81\x60"),
                 "«Vyse» Wait… 1 ~") == 0);
    CHECK(strcmp(round_trip(SKIES_READ_WINDOWS_1252, "\xABVyse\xBB Wait\x85"), "«Vyse» Wait…") == 0);

    /* The same text gives the same bytes. */
    n = skies_text_page_convert(SKIES_READ_UTF_8, russian, strlen(russian), bytes);
    page_of(russian);
    {
        unsigned char again[256];
        CHECK(skies_text_page_convert(SKIES_READ_UTF_8, russian, strlen(russian), again) == n &&
              memcmp(bytes, again, n) == 0);
    }

    /* An accent typed after its letter, one or two of them. */
    page_of("ế é");
    CHECK(strcmp(round_trip(SKIES_READ_UTF_8, "e\xCC\x82\xCC\x81 e\xCC\x81"), "ế é") == 0);
    /* A letter the page does not hold loses its accent; one there is no picture of is a '?'. */
    page_of("abc");
    CHECK(strcmp(round_trip(SKIES_READ_UTF_8, "ế Ł 世 ♪ \xF0\x9F\x98\x80"), "e L ? ? ?") == 0);
    /* Nothing is drawn for a byte order mark or a soft hyphen. */
    CHECK(strcmp(round_trip(SKIES_READ_UTF_8, "\xEF\xBB\xBF" "a\xC2\xAD" "b"), "ab") == 0);
    CHECK(skies_letter_sound('a') == SKIES_SOUND_VOWEL && skies_letter_sound(0xE9) == SKIES_SOUND_VOWEL);
    CHECK(skies_letter_sound(0x1EBF) == SKIES_SOUND_VOWEL && skies_letter_sound(0x3AE) == SKIES_SOUND_VOWEL);
    CHECK(skies_letter_sound(0x44E) == SKIES_SOUND_VOWEL && skies_letter_sound(0x451) == SKIES_SOUND_VOWEL);
    CHECK(skies_letter_sound(0x439) == SKIES_SOUND_CONSONANT && skies_letter_sound(0x436) == SKIES_SOUND_CONSONANT);
    CHECK(skies_letter_sound(0xE7) == SKIES_SOUND_CONSONANT && skies_letter_sound('t') == SKIES_SOUND_CONSONANT);
    CHECK(skies_letter_sound('.') == SKIES_SOUND_NONE && skies_letter_sound(0x2026) == SKIES_SOUND_NONE &&
          skies_letter_sound(0xAB) == SKIES_SOUND_NONE && skies_letter_sound(0) == SKIES_SOUND_NONE);
    /* Broken UTF-8 ends. */
    CHECK(skies_text_page_convert(SKIES_READ_UTF_8, "a\xE9", 2, bytes) == 2 && bytes[1] == '?');

    CHECK(skies_text_reading("é", 2) == SKIES_READ_UTF_8);
    CHECK(skies_text_reading("\x81\x73Vyse\x81\x74", 8) == SKIES_READ_SHIFT_JIS);
    CHECK(skies_text_reading("\xE9 bient\xF4t", 8) == SKIES_READ_WINDOWS_1252);

    /* More letters than bytes: every one the port has a picture of. */
    skies_text_page_begin();
    for (i = 0xA1; i < 0x1F00; i++) {
        char utf8[4];
        const size_t length = skies_utf8_put((unsigned int)i, utf8);
        if (skies_letter_known((unsigned int)i)) {
            skies_text_page_count(SKIES_READ_UTF_8, utf8, length);
        }
    }
    drops = 0;
    skies_text_page_build(count_drop, NULL);
    CHECK(drops > 400);
    for (i = 0x80; i < 0x100; i++) {
        CHECK(skies_text_page_unicode((unsigned int)i) != 0);
    }
    CHECK(skies_text_page_unicode(0x85) == 0x2026 && skies_text_page_unicode(0xBB) == 0xBB);
}

/* The pixel at (x, y) of a font glyph: 24x24 I4 in blocks of 8x8. */
static int pixel(const unsigned char *glyph, int x, int y) {
    const unsigned char two = glyph[((y / 8) * 3 + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2];
    return x & 1 ? two & 15 : two >> 4;
}

static void test_letters(void) {
    unsigned char left[SKIES_GLYPH_BYTES], right[SKIES_GLYPH_BYTES];
    int x, y, ink = 0, stray = 0, same = 1;
    CHECK(skies_letter_known(0xE9) && skies_letter_known(0x42F) && !skies_letter_known('a') && !skies_letter_known(0x4E16));
    CHECK(skies_letter_glyph(0xE9, 0, left) && skies_letter_glyph(0xE9, 1, right));
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 12; x++) {
            ink += pixel(left, x, y) != 0;
            stray += pixel(left, x + 12, y) != 0 || pixel(right, x, y) != 0;
            same = same && pixel(left, x, y) == pixel(right, x + 12, y);
        }
    }
    CHECK(ink > 40 && stray == 0 && same);
    /* An accented i stands on the game font's bare stroke: columns 5 and 6, rows 7 to 20. */
    CHECK(skies_letter_glyph(0xED, 0, left));
    for (y = 7; y < 21; y++) {
        CHECK(pixel(left, 5, y) == 15 && pixel(left, 6, y) == 15 && pixel(left, 4, y) == 0 && pixel(left, 7, y) == 0);
    }
    CHECK(!skies_letter_glyph(0x4E16, 0, left) && pixel(left, 5, 10) == 0);
}

static void add_message(FsMessages *messages, const char *name, const char *text) {
    fs_messages_add(messages, name, name, (const uint8_t *)text, strlen(text), fs_default_frame, 2);
}

/* The message's text as UTF-8. */
static const char *message(const FsMessages *messages, const char *name) {
    static char out[512];
    const FsMessage *m = fs_messages_find(messages, name);
    size_t i, k = 0;
    for (i = 0; m != NULL && i < m->length; i++) {
        k += skies_utf8_put(skies_text_page_unicode(m->text[i]), out + k);
    }
    out[k] = 0;
    return out;
}

static int speaker_entries;
static void take_speaker(void *context, const SkiesLanguageEntry *entry) {
    (void)context;
    speaker_entries++;
    CHECK(strcmp(entry->text, strcmp(entry->key, "Air Pirate") == 0 ? "Pirata de l’aire" : "Vyse") == 0);
}

static int entries, menu_entries;
static void take_entry(void *context, const SkiesLanguageEntry *entry) {
    (void)context;
    if (entry->key == NULL) {
        menu_entries++;
        CHECK(strcmp(entry->table, "Executable") != 0 ||
              (entry->index == 0x802ACC64 && strcmp(entry->text, "Ho tornes\\na provar?") == 0));
        return;
    }
    entries++;
    if (strcmp(entry->key, "M0001") == 0) {
        CHECK(strcmp(entry->text, "Això és\\naixí.\\e") == 0 && entry->speaker == NULL && !entry->no_speaker);
    } else if (strcmp(entry->key, "M0002") == 0) {
        CHECK(strcmp(entry->text, "Una línia\\ndues") == 0);
    } else if (strcmp(entry->key, "M0003") == 0) {
        CHECK(strcmp(entry->text, "Hola") == 0 && strcmp(entry->speaker, "Aïca") == 0);
    } else if (strcmp(entry->key, "M0004") == 0) {
        CHECK(entry->no_speaker && entry->speaker == NULL);
    } else if (strcmp(entry->key, "M0006") == 0) {
        CHECK(entry->text == NULL && strcmp(entry->speaker, "Alguna veu") == 0);
    }
}

static const char *written(const char *text) {
    static char out[256];
    FsBuffer buffer = {0};
    skies_language_put_string(&buffer, text);
    snprintf(out, sizeof(out), "%.*s", (int)buffer.length, (const char *)buffer.data);
    fs_buffer_free(&buffer);
    return out;
}

/* How the translators' tools write a mod's files, and what they say of a line. */
static void test_files(void) {
    char out[200], name[64];
    CHECK(strcmp(written("És així.\\nOi?\\e"), "[[És així.\\nOi?\\e]]") == 0);
    CHECK(strcmp(written("[a]"), "\"[a]\"") == 0 && strcmp(written(""), "\"\"") == 0);
    CHECK(strcmp(written("a]]\"\\n\x7F"), "\"a]]\\\"\\\\n\\x7F\"") == 0);

    CHECK(strcmp(skies_language_split("\\h(«Air\x7FPirate»)Hey\\e", name, sizeof(name)), "Hey\\e") == 0);
    CHECK(strcmp(name, "Air Pirate") == 0);
    CHECK(strcmp(skies_language_split("«Hey»\\e", name, sizeof(name)), "«Hey»\\e") == 0 && name[0] == 0);

    CHECK(!skies_language_line_problem("\\h(«Vyse»)Una línia\\ndues\\ntres\\e", out, sizeof(out)));
    CHECK(!skies_language_line_problem("ééééééééééééééééééééééééééééééééééééééééééééééééé\\e", out, sizeof(out)));
    CHECK(skies_language_line_problem("éééééééééééééééééééééééééééééééééééééééééééééééééé\\e", out, sizeof(out)) &&
          strstr(out, "line 1 has 50") != NULL);
    CHECK(skies_language_line_problem("a\\nb\\nc\\nd\\ne\\e", out, sizeof(out)));
    CHECK(!skies_language_line_problem("a\\nb\\nc\\cd\\ne\\e", out, sizeof(out)));
    CHECK(!skies_language_line_problem("\\p(255,0,0)a\\r\\a(20)\\wc(3)b\\x\\e", out, sizeof(out)));
    CHECK(skies_language_line_problem("a\\e b", out, sizeof(out)));
    CHECK(skies_language_line_problem("a\\y", out, sizeof(out)) && skies_language_line_problem("a\\", out, sizeof(out)));
}

static void test_mod(void) {
    static SkiesLanguageMod mods[4];
    const SkiesLanguageMod *mod;
    FsMessages messages = {0};
    SkiesLanguageModCount count;
    char error[700];
    char names[SKIES_SCRIPT_MODS_MAX][64];
    size_t length = 0;
    const unsigned char *text;
    int n;

    skies_script_remove_tree(OUT);
    write_file("mods/catala/mod.txt", "name: En català\nauthor: ningú\nlanguage: ca Català\n");
    write_file("mods/catala/menus.lua", "return {\n  WeaponDataTable = { [0] = 'Sabre', [3] = 'Força' },\n"
                                        "  Executable = { [0x802ACC64] = \"Ho tornes\\na provar?\" },\n"
                                        "  Wrong = 'no', Half = { name = 'no', [1] = 'sí' },\n}\n");
    write_file("mods/catala/speakers.lua", "return { ['Vyse'] = 'Vyse', ['Air Pirate'] = 'Pirata de l’aire', }\n");
    write_file("mods/catala/text/me001a.lua",
               "return {\n"
               "  M0001 = { [[Això és\\naixí.\\e]] },\n"
               "  M0002 = 'Una línia\\ndues',\n"
               "  M0003 = { 'Hola', speaker = 'Aïca' },\n"
               "  M0004 = { [[Ningú\\e]], speaker = false },\n"
               "  M0005 = { [[\\h(《Drachma》)Vell\\e]] },\n"
               "  M0008 = 'Dues paraules',\n"
               "  M0006 = { speaker = 'Alguna veu' },\n"
               "}\n");
    write_file("mods/catala/text/me002a.lua", "return { M0001 = \n");
    write_file("mods/other/mod.txt", "name: Not a language\n");
    write_file("mods/polski/mod.txt", "language: pl\n");
    write_file("mods/second/mod.txt", "language: ca A copy\n");
    write_file("mods/zz-bad/mod.txt", "language: English!\n");

    skies_script_set_reporter(listen);
    said[0] = 0;
    n = skies_language_mods(OUT, mods, 4);
    CHECK(n == 2 && strcmp(mods[0].code, "ca") == 0 && strcmp(mods[0].name, "Català") == 0 &&
          strcmp(mods[0].folder, "catala") == 0 && strcmp(mods[1].code, "pl") == 0 && strcmp(mods[1].name, "pl") == 0);
    CHECK(strstr(said, "mods/catala and mods/second") != NULL);

    /* Only the chosen language is among the mods that load, and it loads last. */
    n = skies_script_mods(OUT, names, SKIES_SCRIPT_MODS_MAX);
    CHECK(n == 2 && strcmp(names[0], "other") == 0 && strcmp(names[1], "zz-bad") == 0);
    skies_script_choose_language("catala");
    n = skies_script_mods(OUT, names, SKIES_SCRIPT_MODS_MAX);
    CHECK(n == 3 && strcmp(names[2], "catala") == 0);
    write_file("mods/load_order.txt", "catala\npolski\nother\n");
    n = skies_script_mods(OUT, names, SKIES_SCRIPT_MODS_MAX);
    CHECK(n == 2 && strcmp(names[0], "other") == 0 && strcmp(names[1], "catala") == 0);
    skies_script_choose_language(NULL);

    CHECK(skies_language_mod_open(OUT, "xx") == NULL && skies_language_mod() == NULL);
    said[0] = 0;
    mod = skies_language_mod_open(OUT, "ca");
    CHECK(mod != NULL && skies_language_mod() == mod && strcmp(mod->folder, "catala") == 0);
    CHECK(strstr(said, "Wrong is not a table") != NULL && strstr(said, "in Half, an entry") != NULL);
    text = skies_language_mod_menu("WeaponDataTable", 3, &length);
    CHECK(text != NULL && length == 5 && memcmp(text, "For\xE7" "a", 5) == 0);
    CHECK(skies_language_mod_menu("WeaponDataTable", 1, &length) == NULL);
    text = skies_language_mod_string(0x802ACC64, &length);
    CHECK(text != NULL && length == 19 && memchr(text, '\n', length) != NULL);

    add_message(&messages, "M0001", "\\h(\x81\x73" "Air\x7FPirate\x81\x74)So it\\nis.\\e");
    add_message(&messages, "M0002", "One line\\ntwo\\e");
    add_message(&messages, "M0003", "\\h(\x81\x73" "Aika\x81\x74)Hi\x81\x63\\e");
    add_message(&messages, "M0004", "\\h(\x81\x73" "Aika\x81\x74)Nobody\\e");
    add_message(&messages, "M0005", "Old\\e");
    add_message(&messages, "M0006", "\\h(\x81\x73" "Voice\x81\x74)Stays\x81\x63\\e");
    add_message(&messages, "M0008", "Two\x7Fwords\\e"); /* the space the disc's dialogue has */
    add_message(&messages, "M0007", "\\h(\x81\x73" "Vyse\x81\x74)English\x81\x63\\e");
    CHECK(skies_language_mod_messages("me001a", &messages, SKIES_READ_SHIFT_JIS, &count, error, sizeof(error)));
    CHECK(count.translated == 6 && count.kept == 2);
    CHECK(strcmp(message(&messages, "M0001"), "\\h(«Pirata\x7F" "de\x7Fl’aire»)Això\x7Fés\\naixí.\\e") == 0);
    CHECK(strcmp(message(&messages, "M0002"), "Una\x7F" "línia\\ndues\\e") == 0);
    CHECK(strcmp(message(&messages, "M0003"), "\\h(«Aïca»)Hola\\e") == 0);
    CHECK(strcmp(message(&messages, "M0004"), "Ningú\\e") == 0);
    CHECK(strcmp(message(&messages, "M0005"), "\\h(«Drachma»)Vell\\e") == 0);
    CHECK(strcmp(message(&messages, "M0006"), "\\h(«Alguna\x7Fveu»)Stays…\\e") == 0);
    CHECK(strcmp(message(&messages, "M0007"), "\\h(«Vyse»)English…\\e") == 0);
    CHECK(strcmp(message(&messages, "M0008"), "Dues\x7Fparaules\\e") == 0);
    /* The face art is found by the English name. */
    CHECK(skies_language_mod_speaker("A\xEF" "ca", 4) != NULL &&
          strcmp(skies_language_mod_speaker("A\xEF" "ca", 4), "Aika") == 0);
    CHECK(strcmp(skies_language_mod_speaker("Pirata\x7F" "de\x7Fl\x92" "aire", 16), "Air Pirate") == 0);
    CHECK(skies_language_mod_speaker("Fina", 4) == NULL);
    fs_messages_free(&messages);

    /* The files as the translators' tools read them. */
    CHECK(skies_language_mod_script_entries("me001a", take_entry, NULL, error, sizeof(error)) == 1 && entries == 7);
    CHECK(skies_language_mod_script_entries("me009z", take_entry, NULL, error, sizeof(error)) == 0);
    CHECK(skies_language_mod_script_entries("me002a", take_entry, NULL, error, sizeof(error)) == -1);
    CHECK(skies_language_mod_menu_entries(take_entry, NULL, error, sizeof(error)) == 1 && menu_entries == 4);
    CHECK(skies_language_mod_speaker_entries(take_speaker, NULL, error, sizeof(error)) == 1 && speaker_entries == 2);

    /* A script the mod has nothing for, and one that does not load. */
    memset(&messages, 0, sizeof(messages));
    add_message(&messages, "M0001", "\\h(\xAB" "Vyse\xBB)English\x85\\e");
    CHECK(skies_language_mod_messages("me009z", &messages, SKIES_READ_WINDOWS_1252, &count, error, sizeof(error)));
    CHECK(count.translated == 0 && strcmp(message(&messages, "M0001"), "\\h(«Vyse»)English…\\e") == 0);
    CHECK(!skies_language_mod_messages("me002a", &messages, SKIES_READ_WINDOWS_1252, &count, error, sizeof(error)));
    CHECK(strstr(error, "text/me002a.lua") != NULL);
    fs_messages_free(&messages);
    skies_language_mod_close();
    CHECK(skies_language_mod() == NULL);
    skies_script_set_reporter(NULL);
}

int main(void) {
    test_page();
    test_letters();
    test_files();
    test_mod();
    printf("language_mod_tests: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
