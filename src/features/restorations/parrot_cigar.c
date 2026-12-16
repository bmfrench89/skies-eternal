/*
 * --cigar (docs/restorations.md): the cigar in the beak of Gilder's parrot.
 *
 * On the Dreamcast the parrot's model has a cigar, a node of its own at the beak with a
 * texture of its own. In the field's models Legends put a triangle of no size and no opacity
 * in that node's place (a222af20, a222af21, a116ag03, a297af20 and a299a22.mld), though it
 * left the cigar in beff/pcwin.mlk. The smoke still rises from the beak.
 *
 * This points the node at a cigar made here: a six-sided roll, wider towards the lit end,
 * then a band of ash and an ember, in plain colours. None of it comes from a disc. Its model
 * has to have a guest address (guest.h), so it is written into the model file's own block, in
 * room the loader leaves past the texture table (model_load.c), and goes when the file does.
 *
 * Confirmed: on the US disc, in Gilder's introduction (a222af20,
 * tools/routes/gilder-introduction.*); the other four files' scenes were not looked at.
 */

#include "parrot_cigar.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "../../game/include/guest.h"
#include "../../game/include/njobject.h"
#include "../../host/platform.h"

#define SIDES 6
#define RINGS 6 /* the mouth end, the body's far end, the ash's two and the ember's two */
#define VERTICES (SIDES * RINGS)

/* Where the node sits under the beak: what tells it from every other node. */
static const float beak[3] = {-0.28953883f, 0.05038393f, 0.31145614f};

typedef struct Cigar {
    NjChunkModel model;
    uint32_t vertex_header; /* type 0x29, a position and a normal each; its length in words above */
    uint32_t vertex_count;  /* the count above, the first index below */
    float vertices[VERTICES][6];
    uint32_t vertex_end;
    uint16_t strips[128];
} Cigar;

/* A model reference once resolved (model_file_resolve_chunk). */
typedef struct ModelReference {
    GuestPtr chunk; /* "NJCM", a length, then the tree's root */
    int32_t flags; /* -1 */
    GuestPtr textures;
} ModelReference;

/* model_load.c's record, as far as this reads it. */
typedef struct ModelRecord {
    uint8_t pad_00[0x14];
    GuestPtr models; /* a count, then each model reference */
    uint8_t pad_18[0x50];
} ModelRecord;

unsigned int skies_model_room(void) { return skies_cigar() ? sizeof(Cigar) + 32 : 0; }

static uint16_t *put_colour(uint16_t *at, int r, int g, int b) {
    *at++ = 0x2513; /* a material: its colour, then its ambient colour */
    *at++ = 4;
    *at++ = (uint16_t)(b << 8 | g);
    *at++ = (uint16_t)(r << 8 | 0xFF);
    *at++ = 0xFFFF;
    *at++ = 0xFFFF;
    return at;
}

/* The wall between two rings, and the end over the second when `closed`. */
static uint16_t *put_wall(uint16_t *at, int ring, int closed, int flags) {
    static const int cap[SIDES] = {0, 1, 5, 2, 4, 3};
    uint16_t *length;
    int i;

    *at++ = (uint16_t)(flags << 8 | 0x40);
    length = at++;
    *at++ = (uint16_t)(closed ? 2 : 1);
    *at++ = 2 * (SIDES + 1);
    for (i = 0; i <= SIDES; i++) {
        *at++ = (uint16_t)(ring * SIDES + i % SIDES);
        *at++ = (uint16_t)((ring + 1) * SIDES + i % SIDES);
    }
    if (closed) {
        *at++ = SIDES;
        for (i = 0; i < SIDES; i++) {
            *at++ = (uint16_t)((ring + 1) * SIDES + cap[i]);
        }
    }
    *length = (uint16_t)(at - length - 1);
    return at;
}

static void make_cigar(Cigar *cigar) {
    static const struct {
        float z, radius;
    } rings[RINGS] = {{0.0f, 0.10f}, {0.92f, 0.15f}, {0.92f, 0.145f}, {1.02f, 0.14f}, {1.02f, 0.135f}, {1.10f, 0.09f}};
    enum { LIT = 0x12, GLOWING = 0x13 }; /* seen from both sides, no highlight; and no shading */
    uint16_t *at = cigar->strips;
    int ring, side;

    for (ring = 0; ring < RINGS; ring++) {
        for (side = 0; side < SIDES; side++) {
            const float angle = 6.2831853f * (float)side / SIDES;
            float *vertex = cigar->vertices[ring * SIDES + side];

            vertex[0] = cosf(angle) * rings[ring].radius;
            vertex[1] = sinf(angle) * rings[ring].radius;
            vertex[2] = rings[ring].z;
            vertex[3] = cosf(angle);
            vertex[4] = sinf(angle);
            vertex[5] = 0.0f;
        }
    }
    cigar->vertex_header = (1 + VERTICES * 6) << 16 | 0x29;
    cigar->vertex_count = VERTICES << 16;
    cigar->vertex_end = 0xFF;
    at = put_wall(put_colour(at, 112, 66, 34), 0, 1, LIT);
    at = put_wall(put_colour(at, 150, 146, 140), 2, 1, LIT);
    at = put_wall(put_colour(at, 255, 104, 24), 4, 1, GLOWING);
    *at = 0xFF;
    cigar->model.vlist = GUEST(&cigar->vertex_header);
    cigar->model.plist = GUEST(cigar->strips);
    cigar->model.center[0] = 0.0f;
    cigar->model.center[1] = 0.0f;
    cigar->model.center[2] = 0.55f;
    cigar->model.radius = 0.6f;
}

/* Whether the node is the beak's, with the triangle in the cigar's place. */
static int holds_triangle(const NjObject *node) {
    const NjChunkModel *model = node->model ? HOST(node->model) : NULL;
    const uint32_t *vertices = model != NULL && model->vlist ? HOST(model->vlist) : NULL;
    int i;

    for (i = 0; i < 3; i++) {
        if (fabsf(node->pos[i] - beak[i]) > 1e-4f) {
            return 0;
        }
    }
    return vertices != NULL && (vertices[0] & 0xFF) == 0x29 && vertices[1] >> 16 == 3;
}

static NjObject *find_beak(NjObject *node, int depth) {
    for (; node != NULL; node = node->next ? HOST(node->next) : NULL) {
        NjObject *found;

        if (holds_triangle(node)) {
            return node;
        }
        found = node->child && depth < 64 ? find_beak(HOST(node->child), depth + 1) : NULL;
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

/*
 * skies_model_loaded (port; model_load_relocate_mld's callers in model_load.c).
 * In: header: the file's (a record count and the records' guest address); length: its block's,
 *   the last skies_model_room() bytes free.
 * Out: nothing.
 * Side effects: with --cigar, in a file with Gilder's parrot, writes the cigar into the free
 *   room and points the parrot's beak node at it.
 */
void skies_model_loaded(void *header, unsigned int length) {
    const struct {
        int32_t count;
        GuestPtr records;
    } *file = header;
    const unsigned int room = skies_model_room();
    Cigar *cigar = NULL;
    int32_t i, k;

    if (room == 0 || length < room || file->records == 0) {
        return;
    }
    for (i = 0; i < file->count; i++) {
        const ModelRecord *record = (const ModelRecord *)HOST(file->records) + i;
        const GuestPtr *models = record->models ? HOST(record->models) : NULL;

        for (k = 0; models != NULL && k < (int32_t)models[0]; k++) {
            const ModelReference *reference = models[1 + k] ? HOST(models[1 + k]) : NULL;
            uint8_t *chunk = reference != NULL && reference->flags == -1 ? HOST(reference->chunk) : NULL;
            NjObject *node;

            if (chunk == NULL || memcmp(chunk, "NJCM", 4) != 0) {
                continue;
            }
            node = find_beak((NjObject *)(chunk + 8), 0);
            if (node == NULL) {
                continue;
            }
            if (cigar == NULL) {
                cigar = (Cigar *)(((uintptr_t)header + length - room + 31) & ~(uintptr_t)31);
                make_cigar(cigar);
            }
            node->model = GUEST(&cigar->model);
            skies_log(SKIES_LOG_INFO, "skies::restorations", "--cigar: the parrot has its cigar back");
        }
    }
}
