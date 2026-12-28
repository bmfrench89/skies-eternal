/*
 * Reading a language mod's folder and putting its text in (language_mod.h).
 */

#include "language_mod.h"

#include "../scripting/scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct MenuText {
    char table[32];
    long index;
    unsigned char *text;
    size_t length;
} MenuText;

typedef struct Speaker {
    char english[64];
    unsigned char *shown; /* page bytes, a space as a space */
    size_t length;
    struct Speaker *next;
} Speaker;

/* The characters that got no letter of their own. */
typedef struct Dropped {
    char list[256];
    size_t length;
    int count;
} Dropped;

static struct {
    int open;
    SkiesLanguageMod mod;
    char path[1100]; /* its folder */
    lua_State *L;
    MenuText *menus; /* sorted by table and index */
    size_t menu_count, menu_room;
    Speaker *speakers; /* speakers.lua */
    Speaker *seen;     /* the names the dialogue's own `speaker` gave */
    Dropped dropped;
} state;

/* --------------------------------------------------------------------------- */
/* Finding the mods */

typedef struct Search {
    const char *scripts;
    SkiesLanguageMod *out;
    int count, max;
} Search;

static void add_language(void *context, const char *folder) {
    Search *search = context;
    SkiesLanguageMod mod;
    char path[1200];
    int i;
    if (folder[0] == '.' || folder[0] == '_' || strlen(folder) >= sizeof(mod.folder)) {
        return;
    }
    snprintf(path, sizeof(path), "%s/mods/%s", search->scripts, folder);
    if (!skies_script_mod_language(path, mod.code, sizeof(mod.code), mod.name, sizeof(mod.name))) {
        return;
    }
    for (i = 0; i < search->count; i++) {
        if (strcmp(search->out[i].code, mod.code) == 0) {
            skies_script_report(SKIES_SCRIPT_WARNING, "mods/%s and mods/%s are both the language '%s'; the first is the "
                                                      "one played", search->out[i].folder, folder, mod.code);
            return;
        }
    }
    if (search->count < search->max) {
        snprintf(mod.folder, sizeof(mod.folder), "%s", folder);
        search->out[search->count++] = mod;
    }
}

int skies_language_mods(const char *scripts, SkiesLanguageMod *out, int max) {
    Search search = {scripts, out, 0, max};
    char path[1200];
    snprintf(path, sizeof(path), "%s/mods", scripts);
    skies_script_list_folders(path, add_language, &search);
    return search.count;
}

/* --------------------------------------------------------------------------- */
/* Its files */

static char *read_file(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    long size;
    char *text;
    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);
    text = size >= 0 ? malloc((size_t)size + 1) : NULL;
    if (text == NULL || fread(text, 1, (size_t)size, file) != (size_t)size) {
        free(text);
        fclose(file);
        return NULL;
    }
    fclose(file);
    text[size] = 0;
    *length = (size_t)size;
    return text;
}

/* Runs one of the mod's files, `relative` to its folder, and leaves the table it returns on the
 * stack with how its text is written. 1; 0 when there is no such file; -1 with `error`. */
static int load_table(const char *relative, SkiesTextReading *reading, char *error, size_t size) {
    lua_State *L = state.L;
    char path[1300], name[160];
    size_t length;
    char *text, *source;
    int ok;
    snprintf(path, sizeof(path), "%s/%s", state.path, relative);
    text = read_file(path, &length);
    if (text == NULL) {
        return 0;
    }
    source = text;
    if (length >= 3 && memcmp(source, "\xEF\xBB\xBF", 3) == 0) {
        source += 3; /* the mark some editors start a file with */
        length -= 3;
    }
    *reading = skies_text_reading(source, length);
    snprintf(name, sizeof(name), "mods/%s/%s", state.mod.folder, relative);
    ok = skies_script_compile(L, source, length, name);
    free(text);
    if (!ok) {
        snprintf(error, size, "%s does not compile (above)", name);
        return -1;
    }
    if (!skies_script_call(L, 0, 1)) {
        snprintf(error, size, "%s: %s", name, lua_tostring(L, -1));
        lua_pop(L, 1);
        return -1;
    }
    if (!lua_istable(L, -1)) {
        snprintf(error, size, "%s does not return a table", name);
        lua_pop(L, 1);
        return -1;
    }
    return 1;
}

/* The string on top of the stack (the caller frees it); NULL when it is not a string or there is
 * no memory. A line that ends in the file is the game's `newline`. */
static char *with_newlines(const char *newline, size_t *length) {
    size_t n, i, k = 0;
    const char *text = lua_type(state.L, -1) == LUA_TSTRING ? lua_tolstring(state.L, -1, &n) : NULL;
    char *lines = text != NULL ? malloc(2 * n + 1) : NULL;
    if (lines == NULL) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        if (text[i] == '\r') {
            continue;
        }
        if (text[i] == '\n') {
            memcpy(lines + k, newline, strlen(newline));
            k += strlen(newline);
        } else {
            lines[k++] = text[i];
        }
    }
    lines[k] = 0;
    *length = k;
    return lines;
}

/* The same in the page's bytes. */
static unsigned char *converted(SkiesTextReading reading, const char *newline, size_t *length) {
    char *lines = with_newlines(newline, length);
    unsigned char *out = lines != NULL ? malloc(*length + 1) : NULL;
    if (out != NULL) {
        *length = skies_text_page_convert(reading, lines, *length, out);
        out[*length] = 0;
    }
    free(lines);
    return out;
}

/* The same in UTF-8. */
static char *in_utf8(SkiesTextReading reading) {
    size_t length;
    char *lines = with_newlines("\\n", &length), *out = NULL;
    if (lines != NULL) {
        out = malloc(3 * length + 1);
        if (out != NULL) {
            out[skies_text_to_utf8(reading, lines, length, out)] = 0;
        }
    }
    free(lines);
    return out;
}

static int compare_menus(const void *a, const void *b) {
    const MenuText *x = a, *y = b;
    const int table = strcmp(x->table, y->table);
    return table != 0 ? table : x->index < y->index ? -1 : x->index > y->index;
}

static void load_menus(void) {
    lua_State *L = state.L;
    SkiesTextReading reading;
    char error[700];
    const int top = lua_gettop(L);
    const int loaded = load_table("menus.lua", &reading, error, sizeof(error));
    if (loaded < 0) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s: the menus stay English", error);
    }
    if (loaded <= 0) {
        return;
    }
    lua_pushnil(L);
    while (lua_next(L, top + 1) != 0) {
        const char *table = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
        const int strings = lua_gettop(L);
        if (table == NULL || !lua_istable(L, strings) || strlen(table) >= sizeof(state.menus->table)) {
            skies_script_report(SKIES_SCRIPT_WARNING, "mods/%s/menus.lua: %s is not a table of strings; skipped",
                                state.mod.folder, table != NULL ? table : "an entry without a name");
            lua_settop(L, strings - 1);
            continue;
        }
        lua_pushnil(L);
        while (lua_next(L, strings) != 0) {
            MenuText item;
            memset(&item, 0, sizeof(item));
            snprintf(item.table, sizeof(item.table), "%s", table);
            item.index = lua_isinteger(L, -2) ? (long)lua_tointeger(L, -2) : -1;
            item.text = item.index >= 0 ? converted(reading, "\n", &item.length) : NULL;
            if (item.text == NULL) {
                skies_script_report(SKIES_SCRIPT_WARNING, "mods/%s/menus.lua: in %s, an entry is not [number] = "
                                                          "\"text\"; skipped", state.mod.folder, table);
            } else {
                if (state.menu_count == state.menu_room) {
                    const size_t room = state.menu_room * 2 + 256;
                    MenuText *grown = realloc(state.menus, room * sizeof(*grown));
                    if (grown == NULL) {
                        free(item.text);
                        lua_settop(L, top);
                        return;
                    }
                    state.menus = grown;
                    state.menu_room = room;
                }
                state.menus[state.menu_count++] = item;
            }
            lua_pop(L, 1);
        }
        lua_settop(L, strings - 1);
    }
    lua_settop(L, top);
    qsort(state.menus, state.menu_count, sizeof(*state.menus), compare_menus);
}

static void add_speaker(Speaker **list, const char *english, const unsigned char *shown, size_t length) {
    Speaker *speaker = calloc(1, sizeof(*speaker));
    if (speaker != NULL && (speaker->shown = malloc(length + 1)) != NULL) {
        snprintf(speaker->english, sizeof(speaker->english), "%s", english);
        memcpy(speaker->shown, shown, length);
        speaker->shown[length] = 0;
        speaker->length = length;
        speaker->next = *list;
        *list = speaker;
    } else {
        free(speaker);
    }
}

static void load_speakers(void) {
    lua_State *L = state.L;
    SkiesTextReading reading;
    char error[700];
    const int top = lua_gettop(L);
    const int loaded = load_table("speakers.lua", &reading, error, sizeof(error));
    if (loaded < 0) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s: the speakers' names stay English", error);
    }
    if (loaded <= 0) {
        return;
    }
    lua_pushnil(L);
    while (lua_next(L, top + 1) != 0) {
        size_t length = 0;
        unsigned char *shown = lua_type(L, -2) == LUA_TSTRING ? converted(reading, " ", &length) : NULL;
        if (shown != NULL) {
            add_speaker(&state.speakers, lua_tostring(L, -2), shown, length);
        } else {
            skies_script_report(SKIES_SCRIPT_WARNING, "mods/%s/speakers.lua: an entry is not [\"English\"] = \"name\"; "
                                                      "skipped", state.mod.folder);
        }
        free(shown);
        lua_pop(L, 1);
    }
    lua_settop(L, top);
}

static void free_speakers(Speaker **list) {
    while (*list != NULL) {
        Speaker *next = (*list)->next;
        free((*list)->shown);
        free(*list);
        *list = next;
    }
}

/* Counts one file's characters, whole: the names and comments are ASCII or the translator's own
 * language, and reading the bytes is quicker than running 260 files. */
static void count_file(void *context, const char *path, const char *relative) {
    size_t length;
    char *text = read_file(path, &length);
    (void)context;
    if (text != NULL) {
        const SkiesTextReading reading = skies_text_reading(text, length);
        if (reading == SKIES_READ_WINDOWS_1252) {
            skies_script_report(SKIES_SCRIPT_WARNING, "mods/%s: %s is not UTF-8; read as Windows-1252",
                                state.mod.folder, relative);
        }
        skies_text_page_count(reading, text, length);
        free(text);
    }
}

static void note_dropped(unsigned int unicode, unsigned int instead, void *context) {
    Dropped *dropped = context;
    dropped->count++;
    if (dropped->length + 16 < sizeof(dropped->list)) {
        dropped->length += skies_utf8_put(unicode, dropped->list + dropped->length);
        dropped->list[dropped->length++] = '=';
        dropped->length += skies_utf8_put(instead, dropped->list + dropped->length);
        dropped->list[dropped->length++] = ' ';
        dropped->list[dropped->length] = 0;
    }
}

void skies_language_mod_close(void) {
    size_t i;
    for (i = 0; i < state.menu_count; i++) {
        free(state.menus[i].text);
    }
    free(state.menus);
    free_speakers(&state.speakers);
    free_speakers(&state.seen);
    if (state.L != NULL) {
        skies_script_close(state.L);
    }
    memset(&state, 0, sizeof(state));
}

/*
 * skies_language_mod_open (port).
 * Game: a player-made language, chosen with --language.
 * In: the scripts folder and the language's code.
 * Out: the mod, or NULL.
 * Side effects: makes the character page (text_page.h) from every text file of the mod, and
 *   keeps its menus and speakers until skies_language_mod_close; logs the letters that have no
 *   picture or no byte left, with what is drawn instead.
 * Confirmed: tests/language/language_mod_tests.c.
 */
const SkiesLanguageMod *skies_language_mod_open(const char *scripts, const char *code) {
    static SkiesLanguageMod mods[SKIES_LANGUAGE_MODS_MAX];
    const int count = skies_language_mods(scripts, mods, SKIES_LANGUAGE_MODS_MAX);
    int i;
    skies_language_mod_close();
    for (i = 0; i < count && strcmp(mods[i].code, code) != 0; i++) {
    }
    if (i == count) {
        return NULL;
    }
    state.mod = mods[i];
    snprintf(state.path, sizeof(state.path), "%s/mods/%s", scripts, mods[i].folder);
    state.L = skies_script_open(NULL);
    if (state.L == NULL) {
        memset(&state, 0, sizeof(state));
        return NULL;
    }
    skies_text_page_begin();
    {
        static const char *const files[] = {"menus.lua", "speakers.lua"};
        char path[1200];
        size_t k;
        for (k = 0; k < sizeof(files) / sizeof(files[0]); k++) {
            snprintf(path, sizeof(path), "%s/%s", state.path, files[k]);
            count_file(NULL, path, files[k]);
        }
        snprintf(path, sizeof(path), "%s/text", state.path);
        skies_script_list_files(path, ".lua", count_file, NULL);
    }
    skies_text_page_build(note_dropped, &state.dropped);
    if (state.dropped.count != 0) {
        skies_script_report(SKIES_SCRIPT_WARNING, "mods/%s: %d characters are drawn as others (no letter of theirs, or "
                                                  "too many letters in one language): %s", state.mod.folder,
                            state.dropped.count, state.dropped.list);
    }
    load_menus();
    load_speakers();
    state.open = 1;
    return &state.mod;
}

const SkiesLanguageMod *skies_language_mod(void) { return state.open ? &state.mod : NULL; }

const unsigned char *skies_language_mod_menu(const char *table, long index, size_t *length) {
    MenuText key, *found;
    if (!state.open || state.menu_count == 0 || strlen(table) >= sizeof(key.table)) {
        return NULL;
    }
    snprintf(key.table, sizeof(key.table), "%s", table);
    key.index = index;
    found = bsearch(&key, state.menus, state.menu_count, sizeof(*state.menus), compare_menus);
    if (found == NULL) {
        return NULL;
    }
    *length = found->length;
    return found->text;
}

const unsigned char *skies_language_mod_string(unsigned int address, size_t *length) {
    return skies_language_mod_menu("Executable", (long)address, length);
}

/* --------------------------------------------------------------------------- */
/* The dialogue */

/* The name in a message's header, \h(<<Name>>), in the page's bytes: its length, with `start`
 * where it starts and `rest` where the text after the header does. 0 when there is none. */
static size_t header(const unsigned char *text, size_t length, size_t *start, size_t *rest) {
    size_t i;
    if (length < 6 || memcmp(text, "\\h(\xAB", 4) != 0) {
        return 0;
    }
    for (i = 4; i + 1 < length && text[i] != 0xBB && text[i] != '\\'; i++) {
    }
    if (i + 1 >= length || text[i] != 0xBB || text[i + 1] != ')' || i == 4) {
        return 0;
    }
    *start = 4;
    *rest = i + 2;
    return i - 4;
}

static void put_header(FsBuffer *out, const unsigned char *name, size_t length) {
    size_t i;
    fs_buffer_add(out, "\\h(\xAB", 4);
    for (i = 0; i < length; i++) {
        /* The box's space inside a name, as the disc writes it. */
        const char c = name[i] == ' ' ? 0x7F : (char)name[i];
        fs_buffer_add(out, &c, 1);
    }
    fs_buffer_add(out, "\xBB)", 2);
}

static const Speaker *renamed(const char *english) {
    const Speaker *speaker;
    for (speaker = state.speakers; speaker != NULL; speaker = speaker->next) {
        if (strcmp(speaker->english, english) == 0) {
            return speaker;
        }
    }
    return NULL;
}

/* The mod's entry for a message on top of the stack: its text and its speaker in the page's
 * bytes. `none` says the mod wants no speaker. */
typedef struct Entry {
    unsigned char *text, *speaker;
    size_t text_length, speaker_length;
    int none;
} Entry;

static Entry read_entry(SkiesTextReading reading) {
    lua_State *L = state.L;
    Entry entry = {NULL, NULL, 0, 0, 0};
    if (lua_istable(L, -1)) {
        lua_getfield(L, -1, "speaker");
        entry.none = lua_isboolean(L, -1) && !lua_toboolean(L, -1);
        entry.speaker = converted(reading, " ", &entry.speaker_length);
        lua_pop(L, 1);
        lua_rawgeti(L, -1, 1);
        entry.text = converted(reading, "\\n", &entry.text_length);
        lua_pop(L, 1);
    } else {
        entry.text = converted(reading, "\\n", &entry.text_length);
    }
    return entry;
}

static int ends_with_code(const unsigned char *text, size_t length) {
    return length >= 2 && memcmp(text + length - 2, "\\e", 2) == 0;
}

int skies_language_mod_messages(const char *script, FsMessages *messages, SkiesTextReading reading,
                                SkiesLanguageModCount *count, char *error, size_t size) {
    lua_State *L = state.L;
    SkiesTextReading written = SKIES_READ_UTF_8;
    char relative[96];
    int top, loaded;
    size_t i;
    count->translated = count->kept = 0;
    if (!state.open) {
        snprintf(error, size, "no language mod is open");
        return 0;
    }
    top = lua_gettop(L);
    snprintf(relative, sizeof(relative), "text/%s.lua", script);
    loaded = load_table(relative, &written, error, size);
    for (i = 0; i < messages->count; i++) {
        FsMessage *m = &messages->items[i];
        Entry entry = {NULL, NULL, 0, 0, 0};
        unsigned char *base = malloc(m->length + 1);
        size_t base_length, start = 0, rest = 0, name_length, name_start = 0, name_rest = 0;
        char english[64] = "";
        const Speaker *speaker;
        FsBuffer out = {0};
        if (base == NULL) {
            lua_settop(L, top);
            snprintf(error, size, "out of memory");
            return 0;
        }
        base_length = skies_text_page_convert(reading, (const char *)m->text, m->length, base);
        name_length = m->inline_text ? 0 : header(base, base_length, &start, &rest);
        if (name_length != 0 && name_length < sizeof(english)) {
            size_t k;
            for (k = 0; k < name_length; k++) {
                english[k] = base[start + k] == 0x7F ? ' ' : (char)base[start + k];
            }
            english[name_length] = 0;
        }
        if (loaded > 0) {
            lua_getfield(L, top + 1, m->key);
            if (lua_isnil(L, -1) && m->name != NULL) {
                lua_pop(L, 1);
                lua_getfield(L, top + 1, m->name);
            }
            entry = read_entry(written);
            lua_settop(L, top + 1);
        }
        speaker = english[0] != 0 ? renamed(english) : NULL;
        if (entry.text != NULL && header(entry.text, entry.text_length, &name_start, &name_rest) != 0) {
            /* The mod wrote the header itself. */
        } else if (entry.speaker != NULL) {
            if (english[0] != 0 && (speaker == NULL || speaker->length != entry.speaker_length ||
                                    memcmp(speaker->shown, entry.speaker, entry.speaker_length) != 0) &&
                skies_language_mod_speaker((const char *)entry.speaker, entry.speaker_length) == NULL) {
                add_speaker(&state.seen, english, entry.speaker, entry.speaker_length);
            }
            put_header(&out, entry.speaker, entry.speaker_length);
        } else if (speaker != NULL && !entry.none) {
            put_header(&out, speaker->shown, speaker->length);
        } else if (rest != 0 && !entry.none) {
            fs_buffer_add(&out, base, rest);
        }
        if (entry.text != NULL) {
            fs_buffer_add(&out, entry.text, entry.text_length);
            if (ends_with_code(base, base_length) && !ends_with_code(entry.text, entry.text_length)) {
                fs_buffer_add(&out, "\\e", 2); /* the end of the message, which it cannot go without */
            }
            count->translated++;
        } else {
            fs_buffer_add(&out, base + rest, base_length - rest);
            count->kept++;
        }
        if (entry.text != NULL && (!m->inline_text || memchr(base, 0x7F, base_length) != NULL)) {
            /* The disc writes a dialogue's spaces as 0x7F, which draws the same; but not the one
             * an unnamed box has for a name, \h( ). */
            size_t k = 0;
            if (out.length > 3 && memcmp(out.data, "\\h(", 3) == 0) {
                for (; k < out.length && out.data[k] != ')'; k++) {
                }
            }
            for (; k < out.length; k++) {
                out.data[k] = out.data[k] == ' ' ? 0x7F : out.data[k];
            }
        }
        free(entry.text);
        free(entry.speaker);
        free(base);
        free(m->text);
        m->text = (uint8_t *)out.data;
        m->length = out.length;
        if (m->text == NULL) {
            m->text = calloc(1, 1);
        }
    }
    lua_settop(L, top);
    return loaded >= 0;
}

/* The entry on top of the stack, as the file has it. */
static void visit_entry(SkiesTextReading reading, SkiesLanguageEntry *entry, SkiesLanguageVisitor visit, void *context) {
    lua_State *L = state.L;
    char *text, *speaker = NULL;
    entry->no_speaker = 0;
    if (lua_istable(L, -1)) {
        lua_getfield(L, -1, "speaker");
        entry->no_speaker = lua_isboolean(L, -1) && !lua_toboolean(L, -1);
        speaker = in_utf8(reading);
        lua_pop(L, 1);
        lua_rawgeti(L, -1, 1);
        text = in_utf8(reading);
        lua_pop(L, 1);
    } else {
        text = in_utf8(reading);
    }
    entry->text = text;
    entry->speaker = speaker;
    visit(context, entry);
    free(text);
    free(speaker);
}

/* Each entry of a file whose keys are names: a script's messages, or the speakers. */
static int named_entries(const char *relative, SkiesLanguageVisitor visit, void *context, char *error, size_t size) {
    lua_State *L = state.L;
    SkiesTextReading reading;
    const int top = lua_gettop(L);
    const int loaded = load_table(relative, &reading, error, size);
    if (loaded > 0) {
        lua_pushnil(L);
        while (lua_next(L, top + 1) != 0) {
            if (lua_type(L, -2) == LUA_TSTRING) {
                SkiesLanguageEntry entry = {lua_tostring(L, -2), NULL, 0, NULL, NULL, 0};
                visit_entry(reading, &entry, visit, context);
            }
            lua_pop(L, 1);
        }
    }
    lua_settop(L, top);
    return loaded;
}

int skies_language_mod_script_entries(const char *script, SkiesLanguageVisitor visit, void *context, char *error,
                                      size_t size) {
    char relative[96];
    snprintf(relative, sizeof(relative), "text/%s.lua", script);
    return named_entries(relative, visit, context, error, size);
}

int skies_language_mod_speaker_entries(SkiesLanguageVisitor visit, void *context, char *error, size_t size) {
    return named_entries("speakers.lua", visit, context, error, size);
}

int skies_language_mod_menu_entries(SkiesLanguageVisitor visit, void *context, char *error, size_t size) {
    lua_State *L = state.L;
    SkiesTextReading reading;
    const int top = lua_gettop(L);
    const int loaded = load_table("menus.lua", &reading, error, size);
    if (loaded > 0) {
        lua_pushnil(L);
        while (lua_next(L, top + 1) != 0) {
            const char *table = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
            const int strings = lua_gettop(L);
            if (table != NULL && lua_istable(L, strings)) {
                lua_pushnil(L);
                while (lua_next(L, strings) != 0) {
                    if (lua_isinteger(L, -2)) {
                        SkiesLanguageEntry entry = {NULL, table, (long)lua_tointeger(L, -2), NULL, NULL, 0};
                        visit_entry(reading, &entry, visit, context);
                    }
                    lua_pop(L, 1);
                }
            }
            lua_settop(L, strings - 1);
        }
    }
    lua_settop(L, top);
    return loaded;
}

const char *skies_language_mod_dropped(int *count) {
    *count = state.dropped.count;
    return state.dropped.list;
}

const char *skies_language_mod_speaker(const char *shown, size_t length) {
    const Speaker *lists[2] = {state.speakers, state.seen};
    int i;
    for (i = 0; i < 2; i++) {
        const Speaker *speaker;
        for (speaker = lists[i]; speaker != NULL; speaker = speaker->next) {
            size_t k;
            for (k = 0; k < length && k < speaker->length &&
                        (shown[k] == 0x7F ? ' ' : shown[k]) == (char)speaker->shown[k]; k++) {
            }
            if (k == length && k == speaker->length) {
                return speaker->english;
            }
        }
    }
    return NULL;
}
