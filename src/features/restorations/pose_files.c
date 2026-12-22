/*
 * The files of Gilder's smoking victory pose, made from both games' (pose_files.h).
 *
 * Both games (the Dreamcast one's Japanese disc; the US disc's already has the parrot) keep the
 * pose in the same three files, in the same layouts (src/formats/battle_files.c
 * and model_data.c have them), little-endian on the Dreamcast:
 *
 *   beff/pcwin.mlk      the victory poses' models and motions. Member 6700526 is Gilder's motion
 *                       when he or an ally is hurt; 1800100 the parrot on the GameCube and the
 *                       smoke on the Dreamcast; 1800101 the cigar, on both.
 *   bchara/ma005.std    his motion records: how the motion blends in.
 *   bchara/ma0050.std   his scenes: the commands, by action. 0x1A is this pose.
 *
 * What is made is the GameCube's file with the pose's parts from the Dreamcast, big-endian, as a
 * disc has it, so the game's loaders and converters take it like any other. The smoke's six
 * textures are the GameCube's own: the sprite is still on its disc as 200501, in the effects of
 * three attacks, with the Dreamcast's names in the same order.
 */

#include "pose_files.h"

#include <stdlib.h>
#include <string.h>

#include "../../host/disc_layout.h"

enum {
    SCENE = 0x1A, /* the victory pose while someone is hurt (battle_party_start_turn_poses) */
    MOTION = 6700526,
    SMOKE = 1800100,
    SMOKE_ELSEWHERE = 200501,
    CIGAR = 1800101,
    /* The weapon's trail: its colour is four bytes to both games, alpha first on the GameCube and
     * last on the Dreamcast, where it is one little-endian word. No other command of the scenes
     * both discs have has bytes that differ so. */
    POLYBORD_GROUP = 3,
    POLYBORD = 9,
    POLYBORD_COLOUR = 0x44,
};

#define ARCHIVE_HEADER 8u
#define ENTRY 0x10u /* an archive's or a scene table's */
#define TABLE_HEADER 0x10u
#define RECORD 0x18u
#define ALIGNED(n) (((n) + 7u) & ~7u)

static uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[1] << 8 | p[0]); }
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static uint32_t le32(const uint8_t *p) { return (uint32_t)p[3] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0]; }

static void put16(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static void put32(uint8_t *p, uint32_t value) {
    put16(p, value >> 16);
    put16(p + 2, value);
}

static void swap_words(uint8_t *p, size_t size) {
    size_t i;

    for (i = 0; i + 4 <= size; i += 4) {
        put32(p + i, le32(p + i));
    }
}

static void swap_halves(uint8_t *p, size_t size) {
    size_t i;

    for (i = 0; i + 2 <= size; i += 2) {
        put16(p + i, le16(p + i));
    }
}

static SkiesPoseFile none(void) {
    SkiesPoseFile file = {NULL, 0};
    return file;
}

static SkiesPoseFile room(size_t size) {
    SkiesPoseFile file;

    file.data = calloc(1, size != 0 ? size : 1);
    file.size = file.data != NULL ? size : 0;
    return file;
}

static int inside(size_t offset, size_t size, size_t whole) { return offset <= whole && size <= whole - offset; }

/* ---- Archives ---- */

/* How many members an archive has, or -1 when they are not all inside it. */
static int members(SkiesPoseFile archive, int little) {
    int count, i;

    if (archive.data == NULL || archive.size < ARCHIVE_HEADER) {
        return -1;
    }
    count = (int16_t)(little ? le16(archive.data + 4) : be16(archive.data + 4));
    if (count <= 0 || !inside(ARCHIVE_HEADER, (size_t)count * ENTRY, archive.size)) {
        return -1;
    }
    for (i = 0; i < count; i++) {
        const uint8_t *entry = archive.data + ARCHIVE_HEADER + (size_t)i * ENTRY;

        if (!(little ? inside(le32(entry + 4), le32(entry + 8), archive.size)
                     : inside(be32(entry + 4), be32(entry + 8), archive.size))) {
            return -1;
        }
    }
    return count;
}

/* A member, still the archive's bytes. */
static SkiesPoseFile member(SkiesPoseFile archive, uint32_t key, int little) {
    const int count = members(archive, little);
    int i;

    for (i = 0; i < count; i++) {
        const uint8_t *entry = archive.data + ARCHIVE_HEADER + (size_t)i * ENTRY;

        if ((little ? le32(entry) : be32(entry)) == key) {
            SkiesPoseFile file;
            file.data = archive.data + (little ? le32(entry + 4) : be32(entry + 4));
            file.size = little ? le32(entry + 8) : be32(entry + 8);
            return file;
        }
    }
    return none();
}

SkiesPoseFile skies_pose_archive_with(SkiesPoseFile archive, const uint32_t *keys, const SkiesPoseFile *with,
                                      int count) {
    const int total = members(archive, 0);
    SkiesPoseFile out;
    size_t at, size;
    int i, k, pass, replaced = 0;

    if (total < 0) {
        return none();
    }
    out = none();
    for (pass = 0; pass < 2; pass++) { /* measured, then written */
        size = at = ARCHIVE_HEADER + (size_t)total * ENTRY;
        for (i = 0; i < total; i++) {
            const uint8_t *entry = archive.data + ARCHIVE_HEADER + (size_t)i * ENTRY;
            SkiesPoseFile data = {archive.data + be32(entry + 4), be32(entry + 8)};

            for (k = 0; k < count; k++) {
                if (be32(entry) == keys[k]) {
                    data = with[k];
                    replaced += pass;
                }
            }
            if (pass == 1) {
                uint8_t *made = out.data + ARCHIVE_HEADER + (size_t)i * ENTRY;

                put32(made + 4, (uint32_t)at);
                put32(made + 8, (uint32_t)data.size);
                memcpy(out.data + at, data.data, data.size);
            }
            size = at + data.size;
            at = ALIGNED(size);
        }
        if (pass == 0) {
            out = room(size);
            if (out.data == NULL) {
                return none();
            }
            memcpy(out.data, archive.data, ARCHIVE_HEADER + (size_t)total * ENTRY);
        }
    }
    if (replaced != count) {
        free(out.data);
        return none();
    }
    return out;
}

/* ---- Model files ---- */

/* The offset of the first item of the list the first record has at `field`, or 0. */
static uint32_t first_item(SkiesPoseFile model, uint32_t field, int little) {
    uint32_t record, list;

#define WORD(at) (little ? le32(model.data + (at)) : be32(model.data + (at)))
    if (model.data == NULL || model.size < 0x14) {
        return 0;
    }
    record = WORD(4);
    if (!inside(record, 0x68, model.size)) {
        return 0;
    }
    list = WORD(record + field);
    if (!inside(list, 8, model.size) || WORD(list) == 0 || !inside(WORD(list + 4), 0x10, model.size)) {
        return 0;
    }
    return WORD(list + 4);
#undef WORD
}

/* A chunk's length with its pointer list ("POF0"), when it is `tag` and ends before `end`; else 0. */
static size_t chunk_length(SkiesPoseFile model, uint32_t at, const char *tag, size_t end) {
    size_t body, list;

    if (!inside(at, 8, end) || memcmp(model.data + at, tag, 4) != 0) {
        return 0;
    }
    body = le32(model.data + at + 4);
    if (!inside(at + 8, body, end) || !inside(at + 8 + body, 8, end) ||
        memcmp(model.data + at + 8 + body + 1, "OF0", 3) != 0) {
        return 0;
    }
    list = le32(model.data + at + 8 + body + 4);
    if (!inside(at + 16 + body, list, end)) {
        return 0;
    }
    return 16 + body + list;
}

/* The GameCube's file up to `gc_at`, the Dreamcast's chunk, and the GameCube's texture archive. The
 * chunk is still little-endian, its lengths apart, at `gc_at` of what is returned. */
static SkiesPoseFile with_chunk(SkiesPoseFile gamecube, uint32_t gc_at, SkiesPoseFile dreamcast, uint32_t dc_at,
                                const char *tag) {
    uint32_t gc_textures, dc_textures, textures;
    size_t length;
    uint8_t *chunk;
    SkiesPoseFile out;

    if (gc_at == 0 || dc_at == 0) {
        return none();
    }
    gc_textures = be32(gamecube.data + 0x10);
    dc_textures = le32(dreamcast.data + 0x10);
    if (gc_textures > gamecube.size || dc_textures > dreamcast.size || !inside(gc_at, 8, gc_textures) ||
        memcmp(gamecube.data + gc_at, tag, 4) != 0) {
        return none();
    }
    length = chunk_length(dreamcast, dc_at, tag, dc_textures);
    if (length == 0) {
        return none();
    }
    textures = gc_at + (dc_textures - dc_at); /* the same gap before the textures, as both games leave */
    out = room(textures + (gamecube.size - gc_textures));
    if (out.data == NULL) {
        return none();
    }
    memcpy(out.data, gamecube.data, gc_at);
    put32(out.data + 0x10, textures);
    memcpy(out.data + textures, gamecube.data + gc_textures, gamecube.size - gc_textures);
    chunk = out.data + gc_at;
    memcpy(chunk, dreamcast.data + dc_at, length);
    swap_words(chunk + 4, 4);
    swap_words(chunk + 8 + be32(chunk + 4) + 4, 4);
    return out;
}

SkiesPoseFile skies_pose_motion(SkiesPoseFile gamecube, SkiesPoseFile dreamcast) {
    const uint32_t at = first_item(gamecube, 0x1C, 0);
    SkiesPoseFile out = with_chunk(gamecube, at, dreamcast, first_item(dreamcast, 0x1C, 1), "NMDM");
    uint8_t *body;
    size_t size;

    if (out.data == NULL) {
        return out;
    }
    body = out.data + at + 8;
    size = be32(out.data + at + 4);
    if (size < 12 || (le16(body + 8) & 0x81A0) != 0) { /* 16-bit keys (model_data.c, motion) */
        free(out.data);
        return none();
    }
    swap_words(body, 8);
    swap_halves(body + 8, 4);
    swap_words(body + 12, size - 12);
    return out;
}

SkiesPoseFile skies_pose_mesh(SkiesPoseFile gamecube, SkiesPoseFile dreamcast) {
    /* The model reference's first word is its chunk's offset from the reference. */
    uint32_t gc_at = first_item(gamecube, 0x14, 0), dc_at = first_item(dreamcast, 0x14, 1);
    uint32_t model, vertices, polygons;
    SkiesPoseFile out;
    uint8_t *body;
    size_t size;

    if (gc_at == 0 || dc_at == 0) {
        return none();
    }
    gc_at += be32(gamecube.data + gc_at);
    dc_at += le32(dreamcast.data + dc_at);
    out = with_chunk(gamecube, gc_at, dreamcast, dc_at, "NJCM");
    if (out.data == NULL) {
        return out;
    }
    body = out.data + gc_at + 8;
    size = be32(out.data + gc_at + 4);
    /* One node, then its polygon list, its vertex list and its model. */
    if (size >= 0x34 && le32(body + 0x2C) == 0 && le32(body + 0x30) == 0) {
        model = le32(body + 4);
        if (inside(model, 0x18, size)) {
            vertices = le32(body + model);
            polygons = le32(body + model + 4);
            if (polygons >= 0x34 && polygons < vertices && vertices < model) {
                swap_words(body, 0x34);
                swap_halves(body + polygons, vertices - polygons);
                swap_words(body + vertices, size - vertices);
                return out;
            }
        }
    }
    free(out.data);
    return none();
}

/* ---- Scenes and motion records ---- */

/* A scene table's commands, or -1 when they are not all inside it. */
static int commands(SkiesPoseFile table, int little) {
    int count;

    if (table.data == NULL) {
        return -1;
    }
    for (count = 0;; count++) {
        const size_t at = TABLE_HEADER + (size_t)count * ENTRY;
        const uint8_t *entry = table.data + at;

        if (!inside(at, ENTRY, table.size)) {
            return -1;
        }
        if ((int16_t)(little ? le16(entry) : be16(entry)) < 0) {
            return count;
        }
        if (!(little ? inside(le32(entry + 0xC), le32(entry + 8), table.size - TABLE_HEADER) && le32(entry + 8) >= 2
                     : inside(be32(entry + 0xC), be32(entry + 8), table.size - TABLE_HEADER) && be32(entry + 8) >= 2)) {
            return -1;
        }
    }
}

SkiesPoseFile skies_pose_scenes(SkiesPoseFile gamecube, SkiesPoseFile dreamcast, int scene,
                                const char *(*command_fields)(int kind, int id)) {
    const int gc_count = commands(gamecube, 0), dc_count = commands(dreamcast, 1);
    typedef struct Command {
        const uint8_t *entry;
        const uint8_t *payload;
        uint32_t size;
        int little;
    } Command;
    Command *list;
    int count = 0, before = -1, put = 0, i, k;
    size_t at;
    SkiesPoseFile out;
    uint8_t *end;

    if (gc_count < 0 || dc_count < 0) {
        return none();
    }
    list = calloc((size_t)gc_count + (size_t)dc_count + 1, sizeof(*list));
    if (list == NULL) {
        return none();
    }
    for (i = 0; i < gc_count; i++) {
        const uint8_t *entry = gamecube.data + TABLE_HEADER + (size_t)i * ENTRY;
        const uint8_t *payload = gamecube.data + TABLE_HEADER + be32(entry + 0xC);

        if ((int16_t)be16(payload) != scene) {
            before = -1;
            list[count++] = (Command){entry, payload, be32(entry + 8), 0};
            continue;
        }
        if (before == 0 || put) { /* one run, replaced once */
            if (before != 0) {
                free(list);
                return none();
            }
            continue;
        }
        before = 0;
        for (k = 0; k < dc_count; k++) {
            const uint8_t *from = dreamcast.data + TABLE_HEADER + (size_t)k * ENTRY;
            const uint8_t *data = dreamcast.data + TABLE_HEADER + le32(from + 0xC);
            const char *fields;

            if ((int16_t)le16(data) != scene) {
                continue;
            }
            fields = command_fields((int16_t)le16(from + 2), (int16_t)le16(from));
            if (fields == NULL || skies_layout_size(fields) != le32(from + 8)) {
                free(list);
                return none();
            }
            list[count++] = (Command){from, data, le32(from + 8), 1};
            put++;
        }
    }
    if (put == 0) {
        free(list);
        return none();
    }
    at = ((size_t)count + 1) * ENTRY; /* offsets count from the first entry */
    for (i = 0; i < count; i++) {
        at = ALIGNED(at) + list[i].size;
    }
    at = ALIGNED(at);
    out = room(TABLE_HEADER + at);
    if (out.data == NULL) {
        free(list);
        return none();
    }
    memcpy(out.data, gamecube.data, TABLE_HEADER);
    put16(out.data, (uint32_t)count + 1);
    put32(out.data + 0xC, (uint32_t)at);
    at = ((size_t)count + 1) * ENTRY;
    for (i = 0; i < count; i++) {
        uint8_t *entry = out.data + TABLE_HEADER + (size_t)i * ENTRY;
        uint8_t *payload;

        at = ALIGNED(at);
        payload = out.data + TABLE_HEADER + at;
        memcpy(entry, list[i].entry, ENTRY);
        memcpy(payload, list[i].payload, list[i].size);
        if (list[i].little) {
            skies_layout_swap(payload, command_fields((int16_t)le16(entry + 2), (int16_t)le16(entry)), list[i].size);
            if (le16(entry + 2) == POLYBORD_GROUP && le16(entry) == POLYBORD && list[i].size >= POLYBORD_COLOUR + 4) {
                swap_words(payload + POLYBORD_COLOUR, 4);
            }
            swap_halves(entry, 4);
            swap_words(entry + 4, 8);
        }
        put32(entry + 0xC, (uint32_t)at);
        at += list[i].size;
    }
    at = ALIGNED(at);
    end = out.data + TABLE_HEADER + (size_t)count * ENTRY;
    put32(end, 0xFFFFFFFFu);
    put32(end + 0xC, (uint32_t)at);
    free(list);
    return out;
}

SkiesPoseFile skies_pose_records(SkiesPoseFile gamecube, SkiesPoseFile dreamcast, int scene) {
    SkiesPoseFile out;
    size_t count, i;
    int found = 0;

    if (gamecube.data == NULL || dreamcast.data == NULL || gamecube.size < TABLE_HEADER ||
        dreamcast.size < TABLE_HEADER) {
        return none();
    }
    count = be32(gamecube.data + 8);
    if (count != le32(dreamcast.data + 8) || count > 0x10000 || !inside(TABLE_HEADER, count * RECORD, gamecube.size) ||
        !inside(TABLE_HEADER, count * RECORD, dreamcast.size)) {
        return none();
    }
    out = room(gamecube.size);
    if (out.data == NULL) {
        return none();
    }
    memcpy(out.data, gamecube.data, gamecube.size);
    for (i = 0; i < count; i++) {
        uint8_t *to = out.data + TABLE_HEADER + i * RECORD;
        const uint8_t *from = dreamcast.data + TABLE_HEADER + i * RECORD;

        if ((int16_t)be16(to) == scene && (int16_t)le16(from) == scene) {
            put32(to + 0x10, le32(from + 0x10));
            found++;
        }
    }
    if (found == 0) {
        free(out.data);
        return none();
    }
    return out;
}

/* ---- The pose ---- */

int skies_pose_smokes(SkiesPoseFile scenes) {
    const int count = commands(scenes, 1);
    int i;

    for (i = 0; i < count; i++) {
        const uint8_t *entry = scenes.data + TABLE_HEADER + (size_t)i * ENTRY;
        const uint8_t *payload = scenes.data + TABLE_HEADER + le32(entry + 0xC);

        if (le32(entry + 8) >= 0xC && (int16_t)le16(payload) == SCENE && le32(payload + 8) == CIGAR) {
            return 1;
        }
    }
    return 0;
}

int skies_pose_build(const SkiesPoseSource *source, SkiesPoseFile out[SKIES_POSE_FILES], const char **problem) {
    static const char *const problems[SKIES_POSE_FILES] = {"pcwin.mlk", "ma005.std", "ma0050.std"};
    static const uint32_t keys[2] = {MOTION, SMOKE};
    const SkiesPoseFile gc = source->gamecube[SKIES_POSE_ARCHIVE], dc = source->dreamcast[SKIES_POSE_ARCHIVE];
    SkiesPoseFile with[2];
    int i;

    memset(out, 0, sizeof(*out) * SKIES_POSE_FILES);
    with[0] = skies_pose_motion(member(gc, MOTION, 0), member(dc, MOTION, 1));
    with[1] = skies_pose_mesh(member(source->smoke, SMOKE_ELSEWHERE, 0), member(dc, SMOKE, 1));
    if (with[0].data != NULL && with[1].data != NULL) {
        out[SKIES_POSE_ARCHIVE] = skies_pose_archive_with(gc, keys, with, 2);
    }
    free(with[0].data);
    free(with[1].data);
    out[SKIES_POSE_RECORDS] =
        skies_pose_records(source->gamecube[SKIES_POSE_RECORDS], source->dreamcast[SKIES_POSE_RECORDS], SCENE);
    out[SKIES_POSE_SCENES] = skies_pose_scenes(source->gamecube[SKIES_POSE_SCENES],
                                               source->dreamcast[SKIES_POSE_SCENES], SCENE, source->command_fields);
    for (i = 0; i < SKIES_POSE_FILES; i++) {
        if (out[i].data == NULL) {
            *problem = problems[i];
            for (i = 0; i < SKIES_POSE_FILES; i++) {
                free(out[i].data);
                out[i] = none();
            }
            return 0;
        }
    }
    return 1;
}
