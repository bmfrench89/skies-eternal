/*
 * Tests of the smoking pose's builder (src/features/restorations/pose_files.c) on made-up
 * files: an archive, a motion, a one-node model, a scene table and motion records, each
 * written twice, as the GameCube's and as the Dreamcast's, by the writers below. Then every
 * file cut short at every length, which must give none, or a whole file, and never read past
 * its end (each copy is its own allocation, for AddressSanitizer).
 */

#include "../../src/features/restorations/pose_files.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #condition);                                                     \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

/* A file being written, big- or little-endian. */
typedef struct Writer {
    uint8_t bytes[8192];
    size_t size;
    int little;
} Writer;

static void at16(Writer *w, size_t at, uint32_t value) {
    w->bytes[at + (w->little ? 0 : 1)] = (uint8_t)value;
    w->bytes[at + (w->little ? 1 : 0)] = (uint8_t)(value >> 8);
}

static void at32(Writer *w, size_t at, uint32_t value) {
    at16(w, at + (w->little ? 0 : 2), value & 0xFFFF);
    at16(w, at + (w->little ? 2 : 0), value >> 16);
}

static SkiesPoseFile file_of(const Writer *w) {
    SkiesPoseFile file = {malloc(w->size), w->size};

    memcpy(file.data, w->bytes, w->size);
    return file;
}

static uint32_t word(SkiesPoseFile file, size_t at) {
    return (uint32_t)file.data[at] << 24 | (uint32_t)file.data[at + 1] << 16 | (uint32_t)file.data[at + 2] << 8 |
           file.data[at + 3];
}

static int same(SkiesPoseFile a, SkiesPoseFile b) {
    return a.data != NULL && b.data != NULL && a.size == b.size && memcmp(a.data, b.data, a.size) == 0;
}

/* ---- The made-up files ---- */

/* A model file whose list at `field` of its record leads to the chunk at 0x90, `textures` at the end. */
static size_t model_start(Writer *w, int little, uint32_t field) {
    memset(w, 0, sizeof(*w));
    w->little = little;
    at32(w, 4, 0x14);            /* the record */
    at32(w, 0x14 + field, 0x7C); /* its list: one item */
    at32(w, 0x7C, 1);
    return 0x90;
}

static size_t chunk_end(Writer *w, size_t at, const char *tag, size_t body, const char *textures) {
    const size_t list = at + 8 + body;

    memcpy(w->bytes + at, tag, 4);
    memcpy(w->bytes + list, "POF0", 4);
    /* Chunk lengths are little-endian on the Dreamcast; big-endian on the GameCube. */
    at32(w, at + 4, (uint32_t)body);
    at32(w, list + 4, 4);
    memcpy(w->bytes + list + 8, "\x40\x41\x42\x43", 4);
    at32(w, 0x10, (uint32_t)(list + 12 + 4));
    memcpy(w->bytes + list + 16, textures, 8);
    w->size = list + 24;
    return list;
}

static SkiesPoseFile motion(int little, uint32_t keys, uint32_t first, const char *textures) {
    Writer w;
    const size_t at = model_start(&w, little, 0x1C);
    uint32_t i;

    at32(&w, 0x80, (uint32_t)at);
    at32(&w, at + 8, 0x0C);
    at32(&w, at + 12, 60);
    at16(&w, at + 16, 3);
    at16(&w, at + 18, 2);
    for (i = 0; i < keys; i++) {
        at32(&w, at + 20 + i * 4, first + i * 0x01020304u);
    }
    chunk_end(&w, at, "NMDM", 12 + keys * 4, textures);
    return file_of(&w);
}

static SkiesPoseFile sprite(int little, uint32_t vertices, uint32_t colour, const char *textures) {
    Writer w;
    const size_t at = model_start(&w, little, 0x14) + 0x10, body = at + 8;
    const uint32_t polygons = 0x34, points = 0x40, model = 0x40 + vertices * 4;
    uint32_t i;

    at32(&w, 0x80, 0x90);
    at32(&w, 0x90, 0x10);
    at32(&w, body, 0x17);
    at32(&w, body + 4, model);
    for (i = 0; i < 6; i++) {
        at16(&w, body + polygons + i * 2, colour + i);
    }
    for (i = 0; i < vertices; i++) {
        at32(&w, body + points + i * 4, 0x3F800000u + i);
    }
    at32(&w, body + model, points);
    at32(&w, body + model + 4, polygons);
    chunk_end(&w, at, "NJCM", model + 0x18, textures);
    return file_of(&w);
}

static SkiesPoseFile archive(int little, const uint32_t *keys, SkiesPoseFile *data, int count) {
    Writer w;
    int i;

    memset(&w, 0, sizeof(w));
    w.little = little;
    at16(&w, 4, (uint32_t)count);
    w.size = 8 + (size_t)count * 0x10;
    for (i = 0; i < count; i++) {
        w.size = (w.size + 7) & ~(size_t)7;
        at32(&w, 8 + (size_t)i * 0x10, keys[i]);
        at32(&w, 12 + (size_t)i * 0x10, (uint32_t)w.size);
        at32(&w, 16 + (size_t)i * 0x10, (uint32_t)data[i].size);
        memcpy(w.bytes + w.size, data[i].data, data[i].size);
        w.size += data[i].size;
        free(data[i].data);
    }
    return file_of(&w);
}

/* Commands of 12 bytes: {action, slot, sub, control, word}; and the weapon's trail, 0x48 bytes
 * with a colour at the end. */
#define TRAIL 9
static const char *fields(int kind, int id) { return kind != 3 || id >= 100 ? NULL : id == TRAIL ? "4h15w4b" : "4h1w"; }
static size_t command_size(int id) { return id == TRAIL ? 0x48 : 12; }

typedef struct Command {
    int action, id;
    uint32_t value;
} Command;

static SkiesPoseFile scenes(int little, const Command *list, int count) {
    Writer w;
    const size_t payloads = ((size_t)count + 1) * 0x10;
    size_t offset = payloads;
    int i;

    memset(&w, 0, sizeof(w));
    w.little = little;
    at16(&w, 0, (uint32_t)count + 1);
    for (i = 0; i <= count; i++) {
        const size_t entry = 0x10 + (size_t)i * 0x10;

        at32(&w, entry + 0xC, (uint32_t)offset);
        if (i == count) {
            at32(&w, entry, 0xFFFFFFFFu);
            at32(&w, 0xC, (uint32_t)offset);
            w.size = 0x10 + offset;
            break;
        }
        at16(&w, entry, (uint32_t)list[i].id);
        at16(&w, entry + 2, 3);
        at32(&w, entry + 8, (uint32_t)command_size(list[i].id));
        at16(&w, 0x10 + offset, (uint32_t)list[i].action);
        at16(&w, 0x10 + offset + 6, 0x8000);
        at32(&w, 0x10 + offset + 8, list[i].value);
        if (list[i].id == TRAIL) {
            at32(&w, 0x10 + offset + 0x44, 0xFF010203u); /* alpha first on the GameCube, last on the Dreamcast */
        }
        offset = (offset + command_size(list[i].id) + 7) & ~(size_t)7;
    }
    return file_of(&w);
}

static SkiesPoseFile records(int little, uint32_t blend) {
    Writer w;
    uint32_t i;

    memset(&w, 0, sizeof(w));
    w.little = little;
    at32(&w, 8, 3);
    for (i = 0; i < 3; i++) {
        at16(&w, 0x10 + i * 0x18, 0x19 + i);
        at32(&w, 0x10 + i * 0x18 + 0x10, blend + i);
    }
    w.size = 0x10 + 3 * 0x18;
    return file_of(&w);
}

/* ---- The tests ---- */

static void release(SkiesPoseFile *files, int count) {
    while (count-- > 0) {
        free(files[count].data);
    }
}

static const Command gc_commands[] = {{1, 5, 1}, {0x1A, 6, 2}, {0x1A, 7, 3}, {0x1B, 8, 4}};
static const Command dc_commands[] = {{1, 5, 9}, {0x1A, 10, 1800101}, {0x1A, TRAIL, 21}, {0x1A, 12, 22}, {0x1B, 8, 9}};
static const Command wanted_commands[] = {{1, 5, 1}, {0x1A, 10, 1800101}, {0x1A, TRAIL, 21}, {0x1A, 12, 22}, {0x1B, 8, 4}};

static SkiesPoseSource made_up(void) {
    static const uint32_t gc_keys[] = {7, 6700526, 1800100}, dc_keys[] = {6700526, 1800100}, smoke_keys[] = {200501};
    SkiesPoseFile gc[3] = {motion(0, 3, 1, "gctexnon"), motion(0, 5, 100, "gctexmot"), sprite(0, 9, 5, "parrot..")};
    SkiesPoseFile dc[2] = {motion(1, 11, 200, "dctexmot"), sprite(1, 6, 0x2117, "dcsmoke.")};
    SkiesPoseFile smoke[1] = {sprite(0, 7, 3, "gcsmoke.")};
    SkiesPoseSource source = {0};

    source.gamecube[SKIES_POSE_ARCHIVE] = archive(0, gc_keys, gc, 3);
    source.dreamcast[SKIES_POSE_ARCHIVE] = archive(1, dc_keys, dc, 2);
    source.smoke = archive(0, smoke_keys, smoke, 1);
    source.gamecube[SKIES_POSE_RECORDS] = records(0, 0x100);
    source.dreamcast[SKIES_POSE_RECORDS] = records(1, 0x40A00000);
    source.gamecube[SKIES_POSE_SCENES] = scenes(0, gc_commands, 4);
    source.dreamcast[SKIES_POSE_SCENES] = scenes(1, dc_commands, 5);
    source.command_fields = fields;
    return source;
}

static void whole_pose(void) {
    static const uint32_t keys[] = {7, 6700526, 1800100};
    SkiesPoseSource source = made_up();
    SkiesPoseFile want[3] = {motion(0, 3, 1, "gctexnon"), motion(0, 11, 200, "gctexmot"),
                             sprite(0, 6, 0x2117, "gcsmoke.")};
    SkiesPoseFile out[SKIES_POSE_FILES], wanted;
    const char *problem = NULL;

    CHECK(skies_pose_build(&source, out, &problem));
    wanted = archive(0, keys, want, 3);
    CHECK(same(out[SKIES_POSE_ARCHIVE], wanted));
    free(wanted.data);
    wanted = scenes(0, wanted_commands, 5);
    CHECK(same(out[SKIES_POSE_SCENES], wanted));
    free(wanted.data);
    CHECK(out[SKIES_POSE_RECORDS].size == 0x10 + 3 * 0x18);
    CHECK(word(out[SKIES_POSE_RECORDS], 0x20) == 0x100);
    CHECK(word(out[SKIES_POSE_RECORDS], 0x38) == 0x40A00001);
    CHECK(word(out[SKIES_POSE_RECORDS], 0x50) == 0x102);
    release(out, SKIES_POSE_FILES);
    release(source.gamecube, SKIES_POSE_FILES);
    release(source.dreamcast, SKIES_POSE_FILES);
    free(source.smoke.data);
}

static void which_disc(void) {
    SkiesPoseFile japanese = scenes(1, dc_commands, 5), us = scenes(1, gc_commands, 4), empty = {NULL, 0};

    CHECK(skies_pose_smokes(japanese));
    CHECK(!skies_pose_smokes(us));
    CHECK(!skies_pose_smokes(empty));
    free(japanese.data);
    free(us.data);
}

/* A command whose size is not its layout's, and one without a layout. */
static void unknown_commands(void) {
    static const Command unknown[] = {{0x1A, 100, 1}};
    SkiesPoseFile gc = scenes(0, gc_commands, 4), dc = scenes(1, unknown, 1);

    CHECK(skies_pose_scenes(gc, dc, 0x1A, fields).data == NULL);
    CHECK(skies_pose_scenes(gc, dc, 0x30, fields).data == NULL);
    free(gc.data);
    free(dc.data);
}

static void cut_short(void) {
    SkiesPoseSource source = made_up();
    SkiesPoseFile *files[7];
    int i;

    for (i = 0; i < 3; i++) {
        files[i] = &source.gamecube[i];
        files[i + 3] = &source.dreamcast[i];
    }
    files[6] = &source.smoke;
    for (i = 0; i < 7; i++) {
        const SkiesPoseFile whole = *files[i];
        size_t size;

        for (size = 0; size < whole.size; size++) {
            SkiesPoseFile out[SKIES_POSE_FILES];
            const char *problem = NULL;

            files[i]->data = malloc(size != 0 ? size : 1);
            files[i]->size = size;
            memcpy(files[i]->data, whole.data, size);
            if (!skies_pose_build(&source, out, &problem)) {
                CHECK(problem != NULL && out[0].data == NULL && out[1].data == NULL && out[2].data == NULL);
            }
            skies_pose_smokes(source.dreamcast[SKIES_POSE_SCENES]);
            release(out, SKIES_POSE_FILES);
            free(files[i]->data);
        }
        *files[i] = whole;
    }
    release(source.gamecube, SKIES_POSE_FILES);
    release(source.dreamcast, SKIES_POSE_FILES);
    free(source.smoke.data);
}

int main(void) {
    whole_pose();
    which_disc();
    unknown_commands();
    cut_short();
    printf("%s\n", failures == 0 ? "the smoking pose's files: all passed" : "the smoking pose's files: FAILED");
    return failures != 0;
}
