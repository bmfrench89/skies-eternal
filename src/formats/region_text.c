/*
 * The Japanese executable's text over the US one (decision 0048, region_dol.h).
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
static const SkiesTextMap *applied;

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

static void sha1_update_buffer(uint8_t **buffer, size_t *length, const uint8_t *data, size_t size) {
    memcpy(*buffer + *length, data, size);
    *length += size;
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
    uint8_t *patched = NULL, *block = NULL, *hashed = NULL;
    size_t hashed_length = 0, data_total = 0;
    char sha1[41];
    uint32_t i;
    int s;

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
        uint32_t value = map->pointers[i][1];
        if (to < 0) {
            goto fail;
        }
        patched[to] = (uint8_t)(value >> 24);
        patched[to + 1] = (uint8_t)(value >> 16);
        patched[to + 2] = (uint8_t)(value >> 8);
        patched[to + 3] = (uint8_t)value;
    }

    /* The SHA-1 of the data sections in order, then the block, as textmap.py computes it. */
    for (s = DOL_TEXT_SECTIONS; s < DOL_SECTIONS; s++) {
        data_total += us.length[s];
    }
    hashed = malloc(data_total + map->extension_size + 1);
    if (hashed == NULL) {
        goto fail;
    }
    for (s = DOL_TEXT_SECTIONS; s < DOL_SECTIONS; s++) {
        if (us.length[s] != 0) {
            sha1_update_buffer(&hashed, &hashed_length, patched + us.offset[s], us.length[s]);
        }
    }
    sha1_update_buffer(&hashed, &hashed_length, block, map->extension_size);
    sha1_hex(hashed, hashed_length, sha1);
    free(hashed);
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
    applied = map;
    skies_log(SKIES_LOG_INFO, MODULE, "%s: the executable's text: %u runs in place, %u strings in an extension block of "
              "0x%X bytes, %u pointers moved", id, map->run_count, map->extension_count, map->extension_size,
              map->pointer_count);
    return 1;

fail:
    free(patched);
    free(block);
    return 0;
}

/*
 * Game: the strings the code addresses directly (6, the map's "code" list).
 * In: a US guest address. Out: the guest address of its Japanese string in the extension
 *     block, or 0 when it did not move (or no text map applied).
 * Side effects: none. Confirmed: read from the map; shop and save menus in ja runs.
 */
uint32_t skies_text_moved(uint32_t address) {
    uint32_t low = 0, high;
    if (applied == NULL) {
        return 0;
    }
    high = applied->code_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        if (applied->code[middle][0] < address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < applied->code_count && applied->code[low][0] == address ? applied->code[low][1] : 0;
}
