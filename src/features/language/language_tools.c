/*
 * The translators' tools (decision 0058, docs/modding/languages.md): no game, only the disc's
 * text and a mod's.
 *
 *   --export-language <folder>   the disc's text as a mod's files, to translate: English, or
 *                                the language --language names. With a European disc whose
 *                                Spanish a fan patch replaced, --language es writes the
 *                                patch's text, which makes the patch a language of its own.
 *   --check-language <report>    what the mod --language names leaves out or cannot show.
 *   --share-language <folder>    a copy of that mod without the lines that are still the
 *                                disc's, which nobody may give away.
 *
 * The dialogue is matched by message name: the European scripts hold each message in all four
 * languages, French as MF, German as MG and Spanish as MS before what follows the English
 * name's M. 24,533 messages of the US disc have all three (measured over both discs).
 */

#include "language_tools.h"

#include "disc_source.h"
#include "language.h"
#include "language_files.h"
#include "language_mod.h"

#include "../scripting/scripting.h"
#include "../../formats/region_dol.h"

#include "platform.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "language"

/* ---- Files ---- */

static int write_file(const char *folder, const char *relative, const void *data, size_t length) {
    char path[1400];
    FILE *file;
    int ok;
    snprintf(path, sizeof(path), "%s/%s", folder, relative);
    *strrchr(path, '/') = 0;
    if (!skies_script_make_folders(path)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot make the folder %s", path);
        return 0;
    }
    snprintf(path, sizeof(path), "%s/%s", folder, relative);
    file = fopen(path, "wb");
    ok = file != NULL && fwrite(data, 1, length, file) == length;
    ok = file != NULL && fclose(file) == 0 && ok;
    if (!ok) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s: %s", path, strerror(errno));
    }
    return ok;
}

/* A folder to write a language into: never one with something in it, which may be somebody's
 * translation. */
static int new_folder(const char *folder) {
    char path[1200];
    FILE *file;
    snprintf(path, sizeof(path), "%s/mod.txt", folder);
    file = fopen(path, "rb");
    snprintf(path, sizeof(path), "%s/text", folder);
    if (file == NULL && !skies_script_is_folder(path)) {
        return 1;
    }
    if (file != NULL) {
        fclose(file);
    }
    skies_log(SKIES_LOG_ERROR, MODULE, "%s holds a mod already: give a new folder", folder);
    return 0;
}

/* `text` in UTF-8 (the caller frees it), a real line's end as the scripts' \n, and the byte the
 * scripts have for a space, 0x7F, as one (skies_language_mod_messages puts it back). */
static char *utf8(SkiesTextReading reading, const void *text, size_t length) {
    char *out = malloc(3 * length + 1), *lines = NULL;
    size_t n, i, k = 0;
    if (out == NULL) {
        return NULL;
    }
    n = skies_text_to_utf8(reading, text, length, out);
    out[n] = 0;
    for (i = 0; i < n; i++) {
        out[i] = out[i] == 0x7F ? ' ' : out[i];
    }
    if (memchr(out, '\n', n) == NULL) {
        return out;
    }
    lines = malloc(2 * n + 1);
    for (i = 0; lines != NULL && i < n; i++) {
        if (out[i] == '\n') {
            lines[k++] = '\\';
            lines[k++] = 'n';
        } else {
            lines[k++] = out[i];
        }
    }
    if (lines != NULL) {
        lines[k] = 0;
    }
    free(out);
    return lines;
}

/* Whether a text of the disc is one its own translators left in Japanese: notes for the makers in
 * the scripts and tables, which no player sees and no translation needs. */
static int left_in_japanese(const char *text) {
    const unsigned char *p = (const unsigned char *)text;
    for (; *p != 0; p++) {
        if ((*p == 0xE3 && p[1] >= 0x81) || (*p >= 0xE4 && *p <= 0xE9)) { /* U+3040 to U+9FFF */
            return 1;
        }
    }
    return 0;
}

/* ---- The names over the box ---- */

typedef struct Name {
    char english[64], shown[128];
    unsigned int count;
} Name;

typedef struct Names {
    Name *items;
    size_t count, room;
} Names;

static void count_name(Names *names, const char *english, const char *shown) {
    size_t i;
    if (english[0] == 0 || shown[0] == 0) {
        return;
    }
    for (i = 0; i < names->count; i++) {
        if (strcmp(names->items[i].english, english) == 0 && strcmp(names->items[i].shown, shown) == 0) {
            names->items[i].count++;
            return;
        }
    }
    if (names->count == names->room) {
        const size_t room = names->room * 2 + 64;
        Name *grown = realloc(names->items, room * sizeof(*grown));
        if (grown == NULL) {
            return;
        }
        names->items = grown;
        names->room = room;
    }
    snprintf(names->items[names->count].english, sizeof(names->items[0].english), "%s", english);
    snprintf(names->items[names->count].shown, sizeof(names->items[0].shown), "%s", shown);
    names->items[names->count++].count = 1;
}

/* By English name, the commonest translation of each first. */
static int by_name(const void *a, const void *b) {
    const Name *x = a, *y = b;
    const int name = strcmp(x->english, y->english);
    return name != 0 ? name : x->count != y->count ? (x->count < y->count ? 1 : -1) : strcmp(x->shown, y->shown);
}

static const char *usual_name(const Names *names, const char *english) {
    size_t i;
    for (i = 0; i < names->count; i++) {
        if (strcmp(names->items[i].english, english) == 0) {
            return names->items[i].shown;
        }
    }
    return "";
}

/* ---- The disc's dialogue ---- */

static const struct {
    const char *code, *prefix;
} europeans[] = {{"fr", "MF"}, {"de", "MG"}, {"es", "MS"}};

/* The European disc's messages of a script: the main disc's own when the game runs from it. */
static int european_messages(const char *name, const FsMessages *main_messages, int main_european, FsMessages *out) {
    char file[96];
    size_t packed_length = 0, length = 0;
    unsigned char *packed, *data;
    SkiesDisc *disc;
    int ok;
    memset(out, 0, sizeof(*out));
    if (main_european) {
        *out = *main_messages;
        return 1;
    }
    disc = skies_disc_path(SKIES_DISC_EU)[0] != 0 ? skies_disc_get(SKIES_DISC_EU) : NULL;
    if (disc == NULL) {
        return 0;
    }
    snprintf(file, sizeof(file), "field/%s.sct", name);
    packed = skies_disc_read(disc, file, &packed_length);
    data = packed != NULL ? skies_aklz_unpack(packed, packed_length, &length) : NULL;
    if (packed != NULL && data == NULL) {
        data = packed; /* stored plain */
        length = packed_length;
        packed = NULL;
    }
    free(packed);
    ok = data != NULL && skies_field_script_messages(name, data, (unsigned int)length, out);
    free(data);
    return ok;
}

static const FsMessage *named(const FsMessages *messages, const char *prefix, const char *name) {
    char wanted[128];
    size_t i;
    if (name == NULL || name[0] != 'M') {
        return NULL;
    }
    snprintf(wanted, sizeof(wanted), "%s%s", prefix, name + 1);
    for (i = 0; i < messages->count; i++) {
        if (messages->items[i].name != NULL && strcmp(messages->items[i].name, wanted) == 0) {
            return &messages->items[i];
        }
    }
    return NULL;
}

/* Whether a name is another language's copy of one of the script's own messages: from the
 * European disc, "MS0110" beside "M0110". */
static int is_a_copy(const FsMessages *messages, const char *name) {
    size_t i;
    if (name == NULL || name[0] != 'M' || (name[1] != 'F' && name[1] != 'G' && name[1] != 'S')) {
        return 0;
    }
    for (i = 0; i < messages->count; i++) {
        const char *other = messages->items[i].name;
        if (other != NULL && other[0] == 'M' && strcmp(other + 1, name + 2) == 0) {
            return 1;
        }
    }
    return 0;
}

/* The disc's own strings, in English and maybe another language, or 0 after saying why. */
static int each_menu_text(const char *code, void (*visit)(void *context, const SkiesStringsText *string), void *context,
                          SkiesTextReading *reading) {
    unsigned int size;
    int rebuilt, ok = 0;
    const uint8_t *dol = skies_retail_data_plain_dol(&size, &rebuilt);
    *reading = rebuilt ? SKIES_READ_WINDOWS_1252 : SKIES_READ_SHIFT_JIS;
    if (dol == NULL) {
        return 0;
    }
    if (code == NULL && rebuilt && !skies_language_is_mod() && skies_text_applied()) {
        code = "en"; /* a fan translation in place of the disc's English */
    }
    if (code == NULL) {
        ok = skies_region_strings_each(SKIES_DISC_EU, dol, size, NULL, visit, context);
    } else {
        SkiesDisc *disc = skies_disc_get(SKIES_DISC_EU);
        size_t eu_size = 0, sot_size = 0;
        uint8_t *eu = skies_disc_read_dol(disc, &eu_size);
        uint8_t *sot = skies_disc_read(disc, skies_region_strings_file(SKIES_DISC_EU, code), &sot_size);
        if (eu != NULL && sot != NULL) {
            const SkiesStringTable table = {sot, sot_size};
            const SkiesStringsOther other = {code, eu, (uint32_t)eu_size, &table};
            ok = skies_region_strings_each(SKIES_DISC_EU, dol, size, &other, visit, context);
        }
        free(eu);
        free(sot);
    }
    if (!ok) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the menus' text could not be read from the disc");
    }
    return ok;
}

/* ---- The menus' text, collected and written ---- */

typedef struct MenuLine {
    char table[32];
    long index;
    char *text;
} MenuLine;

typedef struct MenuLines {
    MenuLine *items;
    size_t count, room;
} MenuLines;

static void add_menu_line(MenuLines *lines, const char *table, long index, char *text) {
    if (lines->count == lines->room) {
        const size_t room = lines->room * 2 + 1024;
        MenuLine *grown = realloc(lines->items, room * sizeof(*grown));
        if (grown == NULL) {
            free(text);
            return;
        }
        lines->items = grown;
        lines->room = room;
    }
    snprintf(lines->items[lines->count].table, sizeof(lines->items[0].table), "%s", table);
    lines->items[lines->count].index = index;
    lines->items[lines->count++].text = text;
}

static int by_place(const void *a, const void *b) {
    const MenuLine *x = a, *y = b;
    const int table = strcmp(x->table, y->table);
    return table != 0 ? table : x->index < y->index ? -1 : x->index > y->index;
}

static int write_menus(const char *folder, MenuLines *lines) {
    FsBuffer out = {0};
    size_t i;
    int ok;
    if (lines->count != 0) {
        qsort(lines->items, lines->count, sizeof(*lines->items), by_place);
    }
    fs_buffer_printf(&out, "-- menus.lua: menus, items, magic and battle messages.\n"
                           "-- Keep each %%s and %%d, in the same order. \\n starts a new line.\nreturn {\n");
    for (i = 0; i < lines->count; i++) {
        const MenuLine *line = &lines->items[i];
        const int executable = strcmp(line->table, "Executable") == 0;
        if (i != 0 && by_place(line, line - 1) == 0) {
            free(line->text); /* the map has a text twice where its two readers differ */
            continue;
        }
        if (i == 0 || strcmp(line->table, line[-1].table) != 0) {
            fs_buffer_printf(&out, "%s  %s = {\n", i == 0 ? "" : "  },\n", line->table);
        }
        fs_buffer_printf(&out, executable ? "    [0x%08lX] = " : "    [%ld] = ", line->index);
        skies_language_put_string(&out, line->text);
        fs_buffer_printf(&out, ",\n");
        free(line->text);
    }
    fs_buffer_printf(&out, "%s}\n", lines->count != 0 ? "  },\n" : "");
    ok = write_file(folder, "menus.lua", out.data, out.length);
    fs_buffer_free(&out);
    free(lines->items);
    return ok;
}

/* speakers.lua, an entry at a time. */
static void begin_speakers(FsBuffer *out) {
    fs_buffer_printf(out, "-- speakers.lua: the names over the dialogue box, [the English] = yours.\nreturn {\n");
}

static void put_speaker(FsBuffer *out, const char *english, const char *shown) {
    fs_buffer_printf(out, "  [");
    skies_language_put_quoted(out, english);
    fs_buffer_printf(out, "] = ");
    skies_language_put_string(out, shown);
    fs_buffer_printf(out, ",\n");
}

/* Out: 1 when written; frees `out`. */
static int write_speakers(const char *folder, FsBuffer *out) {
    int ok;
    fs_buffer_printf(out, "}\n");
    ok = write_file(folder, "speakers.lua", out->data, out->length);
    fs_buffer_free(out);
    return ok;
}

/* ---- --export-language ---- */

typedef struct Export {
    const char *folder;
    const char *prefix; /* the message names' of a European language; NULL for English */
    int main_european;
    SkiesTextReading reading, menu_reading;
    Names names;
    int writing; /* 0: the first pass, which counts the speakers' names */
    unsigned int scripts, lines, missing;
    int failed;
    MenuLines menus;
} Export;

static void export_script(void *context, const char *name, FsMessages *messages) {
    Export *e = context;
    FsMessages european;
    FsBuffer out = {0};
    size_t i;
    unsigned int lines = 0;
    if (e->prefix != NULL && !european_messages(name, messages, e->main_european, &european)) {
        return;
    }
    fs_buffer_printf(&out, "-- text/%s.lua: the dialogue of field/%s.sct. \\n starts a new line, \\e ends the message.\n"
                           "return {\n", name, name);
    for (i = 0; i < messages->count; i++) {
        const FsMessage *m = &messages->items[i], *from = m;
        char *english, *text;
        char speaker[64], shown[128];
        const char *rest, *usual;
        if (e->main_european && is_a_copy(messages, m->name)) {
            continue;
        }
        if (e->prefix != NULL) {
            from = named(&european, e->prefix, m->name);
        }
        if (from == NULL) {
            e->missing += e->writing;
            continue;
        }
        english = utf8(e->reading, m->text, m->length);
        text = utf8(e->prefix != NULL ? SKIES_READ_WINDOWS_1252 : e->reading, from->text, from->length);
        if (english != NULL && text != NULL && !left_in_japanese(text)) {
            skies_language_split(english, speaker, sizeof(speaker));
            rest = skies_language_split(text, shown, sizeof(shown));
            count_name(&e->names, speaker, e->writing ? "" : shown);
            usual = usual_name(&e->names, speaker);
            fs_buffer_printf(&out, "  %s = { ", m->key);
            if (strcmp(shown, usual) != 0) { /* not what speakers.lua makes of the English name */
                fs_buffer_printf(&out, "speaker = ");
                if (shown[0] != 0) {
                    skies_language_put_string(&out, shown);
                } else {
                    fs_buffer_printf(&out, "false");
                }
                fs_buffer_printf(&out, ", ");
            }
            skies_language_put_string(&out, rest);
            fs_buffer_printf(&out, " },");
            if (shown[0] != 0 && strcmp(shown, usual) == 0) {
                fs_buffer_printf(&out, " -- %s", shown);
            }
            fs_buffer_printf(&out, "\n");
            lines++;
        }
        free(english);
        free(text);
    }
    fs_buffer_printf(&out, "}\n");
    if (e->writing && lines != 0) {
        char relative[96];
        snprintf(relative, sizeof(relative), "text/%s.lua", name);
        e->failed = e->failed || !write_file(e->folder, relative, out.data, out.length);
        e->scripts++;
        e->lines += lines;
    }
    fs_buffer_free(&out);
    if (e->prefix != NULL && !e->main_european) {
        fs_messages_free(&european);
    }
}

static void export_menu(void *context, const SkiesStringsText *string) {
    Export *e = context;
    char *text = string->other != NULL ? utf8(SKIES_READ_WINDOWS_1252, string->other, string->other_length)
                 : e->prefix == NULL   ? utf8(e->menu_reading, string->english, string->english_length)
                                       : NULL;
    if (text != NULL && text[0] != 0 && !left_in_japanese(text)) {
        add_menu_line(&e->menus, string->table, string->index, text);
    } else {
        free(text);
    }
}

/*
 * skies_export_language (port): --export-language.
 * In: the folder to write, and the chosen language.
 * Out: 1 when every file was written. Side effects: writes <folder>/mod.txt, speakers.lua,
 *   menus.lua and text/<script>.lua, which hold the disc's text; refuses a folder with a mod.
 * Confirmed: see docs/language.md, "Language mods".
 */
int skies_export_language(const char *folder) {
    static const char mod_text[] = "name: My translation\n"
                                   "author: \n"
                                   "link: \n"
                                   "# The language's code (letters, digits and -) and its own name for itself.\n"
                                   "# The language list of the launcher shows the name.\n"
                                   "language: xx My language\n";
    const char *code = skies_language_code();
    Export e = {0};
    FsBuffer speakers = {0};
    size_t i;
    if (skies_language_is_mod() || skies_language_japanese()) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--export-language writes English, or fr, es or de with the European disc");
        return 0;
    }
    if (!new_folder(folder)) {
        return 0;
    }
    e.folder = folder;
    e.main_european = skies_language_european_main_disc();
    e.reading = e.main_european ? SKIES_READ_WINDOWS_1252 : SKIES_READ_SHIFT_JIS;
    for (i = 0; i < sizeof(europeans) / sizeof(europeans[0]); i++) {
        if (strcmp(europeans[i].code, code) == 0) {
            e.prefix = europeans[i].prefix;
        }
    }
    if (!skies_field_scripts_each(export_script, &e)) {
        return 0;
    }
    if (e.names.count != 0) {
        qsort(e.names.items, e.names.count, sizeof(*e.names.items), by_name);
    }
    e.writing = 1;
    skies_field_scripts_each(export_script, &e);
    if (!each_menu_text(e.prefix != NULL ? code : NULL, export_menu, &e, &e.menu_reading)) {
        e.failed = 1;
    }
    begin_speakers(&speakers);
    for (i = 0; i < e.names.count; i++) {
        if (i == 0 || strcmp(e.names.items[i].english, e.names.items[i - 1].english) != 0) {
            put_speaker(&speakers, e.names.items[i].english, e.names.items[i].shown);
        }
    }
    skies_log(SKIES_LOG_INFO, MODULE, "--export-language: %u lines of dialogue in %u scripts and %zu menu texts, in %s, "
              "to %s; %u messages have no %s text", e.lines, e.scripts, e.menus.count, code, folder, e.missing, code);
    e.failed = !write_menus(folder, &e.menus) || e.failed;
    e.failed = !write_speakers(folder, &speakers) || e.failed;
    e.failed = !write_file(folder, "mod.txt", mod_text, sizeof(mod_text) - 1) || e.failed;
    free(e.names.items);
    return !e.failed;
}

/* ---- --check-language and --share-language: a mod beside the disc's text ---- */

typedef struct Line {
    char *key, *text, *speaker;
    int no_speaker, used;
} Line;

enum { LONG_LINE = 24 }; /* see is_the_discs */

typedef struct Compare {
    const char *name;    /* the script */
    FILE *report;        /* --check-language */
    const char *folder;  /* --share-language */
    int main_european, has_european;
    SkiesTextReading reading, menu_reading;
    Line *lines; /* the mod's of this script */
    size_t line_count, line_room;
    char (*scripts)[64]; /* those of the disc */
    size_t script_count, script_room;
    MenuLines menus; /* the mod's, sorted */
    uint8_t *menu_used;
    MenuLines discs[3]; /* the European languages', to leave out of a shared copy */
    MenuLines shared;
    FsBuffer speakers;     /* the shared copy's speakers.lua */
    unsigned int translated, untranslated, problems, menu_translated, menu_untranslated, dropped, kept, names;
    int failed;
} Compare;

static void problem(Compare *c, const char *file, const char *key, const char *format, ...) SKIES_PRINTF(4, 5);
static void problem(Compare *c, const char *file, const char *key, const char *format, ...) {
    va_list arguments;
    c->problems++;
    if (c->report != NULL) {
        fprintf(c->report, "%s\t%s\t", file, key);
        va_start(arguments, format);
        vfprintf(c->report, format, arguments);
        va_end(arguments);
        fprintf(c->report, "\n");
    }
}

static char *copy_string(const char *text) {
    char *copy = text != NULL ? malloc(strlen(text) + 1) : NULL;
    return copy != NULL ? strcpy(copy, text) : NULL;
}

static void take_line(void *context, const SkiesLanguageEntry *entry) {
    Compare *c = context;
    Line *line;
    if (c->line_count == c->line_room) {
        const size_t room = c->line_room * 2 + 256;
        Line *grown = realloc(c->lines, room * sizeof(*grown));
        if (grown == NULL) {
            return;
        }
        c->lines = grown;
        c->line_room = room;
    }
    line = &c->lines[c->line_count++];
    line->key = copy_string(entry->key);
    line->text = copy_string(entry->text);
    line->speaker = copy_string(entry->speaker);
    line->no_speaker = entry->no_speaker;
    line->used = 0;
}

static void free_lines(Compare *c) {
    size_t i;
    for (i = 0; i < c->line_count; i++) {
        free(c->lines[i].key);
        free(c->lines[i].text);
        free(c->lines[i].speaker);
    }
    c->line_count = 0;
}

static Line *find_line(Compare *c, const FsMessage *m) {
    size_t i;
    for (i = 0; i < c->line_count; i++) {
        if (c->lines[i].key != NULL &&
            (strcmp(c->lines[i].key, m->key) == 0 || (m->name != NULL && strcmp(c->lines[i].key, m->name) == 0))) {
            return &c->lines[i];
        }
    }
    return NULL;
}

/* Whether two texts are the same but for the end code, which a mod may leave out, and the two
 * bytes for a space. */
static int same_text(const char *a, const char *b) {
    size_t x = strlen(a), y = strlen(b), i;
    x -= x >= 2 && strcmp(a + x - 2, "\\e") == 0 ? 2 : 0;
    y -= y >= 2 && strcmp(b + y - 2, "\\e") == 0 ? 2 : 0;
    for (i = 0; i < x && x == y && (a[i] == 0x7F ? ' ' : a[i]) == (b[i] == 0x7F ? ' ' : b[i]); i++) {
    }
    return i == x && x == y;
}

/*
 * Whether the mod's text for a message is the disc's: its English, or, with the European disc
 * there, one of its other languages (what a patch left as it was). A short line can be the same
 * in two languages by itself ("Si!"), and without it the message would show in English, so only
 * a long one counts as those.
 */
static int is_the_discs(Compare *c, const FsMessages *european, const FsMessage *m, const char *text) {
    char *own = utf8(c->reading, m->text, m->length);
    char speaker[64];
    int same = own != NULL && same_text(skies_language_split(own, speaker, sizeof(speaker)), text);
    size_t i;
    free(own);
    for (i = 0; !same && european != NULL && strlen(text) >= LONG_LINE && i < sizeof(europeans) / sizeof(europeans[0]);
         i++) {
        const FsMessage *from = named(european, europeans[i].prefix, m->name);
        char *other = from != NULL ? utf8(SKIES_READ_WINDOWS_1252, from->text, from->length) : NULL;
        char shown[128];
        same = other != NULL && same_text(skies_language_split(other, shown, sizeof(shown)), text);
        free(other);
    }
    return same;
}

static void take_disc_menu(void *context, const SkiesStringsText *string) {
    char *text = string->other != NULL ? utf8(SKIES_READ_WINDOWS_1252, string->other, string->other_length) : NULL;
    if (text != NULL) {
        add_menu_line(context, string->table, string->index, text);
    }
}

/* The same for a menu text. */
static int is_the_discs_menu(const Compare *c, const MenuLine *line, const char *english) {
    size_t i;
    int same = same_text(line->text, english);
    for (i = 0; !same && strlen(line->text) >= LONG_LINE && i < sizeof(europeans) / sizeof(europeans[0]); i++) {
        const MenuLine *other = c->discs[i].count != 0 ? bsearch(line, c->discs[i].items, c->discs[i].count,
                                                                 sizeof(*line), by_place)
                                                       : NULL;
        same = other != NULL && same_text(line->text, other->text);
    }
    return same;
}

static void free_menus(MenuLines *lines) {
    size_t i;
    for (i = 0; i < lines->count; i++) {
        free(lines->items[i].text);
    }
    free(lines->items);
    memset(lines, 0, sizeof(*lines));
}

static void compare_script(void *context, const char *name, FsMessages *messages) {
    Compare *c = context;
    char relative[96], error[700], speaker[128];
    FsMessages european;
    int has_european, loaded;
    FsBuffer out = {0};
    unsigned int kept = 0, written = 0;
    size_t i;
    if (c->script_count == c->script_room) {
        const size_t room = c->script_room * 2 + 128;
        char(*grown)[64] = realloc(c->scripts, room * sizeof(*grown));
        if (grown == NULL) {
            c->failed = 1;
            return;
        }
        c->scripts = grown;
        c->script_room = room;
    }
    snprintf(c->scripts[c->script_count++], sizeof(c->scripts[0]), "%s", name);
    snprintf(relative, sizeof(relative), "text/%s.lua", name);
    loaded = skies_language_mod_script_entries(name, take_line, c, error, sizeof(error));
    if (loaded < 0) {
        problem(c, relative, "", "%s", error);
        c->failed = c->failed || c->folder != NULL;
    }
    has_european = c->folder != NULL && loaded > 0 && c->has_european &&
                   european_messages(name, messages, c->main_european, &european);
    fs_buffer_printf(&out, "-- text/%s.lua\nreturn {\n", name);
    for (i = 0; i < messages->count; i++) {
        const FsMessage *m = &messages->items[i];
        Line *line;
        const char *text;
        if (c->main_european && is_a_copy(messages, m->name)) {
            continue;
        }
        line = find_line(c, m);
        if (line != NULL) {
            line->used = 1;
        }
        if (line == NULL || line->text == NULL) {
            char *english = utf8(c->reading, m->text, m->length);
            if (english != NULL && !left_in_japanese(english)) {
                c->untranslated++;
                if (c->report != NULL) {
                    fprintf(c->report, "%s\t%s\tnot translated: %s\n", relative, m->key, english);
                }
            }
            free(english);
        }
        if (line == NULL) {
            continue;
        }
        text = line->text;
        if (text != NULL) {
            char *english = utf8(c->reading, m->text, m->length);
            c->translated++;
            if (!m->inline_text && skies_language_line_problem(text, error, sizeof(error))) {
                char *own = english;
                char ignored[200];
                /* The disc's English has a few of these itself; the same line is no news. */
                if (own == NULL || !skies_language_line_problem(own, ignored, sizeof(ignored))) {
                    problem(c, relative, m->key, "%s: %s", error, text);
                }
            }
            free(english);
            if (c->folder != NULL && is_the_discs(c, has_european ? &european : NULL, m,
                                                  skies_language_split(text, speaker, sizeof(speaker)))) {
                c->dropped++;
                text = NULL;
            }
        }
        if (text != NULL || line->speaker != NULL || line->no_speaker) {
            fs_buffer_printf(&out, "  %s = { ", m->key);
            if (line->speaker != NULL || line->no_speaker) {
                fs_buffer_printf(&out, "speaker = ");
                if (line->speaker != NULL) {
                    skies_language_put_string(&out, line->speaker);
                } else {
                    fs_buffer_printf(&out, "false");
                }
                fs_buffer_printf(&out, text != NULL ? ", " : " ");
            }
            if (text != NULL) {
                skies_language_put_string(&out, text);
                kept++;
            }
            fs_buffer_printf(&out, " },\n");
            written++;
        }
    }
    fs_buffer_printf(&out, "}\n");
    for (i = 0; i < c->line_count; i++) {
        if (!c->lines[i].used) {
            problem(c, relative, c->lines[i].key, "the script has no message of this name");
        }
    }
    if (c->folder != NULL && written != 0) {
        c->failed = !write_file(c->folder, relative, out.data, out.length) || c->failed;
        c->kept += kept;
    }
    fs_buffer_free(&out);
    if (has_european && !c->main_european) {
        fs_messages_free(&european);
    }
    free_lines(c);
}

static void take_menu(void *context, const SkiesLanguageEntry *entry) {
    Compare *c = context;
    char *text = copy_string(entry->text);
    if (text != NULL) {
        add_menu_line(&c->menus, entry->table, entry->index, text);
    }
}

static void compare_menu(void *context, const SkiesStringsText *string) {
    Compare *c = context;
    MenuLine key, *line;
    char place[64], *english;
    snprintf(key.table, sizeof(key.table), "%s", string->table);
    key.index = string->index;
    line = c->menus.count != 0 ? bsearch(&key, c->menus.items, c->menus.count, sizeof(key), by_place) : NULL;
    snprintf(place, sizeof(place), strcmp(string->table, "Executable") == 0 ? "%s[0x%08lX]" : "%s[%ld]", string->table,
             string->index);
    english = utf8(c->menu_reading, string->english, string->english_length);
    if (english == NULL) {
        return;
    }
    if (line == NULL && left_in_japanese(english)) {
        /* nothing to do */
    } else if (line == NULL) {
        c->menu_untranslated++;
        if (c->report != NULL) {
            fprintf(c->report, "menus.lua\t%s\tnot translated: %s\n", place, english);
        }
    } else {
        const unsigned int length = (unsigned int)strlen(line->text);
        unsigned int letters = 0, i;
        c->menu_translated++;
        c->menu_used[line - c->menus.items] = 1;
        for (i = 0; i < length; i++) {
            letters += (line->text[i] & 0xC0) != 0x80;
            /* \n is one byte where the English has a real line's end. */
            i += line->text[i] == '\\' && line->text[i + 1] == 'n' &&
                 memchr(string->english, '\\', string->english_length) == NULL;
        }
        if (!skies_region_strings_convert_alike(string, (const uint8_t *)line->text, length)) {
            problem(c, "menus.lua", place, "needs the %%s and %%d of the English, in its order, or it stays English: %s, "
                    "for %s", line->text, english);
        }
        if (letters > string->limit && !same_text(line->text, english)) {
            problem(c, "menus.lua", place, "%u letters, and there is room for %u; the end is cut off: %s", letters,
                    string->limit, line->text);
        }
        if (c->folder != NULL && !is_the_discs_menu(c, line, english)) {
            add_menu_line(&c->shared, line->table, line->index, copy_string(line->text));
        } else if (c->folder != NULL) {
            c->dropped++;
        }
    }
    free(english);
}

/* A file of the mod the disc has no script for. */
static void other_script(void *context, const char *path, const char *relative) {
    Compare *c = context;
    size_t i;
    (void)path;
    for (i = 0; i < c->script_count; i++) {
        const size_t length = strlen(c->scripts[i]);
        if (strncmp(relative, c->scripts[i], length) == 0 && strcmp(relative + length, ".lua") == 0) {
            return;
        }
    }
    problem(c, "text", relative, "the game has no field script of this name (they are in small letters)");
}

/* A name over the box, into the shared copy when it is not the English one. A name left out
 * shows in English, which is the same. */
static void share_speaker(void *context, const SkiesLanguageEntry *entry) {
    Compare *c = context;
    if (entry->text == NULL) {
        return;
    }
    if (same_text(entry->text, entry->key)) {
        c->dropped++;
    } else {
        put_speaker(&c->speakers, entry->key, entry->text);
        c->names++;
    }
}

/* Everything of the mod that holds no text of the disc's, as it is. */
static void share_file(void *context, const char *path, const char *relative) {
    Compare *c = context;
    FILE *file;
    long size;
    char *data;
    if (strncmp(relative, "text/", 5) == 0 || strcmp(relative, "menus.lua") == 0 ||
        strcmp(relative, "speakers.lua") == 0 || relative[0] == '.') {
        return;
    }
    file = fopen(path, "rb");
    data = NULL;
    size = -1;
    if (file != NULL && fseek(file, 0, SEEK_END) == 0 && (size = ftell(file)) >= 0) {
        rewind(file);
        data = malloc((size_t)size + 1);
    }
    if (data == NULL || fread(data, 1, (size_t)size, file) != (size_t)size) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot read %s", path);
        c->failed = 1;
    } else {
        c->failed = !write_file(c->folder, relative, data, (size_t)size) || c->failed;
    }
    free(data);
    if (file != NULL) {
        fclose(file);
    }
}

/* The mod --language names, beside the disc's text: into `report` or `folder`. */
static int compare(const char *option, FILE *report, const char *folder) {
    const SkiesLanguageMod *mod = skies_language_mod();
    Compare c = {0};
    char path[1200], error[700];
    const char *code;
    size_t i;
    int index, dropped = 0;
    if (mod == NULL || !skies_language_is_mod()) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s needs --language with a language mod's code", option);
        return 0;
    }
    snprintf(path, sizeof(path), "%s/mods/%s", skies_scripts_folder(), mod->folder);
    c.report = report;
    c.folder = folder;
    c.main_european = skies_language_european_main_disc();
    c.has_european = c.main_european || skies_disc_path(SKIES_DISC_EU)[0] != 0;
    c.reading = c.main_european ? SKIES_READ_WINDOWS_1252 : SKIES_READ_SHIFT_JIS;
    if (report != NULL) {
        fprintf(report, "%s (%s), mods/%s\nfile\tplace\twhat\n", mod->name, mod->code, mod->folder);
        for (index = 0; (code = skies_language_list(index, NULL)) != NULL; index++) {
            if (strcmp(code, mod->code) == 0) {
                problem(&c, "mod.txt", "language", "%s is a language of the game: give yours another code", code);
            }
        }
        if (skies_language_mod_dropped(&dropped)[0] != 0) {
            problem(&c, "all", "letters", "%d characters are drawn as others: %s", dropped,
                    skies_language_mod_dropped(&dropped));
        }
    }
    if (!skies_field_scripts_each(compare_script, &c)) {
        return 0;
    }
    snprintf(path + strlen(path), sizeof(path) - strlen(path), "/text");
    skies_script_list_files(path, ".lua", other_script, &c);
    path[strlen(path) - 5] = 0;
    if (skies_language_mod_menu_entries(take_menu, &c, error, sizeof(error)) < 0) {
        problem(&c, "menus.lua", "", "%s", error);
        c.failed = c.failed || folder != NULL;
    }
    if (c.menus.count != 0) {
        qsort(c.menus.items, c.menus.count, sizeof(*c.menus.items), by_place);
    }
    for (i = 0; folder != NULL && c.has_european && i < sizeof(europeans) / sizeof(europeans[0]); i++) {
        if (each_menu_text(europeans[i].code, take_disc_menu, &c.discs[i], &c.menu_reading) && c.discs[i].count != 0) {
            qsort(c.discs[i].items, c.discs[i].count, sizeof(*c.discs[i].items), by_place);
        }
    }
    c.menu_used = calloc(c.menus.count + 1, 1);
    c.failed = c.menu_used == NULL || !each_menu_text(NULL, compare_menu, &c, &c.menu_reading) || c.failed;
    for (i = 0; c.menu_used != NULL && i < c.menus.count; i++) {
        /* "Executable" may name any string by its US address (docs/modding/languages.md). */
        if (!c.menu_used[i] && strcmp(c.menus.items[i].table, "Executable") != 0) {
            char place[64];
            snprintf(place, sizeof(place), "%s[%ld]", c.menus.items[i].table, c.menus.items[i].index);
            problem(&c, "menus.lua", place, "the game has no text there");
        } else if (!c.menu_used[i] && folder != NULL) {
            add_menu_line(&c.shared, "Executable", c.menus.items[i].index, copy_string(c.menus.items[i].text));
        }
        free(c.menus.items[i].text);
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%s (%s): %u of %u lines of dialogue and %u of %u menu texts are translated; %u "
              "problems", mod->name, mod->code, c.translated, c.translated + c.untranslated, c.menu_translated,
              c.menu_translated + c.menu_untranslated, c.problems);
    if (report != NULL) {
        fprintf(report, "\n%u of %u lines of dialogue and %u of %u menu texts are translated; %u problems\n", c.translated,
                c.translated + c.untranslated, c.menu_translated, c.menu_translated + c.menu_untranslated, c.problems);
    }
    if (folder != NULL) {
        const size_t menus = c.shared.count;
        c.failed = !write_menus(folder, &c.shared) || c.failed;
        begin_speakers(&c.speakers);
        if (skies_language_mod_speaker_entries(share_speaker, &c, error, sizeof(error)) < 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s", error);
            c.failed = 1;
        }
        c.failed = !write_speakers(folder, &c.speakers) || c.failed;
        skies_script_list_files(path, "", share_file, &c);
        skies_log(SKIES_LOG_INFO, MODULE, "%s: %u lines of dialogue, %u speakers' names and %zu menu texts of the "
                  "translator's own in %s; %u that are still the disc's were left out", option, c.kept, c.names,
                  menus, folder, c.dropped);
    }
    for (i = 0; i < sizeof(c.discs) / sizeof(c.discs[0]); i++) {
        free_menus(&c.discs[i]);
    }
    free(c.menus.items);
    free(c.menu_used);
    free(c.lines);
    free(c.scripts);
    return !c.failed;
}

int skies_check_language(const char *report_path) {
    FILE *report = fopen(report_path, "w");
    int ok;
    if (report == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s: %s", report_path, strerror(errno));
        return 0;
    }
    ok = compare("--check-language", report, NULL);
    return fclose(report) == 0 && ok;
}

int skies_share_language(const char *folder) { return new_folder(folder) && compare("--share-language", NULL, folder); }
