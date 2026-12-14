/*
 * --check-converters <report>: every disc format converter run over every file of its
 * format on the disc, one line per conversion, then exit (decision 0014's harness).
 *
 * A converter (src/formats/*_data.c, *_files.c) turns a big-endian disc block into
 * host order in place. Before a converter is rewritten, and after, this runs it over
 * every file it serves and writes "path<TAB>converter<TAB>result<TAB>hash" lines (FNV-1a
 * 64 of the converted bytes), so the two reports must be identical. Files the loader
 * reads AKLZ-compressed are decompressed first, as loader_load_sync does (an LZSS stream
 * with a 0x1000-byte window). The report names files and hashes only: nothing from
 * the disc's contents, and it is never committed.
 *
 * Which files each converter serves, as the converters' own comments list them:
 *   archive  every .mll archive (skies_archive_to_host); then its members:
 *   sprite   the .bin members of the archives, and /battle/hrsbincw.bin,
 *            /battle/hrsbinpcwin.bin, /field/HRS_BEND.BIN (skies_sprite_file_to_host)
 *   font     /FontData.US (skies_font_data_to_host)
 *   texture  every .mld file's texture table (skies_texture_archive_to_host)
 *   model    every .mld file, after its texture table (skies_model_file_to_host)
 *   script   every .sct file (skies_script_file_to_host)
 *   musyx    every /sound/*.info bank (skies_musyx_bank_to_host)
 *   std      every .std file (skies_battle_std_to_host: resource and record tables)
 *   barchive every .mlk, .sml and .sst archive (skies_battle_archive_to_host); then each
 *   stage    .sst entry's command buffer (skies_battle_stage_commands_to_host), and each
 *            .mlk and .sml entry's model file (texture, model)
 */

#include "platform.h"
#include "../game/include/archive_data.h"
#include "../game/include/battle_files.h"
#include "../game/include/font_data.h"
#include "../game/include/model_data.h"
#include "../game/include/musyx_data.h"
#include "../game/include/script_data.h"
#include "../game/include/sprite_files.h"
#include "../game/include/texture_data.h"

#include <dolphin/dvd.h>

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::convcheck"

static FILE *report;
static unsigned int conversions;

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static uint64_t fnv1a(const uint8_t *bytes, size_t length) {
    uint64_t hash = 0xCBF29CE484222325ull;
    for (size_t i = 0; i < length; i++) {
        hash = (hash ^ bytes[i]) * 0x100000001B3ull;
    }
    return hash;
}

static void line(const char *path, const char *converter, int result, const uint8_t *bytes, size_t length) {
    fprintf(report, "%s\t%s\t%d\t%016llx\n", path, converter, result,
            (unsigned long long)fnv1a(bytes, length));
    fflush(report);
    conversions++;
}

static int ends_with(const char *name, const char *suffix) {
    size_t n = strlen(name), s = strlen(suffix);
    if (n < s) {
        return 0;
    }
    for (size_t i = 0; i < s; i++) {
        if (tolower((unsigned char)name[n - s + i]) != tolower((unsigned char)suffix[i])) {
            return 0;
        }
    }
    return 1;
}

/* AKLZ: a 0x10-byte header ("AKLZ", 0x7E3F5164, the version, the decompressed size)
 * and from +0x10 (loader_open_sync's first offset) an LZSS stream: a flag byte for each eight items, a set bit a literal byte, a
 * clear bit a 12-bit window position and a 4-bit length (+3) into a 0x1000-byte ring
 * that starts zeroed with its write position at 0xFEE (loader_load_sync, aklz_decode_file_sync). */
uint8_t *skies_aklz_unpack(const uint8_t *data, size_t length, size_t *out_length) {
    if (length < 0x10 || memcmp(data, "AKLZ", 4) != 0 || be32(data + 4) != 0x7E3F5164u) {
        return NULL;
    }
    size_t size = be32(data + 0xC);
    uint8_t *out = malloc(size ? size : 1);
    uint8_t ring[0x1000];
    size_t in = 0x10, written = 0;
    unsigned int position = 0xFEE, flags = 0;
    memset(ring, 0, sizeof(ring));
    while (written < size && in < length) {
        flags >>= 1;
        if ((flags & 0x100) == 0) {
            flags = data[in++] | 0xFF00u;
            if (in >= length) {
                break;
            }
        }
        if (flags & 1) {
            uint8_t byte = data[in++];
            out[written++] = byte;
            ring[position] = byte;
            position = (position + 1) & 0xFFF;
        } else {
            if (in + 1 >= length) {
                break;
            }
            unsigned int low = data[in++], high = data[in++];
            unsigned int from = low | (high & 0xF0) << 4;
            unsigned int count = (high & 0x0F) + 3;
            for (unsigned int k = 0; k < count && written < size; k++) {
                uint8_t byte = ring[(from + k) & 0xFFF];
                out[written++] = byte;
                ring[position] = byte;
                position = (position + 1) & 0xFFF;
            }
        }
    }
    *out_length = written;
    return out;
}

/* A whole disc file by its entry number, decompressed when it is AKLZ (platform.h);
 * --extract-scripts reads the enemy files through it too. */
unsigned char *skies_disc_read_whole(int entry, size_t *length) {
    DVDFileInfo info;
    if (!DVDFastOpen(entry, &info)) {
        return NULL;
    }
    size_t size = info.length;
    size_t padded = (size + 31) & ~(size_t)31;
    uint8_t *data = calloc(1, padded ? padded : 32);
    if (size != 0 && DVDReadPrio(&info, data, (s32)padded, 0, 2) < (s32)size) {
        DVDClose(&info);
        free(data);
        return NULL;
    }
    DVDClose(&info);
    size_t plain_length;
    uint8_t *plain = skies_aklz_unpack(data, size, &plain_length);
    if (plain != NULL) {
        free(data);
        *length = plain_length;
        return plain;
    }
    *length = size;
    return data;
}

static uint8_t *copy(const uint8_t *data, size_t length) {
    uint8_t *out = malloc(length ? length : 1);
    memcpy(out, data, length);
    return out;
}

static void check_sprite(const char *path, const uint8_t *data, size_t length) {
    uint8_t *block = copy(data, length);
    int result = skies_sprite_file_to_host(block, (unsigned int)length);
    line(path, "sprite", result, block, length);
    free(block);
}

static void check_model(const char *path, const uint8_t *data, size_t length) {
    /* Only what the field's loaders take (model_load_register_textures, model_load_relocate_mld): a record table
     * that fits. The battle characters' /bchara models take another path. */
    uint32_t count = length >= 8 ? be32(data) : 0, records = length >= 8 ? be32(data + 4) : 0;
    if (length < 0x18 || records == 0 || (uint64_t)records + 0x68ull * count > length) {
        fprintf(report, "%s\tnote\tnot a field model\n", path);
        return;
    }
    uint8_t *block = copy(data, length);
    uint32_t table = be32(block + 0x10);
    if (table == 0) {
        fprintf(report, "%s\tnote\tno texture table\n", path);
    } else {
        skies_texture_archive_to_host(block, (unsigned int)length);
        line(path, "texture", 0, block, length);
    }
    int result = skies_model_file_to_host(block, (unsigned int)length);
    line(path, "model", result, block, length);
    free(block);
}

static void check_archive(const char *path, const uint8_t *data, size_t length) {
    uint8_t *block = copy(data, length);
    int result = skies_archive_to_host(block, (unsigned int)length, path);
    line(path, "archive", result, block, length);
    if (result) {
        /* The directory, now in host order: count at +0x4, 0x20-byte records from +0x8. */
        int16_t count;
        memcpy(&count, block + 4, sizeof(count));
        for (int i = 0; i < count; i++) {
            const uint8_t *record = block + 8 + 0x20 * i;
            char name[0x15];
            uint32_t offset, size;
            memcpy(name, record, 0x14);
            name[0x14] = 0;
            memcpy(&offset, record + 0x14, 4);
            memcpy(&size, record + 0x18, 4);
            if ((uint64_t)offset + size > length) {
                continue;
            }
            char member[512];
            snprintf(member, sizeof(member), "%s/%s", path, name);
            if (ends_with(name, ".bin")) {
                check_sprite(member, block + offset, size);
            } else if (ends_with(name, ".mld")) {
                check_model(member, block + offset, size);
            }
        }
    }
    free(block);
}

static void check_battle_archive(const char *path, const uint8_t *data, size_t length, int stage) {
    uint8_t *block = copy(data, length);
    int result = skies_battle_archive_to_host(block, (unsigned int)length);
    line(path, "barchive", result, block, length);
    if (result) {
        int16_t count;
        memcpy(&count, block + 4, sizeof(count));
        for (int i = 0; i < count && 8 + 0x10 * (size_t)(i + 1) <= length; i++) {
            uint32_t offset, size;
            memcpy(&offset, block + 8 + 0x10 * i + 4, 4);
            memcpy(&size, block + 8 + 0x10 * i + 8, 4);
            if ((uint64_t)offset + size > length || size == 0) {
                continue;
            }
            char member[512];
            snprintf(member, sizeof(member), "%s#%d", path, i);
            if (stage) {
                uint8_t *buffer = copy(block + offset, size);
                int converted = skies_battle_stage_commands_to_host(buffer, size);
                line(member, "stage", converted, buffer, size);
                free(buffer);
            } else {
                check_model(member, block + offset, size);
            }
        }
    }
    free(block);
}

static void check_file(const char *path, s32 entry) {
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    int archive = ends_with(name, ".mll");
    int model = ends_with(name, ".mld");
    int script = ends_with(name, ".sct");
    int bank = ends_with(name, ".info") && strncmp(path, "/sound/", 7) == 0;
    int font = strcmp(path, "/FontData.US") == 0;
    int std = ends_with(name, ".std");
    int barchive = ends_with(name, ".mlk") || ends_with(name, ".sml") || ends_with(name, ".sst");
    int sprite = strcmp(path, "/battle/hrsbincw.bin") == 0 || strcmp(path, "/battle/hrsbinpcwin.bin") == 0 ||
                 strcmp(path, "/field/HRS_BEND.BIN") == 0;
    if (!archive && !model && !script && !bank && !font && !sprite && !std && !barchive) {
        return;
    }
    size_t length;
    skies_log(SKIES_LOG_DEBUG, MODULE, "%s", path);
    uint8_t *data = skies_disc_read_whole(entry, &length);
    if (data == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot read %s", path);
        return;
    }
    if (archive) {
        check_archive(path, data, length);
    } else if (barchive) {
        check_battle_archive(path, data, length, ends_with(name, ".sst"));
    } else if (std) {
        uint8_t *block = copy(data, length);
        int result = skies_battle_std_to_host(block, (unsigned int)length);
        line(path, "std", result, block, length);
        free(block);
    } else if (model) {
        check_model(path, data, length);
    } else if (sprite) {
        check_sprite(path, data, length);
    } else {
        uint8_t *block = copy(data, length);
        int result = 0;
        if (script) {
            result = skies_script_file_to_host(block, (unsigned int)length);
            line(path, "script", result, block, length);
            skies_script_file_released(block);
        } else if (bank) {
            skies_musyx_bank_to_host(block, (unsigned int)length);
            line(path, "musyx", 0, block, length);
        } else {
            skies_font_data_to_host(block, (unsigned int)length);
            line(path, "font", 0, block, length);
        }
        free(block);
    }
    free(data);
}

static void walk(const char *directory) {
    DVDDir dir;
    DVDDirEntry entry;
    if (!DVDOpenDir(directory, &dir)) {
        return;
    }
    while (DVDReadDir(&dir, &entry)) {
        char path[512];
        snprintf(path, sizeof(path), "%s%s%s", directory, strcmp(directory, "/") == 0 ? "" : "/", entry.name);
        if (entry.isDir) {
            walk(path);
        } else {
            check_file(path, entry.entryNum);
        }
    }
    DVDCloseDir(&dir);
}

int skies_check_converters(const char *path) {
    report = fopen(path, "w");
    if (report == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s", path);
        return 0;
    }
    walk("/");
    fclose(report);
    skies_log(SKIES_LOG_INFO, MODULE, "%u conversions written to %s", conversions, path);
    return 1;
}
