/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * dcaudio --textures (textures.h): the textures and files the game asks for, copied from the
 * player's Dreamcast discs undecoded.
 *
 * The Dreamcast game keeps its textures where the GameCube's does, in the archive at the
 * end of every model file, with the same names, but little-endian and not compressed:
 *
 *   model file (.mld)  +0x10 u32 offset of the archive: u32 count, then entries of 0x2C
 *                      bytes {char name[0x20]; u32; u32; u32 size}, zero bytes, and the
 *                      images in order, each "GBIX" (an index) and "PVRT" (the picture)
 *   .mlk, .sml         s16 count at +4; from +8, entries of 0x10 bytes {s32 key; u32
 *                      offset; u32 size; u32}, each a model file
 *   .mll               s16 count at +4; from +8, entries of 0x20 bytes {char name[0x14];
 *                      u32 offset; u32 size; s32}, those named .mld model files
 *
 * The output is little-endian records after the line "DCTX1\n":
 *
 *   'P' u32 size, bytes               a picture, from its PVRT header; numbered from 0
 *   'U' u32 picture, u16 length, text a use of it: "field/a222af20.mld#:tabaco", the file
 *                                     with its folder, in lower case, the member in an
 *                                     archive (%08x of its key, or its name; empty for a
 *                                     model file on its own), and the texture's name
 *   'F' u16 length, text, u32 size, bytes
 *                                     a whole file the list asks for, "bchara/ma0050.std",
 *                                     from the first disc that has it
 *   'E'                               the end (a file without it was cut short)
 *
 * A picture many files hold is written once. The decoding is the game's
 * (src/formats/texture_images.cpp), so this program holds none of it.
 */
#include "textures.h"
#include "util.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char name[33];
    uint32_t texels; /* only a picture with more is copied */
} Name;

#define MAX_FILES 16

typedef struct {
    char path[64]; /* as short_path gives it */
    int copied;
} Wanted;

typedef struct {
    uint64_t hash;
    uint32_t size;
    uint32_t index;
    int used;
} Seen;

typedef struct {
    FILE *out;
    Name *names;
    size_t name_count;
    Wanted files[MAX_FILES];
    int file_count;
    Seen *seen; /* open addressing, `seen_room` a power of two */
    size_t seen_room, seen_count;
    uint32_t uses;
    int failed;
} Copy;

static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

static uint32_t le32(const uint8_t *p) {
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static void lower(char *text) {
    for (; *text; text++)
        if (*text >= 'A' && *text <= 'Z')
            *text += 'a' - 'A';
}

static int by_name(const void *a, const void *b) { return strcmp(((const Name *)a)->name, ((const Name *)b)->name); }

static int read_names(Copy *copy, const char *path) {
    FILE *f = dc_fopen(path, "rb");
    char line[256];
    size_t room = 0;
    if (f == NULL)
        return 0;
    while (fgets(line, sizeof line, f) != NULL) {
        Name name;
        unsigned texels = 0;
        memset(&name, 0, sizeof name);
        if (copy->file_count < MAX_FILES && sscanf(line, "file %63s", copy->files[copy->file_count].path) == 1) {
            lower(copy->files[copy->file_count++].path);
            continue;
        }
        if (sscanf(line, "%32s %u", name.name, &texels) != 2)
            continue;
        name.texels = texels;
        lower(name.name);
        if (copy->name_count == room) {
            Name *grown = realloc(copy->names, (room = room ? room * 2 : 4096) * sizeof *grown);
            if (grown == NULL) {
                fclose(f);
                return 0;
            }
            copy->names = grown;
        }
        copy->names[copy->name_count++] = name;
    }
    fclose(f);
    if (copy->name_count != 0)
        qsort(copy->names, copy->name_count, sizeof *copy->names, by_name);
    return 1;
}

static void put(Copy *copy, const void *data, size_t size) {
    if (fwrite(data, 1, size, copy->out) != size)
        copy->failed = 1;
}

static void put32(Copy *copy, uint32_t v) {
    const uint8_t b[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
    put(copy, b, 4);
}

/* The picture's number, writing it the first time. */
static uint32_t picture(Copy *copy, const uint8_t *data, uint32_t size) {
    uint64_t hash = 0xCBF29CE484222325ull; /* FNV-1a */
    for (uint32_t i = 0; i < size; i++)
        hash = (hash ^ data[i]) * 0x100000001B3ull;
    if (copy->seen_count * 2 >= copy->seen_room) {
        const size_t room = copy->seen_room ? copy->seen_room * 2 : 8192;
        Seen *grown = calloc(room, sizeof *grown);
        if (grown == NULL) {
            copy->failed = 1;
            return 0;
        }
        for (size_t i = 0; i < copy->seen_room; i++) {
            if (copy->seen[i].used) {
                size_t at = copy->seen[i].hash & (room - 1);
                while (grown[at].used)
                    at = (at + 1) & (room - 1);
                grown[at] = copy->seen[i];
            }
        }
        free(copy->seen);
        copy->seen = grown;
        copy->seen_room = room;
    }
    size_t at = hash & (copy->seen_room - 1);
    for (; copy->seen[at].used; at = (at + 1) & (copy->seen_room - 1))
        if (copy->seen[at].hash == hash && copy->seen[at].size == size)
            return copy->seen[at].index;
    copy->seen[at] = (Seen){hash, size, (uint32_t)copy->seen_count++, 1};
    put(copy, "P", 1);
    put32(copy, size);
    put(copy, data, size);
    return copy->seen[at].index;
}

/* The wanted textures of one model file; `place` is "folder/file#member:". */
static void model_textures(Copy *copy, const char *place, const uint8_t *data, size_t size) {
    if (size < 0x14)
        return;
    const uint32_t table = le32(data + 0x10);
    if (table == 0 || table > size - 4)
        return;
    const uint32_t count = le32(data + table);
    if (count == 0 || count > 4096 || (size - table - 4) / 0x2C < count)
        return;
    size_t at = table + 4 + (size_t)count * 0x2C;
    while (at < size && data[at] == 0)
        at++;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *entry = data + table + 4 + (size_t)i * 0x2C;
        const uint32_t length = le32(entry + 0x28);
        const uint8_t *image = data + at;
        uint32_t o = 0;
        Name key;
        const Name *wanted;
        if (length > size - at)
            return;
        at += length;
        memset(&key, 0, sizeof key);
        memcpy(key.name, entry, 32);
        lower(key.name);
        wanted = bsearch(&key, copy->names, copy->name_count, sizeof key, by_name);
        if (wanted == NULL)
            continue;
        /* Past the index chunk to the picture's. */
        while (o + 8 <= length && memcmp(image + o, "GBIX", 4) == 0 && le32(image + o + 4) <= 0x100)
            o += 8 + le32(image + o + 4);
        if (o + 16 > length || memcmp(image + o, "PVRT", 4) != 0)
            continue;
        if ((uint32_t)le16(image + o + 12) * le16(image + o + 14) <= wanted->texels)
            continue;
        const uint32_t index = picture(copy, image + o, length - o);
        char use[512];
        const int n = snprintf(use, sizeof use, "%s%s", place, key.name);
        const uint8_t use_length[2] = {(uint8_t)n, (uint8_t)(n >> 8)};
        if (n < 0 || (size_t)n >= sizeof use)
            continue;
        put(copy, "U", 1);
        put32(copy, index);
        put(copy, use_length, 2);
        put(copy, use, (size_t)n);
        copy->uses++;
    }
}

static int ends_with(const char *text, const char *end) {
    const size_t n = strlen(text), m = strlen(end);
    return n >= m && strcmp(text + n - m, end) == 0;
}

/* "field/a222af20.mld" of "/FIELD/A222AF20.MLD": the file and the folder it is in. */
static void short_path(const char *path, char *out, size_t size) {
    const char *from = path + strlen(path);
    int slashes = 0;
    while (from > path) {
        if (from[-1] == '/' && ++slashes == 2)
            break;
        from--;
    }
    snprintf(out, size, "%s", from[0] == '/' ? from + 1 : from);
    lower(out);
}

static int is_model_file(const char *path) {
    return ends_with(path, ".mld") || ends_with(path, ".mlk") || ends_with(path, ".sml") || ends_with(path, ".mll");
}

static void file_textures(Copy *copy, const char *path, const uint8_t *data, size_t size) {
    char place[400];
    if (ends_with(path, ".mld")) {
        snprintf(place, sizeof place, "%s#:", path);
        model_textures(copy, place, data, size);
        return;
    }
    const int named = ends_with(path, ".mll");
    const size_t entry_size = named ? 0x20 : 0x10;
    const int count = size >= 8 ? (int16_t)le16(data + 4) : 0;
    if (count <= 0 || (size - 8) / entry_size < (size_t)count)
        return;
    for (int i = 0; i < count; i++) {
        const uint8_t *entry = data + 8 + (size_t)i * entry_size;
        const uint32_t offset = le32(entry + (named ? 0x14 : 4)), length = le32(entry + (named ? 0x18 : 8));
        if (offset > size || length > size - offset)
            continue;
        if (named) {
            char name[0x15] = {0};
            memcpy(name, entry, 0x14);
            lower(name);
            if (!ends_with(name, ".mld"))
                continue;
            snprintf(place, sizeof place, "%s#%s:", path, name);
        } else {
            snprintf(place, sizeof place, "%s#%08x:", path, (unsigned)le32(entry));
        }
        model_textures(copy, place, data + offset, length);
    }
}

/* The file whole, when the list asks for it and no disc before this one had it. */
static void whole_file(Copy *copy, const char *path, const uint8_t *data, uint32_t size) {
    for (int i = 0; i < copy->file_count; i++) {
        const uint8_t length[2] = {(uint8_t)strlen(path), 0};
        if (copy->files[i].copied || strcmp(copy->files[i].path, path) != 0)
            continue;
        copy->files[i].copied = 1;
        put(copy, "F", 1);
        put(copy, length, 2);
        put(copy, path, length[0]);
        put32(copy, size);
        put(copy, data, size);
    }
}

static int is_wanted_file(const Copy *copy, const char *path) {
    for (int i = 0; i < copy->file_count; i++)
        if (!copy->files[i].copied && strcmp(copy->files[i].path, path) == 0)
            return 1;
    return 0;
}

int dc_textures_copy(Disc *const *discs, int disc_count, const char *list, const char *out, char *err,
                     size_t err_size) {
    Copy copy;
    int total = 0, done = 0, ok = 0;
    memset(&copy, 0, sizeof copy);
    if (!read_names(&copy, list)) {
        snprintf(err, err_size, "can't read the list of textures %s", list);
        goto end;
    }
    copy.out = dc_fopen(out, "wb");
    if (copy.out == NULL) {
        snprintf(err, err_size, "can't write %s", out);
        goto end;
    }
    put(&copy, "DCTX1\n", 6);
    for (int d = 0; d < disc_count; d++) {
        for (size_t i = 0; i < disc_file_count(discs[d]); i++) {
            char path[256];
            short_path(disc_file(discs[d], i)->path, path, sizeof path);
            total += is_model_file(path);
        }
    }
    printf("renders %d\n", total);
    for (int d = 0; d < disc_count; d++) {
        for (size_t i = 0; i < disc_file_count(discs[d]); i++) {
            const DiscFile *file = disc_file(discs[d], i);
            char path[256];
            uint8_t *data;
            short_path(file->path, path, sizeof path);
            if (!is_model_file(path) && !is_wanted_file(&copy, path))
                continue;
            data = disc_read_file(discs[d], file, err, err_size);
            if (data == NULL)
                goto end;
            whole_file(&copy, path, data, (uint32_t)file->size);
            if (is_model_file(path))
                file_textures(&copy, path, data, file->size);
            free(data);
            if (copy.failed) {
                snprintf(err, err_size, "can't write %s: is the disk full?", out);
                goto end;
            }
            if (is_model_file(path) && (++done % 25 == 0 || done == total)) {
                printf("done %d/%d %s\n", done, total, path);
                fflush(stdout);
            }
        }
    }
    put(&copy, "E", 1);
    ok = !copy.failed;
end:
    if (copy.out != NULL && fclose(copy.out) != 0 && ok) {
        snprintf(err, err_size, "can't write %s: is the disk full?", out);
        ok = 0;
    }
    if (ok)
        printf("finished %u textures in %u places\n", (unsigned)copy.seen_count, (unsigned)copy.uses);
    free(copy.names);
    free(copy.seen);
    return ok;
}
