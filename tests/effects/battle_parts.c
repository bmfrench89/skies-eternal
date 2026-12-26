/* See battle_parts.h. */

#include "battle_parts.h"

#include "platform.h"
#include "../../src/game/include/battle_files.h"
#include "../../src/game/include/model_data.h"
#include "../../src/game/include/texture_data.h"

#include "effect_merge.h"
#include "scripting.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char current[200], reported[600];
int failures, warnings, quiet;
jmp_buf stop;

void fail(const char *format, ...) {
    va_list args;
    failures++;
    printf("FAIL %s: ", current);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

/* The loaders of the tables and the scenes say here what is wrong. */
void report(int level, const char *message) {
    if (level != SKIES_SCRIPT_INFO && !quiet) {
        warnings++;
        snprintf(reported, sizeof(reported), "%s", message);
    }
}

/* The converters of the game's files say it here, and end the game at a fault. */
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    va_list args;
    if (level < SKIES_LOG_WARNING) {
        return;
    }
    warnings++;
    printf("%s: %s: ", current, module);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

void skies_exit(int status) { longjmp(stop, status != 0 ? status : 1); }

/* The whole file with a 0 after it, or NULL. */
uint8_t *read_file(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    uint8_t *data = NULL;
    long size;
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) == 0 && (size = ftell(file)) >= 0 && fseek(file, 0, SEEK_SET) == 0) {
        data = calloc((size_t)size + 1, 1);
        *length = (size_t)size;
        if (data != NULL && fread(data, 1, *length, file) != *length) {
            free(data);
            data = NULL;
        }
    }
    fclose(file);
    return data;
}

/* The disc's tables, all zeros: the port's own records of super_moves come after its 26. */
static const unsigned char *no_records(void *context, const SkiesTableDef *table) {
    static unsigned char zeros[1 << 18];
    (void)context;
    return (size_t)table->record_size * table->count <= sizeof(zeros) ? zeros : NULL;
}

static const char *no_text(void *context, unsigned int address) {
    (void)context, (void)address;
    return NULL;
}

const SkiesTablesSource made_up_disc = {no_records, no_text, NULL, NULL};

/* ---- An archive ---------------------------------------------------------------- */

/* A block as the game's arena gives one. None is freed: the converters remember the blocks they
 * have done by their address. */
uint8_t *block(const uint8_t *from, size_t size) {
    uint8_t *memory = calloc(size + 64, 1);
    if (memory == NULL) {
        printf("FAIL: out of memory\n");
        exit(1);
    }
    memory += (32 - ((uintptr_t)memory & 31)) & 31;
    memcpy(memory, from, size);
    return memory;
}

uint32_t host32(const uint8_t *p) {
    uint32_t value;
    memcpy(&value, p, sizeof(value));
    return value;
}

/* A word of a file as it lies on the disc; 0 past its end. */
uint32_t disc32(const uint8_t *data, uint32_t size, uint32_t at) {
    if (size < 4 || at > size - 4) {
        return 0;
    }
    return (uint32_t)data[at] << 24 | (uint32_t)data[at + 1] << 16 | (uint32_t)data[at + 2] << 8 | data[at + 3];
}

/* The frames of motion `k` of a model file's first record; 0 when it has none. */
int motion_frames(const uint8_t *data, uint32_t size, uint32_t k) {
    uint32_t list = disc32(data, size, disc32(data, size, 4) + 0x1C);
    uint32_t chunk = k < disc32(data, size, list) ? disc32(data, size, list + 4 + 4 * k) : 0;
    if (chunk == 0 || size < 16 || chunk > size - 16 || memcmp(data + chunk, "NMDM", 4) != 0) {
        return 0;
    }
    return (int)disc32(data, size, chunk + 12); /* its body: the nodes' tracks, then its length */
}

/* Keeps a picture's name, once: several members may share one. Names count whatever their case. */
static void keep_picture(Archive *archive, const uint8_t *entry, const uint8_t *picture, uint32_t length) {
    char name[PICTURE_NAME] = "";
    uint64_t sum = 14695981039346656037u; /* FNV-1a */
    for (uint32_t c = 0; c < length; c++) {
        sum = (sum ^ picture[c]) * 1099511628211u;
    }
    for (int c = 0; c < PICTURE_NAME - 1 && entry[c] != 0; c++) {
        name[c] = (char)(entry[c] >= 'A' && entry[c] <= 'Z' ? entry[c] + 32 : entry[c]);
    }
    for (int i = 0; i < archive->picture_count; i++) {
        if (strcmp(archive->pictures[i], name) == 0) {
            if (archive->sums[i] != sum) {
                fail("two pictures named %s: the battle shows the first for both", name);
            }
            return;
        }
    }
    if (archive->picture_count == MAX_PICTURES) {
        fail("more pictures than this test keeps");
        return;
    }
    archive->sums[archive->picture_count] = sum;
    memcpy(archive->pictures[archive->picture_count++], name, sizeof(name));
}

void convert_member(Archive *archive, const uint8_t *data, uint32_t size) {
    uint8_t *file = block(data, size);
    uint32_t table, count, at, i;

    skies_texture_archive_to_host(file, size);
    table = host32(file + 0x10);
    count = host32(file + table);
    at = table + 4 + count * PICTURE_ENTRY;
    while (count != 0 && at < size && file[at] == 0) { /* texture_cache_register_archive_texture */
        at++;
    }
    for (i = 0; i < count; i++) {
        const uint8_t *entry = file + table + 4 + i * PICTURE_ENTRY;
        uint32_t length = host32(entry + 0x28);
        if (length < 0x20 || at > size || length > size - at) {
            fail("picture %u of %u is not inside the file", i, count);
            return;
        }
        keep_picture(archive, entry, file + at, length);
        skies_texture_image_to_host(file + at);
        at += length;
    }
    if (skies_model_file_to_host(file, size) != 1) {
        fail("model_data.c does not convert it");
    }
}

/* The members of an open archive; `data` is the file as it lies, `file` its converted copy. */
static void check_members(Archive *archive, const uint8_t *data, const uint8_t *file, uint32_t size, const char *who,
                          int kind, int sub) {
    int16_t header[4];
    memcpy(header, file, sizeof(header));
    if (header[0] != kind || header[1] != sub || header[3] != -1) {
        fail("its header is (%d, %d, count, %d), not (%d, %d, count, -1)", header[0], header[1], header[3], kind,
             sub);
    }
    if (header[2] < 1 || header[2] > MAX_MEMBERS || 8 + 16 * (uint32_t)header[2] > size) {
        fail("%d members in %u bytes", header[2], size);
        return;
    }
    for (int i = 0; i < header[2]; i++) {
        const uint8_t *entry = file + 8 + 16 * i;
        uint32_t offset = host32(entry + 4), length = host32(entry + 8);
        Member *member = &archive->members[archive->member_count];
        int before = warnings, failed = failures;

        member->id = (int)host32(entry);
        snprintf(current, sizeof(current), "%s, model %d of the archive", who, member->id);
        if (member->id < FIRST_FREE_ID || member->id > LAST_FREE_ID) {
            fail("its id is not from %d to %d, which the disc leaves free", FIRST_FREE_ID, LAST_FREE_ID);
        }
        for (int k = 0; k < archive->member_count; k++) {
            if (archive->members[k].id == member->id) {
                fail("it is in the archive twice"); /* battle_resource_block_keys_unique */
            }
        }
        if (offset > size || length > size - offset) {
            fail("it is not inside the file");
            continue;
        }
        for (int k = 0; k < MOTIONS; k++) {
            member->frames[k] = motion_frames(data + offset, length, (uint32_t)k);
        }
        archive->member_count++;
        if (setjmp(stop) == 0) {
            convert_member(archive, data + offset, length);
            if (warnings != before && failures == failed) {
                fail("a converter warns (above)");
            }
        } else {
            fail("the game would stop here");
        }
    }
}

void read_archive(Archive *archive, const char *path, const char *who, int kind, int sub) {
    size_t length = 0;
    uint8_t *data = read_file(path, &length), *file;

    if (data == NULL) {
        fail("%s cannot be read", path);
        return;
    }
    file = block(data, length);
    warnings = 0;
    if (setjmp(stop) != 0) {
        fail("the game would stop here");
    } else if (skies_battle_archive_to_host(file, (unsigned int)length) != 1 || warnings != 0) {
        fail("battle_files.c does not convert it");
    } else {
        check_members(archive, data, file, (uint32_t)length, who, kind, sub);
    }
    free(data);
}

Member *member_of(Archive *archive, int id) {
    for (int i = 0; i < archive->member_count; i++) {
        if (archive->members[i].id == id) {
            return &archive->members[i];
        }
    }
    return NULL;
}

void check_archives_apart(const Archive *a, const Archive *b) {
    for (int i = 0; i < a->member_count; i++) {
        for (int k = 0; k < b->member_count; k++) {
            if (a->members[i].id == b->members[k].id) {
                fail("both have a model %d", a->members[i].id);
            }
        }
    }
    for (int i = 0; i < a->picture_count; i++) {
        for (int k = 0; k < b->picture_count; k++) {
            if (strcmp(a->pictures[i], b->pictures[k]) == 0 && a->sums[i] != b->sums[k]) {
                fail("both have a picture named %s, and not the same one", a->pictures[i]);
            }
        }
    }
}

void check_models(Archive *archive, const SkiesEffectFile *file, int i) {
    const SkiesEffectItem *item = &file->items[i];
    const char *what = type_of(item)->lua;
    int model = (int)field(item, "model"), start = (int)field(item, "start"), finish = (int)field(item, "finish");
    double step = field(item, "phase_step");
    Member *member;

    if (model == 0) {
        return;
    }
    member = member_of(archive, model);
    if (member == NULL) {
        fail("command %d (%s) names model %d, which the archive lacks: the game would stop", i, what, model);
        return;
    }
    member->named = 1;
    if (finish < start) {
        fail("command %d (%s of %d) ends at %d, before it starts at %d", i, what, model, finish, start);
    }
    if (strcmp(what, "motion_camera") == 0) {
        /* battle_key_animation_step_two_stream: past the last key the view stands still */
        for (int k = 0; k < MOTIONS; k++) {
            if (member->frames[k] < finish - start + 1) {
                fail("camera %d has %d frames of the %s, and its beat runs from %d to %d", model,
                     member->frames[k], k == 0 ? "eye" : "target", start, finish);
            }
        }
    } else if (step > 0 && member->frames[0] > 0) {
        /* battle_attached_effect_tweaked_task: at the last row but one it goes back to the first */
        double last = step * (finish + (int)field(item, "fade_out") - start);
        if (last >= member->frames[0] - 1) {
            fail("model %d moves for %d frames, and command %d shows it past them, to row %.0f", model,
                 member->frames[0], i, last);
        }
    }
}

/* ---- Scenes and records -------------------------------------------------------- */

const SkiesEffectType *type_of(const SkiesEffectItem *item) {
    return item->type < 0 ? skies_effect_record() : skies_effect_type(0, item->type);
}

/* A field of a command or record; 0 when its type has none of that name. */
double field(const SkiesEffectItem *item, const char *name) {
    const SkiesEffectType *type = type_of(item);
    for (int i = 0; i < type->fields; i++) {
        const SkiesEffectField *f = skies_effect_field(type, i);
        if (strcmp(f->name, name) == 0) {
            int64_t value = skies_effect_get(item->bytes, f, 0, 0);
            if (f->type == SKIES_EFFECT_F32) {
                uint32_t bits = (uint32_t)value;
                float number;
                memcpy(&number, &bits, sizeof(number));
                return number;
            }
            return (double)value;
        }
    }
    return 0;
}

/* What the battle finds an item by: a scene's kind and move, a record's action and value. */
void key_of(const SkiesEffectFile *file, int i, int *kind, int *sub) {
    if (file->format == SKIES_EFFECT_COMMANDS) {
        skies_effect_scene_key(file->items[i].bytes, kind, sub);
    } else {
        *kind = (int)field(&file->items[i], "action");
        *sub = skies_effect_kind_has_sub(*kind) ? (int)field(&file->items[i], "value") : SKIES_EFFECT_NO_SUB;
    }
}

int has_key(const SkiesEffectFile *file, int i, int kind, int sub) {
    int k, s;
    key_of(file, i, &k, &s);
    return k == kind && s == sub;
}
