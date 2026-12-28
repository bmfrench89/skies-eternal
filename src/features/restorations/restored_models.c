/*
 * Models Legends changed, put back as their files load (docs/restorations.md): the cigars of
 * Gilder's parrot, Dyne, a man of Nasrad, a Nasr merchant and a weapons merchant (--cigar), and the dancer Belleza plays in
 * see-through trousers (--dreamcast-dancer).
 *
 * The cigars: on the Dreamcast each is a node of its model at the mouth. Legends put a triangle
 * of no size and next to no opacity in the node's place, and left the node. This points the
 * node at a cigar made here: a six-sided roll, wider towards the lit end, then a band of ash
 * and, on those that are lit, an ember, in plain colours. None of it comes from a disc.
 * - the parrot (a222af20, a222af21, a116ag03, a297af20 and a299a22.mld), whose smoke still
 *   rises from the beak; the cigar stayed in beff/pcwin.mlk;
 * - Dyne (18 files: his ship and Pirate Isle, Valua's cells and the execution, and later
 *   scenes); his cigar stayed in a299a01b.mld and a398a.mld;
 * - the man of a013be.mld and a013ee.mld, in Nasrad;
 * - the Nasr merchant who sits in his shop (a018a.mld).
 * The weapons merchant (a004ad.mld and a005aa.mld) got a toothpick in his cigar's place, a
 * mesh of its own on the same node, which Legends moved to suit; the node is moved back.
 *
 * The trousers: the last strips of the body's polygon list are at half opacity on the
 * Dreamcast, over legs the model still has. Legends took out the material chunk that says so
 * and the strips' alpha flag. This copies the list with both back.
 *
 * What is made has to have a guest address (guest.h), so it is written into the model file's
 * own block, in room the loader leaves past the texture table (model_load.c), and goes when
 * the file does. Only files whose texture names say they hold one of these leave room.
 *
 * Confirmed on the US disc, each seen in the game with the options off and on (2026-12-22, the
 * routes in tools/routes/README.md); in the pairs at one frame nothing else differed: the parrot
 * (a222af20), Dyne (a002da10), the man in Nasrad (a013be), the Nasr merchant (a018a), the weapons
 * merchant (a005aa, a004ad) and the dancer (me109ad06).
 */

#include "restored_models.h"

#include <math.h>
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#define strncasecmp _strnicmp
#else
#include <strings.h>
#endif

#include "../../game/include/guest.h"
#include "../../game/include/njobject.h"
#include "../../host/platform.h"

#define SIDES 6
#define RINGS 6 /* the mouth end, the body's far end, the ash's two and the ember's two */
#define VERTICES (SIDES * RINGS)

#define NAME_LENGTH 6 /* of a texture's name, the part that says whose it is */
#define BLOCKS 5      /* cigars a file has room for: one of each smoker */
#define LIST_ROOM 0x2000 /* the dancer's polygon list with its additions; hers is about 0x1500 */

/* Who smokes. */
typedef struct Smoker {
    const char *textures; /* what their model's texture names start with */
    int vertices;         /* of what Legends left on the cigar's node: 3 the triangle, 8 the toothpick */
    float mouth[3];       /* where the cigar's node sits: what tells it from every other node */
    float from[3], to[3]; /* the mouth end and the far end, measured from the Dreamcast's cigar */
    float radius;         /* at the far end */
    int lit;              /* an ember past the ash */
    const char *who;
    const float *moved;   /* where the Dreamcast has the node, when Legends moved it, else NULL */
} Smoker;

/* His motions place the node themselves while he serves (he takes the cigar from his mouth and
 * holds it in his fist, on both consoles), so the node is moved and the cigar is not shifted. */
static const float merchant_mouth[3] = {-0.376672f, -0.427942f, 3.066571f};

static const Smoker smokers[BLOCKS] = {
    {"tc9015", 3, {-0.28953883f, 0.05038393f, 0.31145614f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.10f}, 0.15f, 1,
     "Gilder's parrot"},
    {"tc0023", 3, {-0.39f, 0.152f, 1.663f}, {0.0f, -0.006f, -0.40f}, {0.004f, -0.018f, 1.09f}, 0.12f, 0, "Dyne"},
    {"tc0628", 3, {-0.4316147f, -0.01343254f, 1.2267164f}, {0.026f, 0.0f, -0.09f}, {-0.263f, 0.026f, 0.867f}, 0.11f, 1, "the man in Nasrad"},
    {"tc0713", 3, {1.4982114f, -0.4031248f, -0.310821f}, {0.04f, 0.01f, -0.12f}, {-0.585f, -0.145f, 1.06f}, 0.165f, 1,
     "the Nasr merchant"},
    {"tc0113", 8, {-0.16390607f, -0.5093128f, 3.0665708f}, {0.0f, 0.0f, -0.28f}, {0.0f, 0.0f, 1.71f}, 0.166f, 1,
     "the weapons merchant", merchant_mouth},
};

/* The dancer's model: the files that have her, and the last strips of her body's list. */
static const char dancer_textures[] = "tc0406";
enum { TROUSERS = 0x1241, TROUSERS_ALPHA = 0x1A41, TROUSERS_STRIPS = 21 };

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

/* A model file as the loader has it once its textures are registered. */
typedef struct ModelFile {
    uint8_t pad_00[0x10];
    uint32_t textures; /* the offset of a count, then the entries */
} ModelFile;

typedef struct TextureEntry {
    char name[0x20];
    uint8_t pad_20[0xC];
} TextureEntry;

static int dancer;

void skies_dreamcast_dancer_enable(int on) { dancer = on; }

static int has_texture(const void *file, const char *start) {
    const uint8_t *table = (const uint8_t *)file + ((const ModelFile *)file)->textures;
    const TextureEntry *entries = (const TextureEntry *)(table + 4);
    uint32_t count, i;

    memcpy(&count, table, sizeof(count));
    for (i = 0; i < count; i++) {
        if (strncasecmp(entries[i].name, start, NAME_LENGTH) == 0) {
            return 1;
        }
    }
    return 0;
}

static unsigned int cigar_room(const void *file) {
    unsigned int room = 0;
    int i;

    for (i = 0; skies_cigar() && i < BLOCKS; i++) {
        room += has_texture(file, smokers[i].textures) ? sizeof(Cigar) : 0;
    }
    return room;
}

unsigned int skies_model_room(const void *file) {
    const unsigned int room = cigar_room(file) + (dancer && has_texture(file, dancer_textures) ? LIST_ROOM : 0);

    return room != 0 ? room + 32 : 0;
}

static uint16_t *put_colour(uint16_t *at, int r, int g, int b) {
    *at++ = 0x2513; /* a material: its colour, then its ambient colour */
    *at++ = 4;
    *at++ = (uint16_t)(b << 8 | g);
    *at++ = (uint16_t)(r << 8 | 0xFF);
    *at++ = 0xFFFF;
    *at++ = 0xFFFF;
    return at;
}

/* The wall between two rings, and the end over the second when `closed`. `first` is the first
 * ring's place in the vertex buffer. */
static uint16_t *put_wall(uint16_t *at, int first, int ring, int closed, int flags) {
    static const int cap[SIDES] = {0, 1, 5, 2, 4, 3};
    uint16_t *length;
    int i;

    *at++ = (uint16_t)(flags << 8 | 0x40);
    length = at++;
    *at++ = (uint16_t)(closed ? 2 : 1);
    *at++ = 2 * (SIDES + 1);
    for (i = 0; i <= SIDES; i++) {
        *at++ = (uint16_t)(first + ring * SIDES + i % SIDES);
        *at++ = (uint16_t)(first + (ring + 1) * SIDES + i % SIDES);
    }
    if (closed) {
        *at++ = SIDES;
        for (i = 0; i < SIDES; i++) {
            *at++ = (uint16_t)(first + (ring + 1) * SIDES + cap[i]);
        }
    }
    *length = (uint16_t)(at - length - 1);
    return at;
}

static void make_cigar(Cigar *cigar, const Smoker *smoker, int first) {
    /* Along the roll (0 the mouth, 1 the far end), and the radius there as a share of the widest. */
    static const struct {
        float along, radius;
    } rings[RINGS] = {{0.0f, 0.67f}, {0.836f, 1.0f}, {0.836f, 0.967f}, {0.927f, 0.933f}, {0.927f, 0.9f}, {1.0f, 0.6f}};
    enum { LIT = 0x12, GLOWING = 0x13 }; /* seen from both sides, no highlight; and no shading */
    uint16_t *at = cigar->strips;
    float axis[3], side_x[3], side_y[3], length = 0.0f, flat;
    int ring, side, i;

    for (i = 0; i < 3; i++) {
        axis[i] = smoker->to[i] - smoker->from[i];
        length += axis[i] * axis[i];
    }
    length = sqrtf(length);
    /* Two directions square to the roll; it points mostly along z. */
    flat = sqrtf(axis[0] * axis[0] + axis[2] * axis[2]);
    side_x[0] = axis[2] / flat;
    side_x[1] = 0.0f;
    side_x[2] = -axis[0] / flat;
    side_y[0] = axis[1] * side_x[2] / length;
    side_y[1] = (axis[2] * side_x[0] - axis[0] * side_x[2]) / length;
    side_y[2] = -axis[1] * side_x[0] / length;
    for (ring = 0; ring < RINGS; ring++) {
        for (side = 0; side < SIDES; side++) {
            const float angle = 6.2831853f * (float)side / SIDES;
            float *vertex = cigar->vertices[ring * SIDES + side];

            for (i = 0; i < 3; i++) {
                vertex[3 + i] = cosf(angle) * side_x[i] + sinf(angle) * side_y[i];
                vertex[i] = smoker->from[i] + axis[i] * rings[ring].along +
                            vertex[3 + i] * rings[ring].radius * smoker->radius;
            }
        }
    }
    cigar->vertex_header = (1 + VERTICES * 6) << 16 | 0x29;
    cigar->vertex_count = VERTICES << 16 | (uint32_t)first;
    cigar->vertex_end = 0xFF;
    at = put_wall(put_colour(at, 112, 66, 34), first, 0, 1, LIT);
    at = put_wall(put_colour(at, 150, 146, 140), first, 2, 1, LIT);
    if (smoker->lit) {
        at = put_wall(put_colour(at, 255, 104, 24), first, 4, 1, GLOWING);
    }
    *at = 0xFF;
    cigar->model.vlist = GUEST(&cigar->vertex_header);
    cigar->model.plist = GUEST(cigar->strips);
    for (i = 0; i < 3; i++) {
        cigar->model.center[i] = smoker->from[i] + axis[i] * 0.5f;
    }
    cigar->model.radius = length * 0.5f + smoker->radius;
}

/* Whether the node is the smoker's mouth, with what Legends put in the cigar's place. */
static int lost_cigar(const NjObject *node, const Smoker *smoker) {
    const NjChunkModel *model = node->model ? HOST(node->model) : NULL;
    const uint32_t *vertices = model != NULL && model->vlist ? HOST(model->vlist) : NULL;
    int i;

    for (i = 0; i < 3; i++) {
        if (fabsf(node->pos[i] - smoker->mouth[i]) > 1e-4f) {
            return 0;
        }
    }
    return vertices != NULL && (vertices[0] & 0xFF) == 0x29 && vertices[1] >> 16 == (uint32_t)smoker->vertices;
}

/* The end of a polygon list (its 0xFF), and where the trousers' texture chunk starts when its
 * last strips are the trousers, else NULL. */
static const uint16_t *find_trousers(const uint16_t *list, const uint16_t **end) {
    const uint16_t *at = list, *texture = NULL, *trousers = NULL;

    while (at - list < LIST_ROOM / 2 - 16) {
        const int op = *at & 0xFF;

        if (op == 0xFF) {
            *end = at;
            return trousers;
        }
        trousers = NULL;
        if (op < 8) {
            at += 1;
        } else if (op < 0x10) {
            texture = at;
            at += 2;
            continue;
        } else if (op < 0x40) {
            at += 2 + at[1];
        } else {
            if (at[0] == TROUSERS && (at[2] & 0x3FFF) == TROUSERS_STRIPS && texture == at - 2) {
                trousers = texture;
            }
            at += 2 + at[1];
        }
        texture = NULL;
    }
    return NULL;
}

/* The list again at `copy`, its trousers at half opacity. The material goes before the texture,
 * as on the Dreamcast: after a texture the walkers skip eight words when the next has a
 * material's bits (chunk_cpu.c). */
static void copy_list(uint16_t *copy, const uint16_t *list, const uint16_t *trousers, const uint16_t *end) {
    static const uint16_t half[] = {0x2511, 2, 0xFFFF, 0xFF7F}; /* the colour alone: white, 0x7F of 0xFF */
    const size_t before = (size_t)(trousers - list);

    memcpy(copy, list, before * 2);
    memcpy(copy + before, half, sizeof(half));
    memcpy(copy + before + 4, trousers, (size_t)(end + 1 - trousers) * 2);
    copy[before + 4 + 2] = TROUSERS_ALPHA;
}

/* What is left of the room, and what has been made in it. */
typedef struct Restoring {
    uint8_t *at;
    unsigned int left;
    Cigar *cigars[BLOCKS];
    int first; /* where a cigar's vertices go in the vertex buffer, in the tree being restored */
    const uint16_t *list; /* the dancer's, and its copy */
    uint16_t *copy;
} Restoring;

static void *take(Restoring *room, unsigned int size) {
    void *block = room->at;

    if (size > room->left) {
        return NULL;
    }
    room->at += size;
    room->left -= size;
    return block;
}

/* The end of the vertex buffer the tree's models fill, and whether any has weighted vertices. */
static void scan_vertices(const NjObject *node, int *end, int *weighted, int depth) {
    for (; node != NULL; node = node->next ? HOST(node->next) : NULL) {
        const NjChunkModel *model = node->model ? HOST(node->model) : NULL;
        const uint32_t *chunk = model != NULL && model->vlist ? HOST(model->vlist) : NULL;

        for (; chunk != NULL && (chunk[0] & 0xFF) != 0xFF; chunk += (chunk[0] >> 16) + 1) {
            const int base = (int)(chunk[1] & 0xFFFF), count = (int)(chunk[1] >> 16);
            int last = base + count, i;

            /* A weighted vertex says its own place, in the seventh of its words. */
            for (i = 0; (chunk[0] & 0xFF) == 0x2C && i < count; i++) {
                const int at = base + (int)(chunk[2 + i * 7 + 6] & 0xFFFF) + 1;

                last = at > last ? at : last;
                *weighted = 1;
            }
            *end = last > *end ? last : *end;
        }
        if (node->child && depth < 64) {
            scan_vertices(HOST(node->child), end, weighted, depth + 1);
        }
    }
}

/*
 * Where in the vertex buffer a cigar's vertices can go. In a tree with weighted vertices the
 * nodes share the buffer: one node's strips draw vertices that nodes before it left there, so
 * a cigar at the start would drag the smoker's clothes to his mouth. It goes past all of
 * them. Without weights every node draws only its own, and one drawer hands the list itself
 * to GX, which takes no first index (chunk_scan.c, chunk_gpu.c): 0.
 */
static int free_vertices(const NjObject *root) {
    int end = 0, weighted = 0;

    scan_vertices(root, &end, &weighted, 0);
    return weighted ? end : 0;
}

static void restore_node(Restoring *room, NjObject *node, int is_dancer) {
    NjChunkModel *model = node->model ? HOST(node->model) : NULL;
    int i;

    for (i = 0; skies_cigar() && i < BLOCKS; i++) {
        if (!lost_cigar(node, &smokers[i])) {
            continue;
        }
        if (room->cigars[i] == NULL) {
            room->cigars[i] = take(room, sizeof(Cigar));
            if (room->cigars[i] == NULL) {
                return;
            }
            make_cigar(room->cigars[i], &smokers[i], room->first);
            skies_log(SKIES_LOG_INFO, "skies::restorations", "--cigar: %s has the cigar back", smokers[i].who);
        }
        node->model = GUEST(&room->cigars[i]->model);
        if (smokers[i].moved != NULL) {
            memcpy(node->pos, smokers[i].moved, sizeof(node->pos));
        }
        return;
    }
    if (is_dancer && model != NULL && model->plist) {
        const uint16_t *list = HOST(model->plist), *end = NULL;
        const uint16_t *trousers = list == room->list ? NULL : find_trousers(list, &end);

        if (trousers != NULL && room->copy == NULL) {
            uint16_t *copy = take(room, ((unsigned int)(end + 1 - list) + 4) * 2);

            if (copy == NULL) {
                return;
            }
            copy_list(copy, list, trousers, end);
            room->list = list;
            room->copy = copy;
            skies_log(SKIES_LOG_INFO, "skies::restorations", "--dreamcast-dancer: the trousers are see-through");
        }
        if (list == room->list) {
            model->plist = GUEST(room->copy);
        }
    }
}

static void restore_tree(Restoring *room, NjObject *node, int is_dancer, int depth) {
    for (; node != NULL; node = node->next ? HOST(node->next) : NULL) {
        restore_node(room, node, is_dancer);
        if (node->child && depth < 64) {
            restore_tree(room, HOST(node->child), is_dancer, depth + 1);
        }
    }
}

/*
 * skies_model_loaded (port; model_load_relocate_mld's callers in model_load.c).
 * In: header: the file's (a record count and the records' guest address); length: its block's;
 *   room: what skies_model_room said, the block's last bytes, free.
 * Out: nothing.
 * Side effects: in a file with a smoker (--cigar) or the dancer (--dreamcast-dancer), writes
 *   the cigars and her polygon list into the room and points their nodes at them.
 */
void skies_model_loaded(void *header, unsigned int length, unsigned int room) {
    const struct {
        int32_t count;
        GuestPtr records;
    } *file = header;
    Restoring restoring = {0};
    int32_t i, k;
    int is_dancer;

    if (room == 0 || length < room || file->records == 0) {
        return;
    }
    restoring.at = (uint8_t *)(((uintptr_t)header + length - room + 31) & ~(uintptr_t)31);
    restoring.left = room - 32;
    is_dancer = dancer && has_texture(header, dancer_textures);
    for (i = 0; i < file->count; i++) {
        const ModelRecord *record = (const ModelRecord *)HOST(file->records) + i;
        const GuestPtr *models = record->models ? HOST(record->models) : NULL;

        for (k = 0; models != NULL && k < (int32_t)models[0]; k++) {
            const ModelReference *reference = models[1 + k] ? HOST(models[1 + k]) : NULL;
            uint8_t *chunk = reference != NULL && reference->flags == -1 ? HOST(reference->chunk) : NULL;

            if (chunk != NULL && memcmp(chunk, "NJCM", 4) == 0) {
                NjObject *root = (NjObject *)(chunk + 8);

                restoring.first = skies_cigar() ? free_vertices(root) : 0;
                restore_tree(&restoring, root, is_dancer, 0);
            }
        }
    }
}
