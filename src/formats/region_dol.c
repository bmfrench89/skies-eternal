/*
 * Playing from another region's disc (decision 0047). The port is built from the US
 * decomp and fills the game's data from the disc's DOL by US address (decision 0005).
 * The European disc (GEAP8P) holds the same game with its code and data moved about
 * and its strings taken out to <language>.sot files, so the loader rebuilds a DOL laid
 * out as the US one from it, with the map tools/region/dolmap.py generated
 * (config/regions/<id>.json, addresses only), and loads that as it loads the US DOL.
 *
 * The recipe is the one dolmap.py's `synthesize` replays when it checks the map:
 *
 * 1. Copy each run of initialized data from the disc's DOL to its US address.
 * 2. In each run, an aligned word that is an address in the disc's program becomes the
 *    US address of the same thing: the last segment (in the map's sorted order) that
 *    holds it says where. Words the map lists under `keep` are numbers that only look
 *    like addresses and stay as they are.
 * 3. Write the strings the disc keeps in its string table, by table and index.
 * 4. Write the pointer fixups.
 *
 * The result's SHA-1 is the one the map records, which is what was reviewed against the
 * US DOL when the map was made, unless the disc is a changed one, such as a fan translation
 * (decision 0058): one whose sections are where the disc's are goes on with a warning, and
 * anything else stops here. The text
 * sections stay empty: the port runs its own code, and the loader reads only data.
 */

#include "platform.h"
#include "region_dol.h"

#include <dolphin/types.h>
#include <dolphin/dvd.h>

#include <stdlib.h>
#include <string.h>

#define MODULE "skies::region"
#define DOL_HEADER_SIZE 0x100u
#define DOL_TEXT_SECTIONS 7
#define DOL_DATA_SECTIONS 11
#define PROGRAM_LOW 0x80003000u
#define PROGRAM_HIGH 0x81800000u

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void put_be32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

const SkiesRegionMap *skies_region_map_for(const char *dol_sha1) {
    uint32_t i;
    for (i = 0; i < skies_region_map_count; i++) {
        if (skies_region_maps[i].dol_sha1 != NULL && strcmp(skies_region_maps[i].dol_sha1, dol_sha1) == 0) {
            return &skies_region_maps[i];
        }
    }
    return NULL;
}

const SkiesRegionMap *skies_region_map_like(const char *header_sha1) {
    uint32_t i;
    for (i = 0; i < skies_region_map_count; i++) {
        if (skies_region_maps[i].header_sha1 != NULL && strcmp(skies_region_maps[i].header_sha1, header_sha1) == 0) {
            return &skies_region_maps[i];
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------------- */
/* The disc's DOL */

typedef struct Source {
    const uint8_t *dol;
    uint32_t size;
    uint32_t offset[18], address[18], length[18];
} Source;

static int parse_source(Source *source, const uint8_t *dol, uint32_t size) {
    int i;
    if (size < DOL_HEADER_SIZE) {
        return 0;
    }
    source->dol = dol;
    source->size = size;
    for (i = 0; i < 18; i++) {
        source->offset[i] = be32(dol + 4 * i);
        source->address[i] = be32(dol + 0x48 + 4 * i);
        source->length[i] = be32(dol + 0x90 + 4 * i);
        if (source->length[i] != 0 &&
            (source->offset[i] > size || source->length[i] > size - source->offset[i])) {
            return 0;
        }
    }
    return 1;
}

/* The disc DOL's bytes for [address, address + size), in any section, or NULL. */
static const uint8_t *source_bytes(const Source *source, uint32_t address, uint32_t size) {
    int i;
    for (i = 0; i < 18; i++) {
        if (source->length[i] != 0 && address >= source->address[i] && size <= source->length[i] &&
            address - source->address[i] <= source->length[i] - size) {
            return source->dol + source->offset[i] + (address - source->address[i]);
        }
    }
    return NULL;
}

/* ------------------------------------------------------------------------- */
/* The US-layout DOL */

typedef struct Target {
    uint8_t *dol;
    uint32_t size;
    const SkiesRegionMap *map;
    uint32_t *section_offsets;
} Target;

/* The target's bytes for [address, address + size) inside one US section, or NULL. */
static uint8_t *target_bytes(const Target *target, uint32_t address, uint32_t size) {
    uint32_t i;
    for (i = 0; i < target->map->section_count; i++) {
        uint32_t start = target->map->sections[i][0], length = target->map->sections[i][1];
        if (address >= start && size <= length && address - start <= length - size) {
            return target->dol + target->section_offsets[i] + (address - start);
        }
    }
    return NULL;
}

/* The US address of `address` in the disc's program: the last segment holding it. */
static int translate(const SkiesRegionMap *map, const uint32_t *reach, uint32_t address, uint32_t *out) {
    uint32_t low = 0, high = map->segment_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        if (map->segments[middle][0] <= address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    while (low > 0 && reach[low - 1] > address) {
        const uint32_t *segment = map->segments[low - 1];
        if (address - segment[0] < segment[2]) {
            *out = segment[1] + (address - segment[0]);
            return 1;
        }
        low--;
    }
    return 0;
}

static int kept(const SkiesRegionMap *map, uint32_t address) {
    uint32_t low = 0, high = map->keep_count;
    while (low < high) {
        uint32_t middle = low + (high - low) / 2;
        if (map->keep[middle] < address) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < map->keep_count && map->keep[low] == address;
}

/* A string table (`<language>.sot`, little-endian): a 16-byte header whose first u32 is
 * the table count, then 48-byte entries (32-byte name, u32 offset, u32 -1, u16 string count, u16 -1,
 * u32 byte size), each table's strings NUL-separated at its offset. */
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[3] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0];
}

const uint8_t *skies_region_table_string(const SkiesStringTable *sot, const char *name, uint32_t index,
                                         uint32_t *length) {
    uint32_t count, i;
    if (sot->size < 16) {
        return NULL;
    }
    count = le32(sot->data);
    for (i = 0; i < count && 16 + 48 * (size_t)(i + 1) <= sot->size; i++) {
        const uint8_t *entry = sot->data + 16 + 48 * i;
        uint32_t offset = le32(entry + 32), strings = (uint32_t)entry[40] | (uint32_t)entry[41] << 8;
        uint32_t size = le32(entry + 44), at = 0, n = 0;
        char entry_name[33];
        memcpy(entry_name, entry, 32);
        entry_name[32] = '\0';
        if (strcmp(entry_name, name) != 0) {
            continue;
        }
        if (index >= strings || offset > sot->size || size > sot->size - offset) {
            return NULL;
        }
        while (at < size) {
            const uint8_t *start = sot->data + offset + at;
            const uint8_t *end = memchr(start, 0, size - at);
            uint32_t span = end != NULL ? (uint32_t)(end - start) : size - at;
            if (n == index) {
                *length = span;
                return start;
            }
            at += span + 1;
            n++;
        }
        return NULL;
    }
    return NULL;
}

uint32_t skies_region_unescape_newlines(uint8_t *text, uint32_t length) {
    uint32_t in, out = 0;
    for (in = 0; in < length; in++) {
        if (text[in] == '\\' && in + 1 < length && text[in + 1] == 'n') {
            text[out++] = '\n';
            in++;
        } else {
            text[out++] = text[in];
        }
    }
    return out;
}

/* The bytes the string at US address `address` may take, its NUL included, by the strings map
 * (langmap.py), which holds every string a region map writes (tools/region/test_maps.py); 0
 * for one it does not. */
static uint32_t string_room(const char *id, uint32_t address) {
    uint32_t i, k;
    for (i = 0; i < skies_strings_map_count; i++) {
        const SkiesStringsMap *map = &skies_strings_maps[i];
        for (k = 0; map->id != NULL && strcmp(map->id, id) == 0 && k < map->string_count; k++) {
            if (map->strings[k][0] == address) {
                return map->strings[k][1];
            }
        }
    }
    return 0;
}

uint8_t *skies_region_build_dol(const SkiesRegionMap *map, const uint8_t *dol, uint32_t dol_size,
                                uint32_t *out_size, void (*sha1_hex)(const uint8_t *, size_t, char[41])) {
    Source source;
    Target target;
    SkiesStringTable sot = {NULL, 0};
    uint8_t *sot_data = NULL;
    uint32_t *reach = NULL;
    uint32_t i, k, total = 0, furthest = 0, translated = 0, written = 0;
    char sha1[41];

    if (map->section_count > DOL_DATA_SECTIONS || !parse_source(&source, dol, dol_size)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: the disc's main program has a malformed header", map->id);
        return NULL;
    }
    for (i = 0; i < map->section_count; i++) {
        total += map->sections[i][1];
    }
    target.map = map;
    target.size = DOL_HEADER_SIZE + total;
    target.dol = calloc(1, target.size);
    target.section_offsets = calloc(map->section_count ? map->section_count : 1, sizeof(uint32_t));
    reach = malloc(sizeof(*reach) * (map->segment_count ? map->segment_count : 1));
    if (target.dol == NULL || target.section_offsets == NULL || reach == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "out of memory building the US layout of the %s executable", map->id);
        goto fail;
    }

    /* The header: no text, the US data sections one after another, in address order. */
    {
        uint32_t offset = DOL_HEADER_SIZE;
        for (i = 0; i < map->section_count; i++) {
            target.section_offsets[i] = offset;
            put_be32(target.dol + 4 * (DOL_TEXT_SECTIONS + i), offset);
            put_be32(target.dol + 0x48 + 4 * (DOL_TEXT_SECTIONS + i), map->sections[i][0]);
            put_be32(target.dol + 0x90 + 4 * (DOL_TEXT_SECTIONS + i), map->sections[i][1]);
            offset += map->sections[i][1];
        }
        put_be32(target.dol + 0xE0, 0x80003140u); /* the entry point, as in both DOLs */
    }

    for (i = 0; i < map->segment_count; i++) {
        uint32_t end = map->segments[i][0] + map->segments[i][2];
        furthest = end > furthest ? end : furthest;
        reach[i] = furthest;
    }

    /* 1 and 2: the runs, with the disc's addresses turned into US ones. */
    for (i = 0; i < map->run_count; i++) {
        uint32_t us = map->runs[i][0], other = map->runs[i][1], length = map->runs[i][2];
        const uint8_t *from = source_bytes(&source, other, length);
        uint8_t *to = target_bytes(&target, us, length);
        if (from == NULL || to == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: the run at 0x%08X (0x%X bytes from 0x%08X) is outside the "
                      "executable's data", map->id, us, length, other);
            goto fail;
        }
        memcpy(to, from, length);
        for (k = (0u - us) & 3u; k + 4 <= length; k += 4) {
            uint32_t word = be32(to + k), us_word;
            if (word >= PROGRAM_LOW && word < PROGRAM_HIGH && !kept(map, us + k) &&
                translate(map, reach, word, &us_word)) {
                put_be32(to + k, us_word);
                translated++;
            }
        }
    }

    /* 3: the strings the disc keeps in its string table. */
    if (map->string_count != 0) {
        size_t length = 0;
        int entry = DVDConvertPathToEntrynum(map->sot);
        sot_data = entry >= 0 ? skies_disc_read_whole(entry, &length) : NULL;
        if (sot_data == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: the disc has no %s to read the executable's strings from",
                      map->id, map->sot);
            goto fail;
        }
        sot.data = sot_data;
        sot.size = length;
        for (i = 0; i < map->string_count; i++) {
            const SkiesRegionString *s = &map->strings[i];
            uint32_t span = 0;
            const uint8_t *bytes = s->table < map->table_count
                                       ? skies_region_table_string(&sot, map->tables[s->table], s->index, &span)
                                       : NULL;
            const uint32_t room = string_room(map->id, s->address);
            uint8_t *to = bytes != NULL && room != 0 ? target_bytes(&target, s->address, room) : NULL;
            uint8_t *text = NULL;
            if (to == NULL) {
                skies_log(SKIES_LOG_ERROR, MODULE, "%s: string %u of %s for 0x%08X is not in %s", map->id,
                          s->index, s->table < map->table_count ? map->tables[s->table] : "?", s->address, map->sot);
                goto fail;
            }
            text = malloc(span + 1);
            if (text == NULL) {
                goto fail;
            }
            memcpy(text, bytes, span);
            if (s->newlines) {
                span = skies_region_unescape_newlines(text, span);
            }
            if (span >= room) { /* only a changed disc's: region_text.c puts it in in full where it can */
                span = room - 1;
            }
            memcpy(to, text, span);
            free(text);
            to[span] = 0; /* with its NUL: a string in other wording can be shorter than the US one */
            written++;
        }
    }

    /* 4: the pointer fixups. */
    for (i = 0; i < map->pointer_count; i++) {
        uint8_t *to = target_bytes(&target, map->pointers[i][0], 4);
        if (to != NULL) {
            put_be32(to, map->pointers[i][1]);
        }
    }

    sha1_hex(target.dol + DOL_HEADER_SIZE, total, sha1);
    if (strcmp(sha1, map->result_sha1) != 0) {
        char header[41];
        sha1_hex(dol, DOL_HEADER_SIZE, header);
        if (strcmp(header, map->header_sha1) != 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: the executable's data rebuilt in the US layout has SHA-1 %s, and "
                      "the map was checked with %s", map->id, sha1, map->result_sha1);
            goto fail;
        }
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: this is a changed disc (its data has SHA-1 %s, the retail disc's "
                  "%s): playing it as a fan translation", map->id, sha1, map->result_sha1);
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%s: rebuilt the executable's data in the US layout (%u runs, %u addresses "
              "moved, %u strings from %s)", map->id, map->run_count, translated, written, map->sot);
    free(sot_data);
    free(reach);
    free(target.section_offsets);
    *out_size = target.size;
    return target.dol;

fail:
    free(sot_data);
    free(reach);
    free(target.section_offsets);
    free(target.dol);
    return NULL;
}
