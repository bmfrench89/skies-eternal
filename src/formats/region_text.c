/*
 * Another language's text over the US executable's: the Japanese executable's (decision 0048)
 * and the European string tables' (decision 0049), both described in region_dol.h.
 *
 * With Japanese, the menus, battle messages, item names and descriptions come from the
 * Japanese disc's DOL. tools/region/textmap.py paired its text objects with the US ones and
 * wrote a map (config/regions/GEAJ8P-text.json, addresses only), which this applies to the US
 * DOL's data before the retail data loader reads it:
 *
 * 1. Each run copies Japanese bytes over a US object (a string that fits, a record's name
 *    field or its kana sort key) and zeroes the rest of a longer US string.
 * 2. Text too long for its US object goes into the extension block: memory the port
 *    allocates, which takes guest addresses from extension_base, outside the US sections and
 *    MEM1 (retail_data.c resolves them both ways).
 * 3. The pointer fixups point the US data's pointer words at the moved text.
 *
 * The result (the patched data sections, then the extension block) must have the SHA-1 the
 * map records, which is what was reviewed when the map was made; otherwise nothing changes
 * and the executable's text stays English. Text the code addresses directly and which moved
 * is read through skies_language_string (language.c), at each read site.
 *
 * French, German and Spanish come from the European disc's string tables, whose map says which
 * table string each US string is (tools/region/langmap.py). Which of them fit differs by
 * language, so here the loader decides it, by the same rule as langmap.py's `apply`: a text
 * goes in place when it fits with its NUL, the rest zeroed, and otherwise into the extension
 * block, four-byte aligned, once; a pointer word takes its text where it went, or a copy in
 * the block when it is nowhere else.
 *
 * A language mod's text, and that of a European disc a fan translation changed (decision 0058),
 * were checked by nobody, so apply_unchecked keeps to what the code can take: a translation
 * needs the English string's printf conversions; a string leaves its place only when a pointer
 * word or skies_language_string finds it where it went; and none is longer than the code that
 * copies it is known to hold.
 */

#include "platform.h"
#include "region_dol.h"

#include "../features/language/text_page.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::region"
#define DOL_HEADER_SIZE 0x100u
#define DOL_SECTIONS 18
#define DOL_TEXT_SECTIONS 7

uint32_t skies_text_extension_base;
uint32_t skies_text_extension_size;
uint8_t *skies_text_extension;
static const uint32_t (*moved)[2]; /* US address, extension address; sorted */
static uint32_t moved_count;

typedef struct Dol {
    const uint8_t *data;
    uint32_t size;
    uint32_t offset[DOL_SECTIONS], address[DOL_SECTIONS], length[DOL_SECTIONS];
} Dol;

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static int parse(Dol *dol, const uint8_t *data, uint32_t size) {
    int i;
    if (size < DOL_HEADER_SIZE) {
        return 0;
    }
    dol->data = data;
    dol->size = size;
    for (i = 0; i < DOL_SECTIONS; i++) {
        dol->offset[i] = be32(data + 4 * i);
        dol->address[i] = be32(data + 0x48 + 4 * i);
        dol->length[i] = be32(data + 0x90 + 4 * i);
        if (dol->length[i] != 0 && (dol->offset[i] > size || dol->length[i] > size - dol->offset[i])) {
            return 0;
        }
    }
    return 1;
}

/* The file offset of [address, address + size) in one section, or -1. */
static long offset_of(const Dol *dol, uint32_t address, uint32_t size) {
    int i;
    for (i = 0; i < DOL_SECTIONS; i++) {
        if (dol->length[i] != 0 && address >= dol->address[i] && size <= dol->length[i] &&
            address - dol->address[i] <= dol->length[i] - size) {
            return (long)(dol->offset[i] + (address - dol->address[i]));
        }
    }
    return -1;
}

/* The SHA-1 of the data sections in order, then the block, as the tools compute it. */
static int result_sha1(const Dol *dol, const uint8_t *block, uint32_t block_size,
                       void (*sha1_hex)(const uint8_t *, size_t, char[41]), char sha1[41]) {
    size_t total = 0, length = 0;
    uint8_t *hashed;
    int s;
    for (s = DOL_TEXT_SECTIONS; s < DOL_SECTIONS; s++) {
        total += dol->length[s];
    }
    hashed = malloc(total + block_size + 1);
    if (hashed == NULL) {
        return 0;
    }
    for (s = DOL_TEXT_SECTIONS; s < DOL_SECTIONS; s++) {
        memcpy(hashed + length, dol->data + dol->offset[s], dol->length[s]);
        length += dol->length[s];
    }
    memcpy(hashed + length, block, block_size);
    sha1_hex(hashed, length + block_size, sha1);
    free(hashed);
    return 1;
}

static void put_be32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

/* The SHA-1 of the Japanese executable's header: how many bytes each section has, and where. A
 * fan translation written over the Japanese text in its places keeps it. */
#define JAPANESE_HEADER_SHA1 "b324a74719958a9e246b45c9b6d6a3f7a1d15fcd"

/* Whether `dol` is the Japanese executable with other text in the same places. */
static int is_changed_japanese(const uint8_t *dol, uint32_t size,
                               void (*sha1_hex)(const uint8_t *, size_t, char[41])) {
    char sha1[41];
    if (size < DOL_HEADER_SIZE) {
        return 0;
    }
    sha1_hex(dol, DOL_HEADER_SIZE, sha1);
    return strcmp(sha1, JAPANESE_HEADER_SHA1) == 0;
}

/* Ends a fan translation's text inside its place, `length` bytes at `text`, on a whole
 * character, where it would run on: every retail text ends with a NUL inside its place. `more`
 * is the byte that followed it on its own disc, `next` the one that follows it here. Returns 1
 * when it cut the text. */
static uint32_t end_text(uint8_t *text, uint32_t length, uint8_t more, uint8_t next) {
    uint32_t at = 0;
    if (length < 2 || text[length - 1] == 0 || (more == 0 && next == 0)) {
        return 0;
    }
    while (text[at] != 0) {
        const uint32_t wide = (text[at] >= 0x81 && text[at] <= 0x9F) || text[at] >= 0xE0 ? 2 : 1;
        if (at + wide >= length) {
            break;
        }
        at += wide;
    }
    memset(text + at, 0, length - at);
    return 1;
}

/*
 * Japanese executable text over the US DOL (decision 0048, config/regions/GEAJ8P-text.json).
 * Game: menus, items, magic, battle messages and descriptions in Japanese.
 * In: the text map for id, the US DOL (us_dol, us_size) and the Japanese DOL (dol, dol_size).
 * Out: 1 when the map applied; 0 (us_dol untouched) when no map is for id, a DOL's SHA-1 is
 *     not the map's, or the result's SHA-1 is not the map's. A Japanese DOL that a fan
 *     translation changed in its places (docs/language.md, "Chinese") applies as it is, any text
 *     longer than its place cut.
 * Side effects: on success overwrites the runs and pointer words in us_dol and fills the
 *     extension block (skies_text_extension) that retail_data.c maps at its guest base; logs.
 * Confirmed: textmap.py check replays the same recipe on both DOLs; ja runs log the counts
 *     (2050 runs, 621 strings, 631 pointers) and draw Japanese menus and item lists.
 */
int skies_region_text_apply(const char *id, uint8_t *us_dol, uint32_t us_size, const uint8_t *dol, uint32_t dol_size,
                            void (*sha1_hex)(const uint8_t *, size_t, char[41])) {
    const SkiesTextMap *map = NULL;
    Dol us, other;
    uint8_t *patched = NULL, *block = NULL;
    char sha1[41];
    uint32_t i, cut = 0;
    int changed = 0;

    for (i = 0; i < skies_text_map_count; i++) {
        if (skies_text_maps[i].id != NULL && strcmp(skies_text_maps[i].id, id) == 0) {
            map = &skies_text_maps[i];
        }
    }
    if (map == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no text map for %s", id);
        return 0;
    }
    sha1_hex(dol, dol_size, sha1);
    if (strcmp(sha1, map->dol_sha1) != 0) {
        /* A fan translation written over the Japanese text in its places (docs/language.md):
         * the same sections, with other contents. */
        changed = is_changed_japanese(dol, dol_size, sha1_hex);
        if (!changed) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: the disc's main program has SHA-1 %s; the text map is for %s", id,
                      sha1, map->dol_sha1);
            return 0;
        }
    }
    sha1_hex(us_dol, us_size, sha1);
    if (strcmp(sha1, map->us_dol_sha1) != 0 || !parse(&us, us_dol, us_size) || !parse(&other, dol, dol_size)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: the text map applies to the US main program %s", id,
                  map->us_dol_sha1);
        return 0;
    }
    patched = malloc(us_size);
    block = calloc(1, map->extension_size ? map->extension_size : 1);
    if (patched == NULL || block == NULL) {
        goto fail;
    }
    memcpy(patched, us_dol, us_size);
    us.data = patched;

    for (i = 0; i < map->run_count; i++) {
        long to = offset_of(&us, map->runs[i][0], map->runs[i][2] + map->runs[i][3]);
        long from = offset_of(&other, map->runs[i][1], map->runs[i][2]);
        if (to < 0 || from < 0) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: text run at 0x%08X is outside the executables", id,
                      map->runs[i][0]);
            goto fail;
        }
        memcpy(patched + to, dol + from, map->runs[i][2]);
        memset(patched + to + map->runs[i][2], 0, map->runs[i][3]);
    }
    for (i = 0; i < map->extension_count; i++) {
        uint32_t at = map->extension[i][0] - map->extension_base, length = map->extension[i][2];
        long from = offset_of(&other, map->extension[i][1], length);
        if (from < 0 || at > map->extension_size || length > map->extension_size - at) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: extension text at 0x%08X does not fit", id, map->extension[i][0]);
            goto fail;
        }
        memcpy(block + at, dol + from, length);
    }
    for (i = 0; i < map->pointer_count; i++) {
        long to = offset_of(&us, map->pointers[i][0], 4);
        if (to < 0) {
            goto fail;
        }
        put_be32(patched + to, map->pointers[i][1]);
    }
    /* Only now is what follows each text in place. */
    for (i = 0; changed && i < map->run_count; i++) {
        const uint32_t length = map->runs[i][2];
        const uint32_t to = (uint32_t)offset_of(&us, map->runs[i][0], length);
        const uint32_t from = (uint32_t)offset_of(&other, map->runs[i][1], length);
        cut += end_text(patched + to, length, from + length < dol_size ? dol[from + length] : 0,
                        to + length < us_size ? patched[to + length] : 0);
    }
    for (i = 0; changed && i < map->extension_count; i++) {
        const uint32_t at = map->extension[i][0] - map->extension_base, length = map->extension[i][2];
        const uint32_t from = (uint32_t)offset_of(&other, map->extension[i][1], length);
        cut += end_text(block + at, length, from + length < dol_size ? dol[from + length] : 0,
                        at + length < map->extension_size ? block[at + length] : 0);
    }

    if (!result_sha1(&us, block, map->extension_size, sha1_hex, sha1)) {
        goto fail;
    }
    if (changed) {
        skies_log(SKIES_LOG_INFO, MODULE, "%s: the disc's text is not the retail one: playing it as a fan translation "
                  "(%u texts longer than their place, cut)", id, cut);
    } else if (strcmp(sha1, map->result_sha1) != 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: the executable's text applied has SHA-1 %s, and the map was "
                  "checked with %s", id, sha1, map->result_sha1);
        goto fail;
    }
    memcpy(us_dol, patched, us_size);
    free(patched);
    skies_text_extension = block;
    skies_text_extension_base = map->extension_base;
    skies_text_extension_size = map->extension_size;
    moved = map->code;
    moved_count = map->code_count;
    skies_log(SKIES_LOG_INFO, MODULE, "%s: the executable's text: %u runs in place, %u strings in an extension block of "
              "0x%X bytes, %u pointers moved", id, map->run_count, map->extension_count, map->extension_size,
              map->pointer_count);
    return 1;

fail:
    free(patched);
    free(block);
    return 0;
}

/* One text of a strings map in the language: its bytes, which the caller frees, or NULL. */
static uint8_t *strings_text(const SkiesStringsMap *map, uint32_t text, uint32_t language, const Dol *other,
                             const SkiesStringTable *sot, uint32_t *length) {
    const uint16_t *row = map->texts[text];
    uint8_t *out;
    uint32_t i, size = 0;

    if (row[0] != SKIES_TEXT_IN_EXECUTABLE) {
        const uint8_t *found = skies_region_table_string(sot, map->tables[row[0]], row[1], &size);
        out = found != NULL ? malloc(size + 1) : NULL;
        if (out != NULL) {
            memcpy(out, found, size);
            size = row[2] & SKIES_TEXT_NEWLINES ? skies_region_unescape_newlines(out, size) : size;
            while (row[2] & SKIES_TEXT_NO_PADDING && size > 0 && out[size - 1] == ' ') {
                size--;
            }
            *length = size;
        }
        return out;
    }
    if (language == map->result_count) {
        return NULL; /* English: the rebuilt DOL has the disc's own */
    }
    for (i = 0; i < map->piece_count; i++) {
        size += map->pieces[i][0] == text && map->pieces[i][1] == language ? map->pieces[i][3] : 0;
    }
    out = malloc(size + 1);
    size = 0;
    for (i = 0; out != NULL && i < map->piece_count; i++) {
        if (map->pieces[i][0] == text && map->pieces[i][1] == language) {
            long from = offset_of(other, map->pieces[i][2], map->pieces[i][3]);
            if (from < 0) {
                free(out);
                return NULL;
            }
            memcpy(out + size, other->data + from, map->pieces[i][3]);
            size += map->pieces[i][3];
        }
    }
    *length = size;
    return out;
}

/* The map for disc `id`, and which of its languages `code` is (English comes after them), or NULL. */
static const SkiesStringsMap *strings_map(const char *id, const char *code, uint32_t *language) {
    uint32_t i, k;
    for (i = 0; i < skies_strings_map_count; i++) {
        const SkiesStringsMap *map = &skies_strings_maps[i];
        if (map->id != NULL && strcmp(map->id, id) == 0 && strcmp(code, "en") == 0) {
            *language = map->result_count;
            return map;
        }
        for (k = 0; map->id != NULL && strcmp(map->id, id) == 0 && k < map->result_count; k++) {
            if (strcmp(map->results[k].code, code) == 0) {
                *language = k;
                return map;
            }
        }
    }
    return NULL;
}

static const char *strings_file(const SkiesStringsMap *map, uint32_t language) {
    return language < map->result_count ? map->results[language].file : "english.sot";
}

const char *skies_region_strings_file(const char *id, const char *code) {
    uint32_t language;
    const SkiesStringsMap *map = strings_map(id, code, &language);
    return map != NULL ? strings_file(map, language) : "";
}

/* ------------------------------------------------------------------------- */
/* Text nobody checked (decision 0058) */

/* Text `text` of the map for the US string at `address`, whose English is `english`: malloc'ed,
 * or NULL for none. */
typedef uint8_t *(*TextOf)(void *context, const SkiesStringsMap *map, uint32_t text, uint32_t address,
                           const uint8_t *english, uint32_t english_length, uint32_t *length);

typedef struct Unchecked {
    const char *what; /* names the text in the log */
    TextOf text;
    void *context;
    SkiesTextReading reading; /* of the US-layout DOL's own strings */
} Unchecked;

/* The next printf conversion in [p, end), by langmap.py's FORMAT_RE; its letter, with its size
 * letters counted in `longs`, or 0. */
static int next_conversion(const uint8_t **p, const uint8_t *end, int *longs) {
    const uint8_t *s;
    for (s = *p; s < end; s++) {
        const uint8_t *at = s + 1;
        if (*s != '%') {
            continue;
        }
        *longs = 0;
        while (at < end && strchr("-+#0", *at) != NULL && *at != 0) {
            at++;
        }
        while (at < end && *at >= '0' && *at <= '9') {
            at++;
        }
        if (at + 1 < end && *at == '.' && at[1] >= '0' && at[1] <= '9') {
            for (at++; at < end && *at >= '0' && *at <= '9'; at++) {
            }
        }
        for (; at < end && (*at == 'h' || *at == 'l'); at++) {
            *longs = *longs * 3 + (*at == 'l' ? 1 : 2);
        }
        if (at < end && *at != 0 && strchr("diouxXfsc", *at) != NULL) {
            *p = at + 1;
            return *at;
        }
    }
    *p = end;
    return 0;
}

/* Whether a translation takes the arguments the English string does. */
static int same_conversions(const uint8_t *a, uint32_t a_length, const uint8_t *b, uint32_t b_length) {
    const uint8_t *a_end = a + a_length, *b_end = b + b_length;
    for (;;) {
        int a_longs = 0, b_longs = 0;
        const int x = next_conversion(&a, a_end, &a_longs), y = next_conversion(&b, b_end, &b_longs);
        if (x != y || a_longs != b_longs) {
            return 0;
        }
        if (x == 0) {
            return 1;
        }
    }
}

/* The descriptions, which the game draws as they are: a % in them converts nothing. */
static int is_message_table(const SkiesStringsMap *map, uint32_t text) {
    static const char end[] = "MessageDataTable";
    const uint16_t table = map->texts[text][0];
    const size_t length = table != SKIES_TEXT_IN_EXECUTABLE ? strlen(map->tables[table]) : 0;
    return length >= sizeof(end) - 1 && strcmp(map->tables[table] + length - (sizeof(end) - 1), end) == 0;
}

/* The printf conversions of the English of `text`, as the retail US executable has them ("" for
 * none). From the map: a changed disc's own English is not there to ask. */
static const char *formats_of(const SkiesStringsMap *map, uint32_t text) {
    uint32_t low = 0, high = map->format_count;
    while (low < high) {
        const uint32_t middle = low + (high - low) / 2;
        if (map->formats[middle].text < text) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < map->format_count && map->formats[low].text == text ? map->formats[low].conversions : "";
}

/* Whether the code that prints `text` gives this translation the arguments it takes. */
static int takes_the_arguments(const SkiesStringsMap *map, uint32_t text, const uint8_t *bytes, uint32_t length) {
    const char *formats = formats_of(map, text);
    return is_message_table(map, text) || same_conversions(bytes, length, (const uint8_t *)formats, (uint32_t)strlen(formats));
}

/* The most bytes a translation of `text` may take. A format gets what its place holds or the
 * longest one the European disc has there, because the code prints it into a buffer of its own.
 * A name gets a line of 31, and text that is only drawn half as much again as the disc's
 * longest, or 24 more: the few buffers they are copied to hold that (shop_panels.c and
 * script_messages.c, "skies: language"). */
static uint32_t text_limit(const SkiesStringsMap *map, uint32_t text, uint32_t room) {
    enum { NAME = 31, MORE = 24 };
    uint32_t limit = map->longest[text];
    if (is_message_table(map, text)) {
        limit += limit / 2 > MORE ? limit / 2 : MORE;
    } else if (map->texts[text][2] & SKIES_TEXT_NO_PADDING) {
        limit = limit > NAME ? limit : NAME;
    } else if (formats_of(map, text)[0] == 0) {
        limit += limit / 2 > MORE ? limit / 2 : MORE;
    }
    return limit > room - 1 ? limit : room - 1;
}

static const char *table_name(const SkiesStringsMap *map, uint32_t text) {
    return map->texts[text][0] == SKIES_TEXT_IN_EXECUTABLE ? "Executable" : map->tables[map->texts[text][0]];
}

static long table_index(const SkiesStringsMap *map, uint32_t text, uint32_t address) {
    return map->texts[text][0] == SKIES_TEXT_IN_EXECUTABLE ? (long)address : (long)map->texts[text][1];
}

/* The length of the string at `at`, in its `room` bytes. */
static uint32_t string_length(const uint8_t *at, uint32_t room) {
    const uint8_t *end = memchr(at, 0, room);
    return end != NULL ? (uint32_t)(end - at) : room;
}

/* The string of the map at US address `address`, or -1. */
static long string_at(const SkiesStringsMap *map, uint32_t address) {
    uint32_t low = 0, high = map->string_count;
    while (low < high) {
        const uint32_t middle = low + (high - low) / 2;
        if (map->strings[middle][0] < address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < map->string_count && map->strings[low][0] == address ? (long)low : -1;
}

static int unchecked; /* the text applied is a mod's or a changed disc's */

typedef struct Block {
    uint8_t *bytes;
    uint32_t size, room;
} Block;

/* Adds a string to the extension block; its offset there, or 0xFFFFFFFF without memory. */
static uint32_t block_add(Block *block, const uint8_t *text, uint32_t length) {
    const uint32_t need = (length + 1 + 3) & ~3u, at = block->size;
    if (need > block->room - block->size) {
        const uint32_t bigger = block->room + need + 0x4000;
        uint8_t *grown = realloc(block->bytes, bigger);
        if (grown == NULL) {
            return 0xFFFFFFFFu;
        }
        block->bytes = grown;
        block->room = bigger;
    }
    memset(block->bytes + at, 0, need);
    memcpy(block->bytes + at, text, length);
    block->size += need;
    return at;
}

/*
 * apply_unchecked (port): text nobody checked, over the US-layout DOL (decision 0058).
 * Game: the menus, items, magic and battle messages in a language mod's words, or a changed
 *     European disc's.
 * In: the strings map, the DOL and where the text comes from.
 * Out: 1; 0 when memory runs out or the map does not fit the DOL (us_dol untouched).
 * Side effects: as skies_region_strings_apply. A string without a translation, or with one that
 *     cannot be used, keeps its English, in the text page's bytes. Logs the counts and the
 *     first few of what it left out or cut.
 * Confirmed: tests/language/region_text_tests.c, on a made-up DOL and map.
 */
static int apply_unchecked(const SkiesStringsMap *map, const Unchecked *from, uint8_t *us_dol, uint32_t us_size) {
    enum { SAID = 12 };
    Dol us;
    uint8_t *patched = malloc(us_size);
    uint32_t *place = calloc(map->text_count + 1, sizeof(*place)); /* a text in full, by guest address */
    uint8_t *translated = calloc(map->string_count + 1, 1);
    uint32_t(*moves)[2] = malloc((map->string_count + 1) * sizeof(*moves));
    Block block = {NULL, 0, 0};
    uint32_t i, move_count = 0, count = 0, left_out = 0, cut = 0;

    if (patched == NULL || place == NULL || translated == NULL || moves == NULL ||
        block_add(&block, (const uint8_t *)"", 0) != 0 || !parse(&us, us_dol, us_size)) {
        goto fail;
    }
    memcpy(patched, us_dol, us_size);
    for (i = 0; i < map->string_count; i++) {
        const uint32_t address = map->strings[i][0], room = map->strings[i][1], text = map->strings[i][2];
        const long to = offset_of(&us, address, room);
        const uint8_t *english = us_dol + to;
        uint32_t english_length, length = 0, limit;
        uint8_t *own, *bytes;
        if (to < 0) {
            goto fail;
        }
        english_length = string_length(english, room);
        limit = text_limit(map, text, room);
        own = malloc(english_length + 1);
        if (own == NULL) {
            goto fail;
        }
        bytes = from->text(from->context, map, text, address, english, english_length, &length);
        if (bytes != NULL && !takes_the_arguments(map, text, bytes, length)) {
            if (left_out++ < SAID) {
                skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s[%ld] needs the %%s, %%d and so on of the English text, in "
                          "its order: it stays English", from->what, table_name(map, text),
                          table_index(map, text, address));
            }
            free(bytes);
            bytes = NULL;
        }
        if (bytes == NULL) {
            /* A longer language's English is never longer: two bytes a character become one. */
            length = (uint32_t)skies_text_page_convert(from->reading, (const char *)english, english_length, own);
            memcpy(patched + to, own, length);
            memset(patched + to + length, 0, room - length);
            free(own);
            continue;
        }
        free(own);
        translated[i] = 1;
        count++;
        if (length > limit) {
            if (cut++ < SAID) {
                skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s[%ld] has %u letters and there is room for %u: the end is "
                          "cut off", from->what, table_name(map, text), table_index(map, text, address), length, limit);
            }
            length = limit;
        }
        if (length < room) {
            memcpy(patched + to, bytes, length);
            memset(patched + to + length, 0, room - length);
            place[text] = place[text] != 0 ? place[text] : address;
        } else {
            if (place[text] < map->extension_base) {
                const uint32_t at = block_add(&block, bytes, length);
                if (at == 0xFFFFFFFFu) {
                    free(bytes);
                    goto fail;
                }
                place[text] = map->extension_base + at;
            }
            moves[move_count][0] = address;
            moves[move_count][1] = place[text];
            move_count++;
            if (formats_of(map, text)[0] == 0) {
                /* What fits stays here for code that copies the string from its place (a name in
                 * its record): whatever draws it finds the whole one (text.c). */
                memcpy(patched + to, bytes, room - 1);
                patched[to + room - 1] = 0;
            }
        }
        free(bytes);
    }

    for (i = 0; i < map->pointer_count; i++) {
        const uint32_t text = map->pointers[i][1];
        const long to = offset_of(&us, map->pointers[i][0], 4);
        const uint32_t word = be32(us_dol + to);
        const long shared = string_at(map, word);
        const long at = offset_of(&us, word, 1);
        uint32_t english_length, length = 0, added;
        uint8_t *bytes;
        if (shared >= 0 && map->strings[shared][2] == text && place[text] == 0) {
            continue; /* the string there kept its English */
        }
        if (place[text] != 0) {
            put_be32(patched + to, place[text]);
            continue;
        }
        if (at < 0) {
            continue;
        }
        /* A pooled string the table gives another text: this word gets its own. */
        english_length = string_length(us_dol + at, shared >= 0 ? map->strings[shared][1] : 1024);
        bytes = from->text(from->context, map, text, word, us_dol + at, english_length, &length);
        if (bytes != NULL && !takes_the_arguments(map, text, bytes, length)) {
            free(bytes);
            bytes = NULL;
        }
        if (bytes == NULL) {
            if (shared >= 0 && !translated[shared]) {
                continue;
            }
            bytes = malloc(english_length + 1);
            if (bytes == NULL) {
                goto fail;
            }
            length = (uint32_t)skies_text_page_convert(from->reading, (const char *)us_dol + at, english_length, bytes);
        } else {
            const uint32_t limit = text_limit(map, text, english_length + 1);
            length = length > limit ? limit : length;
            count++;
        }
        added = block_add(&block, bytes, length);
        free(bytes);
        if (added == 0xFFFFFFFFu) {
            goto fail;
        }
        place[text] = map->extension_base + added;
        put_be32(patched + to, place[text]);
    }

    memcpy(us_dol, patched, us_size);
    unchecked = 1;
    free(patched);
    free(place);
    free(translated);
    skies_text_extension = block.bytes;
    skies_text_extension_base = map->extension_base;
    skies_text_extension_size = block.size;
    moved = (const uint32_t(*)[2])moves;
    moved_count = move_count;
    skies_log(SKIES_LOG_INFO, MODULE, "%s: %u menu and battle texts, %u of them in an extension block of 0x%X bytes; %u "
              "cut to fit, %u left in English for their %%s and %%d", from->what, count, move_count, block.size, cut,
              left_out);
    return 1;

fail:
    skies_log(SKIES_LOG_WARNING, MODULE, "%s: the menus' text could not be put in (out of memory, or not the US "
              "executable): they stay as they are", from->what);
    free(patched);
    free(place);
    free(translated);
    free(moves);
    free(block.bytes);
    return 0;
}

/* The language mod's text, in the newlines the string's reader takes: real ones, or the backslash
 * and n of the field scripts where the English has them. */
static uint8_t *mod_text(void *context, const SkiesStringsMap *map, uint32_t text, uint32_t address,
                         const uint8_t *english, uint32_t english_length, uint32_t *length) {
    const SkiesStringsLookup lookup = *(const SkiesStringsLookup *)context;
    const uint16_t *row = map->texts[text];
    size_t size = 0, i, n = 0;
    const uint8_t *found = lookup("Executable", (long)address, &size);
    const int codes = !(row[2] & SKIES_TEXT_NEWLINES) && memchr(english, '\\', english_length) != NULL;
    uint8_t *out;
    if (found == NULL && row[0] != SKIES_TEXT_IN_EXECUTABLE) {
        found = lookup(map->tables[row[0]], row[1], &size);
    }
    out = found != NULL ? malloc(2 * size + 1) : NULL;
    if (out == NULL) {
        return NULL;
    }
    for (i = 0; i < size; i++) {
        if (codes && found[i] == '\n') {
            out[n++] = '\\';
            out[n++] = 'n';
        } else {
            out[n++] = found[i];
        }
    }
    *length = codes ? (uint32_t)n : skies_region_unescape_newlines(out, (uint32_t)n);
    return out;
}

static const SkiesStringsMap *strings_map_of(const char *id) {
    uint32_t i;
    for (i = 0; i < skies_strings_map_count; i++) {
        if (skies_strings_maps[i].id != NULL && strcmp(skies_strings_maps[i].id, id) == 0) {
            return &skies_strings_maps[i];
        }
    }
    return NULL;
}

int skies_region_strings_apply_mod(const char *id, const char *what, uint8_t *us_dol, uint32_t us_size, int rebuilt,
                                   SkiesStringsLookup text, void (*sha1_hex)(const uint8_t *, size_t, char[41])) {
    const SkiesStringsMap *map = strings_map_of(id);
    Unchecked from = {what, mod_text, &text, rebuilt ? SKIES_READ_WINDOWS_1252 : SKIES_READ_SHIFT_JIS};
    char sha1[41];
    sha1_hex(us_dol, us_size, sha1);
    if (map == NULL || (!rebuilt && strcmp(sha1, map->us_dol_sha1) != 0)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: the strings map applies to the US main program %s", what,
                  map != NULL ? map->us_dol_sha1 : "(none)");
        return 0;
    }
    return apply_unchecked(map, &from, us_dol, us_size);
}

/* A changed European disc's text, by the same map (apply_unchecked's `text`). */
typedef struct DiscText {
    uint32_t language;
    const Dol *other;
    const SkiesStringTable *sot;
} DiscText;

static uint8_t *disc_text(void *context, const SkiesStringsMap *map, uint32_t text, uint32_t address,
                          const uint8_t *english, uint32_t english_length, uint32_t *length) {
    const DiscText *disc = context;
    (void)address;
    (void)english;
    (void)english_length;
    return strings_text(map, text, disc->language, disc->other, disc->sot, length);
}

int skies_region_strings_each(const char *id, const uint8_t *us_dol, uint32_t us_size, const SkiesStringsOther *other,
                              void (*visit)(void *context, const SkiesStringsText *string), void *context) {
    const SkiesStringsMap *map = strings_map_of(id);
    uint8_t *seen = map != NULL ? calloc(map->text_count + 1, 1) : NULL;
    uint32_t i, language = 0;
    Dol us, from;
    int ok = 0;
    if (seen == NULL || !parse(&us, us_dol, us_size) ||
        (other != NULL && (strings_map(id, other->code, &language) != map || !parse(&from, other->dol, other->dol_size)))) {
        goto done;
    }
    for (i = 0; i < map->string_count + map->pointer_count; i++) {
        const int is_pointer = i >= map->string_count;
        const uint32_t text = is_pointer ? map->pointers[i - map->string_count][1] : map->strings[i][2];
        const int own = !is_pointer && map->texts[text][0] == SKIES_TEXT_IN_EXECUTABLE; /* named by its address */
        SkiesStringsText string;
        uint32_t address, room;
        uint8_t *translated = NULL;
        long at;
        if (seen[text] && !own) {
            continue;
        }
        memset(&string, 0, sizeof(string));
        if (is_pointer) {
            const long word = offset_of(&us, map->pointers[i - map->string_count][0], 4);
            const long shared = string_at(map, be32(us_dol + word));
            address = be32(us_dol + word);
            room = shared >= 0 ? map->strings[shared][1] : 1;
        } else {
            address = map->strings[i][0];
            room = map->strings[i][1];
        }
        at = offset_of(&us, address, room);
        if (at < 0) {
            continue;
        }
        seen[text] = 1;
        string.table = table_name(map, text);
        string.index = table_index(map, text, address);
        string.english = us_dol + at;
        string.english_length = string_length(us_dol + at, room);
        string.limit = text_limit(map, text, is_pointer ? string.english_length + 1 : room);
        string.drawn_as_it_is = is_message_table(map, text);
        if (other != NULL) {
            translated = strings_text(map, text, language, &from, other->sot, &string.other_length);
            string.other = translated;
        }
        visit(context, &string);
        free(translated);
    }
    ok = 1;
done:
    free(seen);
    return ok;
}

int skies_region_strings_convert_alike(const SkiesStringsText *string, const uint8_t *text, uint32_t length) {
    return string->drawn_as_it_is || same_conversions(text, length, string->english, string->english_length);
}

/*
 * French, German or Spanish over the US DOL (decision 0049, config/regions/GEAP8P-strings.json).
 * Game: menus, items, magic, battle and memory card messages in the chosen European language.
 * In: the map for id, the language's code, the US-layout DOL (us_dol, us_size; rebuilt says it
 *     comes from the European disc alone), the European DOL and the language's string tables.
 * Out: 1 when the map applied; 0 (us_dol untouched) when there is no map or language, or a DOL is
 *     not the map's. A disc whose text a fan translation changed (the result's SHA-1 is not the
 *     map's) goes through apply_unchecked instead.
 * Side effects: on success writes the strings and pointer words of us_dol, fills the extension
 *     block that retail_data.c maps, and records the strings that moved; logs.
 * Confirmed: langmap.py check replays the same recipe; the three languages over the US disc and
 *     from the European disc alone (the log's counts, and the menus in captures).
 */
int skies_region_strings_apply(const char *id, const char *code, uint8_t *us_dol, uint32_t us_size, int rebuilt,
                               const uint8_t *dol, uint32_t dol_size, const SkiesStringTable *sot,
                               void (*sha1_hex)(const uint8_t *, size_t, char[41])) {
    const SkiesStringsMap *map;
    const char *wanted;
    Dol us, other;
    uint8_t *patched = NULL, *block = NULL;
    uint32_t *place = NULL, (*moves)[2] = NULL;
    uint32_t i, language = 0, block_size = 0, block_room = 0, move_count = 0;
    char sha1[41];
    int changed = 0;

    map = strings_map(id, code, &language);
    if (map == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no strings map for %s in %s", code, id);
        return 0;
    }
    sha1_hex(dol, dol_size, sha1);
    if (strcmp(sha1, map->dol_sha1) != 0 && dol_size >= DOL_HEADER_SIZE) {
        char header[41];
        sha1_hex(dol, DOL_HEADER_SIZE, header);
        changed = strcmp(header, map->header_sha1) == 0; /* the disc's program with other contents */
    }
    if ((strcmp(sha1, map->dol_sha1) != 0 && !changed) || !parse(&other, dol, dol_size)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: the disc's main program has SHA-1 %s; the strings map is for %s", id,
                  sha1, map->dol_sha1);
        return 0;
    }
    sha1_hex(us_dol, us_size, sha1);
    if ((!rebuilt && strcmp(sha1, map->us_dol_sha1) != 0) || !parse(&us, us_dol, us_size)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: the strings map applies to the US main program %s", id,
                  map->us_dol_sha1);
        return 0;
    }
    if (language == map->result_count) {
        /* English is in the DOL already, unless a fan translation took its place in english.sot:
         * most menus are in the disc's program as well, and there they stay English. */
        sha1_hex(sot->data, sot->size, sha1);
        if (strcmp(sha1, map->english_sha1) == 0) {
            return 0;
        }
        goto changed_disc;
    }
    patched = malloc(us_size);
    place = calloc(map->text_count + 1, sizeof(*place)); /* where each text went, by guest address */
    moves = malloc((map->string_count + 1) * sizeof(*moves));
    if (patched == NULL || place == NULL || moves == NULL) {
        goto fail;
    }
    memcpy(patched, us_dol, us_size);
    us.data = patched;

    for (i = 0; i < map->string_count + map->pointer_count; i++) {
        int is_pointer = i >= map->string_count;
        uint32_t address = is_pointer ? map->pointers[i - map->string_count][0] : map->strings[i][0];
        uint32_t room = is_pointer ? 4 : map->strings[i][1];
        uint32_t text = is_pointer ? map->pointers[i - map->string_count][1] : map->strings[i][2];
        uint32_t length = 0;
        long to = offset_of(&us, address, room);
        uint8_t *bytes = NULL;

        if (to < 0) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: the string at 0x%08X is outside the executable", id, address);
            goto fail;
        }
        if (is_pointer && place[text] != 0) {
            put_be32(patched + to, place[text]);
            continue;
        }
        bytes = strings_text(map, text, language, &other, sot, &length);
        if (bytes == NULL) {
            goto changed_disc;
        }
        if (!is_pointer && length < room) {
            memcpy(patched + to, bytes, length);
            memset(patched + to + length, 0, room - length);
            place[text] = place[text] != 0 ? place[text] : address;
            free(bytes);
            continue;
        }
        if (place[text] < map->extension_base) {
            uint32_t need = (length + 1 + 3) & ~3u;
            if (need > block_room - block_size) {
                uint32_t bigger = block_room + need + 0x4000;
                uint8_t *grown = realloc(block, bigger);
                if (grown == NULL) {
                    free(bytes);
                    goto fail;
                }
                block = grown;
                block_room = bigger;
            }
            memset(block + block_size, 0, need);
            memcpy(block + block_size, bytes, length);
            place[text] = map->extension_base + block_size;
            block_size += need;
        }
        free(bytes);
        if (is_pointer) {
            put_be32(patched + to, place[text]);
        } else {
            moves[move_count][0] = address;
            moves[move_count][1] = place[text];
            move_count++;
        }
    }

    if (!result_sha1(&us, block != NULL ? block : patched, block_size, sha1_hex, sha1)) {
        goto fail;
    }
    wanted = rebuilt ? map->results[language].over_rebuilt : map->results[language].over_us;
    if (strcmp(sha1, wanted) != 0) {
        goto changed_disc;
    }
    memcpy(us_dol, patched, us_size);
    free(patched);
    free(place);
    skies_text_extension = block;
    skies_text_extension_base = map->extension_base;
    skies_text_extension_size = block_size;
    moved = (const uint32_t(*)[2])moves;
    moved_count = move_count;
    skies_log(SKIES_LOG_INFO, MODULE, "%s: the executable's strings in %s: %u, %u of them in an extension block of 0x%X "
              "bytes, and %u pointers", id, code, map->string_count, move_count, block_size, map->pointer_count);
    return 1;

changed_disc:
    /* A fan translation in place of one of the disc's languages (decision 0058). */
    free(patched);
    free(place);
    free(moves);
    free(block);
    {
        DiscText disc = {language, &other, sot};
        char what[64];
        Unchecked from = {what, disc_text, &disc, rebuilt ? SKIES_READ_WINDOWS_1252 : SKIES_READ_SHIFT_JIS};
        snprintf(what, sizeof(what), "%s, changed", strings_file(map, language));
        skies_log(SKIES_LOG_INFO, MODULE, "%s: the disc's %s is not the retail one: playing it as a fan translation", id,
                  strings_file(map, language));
        skies_text_page_windows_1252();
        return apply_unchecked(map, &from, us_dol, us_size);
    }

fail:
    free(patched);
    free(place);
    free(moves);
    free(block);
    return 0;
}

/*
 * Game: the strings the code addresses directly (6 in Japanese; langmap.py's "code" list).
 * In: a US guest address. Out: the guest address of its translated string in the extension
 *     block, or 0 when it did not move (or no map applied).
 * Side effects: none. Confirmed: read from the maps; shop and save menus in ja runs.
 */
uint32_t skies_text_moved(uint32_t address) {
    uint32_t low = 0, high = moved_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        if (moved[middle][0] < address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < moved_count && moved[low][0] == address ? moved[low][1] : 0;
}

int skies_text_applied(void) { return skies_text_extension != NULL; }

int skies_text_unchecked(void) { return unchecked && skies_text_applied(); }
