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
 */

#include "platform.h"
#include "region_dol.h"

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
static int language_applied; /* another language's text is in the executable */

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

/*
 * Japanese executable text over the US DOL (decision 0048, config/regions/GEAJ8P-text.json).
 * Game: menus, items, magic, battle messages and descriptions in Japanese.
 * In: the text map for id, the US DOL (us_dol, us_size) and the Japanese DOL (dol, dol_size).
 * Out: 1 when the map applied; 0 (us_dol untouched) when no map is for id, a DOL's SHA-1 is
 *     not the map's, or the result's SHA-1 is not the map's.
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
    uint32_t i;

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
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: the disc's main program has SHA-1 %s; the text map is for %s", id,
                  sha1, map->dol_sha1);
        return 0;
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

    if (!result_sha1(&us, block, map->extension_size, sha1_hex, sha1)) {
        goto fail;
    }
    if (strcmp(sha1, map->result_sha1) != 0) {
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
    language_applied = 1;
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

/* The map for disc `id`, and which of its languages `code` is, or NULL. */
static const SkiesStringsMap *strings_map(const char *id, const char *code, uint32_t *language) {
    uint32_t i, k;
    for (i = 0; i < skies_strings_map_count; i++) {
        const SkiesStringsMap *map = &skies_strings_maps[i];
        for (k = 0; map->id != NULL && strcmp(map->id, id) == 0 && k < map->result_count; k++) {
            if (strcmp(map->results[k].code, code) == 0) {
                *language = k;
                return map;
            }
        }
    }
    return NULL;
}

const char *skies_region_strings_file(const char *id, const char *code) {
    uint32_t language;
    const SkiesStringsMap *map = strings_map(id, code, &language);
    return map != NULL ? map->results[language].file : "";
}

/*
 * French, German or Spanish over the US DOL (decision 0049, config/regions/GEAP8P-strings.json).
 * Game: menus, items, magic, battle and memory card messages in the chosen European language.
 * In: the map for id, the language's code, the US-layout DOL (us_dol, us_size; rebuilt says it
 *     comes from the European disc alone), the European DOL and the language's string tables.
 * Out: 1 when the map applied; 0 (us_dol untouched) when there is no map or language, a DOL is
 *     not the map's, or the result's SHA-1 is not the map's.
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

    map = strings_map(id, code, &language);
    if (map == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no strings map for %s in %s", code, id);
        return 0;
    }
    sha1_hex(dol, dol_size, sha1);
    if (strcmp(sha1, map->dol_sha1) != 0 || !parse(&other, dol, dol_size)) {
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
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: the text for 0x%08X is not in %s", id, address,
                      map->results[language].file);
            goto fail;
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
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: the executable's strings in %s have SHA-1 %s, and the map was checked "
                  "with %s", id, code, sha1, wanted);
        goto fail;
    }
    memcpy(us_dol, patched, us_size);
    free(patched);
    free(place);
    skies_text_extension = block;
    skies_text_extension_base = map->extension_base;
    skies_text_extension_size = block_size;
    moved = (const uint32_t(*)[2])moves;
    moved_count = move_count;
    language_applied = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "%s: the executable's strings in %s: %u, %u of them in an extension block of 0x%X "
              "bytes, and %u pointers", id, code, map->string_count, move_count, block_size, map->pointer_count);
    return 1;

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

int skies_text_applied(void) { return language_applied; }

/*
 * skies: mods. A text a mod gives that cannot go where the disc's was (a description longer
 * than the disc's, or one the disc shares with records that keep theirs:
 * src/features/tables/tables_game.c) goes at the end of the extension block, after any
 * language's text, four-byte aligned; without a language the block starts at
 * SKIES_TEXT_EXTENSION_BASE. Only while the executable's data is prepared, before the retail
 * data loads: the block may move.
 * In: the text and its length. Out: its guest address, or 0 when memory ran out.
 * Side effects: grows the block (skies_text_extension and its size).
 */
uint32_t skies_text_extension_append(const char *text, uint32_t length) {
    uint32_t at = skies_text_extension != NULL ? skies_text_extension_size : 0;
    uint32_t need = (length + 1 + 3) & ~3u;
    uint8_t *grown = realloc(skies_text_extension, (size_t)at + need);
    if (grown == NULL) {
        return 0;
    }
    if (skies_text_extension == NULL) {
        skies_text_extension_base = SKIES_TEXT_EXTENSION_BASE;
    }
    memset(grown + at, 0, need);
    memcpy(grown + at, text, length);
    skies_text_extension = grown;
    skies_text_extension_size = at + need;
    return skies_text_extension_base + at;
}
