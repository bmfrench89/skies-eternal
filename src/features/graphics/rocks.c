/*
 * Better rocks (--rocks, docs/rocks.md): the world map's rock fields with real stones in them. A
 * port feature with no console counterpart, off by default; nothing here runs unless it is on.
 *
 * A boulder of a rock field (fldGansyo) is a solid of 32 triangles, and a small rock (fldAster) a
 * flat card of six or seven corners that turns to face the camera. Their tasks hand their trees
 * over each tick (skies_rocks_note), and the drawers ask for each model whether it is one of them
 * (skies_rock_model): if so they draw lists made here in place of the model's own. The model's data
 * is never written, so the game reads what it always did, and what the ship bumps into stays put.
 *
 * A boulder is made from its own triangles. Each is split into DETAIL rows, the grid is rounded
 * toward the curve its corners' normals describe, sixteen random planes chip it, and noise
 * roughens what is left. Every step moves a point by where it is and nothing else, so two
 * triangles that share an edge still share it after. The texture coordinates are carried along,
 * because the texture is clamped and its joins show. A card has no shape to start from: its stone
 * is an icosahedron as wide as the card, chipped the same way, with the card's picture laid on it.
 *
 * A pebble cloud (fldAsterWall) is a tall sheet with pebbles painted on it, and the dense look of a
 * field is theirs. The sheet's own picture is read, each pebble painted in it found, and one put where
 * it is drawn, a little off the sheet so that the cloud has depth; the painted sheet is then not drawn.
 * Near the camera it is a solid with the painted pebble's outline and its picture laid round it, and
 * further off a small card of the picture, cut close and turned to the camera. A view has some 20,000
 * of them, so a sheet is drawn in cells, each with the detail its own distance calls for, and one far
 * off as its piece of the painted sheet. A sheet whose picture can't be read is kept whole, with solid
 * pebbles strewn round it.
 */

#include "../../host/platform.h"
#include "../../game/include/guest.h"
#include "../../game/include/njobject.h"
#include "../../game/include/render_texture.h"
#include "../../game/include/rock_hooks.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::rocks"

int skies_rocks_on;
int skies_rocks_fine = 1; /* the stones the GPU draws (fine_rocks.cpp), in place of those made here for the drawers */

extern void *matrix_stack_base; /* and at the bottom of the stack, the view */
extern void *matrix_stack_top; /* src/engine/render/matrix.c: the matrix in force, 3 rows of 4 */
extern unsigned int chunk_draw_flags; /* chunk_cpu.c: 0x100, models out of sight are left out */
extern int cull_test_bounding_sphere(NjChunkModel *model); /* chunk_cpu.c: not 0 when it is out of sight */
extern int skies_photo_show_everything; /* photo_mode.cpp: the tick a photo is taken from */
extern void *skies_texture_list; /* texture_data.h: the texture list the draw in hand selected */
/* src/formats/texture_images.cpp: a GX image as rows of RGBA, to be freed; NULL when it can't be read. */
extern uint8_t *skies_gx_rgba(unsigned int format, unsigned int width, unsigned int height, const void *data, size_t size,
                              const void *palette, size_t palette_entries, unsigned int palette_format);

enum {
    DETAIL_MAX = 12,
    CORNERS_MAX = 256,     /* of a model that is taken; the rock fields' have 6 to 20 */
    TRIANGLES_MAX = 256,
    LEVELS = 3,            /* of detail: near, middle, far */
    CHUNK_MAX = 9000,      /* vertices in one vertex chunk: its size is 16 bits of words, 7 to a vertex */
    VERTICES_MAX = 28000,  /* of a model made here, */
    INDEX_MAX = VERTICES_MAX + 0x1000, /* and with its own; most drawers read a corner's number as a signed halfword */
    SHEET_MAX = 64000,     /* of a sheet's pebbles, whose drawer (strips_direct_normal_stream_uv_colour_28) reads it as unsigned */
    SENT_MAX = 32000,      /* corners in a strip, whose length is a signed halfword */
    CHIPS_MAX = 32,
    KNOWN_MAX = 4096,      /* a power of two */
    MADE_BYTES_MAX = 64 << 20,
    /* Vertices sent in a tick. aurora has 8 MB for a picture's (5 without the fork) and stops the
     * game past it; one of these takes up to 34 bytes. A photo's tick draws everything twice (docs/rocks.md). */
    BUDGET = 160000,       /* past it every stone is drawn as a far one */
    BUDGET_PHOTO = 90000,
    BUDGET_MORE = 30000,   /* and past this much more as the game's own */
};

typedef struct Look {
    int detail;   /* rows a boulder's triangle is split into */
    int pebble;   /* and one of a small rock's icosahedron */
    float round;  /* 0 the flat triangle, 1 the whole way to the curve */
    int chips;    /* planes that cut the stone */
    float depth;  /* how deep they cut, as a share of the stone's reach that way */
    float rough;  /* the noise's height, as a share of the stone's radius */
    int cards;    /* small rocks too */
    int painted;  /* keep the sheets' painted pebbles, in place of a solid one for each */
    int pebbles;  /* solid ones mixed into each painted sheet that is kept */
    float strewn; /* how far to either side of the sheet, in the game's units */
    int fine;     /* the sheets' pictures made again, larger and with grain */
    int stones;   /* GPU stones in place of each sheet */
    float least, most; /* and how large, in the game's units */
    int grit;     /* and small ones among them, up to twice `least` */
    int thick;    /* and more, there only round the ship, for it to break through */
    float hole, heal; /* how wide a way the ship clears through them, and the seconds until it is closed */
} Look;
static const Look plain = {9, 4, 0.6f, 16, 0.38f, 0.055f, 1, 0, 120, 90.0f, 1, 400, 1.2f, 18.0f, 900, 4000, 50.0f, 5.0f};
static Look look;

typedef struct Vec {
    float x, y, z;
} Vec;
typedef struct Corner {
    Vec at, normal;
} Corner;
/* A pebble's colours: where it faces the light least, half, most, and no brighter than. */
typedef struct Paint {
    float shade[4][3];
} Paint;

/* One pebble painted in a picture: its middle, its half length and half width there as steps in u and
 * v, its colours, and in texels from its middle how far a straight edge laid against it lies at each
 * eighth of a turn, and how far its own texels go at each sixteenth. */
enum { PATCHES_MAX = 1024, SIDES = 8, RIMS = 16 };
typedef struct Patch {
    float u, v, length[2], width[2];
    Paint paint;
    float side[SIDES], rim[RIMS];
} Patch;
typedef struct Picture {
    uint64_t hash;
    int width, height; /* in texels */
    const void *data;  /* where the game has it */
    size_t size;
    uint8_t *rgba;     /* read, while `fine` is being made */
    uint8_t *fine;     /* the same picture FINER times as large, with the stone's grain, and its smaller levels */
    int rows;          /* how many of its rows are made; more than there are once it can be shown */
    int count, wraps; /* wraps: bits 0 and 1, u and v go on past its edges; 2 and 3, mirrored */
    struct Picture *next;
    Patch patch[];
} Picture;
static Picture *pictures;

typedef struct Triangle {
    int corner[3];
    float u[3], v[3];
    const Picture *picture; /* of a sheet's: what is painted on it, NULL when that isn't known */
    int chunk;              /* and which of its strip chunks it is from */
} Triangle;

/* What was made of one model at one level of detail: a vertex list and a strip list the drawers walk
 * as the model's own. */
typedef struct Lists {
    int tried;
    void *vertices, *strips; /* NULL: the model is left as it is */
    int sent;                /* vertices its strips send */
} Lists;

typedef struct Made {
    uint64_t hash; /* of the model's own lists and the seed */
    Lists level[LEVELS];
    int sheet_tried;
    struct Sheet *sheet; /* a pebble sheet's, in cells */
    int stones_tried, stone_count;
    SkiesFineRock *stones; /* the GPU stones in its place */
    SkiesFineSheet spread; /* and where they stand */
    struct Made *next;
} Made;

typedef struct Known {
    const NjChunkModel *model;
    uint32_t seed; /* where the model hangs in its tree, so copies of one card differ */
    int kind, level;
    Made *made;
    int told, other, what; /* is_other: whether it has been told, whether it is neither rock nor ice, and which (SKIES_ROCK_) */
    int stone_made;        /* 1: `stone` is the GPU stone in its place; -1: it has none; 0: not looked at yet */
    SkiesFineRock stone;
} Known;

static Known known[KNOWN_MAX];
static uint32_t known_count;
static Made *made_list;
static size_t made_bytes;

/* The drawers' own vertex buffer holds what the console's models need; these are larger. */
static float transformed[SHEET_MAX * 7];

/* GXInitTexObj, GXInitTexObjLOD and GXLoadTexObj on a texture object of the game's (src/sdk/gx_objects.c). */
extern void fn_8024FDD0(void *object, void *image, int width, int height, int format, int wrap_s, int wrap_t, int mipmap);
extern void fn_8025008C(void *object, int min_filter, int mag_filter, float min_lod, float max_lod, float lod_bias, int bias_clamp,
                        int edge_lod, int max_aniso);
extern void fn_802504A4(void *object, unsigned int map);

static Vec add(Vec a, Vec b) { return (Vec){a.x + b.x, a.y + b.y, a.z + b.z}; }
static Vec sub(Vec a, Vec b) { return (Vec){a.x - b.x, a.y - b.y, a.z - b.z}; }
static Vec scale(Vec a, float s) { return (Vec){a.x * s, a.y * s, a.z * s}; }
static float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec cross(Vec a, Vec b) {
    return (Vec){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
static Vec unit(Vec a) {
    float length = sqrtf(dot(a, a));
    return length > 1e-9f ? scale(a, 1.0f / length) : (Vec){0.0f, 1.0f, 0.0f};
}

static uint32_t mix(uint32_t h) {
    h ^= h >> 16;
    h *= 0x7FEB352Du;
    h ^= h >> 15;
    h *= 0x846CA68Bu;
    return h ^ h >> 16;
}
static float chance(uint32_t *state) { /* 0 to 1; the game's own random chain is never drawn from */
    *state += 0x9E3779B9u;
    return (float)(mix(*state) >> 8) / 16777216.0f;
}

static float lattice(int x, int y, int z, uint32_t seed) {
    return (float)(mix((uint32_t)x * 0x8DA6B343u ^ (uint32_t)y * 0xD8163841u ^ (uint32_t)z * 0xCB1AB31Fu ^ seed) >> 8) /
               8388608.0f - 1.0f;
}

/* Value noise, -1 to 1. */
static float noise(Vec p, uint32_t seed) {
    const float fx = floorf(p.x), fy = floorf(p.y), fz = floorf(p.z);
    const int x = (int)fx, y = (int)fy, z = (int)fz;
    float tx = p.x - fx, ty = p.y - fy, tz = p.z - fz;
    float plane[2];
    tx = tx * tx * (3.0f - 2.0f * tx);
    ty = ty * ty * (3.0f - 2.0f * ty);
    tz = tz * tz * (3.0f - 2.0f * tz);
    for (int k = 0; k < 2; k++) {
        float a = lattice(x, y, z + k, seed), b = lattice(x + 1, y, z + k, seed);
        float c = lattice(x, y + 1, z + k, seed), d = lattice(x + 1, y + 1, z + k, seed);
        a += (b - a) * tx;
        c += (d - c) * tx;
        plane[k] = a + (c - a) * ty;
    }
    return plane[0] + (plane[1] - plane[0]) * tz;
}

/* The planes that chip a stone, and its size. */
typedef struct Cuts {
    Vec centre;
    float radius;
    int count;
    Vec normal[CHIPS_MAX];
    float reach[CHIPS_MAX];
    uint32_t seed;
} Cuts;

static void make_cuts(Cuts *cuts, const Corner *corners, int count, uint32_t seed) {
    uint32_t state = seed;
    Vec low = corners[0].at, high = corners[0].at;
    for (int i = 1; i < count; i++) {
        const Vec p = corners[i].at;
        low = (Vec){fminf(low.x, p.x), fminf(low.y, p.y), fminf(low.z, p.z)};
        high = (Vec){fmaxf(high.x, p.x), fmaxf(high.y, p.y), fmaxf(high.z, p.z)};
    }
    cuts->centre = scale(add(low, high), 0.5f);
    cuts->radius = 0.0f;
    for (int i = 0; i < count; i++) {
        const Vec from = sub(corners[i].at, cuts->centre);
        cuts->radius = fmaxf(cuts->radius, sqrtf(dot(from, from)));
    }
    cuts->seed = seed;
    cuts->count = look.chips;
    for (int k = 0; k < cuts->count; k++) {
        const float y = chance(&state) * 2.0f - 1.0f;
        const float turn = chance(&state) * 6.2831853f, flat = sqrtf(1.0f - y * y);
        const float deep = chance(&state);
        float reach = 0.0f;
        cuts->normal[k] = (Vec){flat * cosf(turn), y, flat * sinf(turn)};
        for (int i = 0; i < count; i++) {
            reach = fmaxf(reach, dot(sub(corners[i].at, cuts->centre), cuts->normal[k]));
        }
        cuts->reach[k] = reach * (1.0f - look.depth * deep);
    }
}

/* Where a point of the rounded stone ends up: cut back to the nearest plane along its line to the
 * centre, then moved along that line by noise. */
static Vec chip(const Cuts *cuts, Vec at) {
    Vec from = sub(at, cuts->centre);
    float keep = 1.0f;
    for (int k = 0; k < cuts->count; k++) {
        const float out = dot(from, cuts->normal[k]);
        if (out * keep > cuts->reach[k]) {
            keep = cuts->reach[k] / out;
        }
    }
    from = scale(from, keep);
    {
        const Vec p = scale(from, 1.0f / cuts->radius);
        const float lumps = noise(scale(p, 2.6f), cuts->seed ^ 0x51u);
        const float ridges = 1.0f - 2.0f * fabsf(noise(scale(p, 5.3f), cuts->seed ^ 0xA7u));
        const float grit = noise(scale(p, 12.0f), cuts->seed ^ 0xF3u);
        from = scale(from, 1.0f + look.rough * (0.9f * lumps + 0.6f * ridges + 0.35f * grit - 0.5f));
    }
    return add(cuts->centre, from);
}

/* A strip's picture coordinates are read by the GPU, not the drawers, so they stay big-endian, as on
 * the disc (src/formats/model_data.c); its lengths and indices are the host's. */
static int16_t swapped(int16_t value) {
    const uint16_t word = (uint16_t)value;
    return (int16_t)(uint16_t)(word >> 8 | word << 8);
}
static int16_t coordinate(float value) { return swapped((int16_t)lrintf(fminf(fmaxf(value * 1024.0f, -32768.0f), 32767.0f))); }

/* The model being made. One at a time: the game draws from one thread. */
static struct {
    Vec at[VERTICES_MAX], normal[VERTICES_MAX], toward[VERTICES_MAX]; /* toward: the original's normal there */
    float u[VERTICES_MAX], v[VERTICES_MAX];
    uint32_t colour[VERTICES_MAX]; /* a pebble's, red in the high byte */
    int edge[VERTICES_MAX]; /* those on a triangle's edge, which another may share */
    int count, edges;
    int first; /* the index the drawers know vertex 0 by */
    int16_t strip[VERTICES_MAX * 3 * 3];
    int strip_count;
    struct Card *card; /* a cell's, turned to the camera at each draw */
    int cards;
} build;

static void strip_vertex(int index) {
    int16_t *to = build.strip + build.strip_count * 3;
    to[0] = (int16_t)(build.first + index);
    to[1] = coordinate(build.u[index]);
    to[2] = coordinate(build.v[index]);
    build.strip_count++;
}

/* Adds one small triangle's normal, as long as its area, to its corners'. */
static void face(int a, int b, int c) {
    const Vec normal = cross(sub(build.at[b], build.at[a]), sub(build.at[c], build.at[a]));
    build.normal[a] = add(build.normal[a], normal);
    build.normal[b] = add(build.normal[b], normal);
    build.normal[c] = add(build.normal[c], normal);
}

/* A card's picture wrapped over one half of its stone. */
typedef struct Wrap {
    const Triangle *triangles; /* the card */
    int count;
    const Corner *corners;
    Vec centre, front;         /* its middle, and the way it faces */
    float u, v;                /* the picture there */
    Vec along, up;             /* how u and v grow across it */
    int back;                  /* the half behind it */
} Wrap;

/* How far the card reaches from its middle, this way across it. */
static float card_reach(const Wrap *wrap, Vec way) {
    const Vec side = cross(wrap->front, way);
    float reach = 0.0f;
    for (int i = 0; i < wrap->count * 3; i++) {
        const Triangle *t = &wrap->triangles[i / 3];
        const Vec a = sub(wrap->corners[t->corner[i % 3]].at, wrap->centre), b = sub(wrap->corners[t->corner[(i + 1) % 3]].at, wrap->centre);
        const float over_a = dot(a, side), over_b = dot(b, side);
        if ((over_a < 0.0f) != (over_b < 0.0f)) {
            reach = fmaxf(reach, dot(add(a, scale(sub(b, a), over_a / (over_a - over_b))), way));
        }
    }
    return reach;
}

/* The picture at a point of the stone: as far from the picture's middle as the point's angle is from
 * the card's front, so that the sides have as much of it as the front. (Laid on straight from the
 * front it ran into stripes there, like wood.) A half's faces reach 30 degrees past its rim. */
static void wrap_picture(const Wrap *wrap, Vec at, float *u, float *v) {
    const Vec from = unit(sub(at, wrap->centre));
    const float ahead = dot(from, wrap->front), away = acosf(fminf(fmaxf(wrap->back ? -ahead : ahead, -1.0f), 1.0f));
    Vec across = sub(from, scale(wrap->front, ahead));
    if (dot(across, across) > 1e-8f) {
        across = unit(across);
        /* Short of the card's rim, where its picture may be cut out. */
        across = scale(across, 0.88f * card_reach(wrap, across) * fminf(away / 2.0944f, 1.0f));
    }
    *u = fminf(fmaxf(wrap->u + dot(wrap->along, across), 0.0f), 1.0f);
    *v = fminf(fmaxf(wrap->v + dot(wrap->up, across), 0.0f), 1.0f);
}

/* Splits one triangle into `rows` rows and adds them to the strip, wound as the triangle is. Its
 * picture is its corners' u and v, or wrapped. */
static void split(const Cuts *cuts, const Corner *const *corner, const float *u, const float *v, const Wrap *wrap, int rows,
                  float round) {
    int here = build.count;
    for (int i = 0; i <= rows; i++) {
        for (int j = 0; j <= rows - i; j++) {
            const float share[3] = {(float)(rows - i - j) / (float)rows, (float)j / (float)rows, (float)i / (float)rows};
            const int index = build.count++;
            Vec flat = {0.0f, 0.0f, 0.0f}, curve = {0.0f, 0.0f, 0.0f}, toward = {0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; k++) {
                flat = add(flat, scale(corner[k]->at, share[k]));
                toward = add(toward, scale(corner[k]->normal, share[k]));
            }
            for (int k = 0; k < 3; k++) { /* onto each corner's own plane (Phong tessellation) */
                const float above = dot(sub(flat, corner[k]->at), corner[k]->normal);
                curve = add(curve, scale(sub(flat, scale(corner[k]->normal, above)), share[k]));
            }
            build.at[index] = chip(cuts, add(flat, scale(sub(curve, flat), round)));
            build.toward[index] = toward;
            build.normal[index] = (Vec){0.0f, 0.0f, 0.0f};
            if (wrap != NULL) {
                wrap_picture(wrap, build.at[index], &build.u[index], &build.v[index]);
            } else {
                build.u[index] = share[0] * u[0] + share[1] * u[1] + share[2] * u[2];
                build.v[index] = share[0] * v[0] + share[1] * v[1] + share[2] * v[2];
            }
            if (i == 0 || j == 0 || i + j == rows) {
                build.edge[build.edges++] = index;
            }
        }
    }
    for (int i = 0; i < rows; i++) {
        const int wide = rows - i, next = here + wide + 1;
        /* The row is a strip here, next, here + 1...; its first triangle is wound backwards, so it
         * starts at an odd place, after triangles without area that join it to the last row. */
        if (build.strip_count != 0) {
            strip_vertex((uint16_t)build.strip[(build.strip_count - 1) * 3] - build.first);
        }
        strip_vertex(here);
        if ((build.strip_count & 1) == 0) {
            strip_vertex(here);
        }
        for (int j = 0; j < wide; j++) {
            strip_vertex(here + j);
            strip_vertex(next + j);
            face(here + j, here + j + 1, next + j);
            if (j + 1 < wide) {
                face(next + j, here + j + 1, next + j + 1);
            }
        }
        strip_vertex(here + wide);
        here = next;
    }
}

/* Two triangles' copies of a point on the edge they share: one place, and one normal, so that the
 * light runs across the edge. Then every normal to unit length, facing the way the original's do. */
static void join(float radius) {
    static int same[VERTICES_MAX];
    const float near = radius * 1e-3f * radius * 1e-3f;
    float agree = 0.0f;
    for (int i = 0; i < build.edges; i++) {
        const int a = build.edge[i];
        same[i] = a;
        for (int j = 0; j < i; j++) {
            const int b = build.edge[j];
            const Vec apart = sub(build.at[a], build.at[b]);
            if (same[j] == b && dot(apart, apart) < near) {
                same[i] = b;
                build.at[a] = build.at[b];
                build.normal[b] = add(build.normal[b], build.normal[a]);
                break;
            }
        }
    }
    for (int i = 0; i < build.edges; i++) {
        build.normal[build.edge[i]] = build.normal[same[i]];
    }
    for (int i = 0; i < build.count; i++) {
        agree += dot(build.normal[i], build.toward[i]);
    }
    for (int i = 0; i < build.count; i++) {
        build.normal[i] = unit(scale(build.normal[i], agree < 0.0f ? -1.0f : 1.0f));
    }
}

/* The corners a model's triangles meet at: one for each place, with the normals there averaged. */
static int weld_corners(const float *vertices, int words, int count, Corner *corners, int *corner_of) {
    int made = 0;
    float size = 0.0f;
    for (int i = 0; i < count; i++) {
        for (int k = 0; k < 3; k++) {
            size = fmaxf(size, fabsf(vertices[i * words + k] - vertices[k]));
        }
    }
    for (int i = 0; i < count; i++) {
        const float *from = vertices + i * words;
        const Vec at = {from[0], from[1], from[2]}, normal = {from[3], from[4], from[5]};
        int c = 0;
        for (; c < made; c++) {
            const Vec apart = sub(corners[c].at, at);
            if (dot(apart, apart) <= size * size * 1e-6f) {
                break;
            }
        }
        if (c == made) {
            corners[made++] = (Corner){at, {0.0f, 0.0f, 0.0f}};
        }
        corners[c].normal = add(corners[c].normal, normal);
        corner_of[i] = c;
    }
    for (int c = 0; c < made; c++) {
        corners[c].normal = unit(corners[c].normal);
    }
    return made;
}

/* The triangles of a strip chunk, all wound as the strips draw them; -1 when they are not taken. */
static int read_strips(const int16_t *at, int op, int first, int count, const int *corner_of, Triangle *to, int room) {
    const float unit_uv = op == 0x41 ? 1.0f / 256.0f : 1.0f / 1024.0f;
    const int step = 3 + ((at[1] >> 14) & 3);
    int strips = at[1] & 0x3FFF, made = 0;
    const int16_t *const end = at + *(const uint16_t *)at + 1;
    for (at += 2; strips > 0; strips--) {
        const int backwards = *at < 0;
        const int length = backwards ? -*at : *at;
        const int16_t *const v = at + 1;
        at += 1 + length * step;
        if (at > end) {
            return -1;
        }
        for (int i = 0; i + 2 < length; i++) {
            const int turned = (i & 1) ^ backwards;
            const int order[3] = {i + turned, i + 1 - turned, i + 2};
            Triangle t = {0};
            for (int k = 0; k < 3; k++) {
                const int16_t *from = v + order[k] * step;
                const int index = (uint16_t)from[0] - first;
                if (index < 0 || index >= count) {
                    return -1;
                }
                t.corner[k] = corner_of[index];
                t.u[k] = (float)swapped(from[1]) * unit_uv;
                t.v[k] = (float)swapped(from[2]) * unit_uv;
            }
            if (t.corner[0] == t.corner[1] || t.corner[1] == t.corner[2] || t.corner[2] == t.corner[0]) {
                continue;
            }
            if (made == room) {
                return -1;
            }
            to[made++] = t;
        }
    }
    return made;
}

/* Rows for a level of detail, from those of the nearest. */
static int at_level(int rows, int level) {
    const int left = level == 0 ? rows : (rows + 2) / (level + 1);
    return left > 0 ? left : 1;
}

static int points_in(int rows) { return (rows + 1) * (rows + 2) / 2; }

/* A boulder: its own triangles, split. */
static void make_boulder(const Triangle *triangles, int count, const Corner *corners, const Cuts *cuts, int rows) {
    for (int i = 0; i < count; i++) {
        const Triangle *t = &triangles[i];
        const Corner *corner[3] = {&corners[t->corner[0]], &corners[t->corner[1]], &corners[t->corner[2]]};
        split(cuts, corner, t->u, t->v, NULL, rows, look.round);
    }
}

/* An icosahedron: its corners and its faces, wound outward. */
static const signed char ball_corner[12][3] = {{-1, 2, 0}, {1, 2, 0}, {-1, -2, 0}, {1, -2, 0}, {0, -1, 2}, {0, 1, 2},
                                               {0, -1, -2}, {0, 1, -2}, {2, 0, -1}, {2, 0, 1}, {-2, 0, -1}, {-2, 0, 1}};
static const uint8_t ball_face[20][3] = {{0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4},
                                             {11, 10, 2}, {10, 7, 6}, {7, 1, 8}, {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8},
                                             {3, 8, 9}, {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};

static Vec ball_way(int i) {
    float across[3];
    for (int k = 0; k < 3; k++) {
        const int c = ball_corner[i][k];
        across[k] = c == 2 || c == -2 ? (float)c * 0.8090170f : (float)c; /* 2 stands for the golden ratio */
    }
    return unit((Vec){across[0], across[1], across[2]});
}

/* A small rock: an icosahedron the size of its card, with the card's picture wrapped over its front
 * and, mirrored, its back. */
static void make_stone(const Triangle *triangles, int count, const Corner *corners, uint32_t seed, Cuts *cuts, int rows) {
    uint32_t state = seed ^ 0x57A7Eu;
    Corner stone[12];
    float wide[3], best = 0.0f;
    const Vec centre = cuts->centre;
    Wrap wrap = {triangles, count, corners, centre, {0, 0, 1}, 0.5f, 0.5f, {0, 0, 0}, {0, 0, 0}, 0};
    int largest = 0;
    for (int i = 0; i < count; i++) {
        const Triangle *t = &triangles[i];
        const Vec n = cross(sub(corners[t->corner[1]].at, corners[t->corner[0]].at), sub(corners[t->corner[2]].at, corners[t->corner[0]].at));
        if (dot(n, n) > best) {
            best = dot(n, n);
            largest = i;
        }
    }
    {
        /* u and v as they grow across the card: the gradient on its largest triangle. */
        const Triangle *t = &triangles[largest];
        const Vec a = corners[t->corner[0]].at, b = sub(corners[t->corner[1]].at, a), c = sub(corners[t->corner[2]].at, a);
        const Vec n = cross(b, c);
        const Vec by_b = scale(cross(c, n), 1.0f / dot(n, n)), by_c = scale(cross(n, b), 1.0f / dot(n, n));
        wrap.front = unit(n);
        wrap.along = add(scale(by_b, t->u[1] - t->u[0]), scale(by_c, t->u[2] - t->u[0]));
        wrap.up = add(scale(by_b, t->v[1] - t->v[0]), scale(by_c, t->v[2] - t->v[0]));
        wrap.u = t->u[0] + dot(wrap.along, sub(centre, a));
        wrap.v = t->v[0] + dot(wrap.up, sub(centre, a));
    }
    for (int k = 0; k < 3; k++) {
        wide[k] = 0.68f + 0.3f * chance(&state);
    }
    for (int i = 0; i < 12; i++) {
        const Vec out = ball_way(i);
        const Vec from = {out.x * wide[0], out.y * wide[1], out.z * wide[2]};
        stone[i].at = add(centre, scale(from, cuts->radius));
        stone[i].normal = unit((Vec){out.x / wide[0], out.y / wide[1], out.z / wide[2]});
    }
    make_cuts(cuts, stone, 12, seed);
    cuts->centre = centre;
    for (int i = 0; i < 20; i++) {
        const Corner *corner[3] = {&stone[ball_face[i][0]], &stone[ball_face[i][1]], &stone[ball_face[i][2]]};
        const Vec middle = add(add(corner[0]->at, corner[1]->at), corner[2]->at);
        wrap.back = dot(sub(scale(middle, 1.0f / 3.0f), centre), wrap.front) < 0.0f;
        split(cuts, corner, NULL, NULL, &wrap, rows, 1.0f);
    }
}

enum { STRIP_MAX = 320 * 6 };

/* The solids a pebble is made from, by how near it is and how large: corners, and faces wound outward. */
static const signed char four_corner[4][3] = {{1, 1, 1}, {1, -1, -1}, {-1, 1, -1}, {-1, -1, 1}};
static const uint8_t four_face[4][3] = {{0, 1, 2}, {0, 3, 1}, {0, 2, 3}, {1, 3, 2}};
static const signed char eight_corner[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
static const uint8_t eight_face[8][3] = {{0, 2, 4}, {2, 1, 4}, {1, 3, 4}, {3, 0, 4}, {2, 0, 5}, {1, 2, 5}, {3, 1, 5}, {0, 3, 5}};

typedef struct Solid {
    int corners, faces;
    const uint8_t (*face)[3];
    uint8_t strip[STRIP_MAX]; /* the order one strip visits the corners in; found once */
    int length;
} Solid;
static uint8_t fine_face[80][3], finest_face[320][3]; /* the icosahedron with each face split in four, and in sixteen */
static Vec fine_corner[162]; /* of both */
static Solid solids[5] = {
    {4, 4, four_face, {0}, 0}, {6, 8, eight_face, {0}, 0}, {12, 20, ball_face, {0}, 0}, {42, 80, fine_face, {0}, 0},
    {162, 320, finest_face, {0}, 0}};

/* Splits each face in four, with a new corner in the middle of each edge. */
static int split_faces(const uint8_t (*face_of)[3], int faces, uint8_t (*to)[3], int corners) {
    static uint8_t middle_of[42][42];
    memset(middle_of, 0, sizeof(middle_of));
    for (int f = 0; f < faces; f++) {
        const uint8_t *const c = face_of[f];
        int m[3];
        for (int k = 0; k < 3; k++) {
            const int a = c[k] < c[(k + 1) % 3] ? c[k] : c[(k + 1) % 3], b = c[k] + c[(k + 1) % 3] - a;
            if (middle_of[a][b] == 0) {
                fine_corner[corners] = unit(add(fine_corner[a], fine_corner[b]));
                middle_of[a][b] = (uint8_t)corners++;
            }
            m[k] = middle_of[a][b];
        }
        for (int k = 0; k < 3; k++) {
            to[f * 4 + k][0] = c[k];
            to[f * 4 + k][1] = (uint8_t)m[k];
            to[f * 4 + k][2] = (uint8_t)m[(k + 2) % 3];
            to[f * 4 + 3][k] = (uint8_t)m[k];
        }
    }
    return corners;
}

static void make_fine(void) {
    for (int i = 0; i < 12; i++) {
        fine_corner[i] = ball_way(i);
    }
    split_faces((const uint8_t(*)[3])fine_face, 80, finest_face, split_faces(ball_face, 20, fine_face, 12));
}

static Vec solid_way(int solid, int i) {
    if (solid >= 2) {
        return solid >= 3 ? fine_corner[i] : ball_way(i);
    }
    {
        const signed char *c = solid == 0 ? four_corner[i] : eight_corner[i];
        return unit((Vec){(float)c[0], (float)c[1], (float)c[2]});
    }
}

/* One strip over a solid from a face and a corner of it, by going on to the neighbouring triangle
 * while there is one, and past triangles without area to the next one left when there isn't. */
static int walk_solid(const Solid *solid, int start, int turn, uint8_t *strip) {
    int used[320] = {0}, length = 0;
    for (int begun = 0; begun < solid->faces; turn = 0) {
        while (used[start]) {
            start = (start + 1) % solid->faces;
        }
        if (length != 0) {
            strip[length] = strip[length - 1];
            length++;
            strip[length++] = solid->face[start][0];
            if ((length & 1) != 0) {
                strip[length++] = solid->face[start][0];
            }
        }
        for (int k = 0; k < 3; k++) {
            strip[length++] = solid->face[start][(k + turn) % 3];
        }
        used[start] = 1;
        begun++;
        for (int more = 1; more;) {
            const int a = strip[length - 2], b = strip[length - 1];
            /* The next triangle is (a, b, c) at an even place and (b, a, c) at an odd one. */
            const int from = (length & 1) != 0 ? b : a, to = (length & 1) != 0 ? a : b;
            more = 0;
            for (int f = 0; f < solid->faces && !more; f++) {
                for (int k = 0; k < 3 && !used[f]; k++) {
                    if (solid->face[f][k] == from && solid->face[f][(k + 1) % 3] == to) {
                        strip[length++] = solid->face[f][(k + 2) % 3];
                        used[f] = 1;
                        begun++;
                        more = 1;
                    }
                }
            }
        }
    }
    return length;
}

static const Solid *solid_of(int which) {
    Solid *solid = &solids[which];
    if (solid->length == 0) {
        if (which >= 3) {
            make_fine();
        }
        /* The best of a few starts will do for the largest. */
        for (int start = 0; start < (which == 4 ? 12 : solid->faces * 3); start++) {
            uint8_t strip[STRIP_MAX];
            const int length = walk_solid(solid, start / 3, start % 3, strip);
            if (solid->length == 0 || length < solid->length) {
                memcpy(solid->strip, strip, (size_t)length);
                solid->length = length;
            }
        }
    }
    return solid;
}

/* A pebble's colour where it faces this way: cream above and brown below, as the sheets have them
 * painted. It shows as it is: the combiner for strips without a picture doubles it, and the sheet's
 * task lights it with an ambient light that is a half (light_bank1_set_ambient's 128 for 1.0). */
static const Paint plain_paint = {{{82.0f, 56.0f, 33.0f}, {164.0f, 134.0f, 91.0f}, {208.0f, 188.0f, 146.0f}, {226.0f, 212.0f, 164.0f}}};
static uint32_t pebble_colour(const Paint *paint, Vec normal, float tint) {
    float lit = fminf(fmaxf(0.5f + 0.62f * dot(normal, (Vec){-0.41f, 0.84f, 0.36f}), 0.0f), 1.0f);
    uint32_t colour = 0;
    lit = lit * lit * (3.0f - 2.0f * lit) * 2.0f;
    for (int k = 0; k < 3; k++) {
        const int half = lit >= 1.0f;
        const float from = paint->shade[half][k], shade = from + (paint->shade[half + 1][k] - from) * (lit - (float)half);
        colour = colour << 8 | (uint32_t)fminf(fmaxf(shade * tint, 0.0f), paint->shade[3][k]);
    }
    return colour << 8 | 0xFF;
}

/* One pebble's strip after the last one's, past triangles without area. */
static void pebble_strip(int first, const uint8_t *corner, int count) {
    if (build.strip_count != 0) {
        build.strip[build.strip_count] = build.strip[build.strip_count - 1];
        build.strip_count++;
        build.strip[build.strip_count++] = (int16_t)(build.first + first + corner[0]);
        if ((build.strip_count & 1) != 0) {
            build.strip[build.strip_count++] = (int16_t)(build.first + first + corner[0]);
        }
    }
    for (int k = 0; k < count; k++) {
        build.strip[build.strip_count++] = (int16_t)(build.first + first + corner[k]);
    }
}

/* The corners from `first` on of a solid of 8, 20 or 80 faces, made into the 8 or 20 facets of a
 * broken stone: each its own three or six corners and one colour, since light that runs from corner
 * to corner looks polished. */
static void facets(int first, const Paint *paint, Vec lit, float tint, int pebble, uint32_t seed) {
    /* A facet's corners a, b, c and the middles ab, bc, ca, as one strip over its four triangles. */
    static const uint8_t strip[10] = {0, 3, 5, 4, 2, 2, 3, 3, 4, 1}, strip_three[3] = {0, 1, 2};
    const int corners = build.count - first, each = corners == 42 ? 6 : 3, faces = corners == 6 ? 8 : 20;
    Vec at[42];
    memcpy(at, build.at + first, (size_t)corners * sizeof(at[0]));
    build.count = first;
    for (int f = 0; f < faces; f++) {
        const uint8_t *const face_of = corners == 6 ? eight_face[f] : ball_face[f], *const middle = fine_face[f * 4 + 3];
        const int corner[6] = {face_of[0], face_of[1], face_of[2], middle[0], middle[1], middle[2]};
        const int here = build.count;
        const Vec way = unit(cross(sub(at[corner[1]], at[corner[0]]), sub(at[corner[2]], at[corner[0]])));
        const float grain = tint * (1.0f + 0.24f * lattice(f, pebble, 11, seed)), speck = each == 6 ? 0.2f : 0.1f;
        for (int k = 0; k < each; k++) {
            Vec here_way = way;
            if (each == 6 && k < 3) { /* the small face at this corner, for a dent to show */
                const Vec a = at[corner[k]];
                here_way = unit(add(way, scale(unit(cross(sub(at[corner[3 + k]], a), sub(at[corner[3 + (k + 2) % 3]], a))), 2.0f)));
            }
            build.at[build.count] = at[corner[k]];
            build.normal[build.count] = lit;
            build.colour[build.count++] = pebble_colour(paint, here_way, grain * (1.0f + speck * lattice(corner[k], pebble, 7, seed)));
        }
        pebble_strip(here, each == 6 ? strip : strip_three, each == 6 ? 10 : 3);
    }
}

/* One solid pebble: a ball chipped by a few planes. It has a colour at each corner and no picture, so
 * its strip is corner numbers alone. */
typedef struct Pebble {
    Vec at, axis[3];    /* its middle, and its half length each way */
    Vec lit;            /* The light falls on it as on the sheet, whose painted ones it stands among: their
                         * light and shade is in the colours, and a normal of its own had the sun light its top twice. */
    const Paint *paint;
    float tint;
    int which, broken;  /* the solid it is made from, and whether that has facets of one colour each */
    int number;
} Pebble;

/* Any three directions at right angles, wound as the axes are. */
static void turn_any(uint32_t *state, Vec *way) {
    way[0] = unit((Vec){chance(state) - 0.5f, chance(state) - 0.5f, chance(state) - 0.5f});
    way[1] = unit(cross(way[0], fabsf(way[0].y) < 0.8f ? (Vec){0.0f, 1.0f, 0.0f} : (Vec){1.0f, 0.0f, 0.0f}));
    way[2] = cross(way[0], way[1]);
}

static void make_pebble(const Pebble *pebble, uint32_t seed, uint32_t *state) {
    enum { PLANES = 6 };
    const Solid *const solid = solid_of(pebble->which);
    const int first = build.count;
    const uint32_t grain = seed + (uint32_t)pebble->number * 0x9E3779B9u;
    /* How far out the corners are for the solid to cover as much of the view as a ball does. */
    static const float full[4] = {1.56f, 1.3f, 1.24f, 1.16f};
    const int planes = pebble->which >= 2 ? PLANES : 0; /* a cut leaves little of a plain one */
    float reach[PLANES];
    Vec plane[PLANES], outward[3], turned[3];
    for (int k = 0; k < PLANES; k++) {
        plane[k] = unit((Vec){chance(state) - 0.5f, chance(state) - 0.5f, chance(state) - 0.5f});
        reach[k] = 0.7f + 0.3f * chance(state);
    }
    turn_any(state, turned); /* its corners any way, or all would lie along the sheet as kites do */
    for (int k = 0; k < 3; k++) {
        outward[k] = unit(pebble->axis[k]);
    }
    for (int c = 0; c < solid->corners; c++) {
        const Vec from = solid_way(pebble->which, c);
        const Vec way = add(scale(turned[0], from.x), add(scale(turned[1], from.y), scale(turned[2], from.z)));
        const int index = build.count++;
        int flat = -1; /* the plane that cuts it here */
        float far = full[pebble->which];
        for (int k = 0; k < planes; k++) {
            const float over = dot(way, plane[k]);
            if (over * far > reach[k]) {
                far = reach[k] / over;
                flat = k;
            }
        }
        far *= 1.0f + 0.2f * noise(scale(way, 2.3f), grain) + 0.14f * noise(scale(way, 5.7f), grain ^ 0xB5u);
        build.at[index] = add(pebble->at, add(scale(pebble->axis[0], way.x * far),
                                              add(scale(pebble->axis[1], way.y * far), scale(pebble->axis[2], way.z * far))));
        build.normal[index] = (Vec){0.0f, 0.0f, 0.0f};
        build.toward[index] = flat < 0 ? (Vec){0.0f, 0.0f, 0.0f}
                                       : add(scale(outward[0], plane[flat].x), add(scale(outward[1], plane[flat].y), scale(outward[2], plane[flat].z)));
    }
    if (pebble->broken) {
        facets(first, pebble->paint, pebble->lit, pebble->tint, pebble->number, seed);
        return;
    }
    for (int f = 0; f < solid->faces; f++) {
        face(first + solid->face[f][0], first + solid->face[f][1], first + solid->face[f][2]);
    }
    for (int c = first; c < build.count; c++) {
        build.normal[c] = unit(build.normal[c]);
        /* One shade for each flat that was cut, so that it looks broken and not polished, and grain.
         * Each face of a plain solid is a mean of few corners, so theirs lie further apart. */
        const Vec way = unit(add(build.normal[c], scale(build.toward[c], 1.2f)));
        build.colour[c] = pebble_colour(pebble->paint, scale(way, pebble->which == 0 ? 1.6f : pebble->which == 1 ? 1.25f : 1.0f),
                                        pebble->tint * (1.0f + 0.3f * lattice(c - first, pebble->number, 7, seed)));
        build.normal[c] = pebble->lit;
    }
    pebble_strip(first, solid->strip, solid->length);
}

/* About what a pebble adds to the strip. */
static int cost_of(int which) { return which == 3 ? 260 : which == 2 ? 120 : which == 1 ? 48 : 9; }

/* Whether one more still fits in the model; a corner is never drawn less than once. */
static int fits(int which) { return build.count + 120 <= VERTICES_MAX - CORNERS_MAX && build.strip_count + cost_of(which) + 20 <= SENT_MAX; }

static Vec lit_of(const Triangle *on, const Corner *corners) {
    return unit(add(add(corners[on->corner[0]].normal, corners[on->corner[1]].normal), corners[on->corner[2]].normal));
}

/* The solid pebbles among a sheet's painted ones, when it is kept: strewn over all its triangles by their area, to either side, in
 * the same places and shapes at every level of detail. */
static void strew_pebbles(const Triangle *triangles, int count, const Corner *corners, int pebbles, uint32_t seed, int level) {
    static float upto[TRIANGLES_MAX];
    uint32_t state = seed ^ 0x9EBB1Eu;
    float area = 0.0f;
    for (int i = 0; i < count; i++) {
        const Vec a = corners[triangles[i].corner[0]].at;
        const Vec n = cross(sub(corners[triangles[i].corner[1]].at, a), sub(corners[triangles[i].corner[2]].at, a));
        area += sqrtf(dot(n, n));
        upto[i] = area;
    }
    for (int p = 0; p < pebbles; p++) {
        const float pick = chance(&state) * area, size = chance(&state);
        const float radius = 2.4f + 4.4f * size * size * size;
        Pebble pebble = {.number = p, .paint = &plain_paint};
        float s = chance(&state), t = chance(&state);
        const Triangle *on;
        Vec at, out;
        int i = 0;
        while (i + 1 < count && upto[i] < pick) {
            i++;
        }
        on = &triangles[i];
        if (s + t > 1.0f) {
            s = 1.0f - s;
            t = 1.0f - t;
        }
        at = corners[on->corner[0]].at;
        out = unit(cross(sub(corners[on->corner[1]].at, at), sub(corners[on->corner[2]].at, at)));
        at = add(at, add(scale(sub(corners[on->corner[1]].at, at), s), scale(sub(corners[on->corner[2]].at, at), t)));
        pebble.at = add(at, scale(out, (chance(&state) + chance(&state) - 1.0f) * look.strewn));
        pebble.lit = lit_of(on, corners);
        pebble.tint = 0.8f + 0.3f * chance(&state);
        turn_any(&state, pebble.axis);
        for (int k = 0; k < 3; k++) {
            pebble.axis[k] = scale(pebble.axis[k], radius * (0.7f + 0.4f * chance(&state)));
        }
        pebble.which = LEVELS - level - (radius < 3.4f); /* most are small, and need fewer faces */
        pebble.broken = radius >= 3.4f && pebble.which >= 2;
        if (!fits(pebble.which)) {
            return;
        }
        make_pebble(&pebble, seed, &state);
    }
}

static uint64_t hash_words(uint64_t hash, const void *bytes, size_t size) {
    const uint8_t *at = (const uint8_t *)bytes;
    for (; size >= 4; size -= 4, at += 4) {
        uint32_t word;
        memcpy(&word, at, 4);
        hash = (hash ^ word) * 0x9E3779B97F4A7C15ull;
        hash ^= hash >> 29;
    }
    for (; size != 0; size--, at++) {
        hash = (hash ^ *at) * 0x9E3779B97F4A7C15ull;
    }
    return hash;
}

/* A picture being read. */
typedef struct Texel {
    float deep;  /* how far the nearest clear one is; 0 for a clear one */
    int owner;   /* towards the deepest texel of its pebble; -1 for none yet */
} Texel;
typedef struct Spread { /* what a pebble's texels add up to, from its deepest one */
    int texels, bright[256], dark, pale, patch;
    double x, y, xx, yy, xy, shade[3][3], held[3];
} Spread;

/* One of the eight texels round this one, or -1 past an edge the picture stops at. */
static int beside(int at, int k, int width, int height, int wraps) {
    static const signed char way[8][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
    int x = at % width + way[k][0], y = at / width + way[k][1];
    if ((wraps & 5) == 1) { /* a mirrored picture meets itself, not its other side */
        x = (x + width) % width;
    }
    if ((wraps & 10) == 2) {
        y = (y + height) % height;
    }
    return x < 0 || y < 0 || x >= width || y >= height ? -1 : y * width + x;
}

static int pebble_of(const Texel *texel, int at) {
    while (texel[at].owner != at) {
        at = texel[at].owner;
    }
    return at;
}

/* From a pebble's deepest texel to another of its texels, the short way round. */
static int apart(int to, int from, int size, int round) {
    const int way = to - from;
    return !round ? way : way > size / 2 ? way - size : way < -(size / 2) ? way + size : way;
}

/* The pebbles painted in a picture. A texel is a pebble's where it is more than half solid, and is as
 * deep as its nearest clear one is far. Going from the deepest down, a texel beside none taken yet
 * begins a pebble, and two that meet are one unless the neck between them is much shallower than
 * both. So touching pebbles come apart, and a long one stays whole. */
static Picture *find_patches(const uint8_t *rgba, int width, int height, int wraps) {
    enum { DEPTHS = 256 }; /* sorted by eighths of a texel */
    const int all = width * height, round_u = (wraps & 5) == 1, round_v = (wraps & 10) == 2;
    Texel *const texel = (Texel *)malloc((size_t)all * sizeof(*texel));
    int *const order = (int *)malloc((size_t)all * sizeof(*order)), *const number = (int *)malloc((size_t)all * sizeof(*number));
    Spread *const spread = (Spread *)calloc(PATCHES_MAX, sizeof(*spread));
    Picture *const picture = (Picture *)calloc(1, sizeof(Picture) + PATCHES_MAX * sizeof(Patch));
    int solid = 0, count = 0, start[DEPTHS + 1] = {0};
    if (texel == NULL || order == NULL || number == NULL || spread == NULL || picture == NULL) {
        goto done;
    }
    picture->wraps = wraps;
    picture->width = width;
    picture->height = height;
    for (int i = 0; i < all; i++) {
        texel[i] = (Texel){rgba[i * 4 + 3] >= 128 ? 1e6f : 0.0f, -1};
    }
    for (int more = 1, pass = 0; more && pass < 64; pass++) { /* there and back until nothing changes */
        more = 0;
        for (int n = 0; n < all; n++) {
            const int i = (pass & 1) != 0 ? all - 1 - n : n;
            for (int k = 0; k < 8 && texel[i].deep > 0.0f; k++) {
                const int to = beside(i, k, width, height, wraps);
                const float step = k < 4 ? 1.0f : 1.4142f;
                if (to >= 0 && texel[to].deep + step < texel[i].deep - 1e-4f) {
                    texel[i].deep = texel[to].deep + step;
                    more = 1;
                }
            }
        }
    }
    for (int pass = 0; pass < 2; pass++) { /* counted, then put in order, the deepest first */
        for (int i = 0; i < all; i++) {
            const int place = DEPTHS - 1 - (int)fminf(texel[i].deep * 8.0f, DEPTHS - 1);
            if (texel[i].deep > 0.0f && pass == 0) {
                start[place + 1]++;
            } else if (texel[i].deep > 0.0f) {
                order[start[place]++] = i;
                solid++;
            }
        }
        for (int depth = 0; depth < DEPTHS && pass == 0; depth++) {
            start[depth + 1] += start[depth];
        }
    }
    for (int n = 0; n < solid; n++) {
        const int i = order[n];
        int own = -1;
        float nearest = 0.0f;
        for (int k = 0; k < 8; k++) {
            const int to = beside(i, k, width, height, wraps);
            if (to >= 0 && texel[to].owner >= 0 && texel[to].deep > nearest) {
                nearest = texel[to].deep;
                own = pebble_of(texel, to);
            }
        }
        texel[i].owner = own >= 0 ? own : i;
        for (int k = 0; k < 8 && own >= 0; k++) {
            const int to = beside(i, k, width, height, wraps);
            const int other = to >= 0 && texel[to].owner >= 0 ? pebble_of(texel, to) : own;
            const float shallower = fminf(texel[other].deep, texel[own].deep);
            if (other != own && (texel[i].deep > 0.72f * shallower || shallower < 1.6f)) {
                const int keep = texel[other].deep > texel[own].deep ? other : own;
                texel[other + own - keep].owner = keep;
                own = keep;
            }
        }
    }
    /* Each pebble's middle and spread; then its colours, the darkest quarter, the palest and the rest. */
    for (int i = 0; i < all; i++) {
        number[i] = texel[i].owner == i && count < PATCHES_MAX ? count++ : -1;
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < all; i++) {
            const int peak = texel[i].owner >= 0 ? pebble_of(texel, i) : -1;
            const uint8_t *const p = rgba + i * 4;
            const int light = (p[0] * 77 + p[1] * 150 + p[2] * 29) >> 8;
            Spread *const to = peak >= 0 && number[peak] >= 0 ? &spread[number[peak]] : NULL;
            if (to != NULL && pass == 0) {
                const double x = apart(i % width, peak % width, width, round_u), y = apart(i / width, peak / width, height, round_v);
                to->texels++;
                to->bright[light]++;
                to->x += x, to->y += y, to->xx += x * x, to->yy += y * y, to->xy += x * y;
            } else if (to != NULL) {
                const int part = light <= to->dark ? 0 : light >= to->pale ? 2 : 1;
                to->held[part] += 1.0;
                for (int c = 0; c < 3; c++) {
                    to->shade[part][c] += p[c];
                }
            }
        }
        for (int i = 0; i < count && pass == 0; i++) {
            Spread *const s = &spread[i];
            int below = s->bright[0], above = s->bright[255];
            for (s->dark = 0; s->dark < 255 && below * 4 < s->texels; below += s->bright[++s->dark]) {
            }
            for (s->pale = 255; s->pale > 0 && above * 4 < s->texels; above += s->bright[--s->pale]) {
            }
        }
    }
    for (int i = 0; i < all; i++) {
        if (number[i] >= 0 && spread[number[i]].texels >= 4) {
            const Spread *const s = &spread[number[i]];
            Patch *const patch = &picture->patch[picture->count++];
            const double n = s->texels, x = s->x / n, y = s->y / n;
            /* A texel's own spread is a twelfth. An even oval's half length is twice its spread that way. */
            const double xx = s->xx / n - x * x + 1.0 / 12, yy = s->yy / n - y * y + 1.0 / 12, xy = s->xy / n - x * y;
            const double half = (xx + yy) / 2, more = sqrt((xx - yy) * (xx - yy) / 4 + xy * xy), turn = 0.5 * atan2(2 * xy, xx - yy);
            const double length = 2 * sqrt(half + more), across = 2 * sqrt(fmax(half - more, 1.0 / 12));
            for (int c = 0; c < 3; c++) {
                const double middle = (s->shade[0][c] + s->shade[1][c] + s->shade[2][c]) / n;
                for (int part = 0; part < 3; part++) {
                    patch->paint.shade[part][c] = (float)(s->held[part] > 0 ? s->shade[part][c] / s->held[part] : middle);
                }
                patch->paint.shade[3][c] = fminf(patch->paint.shade[2][c] * 1.1f, 255.0f);
            }
            for (int k = 0; k < RIMS; k++) {
                const double turned = k * 6.283185307 / RIMS;
                double far = 0.0;
                for (; far < (width + height) / 4; far += 0.25) {
                    int tx = (int)floor(i % width + x + 0.5 + cos(turned) * far), ty = (int)floor(i / width + y + 0.5 + sin(turned) * far);
                    tx = round_u ? (tx + width) % width : tx;
                    ty = round_v ? (ty + height) % height : ty;
                    if (tx < 0 || ty < 0 || tx >= width || ty >= height || texel[ty * width + tx].owner < 0 ||
                        pebble_of(texel, ty * width + tx) != i) {
                        break;
                    }
                }
                patch->rim[k] = (float)far;
            }
            patch->u = (float)((i % width + x + 0.5) / width);
            patch->v = (float)((i / width + y + 0.5) / height);
            patch->u -= round_u ? floorf(patch->u) : 0.0f;
            patch->v -= round_v ? floorf(patch->v) : 0.0f;
            patch->length[0] = (float)(cos(turn) * length / width);
            patch->length[1] = (float)(sin(turn) * length / height);
            patch->width[0] = (float)(-sin(turn) * across / width);
            patch->width[1] = (float)(cos(turn) * across / height);
        }
    }
    /* The straight edges, once every middle is known. */
    for (int i = 0, made = 0; i < all; i++) {
        if (number[i] >= 0) {
            spread[number[i]].patch = spread[number[i]].texels >= 4 ? made++ : -1;
        }
    }
    for (int i = 0; i < all; i++) {
        const int peak = texel[i].owner >= 0 ? pebble_of(texel, i) : -1;
        const Spread *const s = peak >= 0 && number[peak] >= 0 ? &spread[number[peak]] : NULL;
        if (s != NULL && s->patch >= 0) {
            Patch *const patch = &picture->patch[s->patch];
            const float x = (float)(apart(i % width, peak % width, width, round_u) - s->x / s->texels);
            const float y = (float)(apart(i / width, peak / width, height, round_v) - s->y / s->texels);
            for (int k = 0; k < SIDES; k++) {
                const float c = cosf((float)k * 6.2831853f / SIDES), d = sinf((float)k * 6.2831853f / SIDES);
                patch->side[k] = fmaxf(patch->side[k], x * c + y * d + 0.5f * (fabsf(c) + fabsf(d)) + 0.6f); /* the finer picture goes a little further out */
            }
        }
    }
done:
    free(texel);
    free(order);
    free(number);
    free(spread);
    return picture; /* empty when there was no memory for the rest */
}

/*
 * The pebbles' pictures have some 14 texels to a pebble, a blur on one beside the ship. So each is made
 * again at FINER times the size: its own colours and outlines drawn smoothly, and on them what a stone
 * has close up, chipped flats with dark edges between them and grain. A few rows are made a tick, and
 * the game's picture shows until all are.
 */
enum { FINER = 4, ROWS_A_TICK = 24 };

static float flecks(int x, int y, int cells, uint32_t seed) { /* -1 to 1, the same again `cells` further on */
    return lattice((x % cells + cells) % cells, (y % cells + cells) % cells, 0, seed);
}

/* Smooth noise, as many cells across the picture as asked for. */
static float flat_noise(float x, float y, int cells, uint32_t seed) {
    const float fx = floorf(x), fy = floorf(y);
    const int ix = (int)fx, iy = (int)fy;
    const float tx = (x - fx) * (x - fx) * (3.0f - 2.0f * (x - fx)), ty = (y - fy) * (y - fy) * (3.0f - 2.0f * (y - fy));
    const float a = flecks(ix, iy, cells, seed), b = flecks(ix + 1, iy, cells, seed);
    const float c = flecks(ix, iy + 1, cells, seed), d = flecks(ix + 1, iy + 1, cells, seed);
    return a + (b - a) * tx + (c - a + (a - b - c + d) * tx) * ty;
}

/* A stone broken into flats: each leans its own way, so it has a shade and a slope of its own, and the
 * edge between two is darker. */
static float chipped(float x, float y, int cells, uint32_t seed) {
    const int ix = (int)floorf(x), iy = (int)floorf(y);
    float nearest = 9.0f, second = 9.0f, shade = 0.0f;
    for (int j = iy - 1; j <= iy + 1; j++) {
        for (int i = ix - 1; i <= ix + 1; i++) {
            const float dx = (float)i + 0.5f + 0.45f * flecks(i, j, cells, seed) - x;
            const float dy = (float)j + 0.5f + 0.45f * flecks(i, j, cells, seed ^ 0x9Du) - y;
            const float away = dx * dx + dy * dy;
            if (away < nearest) {
                second = nearest;
                nearest = away;
                shade = 0.7f * flecks(i, j, cells, seed ^ 0x3Bu) + 0.7f * (dx * flecks(i, j, cells, seed ^ 0x71u) + dy * flecks(i, j, cells, seed ^ 0xC5u));
            } else if (away < second) {
                second = away;
            }
        }
    }
    return shade - 0.75f * fmaxf(1.0f - (sqrtf(second) - sqrtf(nearest)) * 5.0f, 0.0f);
}

static void finer_row(const Picture *picture, int row) {
    const int width = picture->width, height = picture->height, wide = width * FINER;
    const uint32_t seed = (uint32_t)picture->hash;
    uint8_t *to = picture->fine + (size_t)row * (size_t)wide * 4;
    const float y = ((float)row + 0.5f) / FINER - 0.5f;
    const int iy = (int)floorf(y);
    const float ty = y - (float)iy;
    const float by[4] = {(1 - ty) * (1 - ty) * (1 - ty) / 6, (4 - 6 * ty * ty + 3 * ty * ty * ty) / 6,
                         (1 + 3 * ty + 3 * ty * ty - 3 * ty * ty * ty) / 6, ty * ty * ty / 6};
    for (int column = 0; column < wide; column++, to += 4) {
        const float x = ((float)column + 0.5f) / FINER - 0.5f;
        const int ix = (int)floorf(x);
        const float tx = x - (float)ix;
        const float bx[4] = {(1 - tx) * (1 - tx) * (1 - tx) / 6, (4 - 6 * tx * tx + 3 * tx * tx * tx) / 6,
                             (1 + 3 * tx + 3 * tx * tx - 3 * tx * tx * tx) / 6, tx * tx * tx / 6};
        float held = 0.0f, solid = 1e-6f, colour[3] = {0.0f, 0.0f, 0.0f}, stone, edge;
        for (int j = 0; j < 4; j++) {
            for (int i = 0; i < 4; i++) {
                const int cx = (ix - 1 + i + width) % width, cy = (iy - 1 + j + height) % height;
                const uint8_t *const from = picture->rgba + (cy * width + cx) * 4;
                const float share = bx[i] * by[j] * (float)from[3] / 255.0f;
                /* The half clear texels round a pebble are the sky's blue, which would outline it. */
                const float weight = from[3] >= 128 ? share : share * 1e-3f;
                held += share;
                solid += weight;
                for (int k = 0; k < 3; k++) {
                    colour[k] += weight * (float)from[k];
                }
            }
        }
        memset(to, 0, 4);
        if (held < 0.02f) {
            continue;
        }
        edge = held - 0.5f;
        stone = 0.0f;
        if (edge > -0.3f) { /* where it can show */
            const float rough = flat_noise(x * 0.5f, y * 0.5f, width / 2, seed ^ 0x17u) * 0.6f + flat_noise(x * 1.0f, y * 1.0f, width, seed ^ 0x2Eu) * 0.4f;
            /* The flats run crooked, or they would look like tiles. */
            const float bend = flat_noise(x * 0.25f, y * 0.25f, width / 4, seed ^ 0x33u);
            edge += 0.22f * rough;
            stone = 0.30f * chipped(x * 0.25f + 0.3f * rough, y * 0.25f + 0.3f * bend, width / 4, seed ^ 0x55u) +
                    0.17f * chipped(x * 0.5f + 0.3f * bend, y * 0.5f + 0.2f * rough, width / 2, seed ^ 0x68u) +
                    0.17f * flat_noise(x * 2.0f, y * 2.0f, width * 2, seed ^ 0x7Au) + 0.13f * flecks(column, row, wide, seed ^ 0x8Fu);
        }
        for (int k = 0; k < 3; k++) { /* less blue in the light, and red in the dark: rust, not soot */
            static const float warm[3] = {0.9f, 1.0f, 1.12f};
            to[k] = (uint8_t)fminf(fmaxf(colour[k] / solid * (1.03f + stone * warm[k]), 0.0f), 255.0f);
        }
        to[3] = (uint8_t)(fminf(fmaxf(edge * 3.0f + 0.5f, 0.0f), 1.0f) * 255.0f);
    }
}

static int levels_of(int width, int height) {
    int levels = 1;
    for (; (width >> levels) >= 8 && (height >> levels) >= 8; levels++) {
    }
    return levels;
}

/* The smaller levels of a picture made finer. Each shows as much stone as the whole does: a mean of
 * solid and clear is less than half solid too often, and a field would thin out as it went away. */
static void smaller_levels(Picture *picture) {
    int width = picture->width * FINER, height = picture->height * FINER;
    const int levels = levels_of(width, height);
    const uint8_t *from = picture->fine;
    double whole = 0.0;
    for (int i = 0; i < width * height; i++) {
        whole += from[i * 4 + 3] >= 128;
    }
    whole /= (double)width * height;
    for (int level = 1; level < levels; level++) {
        uint8_t *const to = (uint8_t *)from + (size_t)width * (size_t)height * 4;
        const int half_width = width / 2, half_height = height / 2;
        int of[256] = {0}, kept = 0, least = 255;
        for (int y = 0; y < half_height; y++) {
            for (int x = 0; x < half_width; x++) {
                const uint8_t *const a = from + (y * 2 * width + x * 2) * 4;
                const uint8_t *const four[4] = {a, a + 4, a + width * 4, a + width * 4 + 4};
                uint8_t *const out = to + (y * half_width + x) * 4;
                const int alpha = four[0][3] + four[1][3] + four[2][3] + four[3][3];
                for (int k = 0; k < 3; k++) {
                    int sum = 0;
                    for (int n = 0; n < 4; n++) {
                        sum += four[n][k] * four[n][3];
                    }
                    out[k] = (uint8_t)(alpha != 0 ? sum / alpha : 0);
                }
                out[3] = (uint8_t)(alpha / 4);
                of[out[3]]++;
            }
        }
        for (; least > 1 && kept + of[least] < whole * half_width * half_height; least--) {
            kept += of[least];
        }
        for (int i = 0; i < half_width * half_height; i++) { /* the least that is to show comes to a half */
            to[i * 4 + 3] = (uint8_t)fminf((float)to[i * 4 + 3] * 128.0f / (float)least, 255.0f);
        }
        from = to;
        width = half_width;
        height = half_height;
    }
}

/* A tick's work on the pictures still to be made finer. */
static void finer_pictures(void) {
    for (Picture *picture = pictures; picture != NULL; picture = picture->next) {
        const int rows = picture->height * FINER;
        if (picture->rgba == NULL || !look.fine) {
            continue;
        }
        if (picture->fine == NULL) {
            const size_t whole = (size_t)picture->width * FINER * (size_t)rows * 4;
            picture->fine = picture->width >= 64 && picture->height >= 64 && picture->width <= 512 && picture->height <= 512 &&
                                    (picture->width & (picture->width - 1)) == 0 && (picture->height & (picture->height - 1)) == 0 &&
                                    picture->width == picture->height
                                ? (uint8_t *)malloc(whole + whole / 2)
                                : NULL;
            if (picture->fine == NULL) {
                free(picture->rgba);
                picture->rgba = NULL;
                continue;
            }
        }
        for (int n = 0; n < ROWS_A_TICK && picture->rows < rows; n++) {
            finer_row(picture, picture->rows++);
        }
        if (picture->rows == rows) {
            smaller_levels(picture);
            free(picture->rgba);
            picture->rgba = NULL;
            picture->rows++;
        }
        return;
    }
}

/*
 * skies_rocks_bind (port; --rocks).
 * Game: material_bind_list_texture, for every texture a model binds.
 * In: the texture's image; the game's texture object; its wraps.
 * Out: 1 when it is a pebble sheet's and the finer picture of it is now bound in its place, else 0.
 * Side effects: loads the object into map 0, with levels and filters of its own.
 * Confirmed: read from code, as skies_lip_sync_bind does it; seen bound in a run on the Mac, 2026-12-25.
 */
int skies_rocks_bind(const void *image_of, void *object, int wrap_s, int wrap_t) {
    const TextureImage *const image = (const TextureImage *)image_of;
    const void *const data = HOST(image->data_1C);
    for (const Picture *picture = pictures; picture != NULL && data != NULL; picture = picture->next) {
        if (picture->data != data || picture->rows <= picture->height * FINER || picture->size != image->size_14 ||
            picture->width != (int)image->width_0C || picture->height != (int)image->height_10) {
            continue;
        }
        /* Another map's texture can come to lie there. */
        if (hash_words(0xCBF29CE484222325ull ^ (uint64_t)picture->wraps ^ (uint64_t)image->width_0C << 32, data, picture->size) != picture->hash) {
            return 0;
        }
        fn_8024FDD0(object, picture->fine, picture->width * FINER, picture->height * FINER, 0x46 /* GX_TF_RGBA8_PC */, wrap_s, wrap_t, 1);
        fn_8025008C(object, 5, 1, 0.0f, (float)(levels_of(picture->width * FINER, picture->height * FINER) - 1), -0.25f, 0, 0, 0);
        fn_802504A4(object, 0);
        return 1;
    }
    return 0;
}

/* An image of a texture list, and how much of its data is a palette; NULL when it can't be told.
 * (material_bind_list_texture goes the same way to the texels.) */
static const TextureImage *image_in(const TextureList *list, unsigned int index, unsigned int *palette) {
    const TextureRecord *record;
    const TextureImage *image;
    unsigned int prefix;
    if (list == NULL || list->names_00 == 0 || index >= list->count_04) {
        return NULL;
    }
    record = (const TextureRecord *)HOST(((const TextureName *)HOST(list->names_00))[index].record_08);
    if (record == NULL || record->slot_0C == 0) {
        return NULL;
    }
    image = &((const TextureSlot *)HOST(record->slot_0C))->image_04;
    prefix = (image->flags_18 & 0x40000000) == 0 ? 0 : (image->format_00 & 0xFF) == 9 ? 0x200 : 0x20;
    if (image->data_1C == 0 || image->size_14 <= prefix || image->width_0C > 1024 || image->height_10 > 1024 ||
        ((image->flags_18 & 0x8000) != 0 && prefix == 0)) {
        return NULL;
    }
    *palette = prefix;
    return image;
}

/* The one a strip list's texture chunk names, of the list the draw in hand selected. */
static const TextureImage *image_of(const int16_t *chunk, unsigned int *palette) {
    return image_in((const TextureList *)skies_texture_list, (uint16_t)chunk[1] & 0x1FFF, palette);
}

static uint8_t *texels_of(const TextureImage *image, unsigned int prefix) {
    const uint8_t *const data = (const uint8_t *)HOST(image->data_1C);
    return skies_gx_rgba(image->format_00 & 0xFF, image->width_0C, image->height_10, data + prefix, image->size_14 - prefix,
                         prefix != 0 ? data : NULL, prefix / 2, image->palette_format_08);
}

/* What is painted in the picture a texture chunk names; NULL when it can't be told. Found once for each picture. */
static const Picture *picture_of(const int16_t *chunk) {
    const unsigned int flags = (uint16_t)chunk[0];
    const int wraps = ((flags & 0x2000) == 0) | ((flags & 0x1000) == 0) << 1 | ((flags & 0xA000) == 0x8000) << 2 |
                      ((flags & 0x5000) == 0x4000) << 3;
    unsigned int prefix;
    const TextureImage *const image = image_of(chunk, &prefix);
    const uint8_t *data;
    uint64_t hash;
    Picture *picture;
    uint8_t *rgba;
    if (image == NULL) {
        return NULL;
    }
    data = (const uint8_t *)HOST(image->data_1C);
    hash = hash_words(0xCBF29CE484222325ull ^ (uint64_t)wraps ^ (uint64_t)image->width_0C << 32, data, image->size_14);
    for (picture = pictures; picture != NULL; picture = picture->next) {
        if (picture->hash == hash) {
            picture->data = data;
            return picture->count != 0 ? picture : NULL;
        }
    }
    rgba = texels_of(image, prefix);
    picture = rgba != NULL ? find_patches(rgba, (int)image->width_0C, (int)image->height_10, wraps) : NULL;
    if (picture == NULL) {
        free(rgba);
        return NULL;
    }
    picture->rgba = rgba;
    picture->hash = hash;
    picture->data = data;
    picture->size = image->size_14;
    picture->next = pictures;
    pictures = picture;
    skies_log(SKIES_LOG_DEBUG, MODULE, "picture %016llx, %ux%u: %d painted pebbles", (unsigned long long)hash, image->width_0C,
              image->height_10, picture->count);
    return picture->count != 0 ? picture : NULL;
}

/* Whether the corners all lie in one plane: a card. */
static int is_card(const Triangle *triangles, int count, const Corner *corners, int corner_count, float radius) {
    for (int i = 0; i < count; i++) {
        const Vec a = corners[triangles[i].corner[0]].at;
        const Vec n = cross(sub(corners[triangles[i].corner[1]].at, a), sub(corners[triangles[i].corner[2]].at, a));
        if (dot(n, n) < 1e-6f * radius * radius * radius * radius) {
            continue;
        }
        for (int c = 0; c < corner_count; c++) {
            if (fabsf(dot(sub(corners[c].at, a), unit(n))) > 0.05f * radius) {
                return 0;
            }
        }
        return 1;
    }
    return 1;
}

static size_t vertex_words(const uint32_t *list) {
    const uint32_t *at = list;
    while ((*at & 0xFF) != 0xFF) {
        at += (*at >> 16) + 1;
    }
    return (size_t)(at + 1 - list);
}

/* The next chunk of a strip list. */
static const int16_t *strip_next(const int16_t *at) {
    const int op = *at++ & 0xFF;
    if (op < 8) {
        return at;
    }
    if (op < 0x10) {
        return at + 1 + ((at[1] & 0x18) != 0 ? 8 : 0);
    }
    return op < 0x40 ? at + at[0] + 1 : at + *(const uint16_t *)at + 1;
}

/* The diffuse colour of a material chunk that has one, red in the high byte
 * (material_apply_material_chunk: green and blue in the first halfword, red and alpha in the second). */
static uint32_t diffuse_of(const int16_t *chunk) {
    const uint32_t first = (uint16_t)chunk[2], second = (uint16_t)chunk[3];
    return (second >> 8) << 24 | (first & 0xFF) << 16 | (first >> 8) << 8 | (second & 0xFF);
}

/* The boulders' boxes are drawn with no colour and no alpha. */
static int is_clear(uint32_t diffuse) { return (diffuse >> 24) == 0 || (diffuse & 0xFF) == 0; }

/* A picture's middle colour, by what shows of it; NULL when it can't be read. Worked out once for each picture. */
static const float *tint_of(const TextureImage *image, unsigned int prefix) {
    static struct Tint {
        uint64_t hash;
        float colour[3];
        struct Tint *next;
    } *tints;
    const uint64_t hash = hash_words(0xCBF29CE484222325ull ^ (uint64_t)image->width_0C << 32, (const uint8_t *)HOST(image->data_1C), image->size_14);
    struct Tint *tint = tints;
    while (tint != NULL && tint->hash != hash) {
        tint = tint->next;
    }
    if (tint == NULL) {
        uint8_t *const rgba = texels_of(image, prefix);
        double sum[4] = {0.0, 0.0, 0.0, 1e-6};
        if (rgba == NULL || (tint = (struct Tint *)calloc(1, sizeof(*tint))) == NULL) {
            free(rgba);
            return NULL;
        }
        for (size_t i = 0; i < (size_t)image->width_0C * image->height_10; i++) {
            const double shows = rgba[i * 4 + 3];
            for (int c = 0; c < 3; c++) {
                sum[c] += rgba[i * 4 + c] * shows;
            }
            sum[3] += shows;
        }
        for (int c = 0; c < 3; c++) {
            tint->colour[c] = (float)(sum[c] / sum[3]);
        }
        free(rgba);
        tint->hash = hash;
        tint->next = tints;
        tints = tint;
    }
    return tint->colour;
}

/* What a picture or a model is by its colour, its blue as a share of its red; -1 for what is left as the game has it. The usual
 * rocks are brown (0.56 at most), one field's plain grey (1), and the icebergs round Glacia, which are the boulders' kind of
 * object, bluish (1.10 to 1.12). The lights on the dark city's roofs are the small rocks' kind and are none of these (0.82). */
static int what_is(float red, float blue) {
    return blue < red * 0.68f ? SKIES_ROCK_BROWN
           : blue < red * 0.95f ? -1
           : blue <= red * 1.05f ? SKIES_ROCK_GREY
                                 : SKIES_ROCK_ICE;
}

/* Whether a model is something else than rock or an iceberg; and which, in slot->what. Told the first time its texture list is
 * selected. */
static int is_other(Known *slot) {
    float red = 0.0f, blue = 0.0f, by_red = 1.0f, by_blue = 1.0f;
    const float *tint = NULL;
    int clear = 0;
    if (slot->told) {
        return slot->other;
    }
    for (const int16_t *at = (const int16_t *)HOST(slot->model->plist); (*at & 0xFF) != 0xFF; at = strip_next(at)) {
        const int op = *at & 0xFF;
        unsigned int prefix;
        if (op == 4 || op == 5 || op > 0x42) {
            break; /* read_model takes none with these */
        } else if (op >= 8 && op < 0x10) {
            const TextureImage *const image = image_of(at, &prefix);
            tint = image != NULL ? tint_of(image, prefix) : NULL;
        } else if (op >= 0x10 && op < 0x20 && (op & 1) != 0) {
            const uint32_t diffuse = diffuse_of(at);
            clear = is_clear(diffuse);
            by_red = (float)(diffuse >> 24) / 255.0f;
            by_blue = (float)(diffuse >> 8 & 0xFF) / 255.0f;
        } else if (op >= 0x41 && !clear && (*at & 0x2000) == 0 && tint != NULL) {
            red += tint[0] * by_red;
            blue += tint[2] * by_blue;
        }
    }
    if (red + blue <= 0.0f) {
        return 0; /* not told yet */
    }
    slot->told = 1;
    slot->stone_made = 0; /* it may have been made as another kind before this was known */
    slot->what = what_is(red, blue);
    slot->other = slot->what < 0 || (slot->what == SKIES_ROCK_ICE && (slot->kind != SKIES_ROCKS_BOULDERS || !skies_rocks_fine));
    skies_log(SKIES_LOG_DEBUG, MODULE, "%s %016llx kind %d: red %.0f, blue %.0f", slot->other ? "left" : slot->what == SKIES_ROCK_ICE ? "ice" : slot->what == SKIES_ROCK_GREY ? "grey" : "rock",
              (unsigned long long)slot->made->hash, slot->kind, red, blue);
    return slot->other;
}

/* A model's corners and the triangles that show, of all its strip chunks; how many, or 0 when it is not taken. Of a sheet
 * each has its picture, and `painted` is its one colour. */
static int read_model(const uint32_t *vertices, const int16_t *strips, int kind, Triangle *triangles, Corner *corners, int *corner_of,
                      int *corner_count, uint32_t *painted) {
    const int count = (int)(vertices[1] >> 16), first = (int)(vertices[1] & 0xFFFF);
    const Picture *picture = NULL;
    /* Position and normal, or those and a colour (the grey field's sheets), which only the GPU's stones can do without. */
    const int words = (vertices[0] & 0xFF) == 0x2A && skies_rocks_fine ? 7 : 6;
    int clear = 0, total = 0, chunk = 0;
    if (((vertices[0] & 0xFF) != 0x29 && words == 6) || (vertices[(vertices[0] >> 16) + 1] & 0xFF) != 0xFF || count < 3 || count > CORNERS_MAX ||
        first + count > 0x1000) {
        return 0;
    }
    *painted = 0;
    *corner_count = weld_corners((const float *)(vertices + 2), words, count, corners, corner_of);
    for (const int16_t *at = strips; (*at & 0xFF) != 0xFF; at = strip_next(at)) {
        const int op = *at & 0xFF;
        if (op == 4 || op == 5 || op > 0x42) {
            return 0;
        } else if (op >= 8 && op < 0x10) {
            picture = kind == SKIES_ROCKS_PEBBLES && !look.painted && !skies_rocks_fine ? picture_of(at) : NULL;
        } else if (op >= 0x10 && op < 0x20) {
            if ((op & 1) != 0) {
                const uint32_t diffuse = diffuse_of(at);
                clear = is_clear(diffuse);
                if (kind == SKIES_ROCKS_PEBBLES && !skies_rocks_fine && !clear && *painted != 0 && *painted != diffuse) {
                    return 0; /* one colour for the whole sheet, or its corners could not hold it */
                }
                *painted = clear ? *painted : diffuse;
            }
        } else if (op >= 0x41 && !clear && (*at & 0x2000) == 0) { /* 0x2000: a mirrored surrounding, not a picture */
            const int before = total;
            const int more = read_strips(at + 1, op, first, count, corner_of, triangles + before, TRIANGLES_MAX - before);
            if (more < 0) {
                return 0;
            }
            for (int i = before; i < before + more; i++) {
                triangles[i].picture = picture;
                triangles[i].chunk = chunk;
            }
            chunk++;
            total += more;
        }
    }
    return total;
}

/*
 * make_model (port; --rocks).
 * Game: skies_rocks_note, the first time a tree has a model with these lists.
 * In: the model's vertex and strip lists; what its task draws; its seed; where to put the lists made.
 * Out: nothing. The lists stay NULL for a model that is not taken: one with no textured strips
 *   that show (the clear box around each boulder), several vertex chunks, another vertex kind than
 *   position with normal, or strips kept for another model.
 * Side effects: allocates.
 * Confirmed: tools/scene/rocks_test.py builds and walks lists made from solids and cards.
 */
static void make_model(const uint32_t *vertices, const int16_t *strips, int kind, uint32_t seed, int level, Lists *made) {
    static Triangle triangles[TRIANGLES_MAX];
    static Corner corners[CORNERS_MAX];
    static int corner_of[CORNERS_MAX];
    const int count = (int)(vertices[1] >> 16), first = (int)(vertices[1] & 0xFFFF);
    const float *own = (const float *)(vertices + 2);
    const int16_t *at;
    int corner_count, clear = 0, card, sent = 0;
    size_t strip_words = 0;
    const int rows = at_level(look.detail, level), small_rows = at_level(look.pebble, level);
    uint32_t painted;
    Cuts cuts;
    int16_t *to;
    const int total = read_model(vertices, strips, kind, triangles, corners, corner_of, &corner_count, &painted);

    if (total == 0) {
        return;
    }
    make_cuts(&cuts, corners, corner_count, seed);
    if (cuts.radius <= 0.0f) {
        return;
    }

    /* The model's own vertices stay first, for the strips that are kept as they are. */
    build.first = first + count;
    build.count = build.edges = 0;
    /* A strip chunk at a time: each keeps the texture and material set before it. */
    to = NULL;
    for (int pass = 0; pass < 2; pass++) {
        size_t used = 0;
        clear = 0;
        build.count = build.edges = 0;
        for (at = strips; (*at & 0xFF) != 0xFF; at = strip_next(at)) {
            const int op = *at & 0xFF;
            const size_t size = (size_t)(strip_next(at) - at);
            if (op >= 0x10 && op < 0x20 && (op & 1) != 0) {
                clear = is_clear(diffuse_of(at));
            }
            if (kind != SKIES_ROCKS_PEBBLES && op >= 0x41 && !clear && (*at & 0x2000) == 0) {
                const int more = read_strips(at + 1, op, first, count, corner_of, triangles, TRIANGLES_MAX);
                card = is_card(triangles, more, corners, corner_count, cuts.radius);
                if (build.count + (card ? 20 * points_in(small_rows) : more * points_in(rows)) > VERTICES_MAX - count) {
                    free(to);
                    return;
                }
                build.strip_count = 0;
                if (card && !look.cards) {
                    free(to);
                    return;
                } else if (card) {
                    Cuts stone = cuts;
                    make_stone(triangles, more, corners, seed, &stone, small_rows);
                } else {
                    make_boulder(triangles, more, corners, &cuts, rows);
                }
                if (2 + build.strip_count * 3 > 0xFFFF) { /* a strip chunk's size is 16 bits of words too */
                    free(to);
                    return;
                }
                if (to != NULL) {
                    sent += build.strip_count;
                    to[used] = (int16_t)((*at & 0xFF00) | 0x42);
                    to[used + 1] = (int16_t)(uint16_t)(2 + build.strip_count * 3);
                    to[used + 2] = 1; /* one strip, no words of its own */
                    to[used + 3] = (int16_t)build.strip_count;
                    memcpy(to + used + 4, build.strip, (size_t)build.strip_count * 6);
                }
                used += 4 + (size_t)build.strip_count * 3;
            } else {
                if (to != NULL) {
                    memcpy(to + used, at, size * 2);
                }
                used += size;
            }
        }
        if (kind == SKIES_ROCKS_PEBBLES && to == NULL) {
            used += sizeof(build.strip) / 2; /* room enough; the count is known once they are made */
        } else if (kind == SKIES_ROCKS_PEBBLES) {
            /* The sheet stays as it is, and the solid ones follow it. */
            build.strip_count = 0;
            strew_pebbles(triangles, total, corners, look.pebbles, seed, level);
            to[used] = 0x40; /* a strip without a picture, solid */
            to[used + 1] = (int16_t)(uint16_t)(2 + build.strip_count);
            to[used + 2] = 1;
            to[used + 3] = (int16_t)build.strip_count;
            memcpy(to + used + 4, build.strip, (size_t)build.strip_count * 2);
            sent += build.strip_count;
            used += 4 + (size_t)build.strip_count;
        }
        if (to != NULL) {
            int16_t *fitted;
            to[used] = 0xFF;
            strip_words = used + 1;
            fitted = (int16_t *)realloc(to, strip_words * 2);
            to = fitted != NULL ? fitted : to;
            break;
        }
        strip_words = used + 1;
        to = (int16_t *)malloc(strip_words * 2);
        if (to == NULL) {
            return;
        }
    }
    if (kind != SKIES_ROCKS_PEBBLES) {
        join(cuts.radius); /* the pebbles' normals are set as they are made */
    }
    {
        /* A vertex is a position and a normal, and in a sheet's list a colour too (kind 0x2A): a
         * pebble's own, and at the sheet's corners what its material gave it. */
        const int coloured = kind == SKIES_ROCKS_PEBBLES, wide = coloured ? 7 : 6;
        const int all = count + build.count, chunks = (all + CHUNK_MAX - 1) / CHUNK_MAX;
        const size_t words = (size_t)(chunks * 2 + all * wide + 1);
        uint32_t *list = (uint32_t *)malloc(words * 4), *out = list;
        if (list == NULL) {
            free(to);
            return;
        }
        for (int i = 0; i < all; i++, out += wide) {
            const int b = i - count;
            if (i % CHUNK_MAX == 0) {
                const int here = all - i < CHUNK_MAX ? all - i : CHUNK_MAX;
                *out++ = (coloured ? 0x2A : vertices[0] & 0xFFFF) | (uint32_t)(1 + here * wide) << 16;
                *out++ = (uint32_t)here << 16 | (uint32_t)(first + i);
            }
            if (b < 0) {
                memcpy(out, own + i * 6, 24);
            } else {
                memcpy(out, &build.at[b], 12);
                memcpy(out + 3, &build.normal[b], 12);
            }
            if (coloured) {
                out[6] = b < 0 ? painted : build.colour[b];
            }
        }
        *out = 0xFF;
        made->vertices = list;
        made->strips = to;
        made->sent = sent;
        made_bytes += words * 4 + strip_words * 2;
    }
}

static uint64_t hash_lists(const uint32_t *vertices, const int16_t *strips, uint32_t seed) {
    const int16_t *at = strips;
    while ((*at & 0xFF) != 0xFF) {
        at = strip_next(at);
    }
    return hash_words(hash_words(0xCBF29CE484222325ull ^ seed, vertices, vertex_words(vertices) * 4), strips,
                      (size_t)(at - strips) * 2);
}

/*
 * A sheet whose pictures can be read, as its cells: the part of each of its strip chunks that shows
 * a quarter of one copy of the picture, some 100 units square with 40 to 80 painted pebbles. A field shows some
 * 20,000 at once, so each cell has the detail its own distance calls for: solids for its larger pebbles
 * near by and cards for the rest, and far off, where they are a few pixels wide, its piece of the
 * painted sheet.
 */
enum {
    CELLS_MAX = 128,
    SPLIT = 2,         /* cells across a copy of a picture, and down it */
    PAINTED = 4,       /* the level after those with a pebble for each painted one, 0 to 3 */
    PIECES = PAINTED + 1,
    PIECES_A_TICK = 8,
};

typedef struct Placed { /* a pebble where one is painted */
    const Patch *patch;
    Vec at, lit;        /* its middle; the light falls on it as on the sheet, whose picture has its own light and shade */
    Vec along, down;    /* a texel's step on the sheet, as u grows and as v does */
    float u, v, flip[2]; /* its middle in the sheet's picture, and -1 where that copy runs backwards */
    float radius, thick, tint;
    uint32_t state;     /* of its random numbers, so it is the same stone at every level */
    int next;           /* the cell's next one, or -1 */
} Placed;

typedef struct Card { /* one pebble's picture, on a flat polygon that is turned to the camera */
    int first, count; /* its corners in the piece */
    Vec at, down;     /* its middle; the way v grows, which stays as near to the sheet's as facing the camera lets it */
    float corner[SIDES][2];
} Card;

typedef struct Piece {
    int tried, count, length;
    uint32_t *vertices; /* 7 words each: position, normal, colour */
    int16_t *strip;     /* vertex numbers from the piece's first, with the picture's place after each */
    Card *card;
    int cards;
} Piece;

typedef struct Cell {
    int chunk, column, row; /* the strip chunk it is part of, by its number, and where in its pictures, SPLIT to one */
    int placed;             /* its first pebble, or -1 */
    Vec low, high;
    int level;              /* it was last drawn at */
    int count[PAINTED];     /* vertices of its pebbles at each level, */
    int length[PAINTED];    /* and strip corners, or a little more */
    Piece piece[PIECES];
} Cell;

typedef struct Sheet {
    int cells, placed_count;
    Placed *placed;
    uint32_t colour; /* its material's */
    const Picture *picture[TRIANGLES_MAX]; /* of each strip chunk */
    Cell cell[CELLS_MAX];
    float fit; /* as plan.fit, for its own vertices */
} Sheet;

static Cell *cell_at(Sheet *sheet, int chunk, int column, int row) {
    Cell *cell = sheet->cell;
    while (cell < sheet->cell + sheet->cells && (cell->chunk != chunk || cell->column != column || cell->row != row)) {
        cell++;
    }
    if (cell == sheet->cell + CELLS_MAX) {
        return NULL;
    }
    if (cell == sheet->cell + sheet->cells) {
        sheet->cells++;
        *cell = (Cell){.chunk = chunk, .column = column, .row = row, .placed = -1, .low = {1e9f, 1e9f, 1e9f}, .high = {-1e9f, -1e9f, -1e9f}, .level = PAINTED};
    }
    return cell;
}

/* The columns and rows of cells a triangle lies in. */
static void cells_of(const Triangle *on, int from[2], int to[2]) {
    const float *const along[2] = {on->u, on->v};
    for (int k = 0; k < 2; k++) {
        const float low = fminf(along[k][0], fminf(along[k][1], along[k][2])), high = fmaxf(along[k][0], fmaxf(along[k][1], along[k][2]));
        from[k] = (int)floorf((low + 1e-3f) * SPLIT);
        to[k] = (int)floorf((high - 1e-3f) * SPLIT);
        if ((on->picture->wraps >> k & 1) == 0) { /* its edge goes on for ever */
            from[k] = from[k] < 0 ? 0 : from[k] >= SPLIT ? SPLIT - 1 : from[k];
            to[k] = to[k] < 0 ? 0 : to[k] >= SPLIT ? SPLIT - 1 : to[k];
        }
    }
}

/* The copy of the picture a column or row of cells is in. */
static int copy_of(int place) { return (int)floorf((float)place / SPLIT); }

/* Places a pebble for each painted one whose middle lies on this triangle, in this copy of the
 * picture, and in this cell. 0 when there is no memory for it. */
static int place_pebbles(Sheet *sheet, Cell *cell, const Triangle *on, const Corner *corners, uint32_t seed) {
    const Picture *const picture = on->picture;
    const Vec a = corners[on->corner[0]].at, b = sub(corners[on->corner[1]].at, a), c = sub(corners[on->corner[2]].at, a);
    const float bu = on->u[1] - on->u[0], bv = on->v[1] - on->v[0], cu = on->u[2] - on->u[0], cv = on->v[2] - on->v[0];
    const float det = bu * cv - cu * bv;
    /* Every other copy of a mirrored picture runs backwards. */
    const float turn_u = (picture->wraps & 4) != 0 && (copy_of(cell->column) & 1) != 0 ? -1.0f : 1.0f;
    const float turn_v = (picture->wraps & 8) != 0 && (copy_of(cell->row) & 1) != 0 ? -1.0f : 1.0f;
    /* How the sheet runs as u grows, and as v does. */
    const Vec by_u = scale(sub(scale(b, cv), scale(c, bv)), 1.0f / det), by_v = scale(sub(scale(c, bu), scale(b, cu)), 1.0f / det);
    const Vec out = unit(cross(b, c));
    for (int i = 0; i < picture->count; i++) {
        const Patch *const patch = &picture->patch[i];
        const float at_u = (float)copy_of(cell->column) + (turn_u > 0.0f ? patch->u : 1.0f - patch->u), u = at_u - on->u[0];
        const float at_v = (float)copy_of(cell->row) + (turn_v > 0.0f ? patch->v : 1.0f - patch->v), v = at_v - on->v[0];
        const float s = (u * cv - cu * v) / det, t = (bu * v - u * bv) / det;
        Placed *to;
        if (s < 0.0f || t < 0.0f || s + t >= 1.0f || (int)floorf(at_u * SPLIT) != cell->column || (int)floorf(at_v * SPLIT) != cell->row) {
            continue;
        }
        if ((sheet->placed_count & 511) == 0) {
            Placed *const more = (Placed *)realloc(sheet->placed, (size_t)(sheet->placed_count + 512) * sizeof(*more));
            if (more == NULL) {
                return 0;
            }
            sheet->placed = more;
        }
        to = &sheet->placed[sheet->placed_count];
        *to = (Placed){.patch = patch, .lit = lit_of(on, corners), .u = at_u, .v = at_v, .flip = {turn_u, turn_v}};
        to->state = mix(seed ^ (uint32_t)(sheet->placed_count + 1) * 0x9E3779B1u);
        to->along = scale(by_u, 1.0f / (float)picture->width);
        to->down = scale(by_v, 1.0f / (float)picture->height);
        {
            const Vec length = add(scale(by_u, patch->length[0]), scale(by_v, patch->length[1]));
            const Vec width = add(scale(by_u, patch->width[0]), scale(by_v, patch->width[1]));
            to->radius = sqrtf(sqrtf(dot(length, length) * dot(width, width)));
        }
        /* Off the sheet, so that the field has depth and doesn't slide by as one wall. */
        to->at = add(add(a, add(scale(b, s), scale(c, t))), scale(out, (chance(&to->state) + chance(&to->state) - 1.0f) * look.strewn * 0.6f));
        to->tint = 0.9f + 0.2f * chance(&to->state);
        to->thick = to->radius * (0.8f + 0.35f * chance(&to->state));
        cell->low = (Vec){fminf(cell->low.x, to->at.x), fminf(cell->low.y, to->at.y), fminf(cell->low.z, to->at.z)};
        cell->high = (Vec){fmaxf(cell->high.x, to->at.x), fmaxf(cell->high.y, to->at.y), fmaxf(cell->high.z, to->at.z)};
        to->next = cell->placed;
        cell->placed = sheet->placed_count++;
    }
    return 1;
}

typedef struct Point { /* of a piece of the painted sheet */
    Vec at, normal;
    float u, v;
} Point;

/* The part of a polygon on one side of a line across the picture: way * u (or v) <= way * edge. */
static int cut(Point *points, int count, int by_v, float edge, float way) {
    Point kept[12];
    int made = 0;
    for (int i = 0; i < count; i++) {
        const Point a = points[i], b = points[(i + 1) % count];
        const float over_a = ((by_v ? a.v : a.u) - edge) * way, over_b = ((by_v ? b.v : b.u) - edge) * way;
        if (over_a <= 0.0f) {
            kept[made++] = a;
        }
        if ((over_a < 0.0f && over_b > 0.0f) || (over_a > 0.0f && over_b < 0.0f)) {
            const float t = over_a / (over_a - over_b);
            kept[made++] = (Point){add(a.at, scale(sub(b.at, a.at), t)), add(a.normal, scale(sub(b.normal, a.normal), t)),
                                   a.u + (b.u - a.u) * t, a.v + (b.v - a.v) * t};
        }
    }
    memcpy(points, kept, (size_t)made * sizeof(*points));
    return made;
}

/* The painted sheet in one cell of a triangle, after what the cell has of it. */
static int paint_cell(Cell *cell, const Triangle *on, const Corner *corners, const int from[2], const int to[2], uint32_t colour) {
    const int place[2] = {cell->column, cell->row};
    Piece *const piece = &cell->piece[PAINTED];
    Point point[12];
    int count = 3, lengthened;
    uint32_t *vertices;
    int16_t *strip;
    for (int k = 0; k < 3; k++) {
        point[k] = (Point){corners[on->corner[k]].at, corners[on->corner[k]].normal, on->u[k], on->v[k]};
    }
    for (int k = 0; k < 2; k++) { /* cut from its neighbours */
        if (place[k] > from[k]) {
            count = cut(point, count, k, (float)place[k] / SPLIT, -1.0f);
        }
        if (place[k] < to[k]) {
            count = cut(point, count, k, (float)(place[k] + 1) / SPLIT, 1.0f);
        }
    }
    if (count < 3) {
        return 1;
    }
    vertices = (uint32_t *)realloc(piece->vertices, (size_t)(piece->count + count) * 28);
    piece->vertices = vertices != NULL ? vertices : piece->vertices;
    strip = (int16_t *)realloc(piece->strip, (size_t)(piece->length + count + 3) * 6);
    piece->strip = strip != NULL ? strip : piece->strip;
    if (vertices == NULL || strip == NULL) {
        return 0;
    }
    vertices += piece->count * 7;
    for (int i = 0; i < count; i++, vertices += 7) {
        const Vec normal = unit(point[i].normal), p = point[i].at;
        memcpy(vertices, &p, 12);
        memcpy(vertices + 3, &normal, 12);
        vertices[6] = colour;
        cell->low = (Vec){fminf(cell->low.x, p.x), fminf(cell->low.y, p.y), fminf(cell->low.z, p.z)};
        cell->high = (Vec){fmaxf(cell->high.x, p.x), fmaxf(cell->high.y, p.y), fmaxf(cell->high.z, p.z)};
    }
    /* Corners 0, 1, last, 2, last but one... after two or three without area, to start at an even place. */
    lengthened = piece->length == 0 ? 0 : 2 + (piece->length & 1);
    strip += piece->length * 3;
    for (int i = -lengthened; i < count; i++, strip += 3) {
        const int k = i < 0 ? 0 : (i & 1) != 0 ? (i + 1) / 2 : (count - i / 2) % count;
        if (i == -lengthened && lengthened != 0) {
            memcpy(strip, strip - 3, 6);
            continue;
        }
        strip[0] = (int16_t)(piece->count + k);
        /* The picture goes on, so any whole number of copies may be taken off; a mirrored one's by twos. */
        strip[1] = coordinate(point[k].u - (float)(copy_of(cell->column) & ~1));
        strip[2] = coordinate(point[k].v - (float)(copy_of(cell->row) & ~1));
    }
    piece->count += count;
    piece->length += lengthened + count;
    piece->tried = 1;
    return 1;
}

static void free_sheet(Sheet *sheet) {
    for (int i = 0; sheet != NULL && i < sheet->cells; i++) {
        free(sheet->cell[i].piece[PAINTED].vertices);
        free(sheet->cell[i].piece[PAINTED].strip);
    }
    if (sheet != NULL) {
        free(sheet->placed);
    }
    free(sheet);
}

/* What stands for a pebble of this radius at a level of detail. */
enum { QUAD, OCTAGON, STONE, LARGE_STONE };
static int form_at(const Placed *placed, int level) {
    /* The smallest radius for a card of eight corners, for a solid of 80 faces and for one of 320. */
    static const float least[PAINTED][3] = {{0.0f, 2.5f, 5.0f}, {2.5f, 5.0f, 12.0f}, {4.5f, 1e9f, 1e9f}, {1e9f, 1e9f, 1e9f}};
    if (placed->radius >= least[level][1]) {
        float rim = placed->patch->rim[0];
        for (int k = 1; k < RIMS; k++) {
            rim = fminf(rim, placed->patch->rim[k]);
        }
        return rim < 1.0f ? OCTAGON : placed->radius >= least[level][2] ? LARGE_STONE : STONE; /* a crescent's middle is not on it */
    }
    return placed->radius >= least[level][0] ? OCTAGON : QUAD;
}

/* What each cell's pebbles come to at each level, before they are made. */
static void note_lengths(Sheet *sheet) {
    for (int i = 0; i < sheet->cells; i++) {
        Cell *const cell = &sheet->cell[i];
        for (int k = cell->placed; k >= 0; k = sheet->placed[k].next) {
            for (int level = 0; level < PAINTED; level++) {
                const int form = form_at(&sheet->placed[k], level);
                cell->length[level] += form >= STONE ? solid_of(form - STONE + 3)->length + 3 : form == OCTAGON ? SIDES + 2 : 6;
                cell->count[level] += form >= STONE ? solid_of(form - STONE + 3)->corners : form == OCTAGON ? SIDES : 4;
            }
        }
    }
}

/* The cells of a sheet and the pebbles in each; NULL when one of its pictures isn't known. */
static Sheet *make_sheet(const Triangle *triangles, int count, const Corner *corners, uint32_t colour, uint32_t seed) {
    Sheet *const sheet = (Sheet *)calloc(1, sizeof(*sheet));
    for (int i = 0; sheet != NULL && i < count; i++) {
        const Triangle *const on = &triangles[i];
        const float det = (on->u[1] - on->u[0]) * (on->v[2] - on->v[0]) - (on->u[2] - on->u[0]) * (on->v[1] - on->v[0]);
        int from[2], to[2];
        if (on->picture == NULL) {
            free_sheet(sheet);
            return NULL;
        }
        if (fabsf(det) < 1e-9f) {
            continue;
        }
        sheet->picture[on->chunk] = on->picture;
        cells_of(on, from, to);
        for (int row = from[1]; row <= to[1]; row++) {
            for (int column = from[0]; column <= to[0]; column++) {
                Cell *const cell = cell_at(sheet, on->chunk, column, row);
                if (cell == NULL || !paint_cell(cell, on, corners, from, to, colour) || !place_pebbles(sheet, cell, on, corners, seed)) {
                    free_sheet(sheet);
                    return NULL;
                }
            }
        }
    }
    if (sheet != NULL) {
        sheet->colour = colour;
        note_lengths(sheet);
        sheet->fit = 1.0f;
    }
    return sheet;
}

/* A place in the picture for the next corner, this many texels from a pebble's middle. */
static void picture_at(const Cell *cell, const Placed *placed, const Picture *picture, float x, float y, int index) {
    /* The picture goes on, so any whole number of copies may be taken off; a mirrored one's by twos. */
    build.u[index] = placed->u + x / (float)picture->width - (float)(copy_of(cell->column) & ~1);
    build.v[index] = placed->v + y / (float)picture->height - (float)(copy_of(cell->row) & ~1);
}

static uint32_t tinted(uint32_t colour, float tint) {
    uint32_t made = colour & 0xFF;
    for (int shift = 8; shift < 32; shift += 8) {
        made |= (uint32_t)fminf((float)(colour >> shift & 0xFF) * tint, 255.0f) << shift;
    }
    return made;
}

/* The pebble's picture on a flat polygon cut close to it: where two straight edges laid against it meet. */
static void make_card(const Sheet *sheet, const Cell *cell, const Placed *placed, const Picture *picture, int form) {
    static const uint8_t strip[2][SIDES] = {{0, 1, 3, 2}, {0, 1, 7, 2, 6, 3, 5, 4}};
    const float *const side = placed->patch->side;
    const int count = form == OCTAGON ? SIDES : 4, step = SIDES / count, first = build.count;
    /* Of the two squares, along the picture and across it, the smaller. */
    const int start = form == QUAD && (side[0] + side[4]) * (side[2] + side[6]) > (side[1] + side[5]) * (side[3] + side[7]);
    const float angle = 6.2831853f / (float)count;
    /* Going round as x turns to y is backwards with y down, and right again in a copy that is mirrored
     * one way. turn_cards shows every card the right way round. */
    const int backwards = placed->flip[0] * placed->flip[1] > 0.0f;
    Card *const card = &build.card[build.cards++];
    *card = (Card){first, count, placed->at, unit(placed->down), {{0.0f}}};
    for (int k = 0; k < count; k++) {
        const int a = (backwards ? count - 1 - k : k) * step + start, b = (a + step) % SIDES;
        const float turned = (float)a * 6.2831853f / SIDES;
        const float over = (side[b] - side[a] * cosf(angle)) / sinf(angle); /* along the first edge to the second */
        const float x = (side[a] * cosf(turned) - over * sinf(turned)) * placed->flip[0];
        const float y = (side[a] * sinf(turned) + over * cosf(turned)) * placed->flip[1];
        const int index = build.count++;
        card->corner[k][0] = x * sqrtf(dot(placed->along, placed->along));
        card->corner[k][1] = y * sqrtf(dot(placed->down, placed->down));
        picture_at(cell, placed, picture, x, y, index);
        build.at[index] = placed->at;
        build.normal[index] = placed->lit;
        build.colour[index] = tinted(sheet->colour, placed->tint);
    }
    pebble_strip(first, strip[form], count);
}

/* A solid as wide and as long as the painted pebble, chipped by a few planes, with its picture laid
 * round it from the front and, mirrored, from the back: as far from the picture's middle as a corner's
 * angle is from the front, so that the sides have as much of it as the front. */
static void make_round(const Sheet *sheet, const Cell *cell, const Placed *placed, const Picture *picture, int form) {
    enum { PLANES = 7 };
    const Solid *const solid = solid_of(form - STONE + 3);
    const float *const rim = placed->patch->rim;
    const int first = build.count;
    const Vec across = cross(placed->along, placed->down);
    const Vec out = unit(across);
    uint32_t state = placed->state;
    const uint32_t grain = mix(state);
    float reach[PLANES];
    Vec plane[PLANES], turned[3];
    for (int k = 0; k < PLANES; k++) {
        plane[k] = unit((Vec){chance(&state) - 0.5f, chance(&state) - 0.5f, chance(&state) - 0.5f});
        reach[k] = 0.68f + 0.26f * chance(&state);
    }
    turn_any(&state, turned);
    for (int c = 0; c < solid->corners; c++) {
        const Vec from = solid_way(3, c); /* the smaller solid's corners are the larger one's first */
        const Vec way = add(scale(turned[0], from.x), add(scale(turned[1], from.y), scale(turned[2], from.z)));
        const float flat = sqrtf(way.x * way.x + way.y * way.y), away = acosf(fminf(fabsf(way.z), 1.0f)) / 1.5707963f;
        const float turn = atan2f(way.y, way.x) / 6.2831853f * RIMS + RIMS;
        const int k = (int)floorf(turn);
        const float part = turn - (float)k, here = rim[k % RIMS], next = rim[(k + 1) % RIMS];
        const float edge = here + (next - here) * part;
        /* Between corners the picture is laid straight, so it must stay inside a dent beside them. */
        const float inside = 0.84f * fminf(fminf(here, next), fminf(rim[(k + RIMS - 1) % RIMS], rim[(k + 2) % RIMS]));
        const float cx = flat > 1e-5f ? way.x / flat : 1.0f, cy = flat > 1e-5f ? way.y / flat : 0.0f;
        const int index = build.count++;
        float far = 1.06f;
        for (int p = 0; p < PLANES; p++) {
            const float over = dot(way, plane[p]);
            far = over * far > reach[p] ? reach[p] / over : far;
        }
        far *= 1.08f + 0.2f * noise(scale(way, 2.3f), grain) + 0.13f * noise(scale(way, 5.7f), grain ^ 0xB5u) + 0.07f * noise(scale(way, 12.0f), grain ^ 0x4Eu);
        {
            const float x = way.x * edge * placed->flip[0] * far, y = way.y * edge * placed->flip[1] * far;
            build.at[index] = add(placed->at, add(add(scale(placed->along, x), scale(placed->down, y)), scale(out, way.z * placed->thick * far)));
        }
        picture_at(cell, placed, picture, cx * inside * away * placed->flip[0], cy * inside * away * placed->flip[1], index);
        build.normal[index] = (Vec){0.0f, 0.0f, 0.0f};
    }
    {
        /* The solid is wound outward unless the flips or the sheet's own axes turn it inside out; `out`
         * goes with those axes, so only the flips count. */
        const int backwards = placed->flip[0] * placed->flip[1] < 0.0f;
        const Vec up = scale(unit(placed->down), -1.0f), left = scale(unit(placed->along), -1.0f);
        uint8_t strip[STRIP_MAX + 1];
        for (int f = 0; f < solid->faces; f++) {
            face(first + solid->face[f][0], first + solid->face[f][backwards ? 2 : 1], first + solid->face[f][backwards ? 1 : 2]);
        }
        for (int c = first; c < build.count; c++) {
            /* The picture has a light and a dark side; this is the light on the chips. */
            const Vec n = unit(build.normal[c]);
            const float lit = 0.36f * dot(n, up) + 0.16f * dot(n, left) + 0.12f * lattice(c - first, 3, 7, grain);
            build.normal[c] = placed->lit;
            build.colour[c] = tinted(sheet->colour, placed->tint * (1.0f + lit));
        }
        /* Its first corner twice turns every triangle of a strip over. */
        strip[0] = solid->strip[0];
        memcpy(strip + 1, solid->strip, (size_t)solid->length);
        pebble_strip(first, backwards ? strip : solid->strip, solid->length + backwards);
    }
}

/* A cell's pebbles at a level of detail: what each is goes by its size too. */
static void make_piece(const Sheet *sheet, Cell *cell, int level) {
    static Card cards[PATCHES_MAX * 2];
    Piece *const piece = &cell->piece[level];
    piece->tried = 1;
    build.first = build.count = build.strip_count = build.cards = 0;
    build.card = cards;
    for (int i = cell->placed; i >= 0; i = sheet->placed[i].next) {
        const Placed *const placed = &sheet->placed[i];
        const int form = form_at(placed, level);
        /* A strip chunk's size is 16 bits of words, three to a corner. */
        if (build.count + 162 > VERTICES_MAX || build.strip_count + STRIP_MAX > 0xFFFF / 3 || build.cards == PATCHES_MAX * 2) {
            break;
        }
        if (form >= STONE) {
            make_round(sheet, cell, placed, sheet->picture[cell->chunk], form);
        } else {
            make_card(sheet, cell, placed, sheet->picture[cell->chunk], form);
        }
    }
    piece->vertices = (uint32_t *)malloc((size_t)build.count * 28 + 1);
    piece->strip = (int16_t *)malloc((size_t)build.strip_count * 6 + 1);
    piece->card = (Card *)malloc((size_t)build.cards * sizeof(Card) + 1);
    if (piece->vertices == NULL || piece->strip == NULL || piece->card == NULL) {
        return;
    }
    for (int i = 0; i < build.count; i++) {
        memcpy(piece->vertices + i * 7, &build.at[i], 12);
        memcpy(piece->vertices + i * 7 + 3, &build.normal[i], 12);
        piece->vertices[i * 7 + 6] = build.colour[i];
    }
    for (int i = 0; i < build.strip_count; i++) {
        const int index = build.strip[i];
        piece->strip[i * 3] = (int16_t)index;
        piece->strip[i * 3 + 1] = coordinate(build.u[index]);
        piece->strip[i * 3 + 2] = coordinate(build.v[index]);
    }
    memcpy(piece->card, cards, (size_t)build.cards * sizeof(Card));
    piece->cards = build.cards;
    piece->count = build.count;
    piece->length = build.strip_count;
    made_bytes += (size_t)piece->count * 28 + (size_t)piece->length * 6 + (size_t)piece->cards * sizeof(Card);
}

/* Where the camera is in the space the matrix takes from. */
static Vec camera_place(void) {
    const float *const m = (const float *)matrix_stack_top;
    const float size = fmaxf(m[0] * m[0] + m[4] * m[4] + m[8] * m[8], 1e-12f);
    return (Vec){-(m[0] * m[3] + m[4] * m[7] + m[8] * m[11]) / size, -(m[1] * m[3] + m[5] * m[7] + m[9] * m[11]) / size,
                 -(m[2] * m[3] + m[6] * m[7] + m[10] * m[11]) / size};
}

/* Sets a piece's cards facing the camera, those with corners `from` up to `to`, in the vertices written
 * for this draw. Each turns about the sheet's own up, so none is seen edge on or rolls over as the
 * camera goes past or behind. */
static void turn_cards(const Piece *piece, uint32_t *vertices, int from, int to, Vec camera) {
    for (int i = 0; i < piece->cards; i++) {
        const Card *const card = &piece->card[i];
        const Vec toward = unit(sub(camera, card->at)), side = unit(cross(toward, card->down)), down = cross(side, toward);
        for (int k = 0; k < card->count; k++) {
            const Vec at = add(card->at, add(scale(side, card->corner[k][0]), scale(down, card->corner[k][1])));
            if (card->first + k >= from && card->first + k < to) {
                memcpy(vertices + (card->first + k) * 7, &at, 12);
            }
        }
    }
}

/* What has been sent this tick; and for the cells of the sheets drawn so far, how much of that was
 * theirs, and what the plainest solids of those in reach come to (`plain_before`: in all of the last tick's). */
static struct {
    unsigned int tick;
    int sent, made, cells_sent, plain, plain_before;
} load;

/* How far off each level of detail ends, in units, when there is room for all of it. */
static const float level_ends[PAINTED] = {130.0f, 320.0f, 620.0f, 1100.0f};

typedef struct Reach { /* a cell, for fit_for */
    float away;
    int in_sight;
    const int *cost; /* at each level */
} Reach;

/* The cells of the last tick's sheets, to fit the levels to what may be sent: `fit` is 1 when all of
 * level_ends fit, and at 0 every cell has its plainest solids. */
static struct {
    Reach cell[CELLS_MAX * 16];
    int cells;
    float fit;
} plan = {.fit = 1.0f};

/* How far off a level ends now. The finest ones, dear as they are, draw in the most, so that the
 * nearest cells don't take what would make those a little further off more than plain. */
static float end_of(int level, float fit) {
    return level_ends[level] * (level == 0 ? fit * sqrtf(fit) : level == 1 ? fit : level == 2 ? sqrtf(fit) : 1.0f);
}

/* A photo's tick draws all that is round the camera, and twice. */
static int budget(void) { return skies_photo_show_everything ? BUDGET_PHOTO : BUDGET; }

/* The largest fit at which these cells come to no more than the room there is. */
static float fit_for(const Reach *cell, int cells, int all, int room) {
    float low = 0.0f, high = 1.0f;
    for (int step = 0; step < 8; step++) {
        const float fit = step == 0 ? 1.0f : (low + high) * 0.5f;
        const float ends[PAINTED] = {end_of(0, fit), end_of(1, fit), end_of(2, fit), end_of(3, fit)};
        int sum = 0;
        for (int i = 0; i < cells; i++) {
            int level = 0;
            while (level < PAINTED && cell[i].away > ends[level]) {
                level++;
            }
            if (level < PAINTED && (cell[i].in_sight || all)) {
                sum += cell[i].cost[level];
            }
        }
        if (sum <= room) {
            low = fit;
            if (step == 0) {
                break;
            }
        } else {
            high = fit;
        }
    }
    return low;
}

/* Finer again only slowly, for cells not to go to and fro. */
static float ease(float from, float to) { return skies_photo_show_everything ? to : fminf(to, fmaxf(from * 1.04f, 0.05f)); }

static void note_tick(void) {
    if (load.tick != skies_vi_frames()) {
        const int others = load.sent - load.cells_sent;
        plan.fit = ease(plan.fit, fit_for(plan.cell, plan.cells, skies_photo_show_everything, budget() / 20 * 19 - others));
        plan.cells = 0;
        load.tick = skies_vi_frames();
        load.plain_before = load.plain;
        load.sent = load.made = load.cells_sent = load.plain = 0;
        finer_pictures();
    }
}

/* How far off a cell is where the matrix now puts it, and whether it is in sight there. */
static float away_of(const Cell *cell, int *in_sight) {
    const Vec c = scale(add(cell->low, cell->high), 0.5f), across = sub(cell->high, cell->low);
    const float radius = 0.5f * sqrtf(dot(across, across)) + 8.0f, *m = (const float *)matrix_stack_top;
    NjChunkModel ball = {0, 0, {c.x, c.y, c.z}, radius};
    float away = 0.0f;
    *in_sight = (chunk_draw_flags & 0x100) == 0 || cull_test_bounding_sphere(&ball) == 0;
    for (int row = 0; row < 3; row++, m += 4) {
        const float at = m[0] * c.x + m[1] * c.y + m[2] * c.z + m[3];
        away += at * at;
    }
    return fmaxf(sqrtf(away) - radius * 0.5f, 0.0f);
}

/* Sets the level of detail a cell is to have this far off. It leaves a level a little later than it came to it. */
static void set_level(Cell *cell, float away, float fit) {
    while (cell->level > 0 && away < end_of(cell->level - 1, fit) * 0.94f) {
        cell->level--;
    }
    while (cell->level < PAINTED && away > end_of(cell->level, fit) * 1.06f) {
        cell->level++;
    }
}

/* The piece of a cell to draw. `room` is the vertices there are for it and `kept` how many of them the
 * plainest solids of the cells still to come take; `kept_length` is the same of what the tick may send. The
 * plainest solids of this one may use those too, as the nearer cell. */
static const Piece *piece_of(const Sheet *sheet, Cell *cell, int room, int kept, int kept_length) {
    int level;
    for (level = cell->level; level < PAINTED; level++) {
        Piece *const piece = &cell->piece[level];
        /* A few are made a tick, so that a field coming into sight doesn't stop the game. */
        if (!piece->tried && load.made < PIECES_A_TICK && made_bytes < MADE_BYTES_MAX) {
            load.made++;
            make_piece(sheet, cell, level);
        }
        const int plainest = level == PAINTED - 1;
        if (piece->length != 0 && piece->count <= room - (plainest ? 0 : kept) &&
            load.sent + piece->length <= budget() - (plainest ? 0 : kept_length)) {
            break;
        }
    }
    return &cell->piece[level];
}

/* Puts the lists of a sheet together for this draw: each cell's piece, its vertices as chunks of
 * their own and its strip as another, so that the pictures between ticks can tell one cell from the
 * next. What the sheet's own list sets before a strip chunk stays before the pieces of it. 0 when no
 * cell in sight is solid. */
static int assemble(const NjChunkModel *own, Sheet *sheet, void **vertices, void **strips) {
    enum { WORDS = SHEET_MAX * 7 + 1024, STRIP_WORDS = 3 << 18 };
    static uint32_t to_vertices[WORDS];
    /* aurora reads a strip's picture coordinates where they lie, and only when it comes to draw them (an
     * indexed array: strips_direct_normal_stream_uv_colour_28), so a sheet's lists must outlast the sheets
     * drawn after it. Round and round, this holds several ticks' worth. */
    static int16_t kept_strips[STRIP_WORDS * 5];
    static int next_strips;
    int16_t *const to_strips = kept_strips + (next_strips + STRIP_WORDS > (int)(sizeof(kept_strips) / 2) ? 0 : next_strips);
    const Piece *piece[CELLS_MAX];
    const int16_t *texture = NULL; /* a texture chunk not written yet */
    uint32_t *out = to_vertices;
    int16_t *put = to_strips;
    float away[CELLS_MAX];
    const Vec camera = camera_place();
    /* The vertices of the painted pieces of the cells in sight still to come, and those and the strip
     * corners of their plainest solids; and the corners of the sheets still to come, as they were last tick. */
    int painted_left = 0, plain_left = 0, length_left = 0, others;
    Reach reach[CELLS_MAX];
    int first[CELLS_MAX], order[CELLS_MAX], used = 0, chunk = 0, clear = 0, solid = 0;
    for (int i = 0; i < sheet->cells; i++) { /* the nearest first, for what room there is */
        int k = i;
        Cell *const cell = &sheet->cell[i];
        int in_sight;
        away[i] = away_of(cell, &in_sight);
        if (plan.cells < (int)(sizeof(plan.cell) / sizeof(plan.cell[0]))) {
            plan.cell[plan.cells++] = (Reach){away[i], in_sight, cell->length};
        }
        reach[i] = (Reach){away[i], in_sight, cell->count};
        if (in_sight) {
            painted_left += cell->piece[PAINTED].count;
        } else {
            away[i] = -1.0f;
        }
        for (; k > 0 && away[order[k - 1]] > away[i]; k--) {
            order[k] = order[k - 1];
        }
        order[k] = i;
        piece[i] = NULL;
    }
    sheet->fit = ease(sheet->fit, fit_for(reach, sheet->cells, 0, (SHEET_MAX - painted_left) / 20 * 19));
    for (int i = 0; i < sheet->cells; i++) {
        Cell *const cell = &sheet->cell[i];
        if (away[i] >= 0.0f) {
            set_level(cell, away[i], fminf(sheet->fit, plan.fit));
            if (cell->level < PAINTED) {
                plain_left += cell->count[PAINTED - 1];
                length_left += cell->length[PAINTED - 1];
            }
        }
    }
    load.plain += length_left;
    others = load.plain_before > load.plain ? load.plain_before - load.plain : 0;
    for (int n = 0; n < sheet->cells; n++) {
        const int i = order[n];
        Cell *const cell = &sheet->cell[i];
        if (away[i] < 0.0f) {
            continue;
        }
        painted_left -= cell->piece[PAINTED].count;
        if (cell->level < PAINTED) {
            plain_left -= cell->count[PAINTED - 1];
            length_left -= cell->length[PAINTED - 1];
        }
        /* The painted pieces must have their room whatever happens. */
        piece[i] = piece_of(sheet, cell, SHEET_MAX - used - painted_left, plain_left, length_left + others);
        used += piece[i]->count;
        load.sent += piece[i]->length;
        load.cells_sent += piece[i]->length;
        solid += piece[i] != &sheet->cell[i].piece[PAINTED];
    }
    used = 0;
    for (int i = 0; i < sheet->cells; i++) {
        if (piece[i] == NULL) {
            continue;
        }
        first[i] = used;
        for (int done = 0; done < piece[i]->count;) {
            const int here = piece[i]->count - done < CHUNK_MAX ? piece[i]->count - done : CHUNK_MAX;
            *out++ = 0x2A | (uint32_t)(1 + here * 7) << 16;
            *out++ = (uint32_t)here << 16 | (uint32_t)(used + done);
            memcpy(out, piece[i]->vertices + done * 7, (size_t)here * 28);
            turn_cards(piece[i], out - done * 7, done, done + here, camera);
            out += here * 7;
            done += here;
        }
        used += piece[i]->count;
    }
    *out = 0xFF;
    if (solid == 0) {
        return 0;
    }
    for (const int16_t *at = (const int16_t *)HOST(own->plist); (*at & 0xFF) != 0xFF; at = strip_next(at)) {
        const int op = *at & 0xFF;
        if (op >= 0x10 && op < 0x20 && (op & 1) != 0) {
            clear = is_clear(diffuse_of(at));
        }
        if (op >= 0x41 && !clear && (*at & 0x2000) == 0) {
            for (int i = 0; i < sheet->cells; i++) {
                if (piece[i] == NULL || piece[i]->length == 0 || sheet->cell[i].chunk != chunk ||
                    put + 24 + piece[i]->length * 3 > to_strips + STRIP_WORDS) {
                    continue;
                }
                if (texture != NULL) {
                    const size_t size = (size_t)(strip_next(texture) - texture);
                    memcpy(put, texture, size * 2);
                    put += size;
                    texture = NULL;
                }
                put[0] = (int16_t)((*at & 0xFF00) | 0x42);
                put[1] = (int16_t)(uint16_t)(2 + piece[i]->length * 3);
                put[2] = 1;
                put[3] = (int16_t)piece[i]->length;
                put += 4;
                memcpy(put, piece[i]->strip, (size_t)piece[i]->length * 6);
                for (int k = 0; k < piece[i]->length; k++, put += 3) {
                    put[0] = (int16_t)(uint16_t)((uint16_t)put[0] + first[i]);
                }
            }
            chunk++;
        } else if (op >= 8 && op < 0x10) {
            /* Written only right before a strip that shows it: a drawer that finds 0x08 or 0x10 set in
             * the word after a texture chunk, as another one or a material has, skips eight words. */
            texture = at;
        } else if (put + 512 < to_strips + STRIP_WORDS) {
            const size_t size = (size_t)(strip_next(at) - at);
            memcpy(put, at, size * 2);
            put += size;
        }
    }
    *put++ = 0xFF;
    next_strips = (int)(put - kept_strips);
    *vertices = to_vertices;
    *strips = to_strips;
    return 1;
}

/* Save states (src/features/savestate): the models are other ones now, at the same addresses. */
void skies_rocks_restart(void) {
    memset(known, 0, sizeof(known));
    known_count = 0;
    skies_fine_rocks_forget();
}

/* Where the ship is, from the pebble sheets' task each tick (rock_hooks.h). */
void skies_rocks_ship(const float *place) {
    if (skies_rocks_fine) {
        skies_fine_rocks_ship(place);
    }
}

static Known *find(const NjChunkModel *model) {
    uint32_t slot = mix((uint32_t)((uintptr_t)model >> 2)) & (KNOWN_MAX - 1);
    while (known[slot].model != NULL && known[slot].model != model) {
        slot = (slot + 1) & (KNOWN_MAX - 1);
    }
    return &known[slot];
}

/* Not 0 when stones stand in place of this tree's pebble sheets (or may: it has not been drawn yet), which stay where the
 * ship is among them; the game fades the pictures out there within ten ticks. */
int skies_rocks_stay(const void *tree) {
    if (!skies_fine_rocks_ready()) {
        return 0;
    }
    for (const NjObject *node = (const NjObject *)tree; node != NULL; node = (const NjObject *)HOST(node->next)) {
        const Known *const slot = node->model != 0 ? find((const NjChunkModel *)HOST(node->model)) : NULL;
        if (slot != NULL && slot->model != NULL && slot->made != NULL && !(slot->told && slot->other) &&
            (!slot->made->stones_tried || slot->made->stone_count > 0)) {
            return 1;
        }
        if (node->child != 0 && skies_rocks_stay(HOST(node->child))) {
            return 1;
        }
    }
    return 0;
}

static Made *made_for(const NjChunkModel *model, uint32_t seed) {
    const uint64_t hash = hash_lists((const uint32_t *)HOST(model->vlist), (const int16_t *)HOST(model->plist), seed);
    Made *made = made_list;
    while (made != NULL && made->hash != hash) {
        made = made->next;
    }
    if (made == NULL && (made = (Made *)calloc(1, sizeof(*made))) != NULL) {
        made->hash = hash;
        made->next = made_list;
        made_list = made;
    }
    return made;
}

/* A model's lists at a level of detail, made the first time they are asked for. */
static const Lists *lists_at(const NjChunkModel *model, const Known *slot, int level) {
    Lists *lists = &slot->made->level[level];
    if (!lists->tried && made_bytes < MADE_BYTES_MAX) {
        const uint64_t hash = slot->made->hash;
        lists->tried = 1;
        make_model((const uint32_t *)HOST(model->vlist), (const int16_t *)HOST(model->plist), slot->kind,
                   (uint32_t)(hash ^ hash >> 32), level, lists);
        skies_log(SKIES_LOG_DEBUG, MODULE, "%s %016llx kind %d level %d: %d vertices sent, %zu kB in all",
                  lists->strips != NULL ? "stone" : "left", (unsigned long long)hash, slot->kind, level, lists->sent,
                  made_bytes >> 10);
    }
    return lists;
}

static void note_tree(const NjObject *node, int kind, uint32_t *place) {
    for (; node != NULL; node = (const NjObject *)HOST(node->next)) {
        const NjChunkModel *model = (const NjChunkModel *)HOST(node->model);
        ++*place;
        if (model != NULL && model->vlist != 0 && model->plist != 0) {
            Known *slot = find(model);
            if (slot->model == NULL && known_count < KNOWN_MAX / 2) {
                known_count++;
                slot->model = model;
            }
            if (slot->model != NULL) {
                slot->seed = kind == SKIES_ROCKS_BOULDERS ? 0 : mix(*place + ((uint32_t)kind << 16));
                slot->kind = kind;
                Made *const made = made_for(model, slot->seed);
                slot->told = slot->told && slot->made == made; /* else another map's, at the same address */
                slot->stone_made = slot->made == made ? slot->stone_made : 0;
                slot->made = made;
            }
        }
        if (node->child != 0) {
            note_tree((const NjObject *)HOST(node->child), kind, place);
        }
    }
}

/*
 * skies_rocks_note (port; --rocks).
 * Game: shimmer_mesh_actor_task (the boulders), map_cell_follower_task (the small rocks) and
 *   fld_aster_wall_task (the pebble sheets), each tick before they draw.
 * In: the root of the tree they draw; which of the three it is (rock_hooks.h). The stones of cards
 *   and sheets differ by their place in the tree, a boulder's by its own shape alone.
 * Out: nothing.
 * Side effects: remembers the tree's models.
 * Confirmed: seen in runs on the Mac over a rock field, 2026-12-23 (docs/rocks.md).
 */
void skies_rocks_note(const void *tree, int kind) {
    uint32_t place = 0;
    if (kind == SKIES_ROCKS_PEBBLES && look.painted && look.pebbles == 0) {
        return;
    }
    if (known_count >= KNOWN_MAX / 2) {
        memset(known, 0, sizeof(known)); /* maps come and go; those still here are noted again */
        known_count = 0;
    }
    note_tree((const NjObject *)tree, kind, &place);
}

/* The level a model is drawn at where the matrix now puts it: by how many of its own radii away it is.
 * It leaves a level a little later than it came to it, so that one at the edge doesn't go to and fro. */
static int level_for(const NjChunkModel *model, int kind, int level) {
    static const float stone_ends[LEVELS - 1] = {5.0f, 10.0f}, sheet_ends[LEVELS - 1] = {1.0f, 2.4f};
    const float *const ends = kind == SKIES_ROCKS_PEBBLES ? sheet_ends : stone_ends;
    const float *m = (const float *)matrix_stack_top, *c = model->center;
    float away = 0.0f, size = 0.0f;
    for (int row = 0; row < 3; row++, m += 4) {
        const float at = m[0] * c[0] + m[1] * c[1] + m[2] * c[2] + m[3];
        away += at * at;
        size += m[0] * m[0];
    }
    away = sqrtf(away) / fmaxf(model->radius * sqrtf(size), 1e-3f);
    while (level > 0 && away < ends[level - 1] * 0.92f) {
        level--;
    }
    while (level < LEVELS - 1 && away > ends[level] * 1.08f) {
        level++;
    }
    return level;
}

/* The cells of the sheet, found the first time it is drawn, when its texture list is in hand. */
static Sheet *sheet_of(const NjChunkModel *model, Made *made) {
    if (!made->sheet_tried) {
        static Triangle triangles[TRIANGLES_MAX];
        static Corner corners[CORNERS_MAX];
        static int corner_of[CORNERS_MAX];
        int corner_count;
        uint32_t painted;
        const int total = read_model((const uint32_t *)HOST(model->vlist), (const int16_t *)HOST(model->plist), SKIES_ROCKS_PEBBLES,
                                     triangles, corners, corner_of, &corner_count, &painted);
        made->sheet_tried = 1;
        made->sheet = total != 0 ? make_sheet(triangles, total, corners, painted, (uint32_t)(made->hash ^ made->hash >> 32)) : NULL;
        skies_log(SKIES_LOG_DEBUG, MODULE, "sheet %016llx: %d cells, %d pebbles", (unsigned long long)made->hash,
                  made->sheet != NULL ? made->sheet->cells : 0, made->sheet != NULL ? made->sheet->placed_count : 0);
    }
    return made->sheet;
}

/* A stone's turn, at random, with its size and place. */
static SkiesFineRock fine_stone(Vec at, Vec half, uint32_t *state) {
    Vec way[3];
    turn_any(state, way);
    const Vec a = way[0], b = way[1], c = way[2];
    const SkiesFineRock stone = {
        .rows = {half.x * a.x, half.x * b.x, half.x * c.x, at.x, half.y * a.y, half.y * b.y, half.y * c.y, at.y,
                 half.z * a.z, half.z * b.z, half.z * c.z, at.z},
        .size = (half.x + half.y + half.z) / 3.0f, .number = chance(state), .light = 0.85f + 0.3f * chance(state),
        .shape = (int)(chance(state) * 8.0f)};
    return stone;
}

/* Whether a stone here would run into one of the first `count`. */
static int in_the_way(const Made *made, int count, Vec at, float size) {
    for (int k = 0; k < count; k++) {
        const SkiesFineRock *const other = &made->stones[k];
        const Vec apart = sub(at, (Vec){other->rows[3], other->rows[7], other->rows[11]});
        const float near = (size + other->size) * 0.95f;
        if (dot(apart, apart) < near * near) {
            return 1;
        }
    }
    return 0;
}

/* Where a sheet's stones stand, all but `always`. */
static void measure_spread(Made *made) {
    Vec low = {1e9f, 1e9f, 1e9f}, high = {-1e9f, -1e9f, -1e9f}, middle;
    float reach = 0.0f, largest = 0.0f;
    for (int i = 0; i < made->stone_count; i++) {
        const float *const rows = made->stones[i].rows;
        low = (Vec){fminf(low.x, rows[3]), fminf(low.y, rows[7]), fminf(low.z, rows[11])};
        high = (Vec){fmaxf(high.x, rows[3]), fmaxf(high.y, rows[7]), fmaxf(high.z, rows[11])};
    }
    middle = made->stone_count > 0 ? scale(add(low, high), 0.5f) : (Vec){0.0f, 0.0f, 0.0f};
    for (int i = 0; i < made->stone_count; i++) {
        const SkiesFineRock *const stone = &made->stones[i];
        const Vec off = sub((Vec){stone->rows[3], stone->rows[7], stone->rows[11]}, middle);
        reach = fmaxf(reach, sqrtf(dot(off, off)) + stone->size * 1.3f); /* a little over how far a shape reaches */
        largest = fmaxf(largest, stone->size);
    }
    memcpy(made->spread.middle, &middle, sizeof(made->spread.middle));
    made->spread.reach = reach;
    made->spread.largest = largest;
    skies_fine_rocks_cells(made->stones, made->stone_count, &made->spread);
}

/* The stones that stand for a sheet: strewn over it and to either side, a few large, most small, and grit
 * among them. The largest go first, and one that finds no room in a few tries is left out. Last come those that are
 * there only round the ship, 2 to 6 units large and close to the sheet; they may touch the grit and each other. */
static void strew_stones(const Triangle *triangles, int count, const Corner *corners, uint32_t seed, Made *made) {
    enum { TRIES = 6 };
    static float area[TRIANGLES_MAX];
    float all = 0.0f;
    uint32_t state = seed;
    const int always = look.stones + look.grit, wanted = always + look.thick;
    int large = 0;
    for (int i = 0; i < count; i++) {
        const Vec a = corners[triangles[i].corner[0]].at;
        const Vec n = cross(sub(corners[triangles[i].corner[1]].at, a), sub(corners[triangles[i].corner[2]].at, a));
        area[i] = sqrtf(dot(n, n));
        all += area[i];
    }
    made->stones = (SkiesFineRock *)calloc((size_t)wanted + 1, sizeof(*made->stones));
    for (int k = 0; made->stones != NULL && all > 0.0f && k < wanted; k++) {
        const float down = k < look.stones ? 1.0f - ((float)k + 0.5f) / (float)look.stones : chance(&state);
        const int near = k >= always;
        const float size = k < look.stones ? look.least + (look.most - look.least) * powf(down, 3.2f)
                           : near          ? 2.0f + 4.0f * down * down
                                           : look.least * (0.5f + 1.5f * down * down);
        if (k <= look.stones) {
            large = made->stone_count;
        }
        for (int go = 0; go < TRIES; go++) {
            float at = chance(&state) * all;
            int i = 0;
            while (i < count - 1 && at > area[i]) {
                at -= area[i++];
            }
            const Vec a = corners[triangles[i].corner[0]].at, b = corners[triangles[i].corner[1]].at, c = corners[triangles[i].corner[2]].at;
            float u = chance(&state), v = chance(&state);
            if (u + v > 1.0f) {
                u = 1.0f - u;
                v = 1.0f - v;
            }
            const Vec off = scale(unit(cross(sub(b, a), sub(c, a))), (chance(&state) * 2.0f - 1.0f) * look.strewn * (near ? 0.5f : 1.0f));
            const Vec to = add(add(a, off), add(scale(sub(b, a), u), scale(sub(c, a), v)));
            if (!in_the_way(made, near ? large : made->stone_count, to, size)) {
                SkiesFineRock *const stone = &made->stones[made->stone_count++];
                *stone = fine_stone(to, (Vec){size, size, size}, &state);
                stone->shape |= near ? SKIES_ROCK_NEAR : 0;
                break;
            }
        }
        if (k == always - 1) {
            made->spread.always = made->stone_count;
        }
    }
    measure_spread(made);
}

/* How wide a level cut through a piece of an iceberg is, x and z together, from the edges of its triangles that cross it. */
static float cut_width(const Triangle *triangles, int total, const Corner *corners, const int *piece, int which, float y) {
    float low_x = 1e9f, high_x = -1e9f, low_z = 1e9f, high_z = -1e9f;
    for (int i = 0; i < total; i++) {
        for (int k = 0; k < 3 && piece[triangles[i].corner[0]] == which; k++) {
            const Vec a = corners[triangles[i].corner[k]].at, b = corners[triangles[i].corner[(k + 1) % 3]].at;
            if ((a.y > y) != (b.y > y)) {
                const Vec at = add(a, scale(sub(b, a), (y - a.y) / (b.y - a.y)));
                low_x = fminf(low_x, at.x);
                high_x = fmaxf(high_x, at.x);
                low_z = fminf(low_z, at.z);
                high_z = fmaxf(high_z, at.z);
            }
        }
    }
    return high_x < low_x ? 0.0f : high_x - low_x + high_z - low_z;
}

enum { ICE_PIECES_MAX = 8 }; /* the game's have three at most */

/* Draws an iceberg: a piece of ice for each piece of the game's, as long, wide and high as that and upright, of the shape its
 * outline comes nearest to: the game has 15, none of them with a flat top. */
static int fine_ice(const NjChunkModel *own, const Triangle *triangles, int total, const Corner *corners, int corner_count, uint32_t state) {
    static int piece[CORNERS_MAX];
    Vec lows[ICE_PIECES_MAX], highs[ICE_PIECES_MAX];
    int number[ICE_PIECES_MAX], drawn = 0, count = 0;
    for (int c = 0; c < corner_count; c++) {
        piece[c] = c;
    }
    for (int more = 1; more;) { /* the corners that triangles join have the lowest one's number */
        more = 0;
        for (int i = 0; i < total; i++) {
            const int *const c = triangles[i].corner;
            int low = piece[c[0]] < piece[c[1]] ? piece[c[0]] : piece[c[1]];
            low = piece[c[2]] < low ? piece[c[2]] : low;
            for (int k = 0; k < 3; k++) {
                more |= piece[c[k]] != low;
                piece[c[k]] = low;
            }
        }
    }
    for (int p = 0; p < corner_count && count < ICE_PIECES_MAX; p++) {
        Vec low = corners[p].at, high = low;
        int own_corners = 0;
        for (int c = 0; c < corner_count; c++) {
            if (piece[c] == p) {
                const Vec at = corners[c].at;
                low = (Vec){fminf(low.x, at.x), fminf(low.y, at.y), fminf(low.z, at.z)};
                high = (Vec){fmaxf(high.x, at.x), fmaxf(high.y, at.y), fmaxf(high.z, at.z)};
                own_corners++;
            }
        }
        if (own_corners >= 4 && high.x > low.x && high.y > low.y && high.z > low.z) {
            number[count] = p;
            lows[count] = low;
            highs[count++] = high;
        }
    }
    for (int p = 0; p < count; p++) {
        Vec low = lows[p], high = highs[p], half = scale(sub(high, low), 0.5f);
        /* As shares of its box, 0.85, 0.5 and 0.15 of the way up. */
        const float wide = (half.x + half.z) * 2.0f, high_up = cut_width(triangles, total, corners, piece, number[p], low.y + half.y * 1.7f) / wide;
        const float middle = cut_width(triangles, total, corners, piece, number[p], low.y + half.y) / wide;
        const float low_down = cut_width(triangles, total, corners, piece, number[p], low.y + half.y * 0.3f) / wide;
        const int shape = count > 1                            ? SKIES_ICE_BROAD /* the pieces make one wall */
                          : high_up < 0.3f                     ? SKIES_ICE_SPIKE
                          : low_down < 0.5f                    ? SKIES_ICE_WIDE_TOP
                          : high_up < 0.75f && low_down > 0.9f ? SKIES_ICE_PEAK
                          : middle > 0.93f && low_down > 0.8f  ? SKIES_ICE_BROAD
                                                               : SKIES_ICE_LUMP;
        /* The game's pieces stand flush; ice with worn corners has to reach into the next piece to leave no gap. */
        for (int other = 0; other < count; other++) {
            const Vec way = sub(add(lows[other], highs[other]), add(lows[p], highs[p]));
            const float deep_x = fminf(highs[p].x, highs[other].x) - fmaxf(lows[p].x, lows[other].x);
            const float deep_z = fminf(highs[p].z, highs[other].z) - fmaxf(lows[p].z, lows[other].z);
            const int joined = deep_x > fminf(half.x, (highs[other].x - lows[other].x) * 0.5f) * 0.33f && /* they stand in each other already */
                               deep_z > fminf(half.z, (highs[other].z - lows[other].z) * 0.5f) * 0.33f;
            if (other != p && !joined) {
                low.x = way.x < -half.x ? lows[p].x - half.x * 0.35f : low.x;
                high.x = way.x > half.x ? highs[p].x + half.x * 0.35f : high.x;
                low.z = way.z < -half.z ? lows[p].z - half.z * 0.35f : low.z;
                high.z = way.z > half.z ? highs[p].z + half.z * 0.35f : high.z;
            }
        }
        half = scale(sub(high, low), 0.5f);
        /* Quarter turns only: the shapes fill a box, and the shader's normals want its sides along the axes. */
        static const float sines[4] = {0.0f, 1.0f, 0.0f, -1.0f};
        const int turn = (int)(chance(&state) * 4.0f);
        const float sine = sines[turn & 3], cosine = sines[(turn + 1) & 3];
        const Vec at = scale(add(low, high), 0.5f);
        const SkiesFineRock ice = {
            .rows = {half.x * cosine, 0.0f, half.x * sine, at.x, 0.0f, half.y, 0.0f, at.y, -half.z * sine, 0.0f, half.z * cosine, at.z},
            .size = (half.x + half.y + half.z) / 3.0f, .number = chance(&state), .light = 1.0f, .shape = shape, .what = SKIES_ROCK_ICE};
        drawn |= skies_fine_rocks_draw((const char *)own + p, &ice, 1, NULL, (const float *)matrix_stack_top);
    }
    return drawn;
}

/* Draws the GPU stones that stand for a model the drawers are about to draw; 0 leaves it to them. */
static int fine_model(const NjChunkModel *own, Known *slot) {
    static Triangle triangles[TRIANGLES_MAX];
    static Corner corners[CORNERS_MAX];
    static int corner_of[CORNERS_MAX];
    Made *const made = slot->made;
    const float *const matrix = (const float *)matrix_stack_top;
    uint32_t painted, state = mix((uint32_t)((uintptr_t)own >> 2) ^ slot->seed);
    int corner_count, total;
    if (!skies_fine_rocks_ready()) {
        return 0;
    }
    if (slot->kind == SKIES_ROCKS_PEBBLES && made->stones_tried) {
        return skies_fine_rocks_draw(own, made->stones, made->stone_count, &made->spread, matrix);
    }
    if (slot->stone_made != 0) {
        return slot->stone_made > 0 && skies_fine_rocks_draw(own, &slot->stone, 1, NULL, matrix);
    }
    total = read_model((const uint32_t *)HOST(own->vlist), (const int16_t *)HOST(own->plist), slot->kind, triangles, corners, corner_of,
                       &corner_count, &painted);
    if (slot->kind == SKIES_ROCKS_PEBBLES) {
        made->stones_tried = 1;
        if (total != 0) {
            strew_stones(triangles, total, corners, slot->seed ^ (uint32_t)made->hash, made);
            for (int i = 0; i < made->stone_count; i++) {
                made->stones[i].what = slot->what;
            }
        }
        return skies_fine_rocks_draw(own, made->stones, made->stone_count, &made->spread, matrix);
    }
    if (total == 0) {
        slot->stone_made = -1;
        return 0; /* the clear box round a boulder */
    }
    if (slot->what == SKIES_ROCK_ICE) {
        return fine_ice(own, triangles, total, corners, corner_count, mix((uint32_t)made->hash)); /* the same in every build */
    }
    Vec low = corners[0].at, high = low;
    for (int c = 1; c < corner_count; c++) {
        const Vec at = corners[c].at;
        low = (Vec){fminf(low.x, at.x), fminf(low.y, at.y), fminf(low.z, at.z)};
        high = (Vec){fmaxf(high.x, at.x), fmaxf(high.y, at.y), fmaxf(high.z, at.z)};
    }
    Vec half = scale(sub(high, low), 0.5f);
    if (slot->kind == SKIES_ROCKS_CARDS) {
        const float reach = fmaxf(half.x, fmaxf(half.y, half.z)); /* a flat card has no depth of its own */
        half = (Vec){reach, reach, reach};
    }
    /* A shape reaches about its own unit from the middle, most ways a little less. */
    slot->stone = fine_stone(scale(add(low, high), 0.5f), scale(half, 1.05f), &state);
    slot->stone.what = slot->what;
    slot->stone_made = 1; /* the lists are the same as long as slot->made is */
    return skies_fine_rocks_draw(own, &slot->stone, 1, NULL, matrix);
}

/*
 * skies_rock_model (port; --rocks).
 * Game: the CPU drawers of a chunk model (chunk_cpu.c), for every model they draw.
 * In: the model; where its vertex and strip lists and the vertex buffer are held; the matrix in force.
 * Out: 1 when they are now a rock's, else 0 and unchanged. A sheet's are good until the next sheet's.
 * Side effects: makes the lists of a stone not drawn at that detail before; counts what is sent, and
 *   past the tick's budget gives the far stone, then none.
 * Confirmed: tools/scene/rocks_test.py. The levels and the budget answer a run on the Mac on
 *   2026-12-22, where every stone at full detail overran aurora's vertex buffer and the game stopped.
 */
int skies_rock_model(const void *model, void **vertices, void **strips, void **buffer) {
    const NjChunkModel *const own = (const NjChunkModel *)model;
    Known *slot = find(own);
    const Lists *lists;
    if (slot->model == NULL || slot->made == NULL || own->vlist == 0 || own->plist == 0) {
        return 0;
    }
    /* Another map's model can come to stand where a rock's was. */
    if (hash_lists((const uint32_t *)HOST(own->vlist), (const int16_t *)HOST(own->plist), slot->seed) != slot->made->hash || is_other(slot)) {
        return 0;
    }
    if (skies_rocks_fine) {
        static uint32_t no_vertices[2] = {0xFF, 0};
        static int16_t no_strips[2] = {0xFF, 0};
        if (!fine_model(own, slot)) {
            return 0;
        }
        *vertices = no_vertices;
        *strips = no_strips;
        return 1;
    }
    note_tick();
    if (slot->kind == SKIES_ROCKS_PEBBLES && !look.painted) {
        Sheet *const sheet = sheet_of(own, slot->made);
        if (sheet != NULL) {
            if (!assemble(own, sheet, vertices, strips)) {
                return 0; /* far off, or out of sight: the painted sheet */
            }
            *buffer = transformed;
            return 1;
        }
    }
    slot->level = level_for(own, slot->kind, slot->level);
    lists = lists_at(own, slot, load.sent > budget() ? LEVELS - 1 : slot->level);
    /* A small rock is few vertices, and its card would show edge on: skies_rock_solid has left it unturned. */
    if (lists->strips == NULL || (slot->kind != SKIES_ROCKS_CARDS && load.sent + lists->sent > budget() + BUDGET_MORE)) {
        return 0;
    }
    load.sent += lists->sent;
    *vertices = lists->vertices;
    *strips = lists->strips;
    *buffer = transformed;
    return 1;
}

/*
 * skies_rock_solid (port; --rocks).
 * Game: ninja_tree_draw_staged, which turns each model of a tree to face the camera, asks for each.
 * In: the model.
 * Out: 1 when it is a small rock drawn as a solid stone, which must stay as its node has it.
 * Side effects: may make the stone's lists.
 * Confirmed: the small rocks stand where the cards do (Mac, 2026-12-23). Drawing the group another way in place of this
 *   (route_object_draw_with_textures) turned the whole group to the camera, and its rocks away from
 *   their places (seen in a run on 2026-12-23).
 */
int skies_rock_solid(const void *model) {
    const NjChunkModel *const own = (const NjChunkModel *)model;
    Known *const slot = find(own);
    return slot->model != NULL && slot->made != NULL && slot->kind == SKIES_ROCKS_CARDS && own->vlist != 0 && own->plist != 0 &&
           hash_lists((const uint32_t *)HOST(own->vlist), (const int16_t *)HOST(own->plist), slot->seed) == slot->made->hash &&
           !is_other(slot) &&
           (skies_rocks_fine ? skies_fine_rocks_ready() : lists_at(own, slot, slot->level)->strips != NULL);
}

/*
 * skies_rocks_flying (port; --rocks).
 * Game: footprint_quad_task, for the rocks that fly past the ship inside a field, a flat picture each.
 * In: what tells the rock from others; its texture list, whose first picture it is; its place in the world; its size now; the ticks it has flown.
 * Out: 1 when a stone was drawn in its place, else 0: the picture is to be drawn.
 * Side effects: draws the stone.
 * Confirmed: hiding the pictures on the Mac (2026-12-25) took the blurred rocks of a field away, and the stones
 *   were where they had been.
 */
int skies_rocks_flying(const void *key, const void *textures, const float *place, float size, int age) {
    const float *const view = (const float *)matrix_stack_base;
    uint32_t state = mix((uint32_t)((uintptr_t)key >> 4));
    float matrix[12];
    static const void *last; /* one spawner's rocks have one list, looked at once a tick */
    static unsigned int last_tick;
    static const float *tint;
    if (textures != last || skies_vi_frames() != last_tick) {
        unsigned int prefix;
        const TextureImage *const image = image_in((const TextureList *)textures, 0, &prefix);
        tint = image != NULL ? tint_of(image, prefix) : NULL;
        last = textures;
        last_tick = skies_vi_frames();
    }
    const int what = tint != NULL ? what_is(tint[0], tint[2]) : SKIES_ROCK_BROWN;
    if (!skies_fine_rocks_ready() || what < 0 || what == SKIES_ROCK_ICE) {
        return 0;
    }
    if (size <= 0.0f) {
        return 1; /* not faded in yet */
    }
    for (int r = 0; r < 3; r++) {
        const float *const row = view + r * 4;
        matrix[r * 4 + 3] = row[0] * place[0] + row[1] * place[1] + row[2] * place[2] + row[3];
    }
    /* The rock in the picture fills three quarters of it. One about to pass the camera shrinks away, or it would fill
     * the screen and be gone in the next picture, where the flat one was a faint blur. */
    size *= 0.75f * fminf(fmaxf((-matrix[11] / size - 4.0f) / 3.0f, 0.0f), 1.0f);
    if (size <= 0.0f) {
        return 1;
    }
    SkiesFineRock stone = fine_stone((Vec){0.0f, 0.0f, 0.0f}, (Vec){size, size, size}, &state);
    stone.what = what;
    const float turn = (float)age * (0.04f + 0.05f * chance(&state)), sine = sinf(turn), cosine = cosf(turn);
    for (int r = 0; r < 3; r++) {
        const float *const row = view + r * 4;
        matrix[r * 4] = row[0] * cosine + row[1] * sine;
        matrix[r * 4 + 1] = row[1] * cosine - row[0] * sine;
        matrix[r * 4 + 2] = row[2];
    }
    /* The game draws these after the clouds' pass, which darkens the rest of the field in a storm. */
    skies_fine_rocks_late = 1;
    const int drawn = skies_fine_rocks_draw(key, &stone, 1, NULL, matrix);
    skies_fine_rocks_late = 0;
    return drawn;
}

/*
 * skies_rocks_configure (port): --rocks[=<name>=<value>,...]. Out: 0 for an unknown word.
 */
int skies_rocks_configure(const char *words) {
    look = plain;
    skies_rocks_fine = 1;
    while (words != NULL && *words != '\0') {
        const char *equals = strchr(words, '=');
        const char *end = strchr(words, ',');
        const size_t length = equals != NULL ? (size_t)(equals - words) : 0;
        const float value = equals != NULL ? strtof(equals + 1, NULL) : 0.0f;
#define WORD(name) (length == sizeof(name) - 1 && memcmp(words, name, length) == 0)
        if (WORD("detail") && value >= 1.0f && value <= DETAIL_MAX) {
            look.detail = (int)value;
        } else if (WORD("small") && value >= 0.0f && value <= DETAIL_MAX) {
            look.cards = value >= 1.0f;
            look.pebble = value >= 1.0f ? (int)value : look.pebble;
        } else if (WORD("pebbles") && value >= 0.0f && value <= 200.0f) {
            look.pebbles = (int)value;
        } else if (WORD("painted") && (value == 0.0f || value == 1.0f)) {
            look.painted = (int)value;
        } else if (WORD("gpu") && (value == 0.0f || value == 1.0f)) {
            skies_rocks_fine = (int)value;
        } else if (WORD("stones") && value >= 0.0f && value <= 2000.0f) {
            look.stones = (int)value;
        } else if (WORD("grit") && value >= 0.0f && value <= 4000.0f) {
            look.grit = (int)value;
        } else if (WORD("thick") && value >= 0.0f && value <= 8000.0f) {
            look.thick = (int)value;
        } else if (WORD("hole") && value >= 0.0f && value <= 200.0f) {
            look.hole = value;
        } else if (WORD("heal") && value >= 1.5f && value <= 30.0f) {
            look.heal = value;
        } else if (WORD("least") && value >= 0.5f && value <= 60.0f) {
            look.least = value;
        } else if (WORD("most") && value >= 0.5f && value <= 60.0f) {
            look.most = value;
        } else if (WORD("fine") && (value == 0.0f || value == 1.0f)) {
            look.fine = (int)value;
        } else if (WORD("strewn") && value >= 0.0f && value <= 200.0f) {
            look.strewn = value;
        } else if (WORD("round") && value >= 0.0f && value <= 1.0f) {
            look.round = value;
        } else if (WORD("chips") && value >= 0.0f && value <= CHIPS_MAX) {
            look.chips = (int)value;
        } else if (WORD("depth") && value >= 0.0f && value <= 0.8f) {
            look.depth = value;
        } else if (WORD("rough") && value >= 0.0f && value <= 0.5f) {
            look.rough = value;
        } else {
            return 0;
        }
#undef WORD
        words = end != NULL ? end + 1 : NULL;
    }
    skies_fine_rocks_wake(look.hole, look.heal);
    skies_rocks_on = 1;
    return 1;
}

/* skies_rocks_off (port): the rock fields are the game's own again from the next tick drawn (the launcher's
 * options over a running game, src/features/options/options.c). What was made for them is kept for the next time. */
void skies_rocks_off(void) {
    skies_rocks_on = 0;
    skies_rocks_restart();
}
