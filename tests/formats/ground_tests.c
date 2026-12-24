/*
 * The walkable floors tools/models/ground.py writes, asked about by the game's own code.
 * tests/formats/ground_cases.py makes up the model files and runs this on them.
 *
 * Each file goes through the game's model_load_relocate_mld (so model_data.c's conversion
 * and model_file.c's relocation), ground_pool_register and ground_test_position, which
 * applies the record's transform and asks model_probe.c. The answers over a lattice of
 * points are compared with what the input triangles give by the plain geometry here: the
 * highest face under the point, the highest at or below it, the nearest to it; the same
 * height and flags, or nothing. Nothing from a disc.
 *
 * Compiled from the game's units: model_load, model_file, model_chunk, model_probe,
 * collision_tests, matrix, geometry, setup and formats/model_data.c. Unreached functions
 * are dropped by the linker. Stubbed, and why the answers do not depend on it:
 *   - the SDK's matrix calls (PSMTXCopy, Concat, Inverse, RotRad, Trans, Scale, MultVec,
 *     Identity): aurora's in the port, not the game's code; written plainly below;
 *   - light_bank1/2_to_view_space: they move lights into view space, no matrix or floor;
 *   - the retail data the code reads: the chunk tags and kinds (as model_data.c lists
 *     them), the matrix stack's variables, the pool table, and the ones digit's codes,
 *     which are made up here (the disc's are not in the repository; the queries only
 *     carry the value through the table);
 *   - the arena (a bump allocator in the made-up MEM1), the log and exit, and the
 *     map-object hook (off without --map-objects).
 */

#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/game/include/guest.h"

/* --- the guest memory the units read through HOST() --- */

#define ARENA_SIZE (48u << 20)
#define MEM1_GUEST 0x90000000u

unsigned char *skies_mem1_host;
static size_t arena_used;

unsigned int skies_guest_address_slow(const void *host) {
    if (host == NULL) {
        return 0;
    }
    fprintf(stderr, "a host address outside the arena\n");
    exit(1);
}

void *skies_host_address_slow(unsigned int guest) {
    if (guest == 0) {
        return NULL;
    }
    fprintf(stderr, "guest address 0x%08X outside the arena\n", guest);
    exit(1);
}

/* This file is built without the prelude, which has these inline for the units. */
unsigned int skies_guest_address(const void *host) {
    return (uintptr_t)host - (uintptr_t)skies_mem1_host < ARENA_SIZE
               ? MEM1_GUEST + (unsigned int)((const unsigned char *)host - skies_mem1_host)
               : skies_guest_address_slow(host);
}

void *skies_host_address(unsigned int guest) {
    return guest - MEM1_GUEST < ARENA_SIZE ? skies_mem1_host + (guest - MEM1_GUEST) : skies_host_address_slow(guest);
}

void *arena_allocate_tracked(uint32_t size) {
    void *memory;
    arena_used = (arena_used + 31) & ~(size_t)31;
    if (arena_used + size > ARENA_SIZE) {
        fprintf(stderr, "arena full\n");
        exit(1);
    }
    memory = skies_mem1_host + arena_used;
    arena_used += size;
    return memory;
}

void arena_free_list0_clone(void *memory) { (void)memory; }

/* --- the log and the hooks --- */

void skies_log(int level, const char *module, const char *format, ...) {
    va_list args;
    if (level < 3) { /* below SKIES_LOG_ERROR */
        return;
    }
    va_start(args, format);
    fprintf(stderr, "%s: ", module);
    vfprintf(stderr, format, args);
    fputc('\n', stderr);
    va_end(args);
}

void skies_exit(int status) { exit(status); }
void skies_map_objects_capture(void *file, unsigned int length) { (void)file, (void)length; }
void debug_print_compiled_out(const char *message, ...) { (void)message; }
void light_bank1_to_view_space(void) {}
void light_bank2_to_view_space(void) {}

/* --- retail data --- */

struct {
    uint32_t tag, unused;
    int16_t kind, pad;
} model_chunk_kinds[8] = {
    {0x4E4A434D, 0, 0, 0}, {0x4E4A424D, 0, 1, 0}, {0x4E4A544C, 0, 2, 0}, {0x4E4D444D, 0, 3, 0},
    {0x474F424A, 0, 4, 0}, {0x674F424A, 0, 5, 0}, {0x47524E44, 0, 6, 0}, {0x67524E44, 0, 7, 0},
};

static const uint16_t ones[10] = {0, 0x4000, 0x4800, 0x0400, 0x0800, 0x0100, 0x0200, 0x2000, 0x6000, 0x6800};
uint16_t ground_attribute_ones_codes[10] = {0, 0x4000, 0x4800, 0x0400, 0x0800, 0x0100, 0x0200, 0x2000, 0x6000, 0x6800};

void *matrix_stack_top, *matrix_stack_base;
int32_t render_matrix_capacity, render_matrix_depth, loaded_position_matrix;
unsigned char identity_matrix[0x30];
float lbl_8034D178;
const char ground_pool_register_message[] = "";

struct PoolEntry {
    GuestPtr resources, allocation;
    uint16_t selector;
    int16_t count, entries, unused;
};
static struct PoolEntry pools[8];
void *collision_pool_table = pools;
int16_t collision_pool_count = 8, collision_pools_registered;

/* --- the SDK's matrices: 3 rows of 4, column vectors --- */

typedef float Mtx[3][4];
typedef struct Vec {
    float x, y, z;
} Vec;

void fn_80238B00(Mtx m) {
    memset(m, 0, sizeof(Mtx));
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
}

void fn_80238B2C(Mtx source, Mtx destination) { memmove(destination, source, sizeof(Mtx)); }

void fn_80238B60(Mtx a, Mtx b, Mtx out) {
    Mtx r;
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++) {
            r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + (j == 3 ? a[i][3] : 0.0f);
        }
    }
    memcpy(out, r, sizeof(Mtx));
}

unsigned int fn_80238C7C(Mtx m, Mtx out) {
    Mtx r;
    float det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
                m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    int i, j;
    if (det == 0.0f) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            int a = (j + 1) % 3, b = (j + 2) % 3, c = (i + 1) % 3, d = (i + 2) % 3;
            r[i][j] = (m[a][c] * m[b][d] - m[a][d] * m[b][c]) / det;
        }
        r[i][3] = -(r[i][0] * m[0][3] + r[i][1] * m[1][3] + r[i][2] * m[2][3]);
    }
    memcpy(out, r, sizeof(Mtx));
    return 1;
}

void fn_80238D74(Mtx m, int axis, float angle) {
    float s = sinf(angle), c = cosf(angle);
    int i = axis == 'X' ? 1 : axis == 'Y' ? 2 : 0, j = (i + 1) % 3;
    fn_80238B00(m);
    m[i][i] = m[j][j] = c;
    m[i][j] = -s;
    m[j][i] = s;
}

void fn_80238FB4(Mtx m, float x, float y, float z) {
    fn_80238B00(m);
    m[0][3] = x, m[1][3] = y, m[2][3] = z;
}

void fn_80238FE8(Mtx m, float x, float y, float z) {
    fn_80238B00(m);
    m[0][0] = x, m[1][1] = y, m[2][2] = z;
}

void fn_802390B4(Mtx m, const Vec *in, Vec *out) {
    Vec v = *in;
    out->x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3];
    out->y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3];
    out->z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3];
}

/* --- the game's entry points --- */

extern void model_load_relocate_mld(void *header);
extern void render_matrix_stack_setup(void *base, uint32_t capacity);
extern int16_t ground_pool_register(uint32_t selector, void *header);
extern int32_t ground_test_position(void *resource, void *point, void *state);

typedef struct State {
    Vec corners[3]; /* world space */
    uint16_t flags; /* 0x24, turned into the game's code on a hit */
    uint8_t unused[0x0A];
    uint16_t query; /* 0x30: 1 at or below, 4 nearest, 0 under */
    uint16_t pad[3];
} State;

enum { UNDER = 0, AT_OR_BELOW = 1, NEAREST = 4 };

/* --- a case --- */

typedef struct Triangle {
    double p[3][3];
    int flags;
    double up; /* y of the unit normal */
} Triangle;

typedef struct Case {
    char name[64], file[512];
    double band, tolerance; /* how close to an edge may go either way; height error */
    double position[3], rotation[3], scale[3];
    Triangle *triangles;
    int count;
    double m[3][3]; /* record space to world, without the translation */
} Case;

static long queries, hits, skipped;
static int failures;

static unsigned code_of(int value) {
    unsigned code = ones[value % 10];
    if (value >= 10) {
        code |= (unsigned)(value / 10 % 10);
    }
    if (value >= 100) {
        code |= (unsigned)(value / 100 % 10) << 4;
    }
    if (value >= 1000 && value / 1000 % 10 != 0) {
        code += 0x8000u + 0x200u * (unsigned)(value / 1000 % 10 - 1);
    }
    return code & 0xFFFF;
}

/* The record's transform as ground_test_position applies it: scale, then turns about
 * Z, X and Y (in that order of a point), then the position. */
static void record_matrix(Case *c) {
    double m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    static const int axes[3] = {1, 0, 2}; /* Y X Z, post-multiplied */
    int n, i, j, k;
    for (n = 0; n < 3; n++) {
        int axis = axes[n];
        double angle = (float)(int32_t)(182.04445f * (float)c->rotation[axis]) * 9.587378e-5f;
        double turn[3][3] = {{0}}, r[3][3];
        int a = (axis + 1) % 3, b = (axis + 2) % 3;
        turn[axis][axis] = 1;
        turn[a][a] = turn[b][b] = cos(angle);
        turn[a][b] = -sin(angle);
        turn[b][a] = sin(angle);
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                for (r[i][j] = 0, k = 0; k < 3; k++) {
                    r[i][j] += m[i][k] * turn[k][j];
                }
            }
        }
        memcpy(m, r, sizeof(m));
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            c->m[i][j] = m[i][j] * c->scale[j];
        }
    }
}

static void to_world(const Case *c, const double local[3], double world[3]) {
    int i;
    for (i = 0; i < 3; i++) {
        world[i] = c->position[i] + c->m[i][0] * local[0] + c->m[i][1] * local[1] + c->m[i][2] * local[2];
    }
}

/* The transform is a turn after a scale, so its inverse is the transpose over the squares. */
static void to_local(const Case *c, const Vec *world, double local[3]) {
    double d[3] = {world->x - c->position[0], world->y - c->position[1], world->z - c->position[2]};
    int i;
    for (i = 0; i < 3; i++) {
        local[i] = (c->m[0][i] * d[0] + c->m[1][i] * d[1] + c->m[2][i] * d[2]) / (c->scale[i] * c->scale[i]);
    }
}

static double plane_height(const double p[3][3], double x, double z) {
    double u[3], v[3], n[3];
    int i;
    for (i = 0; i < 3; i++) {
        u[i] = p[1][i] - p[0][i];
        v[i] = p[2][i] - p[0][i];
    }
    n[0] = u[1] * v[2] - u[2] * v[1];
    n[1] = u[2] * v[0] - u[0] * v[2];
    n[2] = u[0] * v[1] - u[1] * v[0];
    return p[0][1] - (n[0] * (x - p[0][0]) + n[2] * (z - p[0][2])) / n[1];
}

/* How far inside the triangle (x, z) is, seen from above; negative outside. An upward
 * face is anticlockwise from above. */
static double depth(const Triangle *t, double x, double z) {
    double least = 1e30;
    int i;
    for (i = 0; i < 3; i++) {
        const double *p = t->p[i], *q = t->p[(i + 1) % 3];
        double dx = q[0] - p[0], dz = q[2] - p[2];
        double d = -(dx * (z - p[2]) - dz * (x - p[0])) / sqrt(dx * dx + dz * dz);
        if (d < least) {
            least = d;
        }
    }
    return least;
}

typedef struct Under {
    double height;
    unsigned code;
    int sure; /* inside by more than the band */
} Under;

#define MAX_UNDER 64

/* The faces under or over (x, z). Returns -1 for a point on the line of a vertical face:
 * the game's test has no area there and takes the whole line (model_probe.c
 * triangle_contains_xz), so either answer is the game's. */
static int faces_at(const Case *c, double x, double z, Under *out) {
    int i, n = 0;
    for (i = 0; i < c->count; i++) {
        const Triangle *t = &c->triangles[i];
        if (fabs(t->up) < 1e-6) {
            const double *p = t->p[0], *q = fabs(t->p[1][0] - p[0]) + fabs(t->p[1][2] - p[2]) > 1e-9 ? t->p[1] : t->p[2];
            double dx = q[0] - p[0], dz = q[2] - p[2];
            if (fabs(dx * (z - p[2]) - dz * (x - p[0])) / sqrt(dx * dx + dz * dz) <= c->band + 1e-3) {
                return -1;
            }
        } else if (t->up > 0) {
            double d = depth(t, x, z);
            if (d >= -c->band - 1e-7 && n < MAX_UNDER) {
                out[n].height = plane_height(t->p, x, z);
                out[n].code = code_of(t->flags);
                out[n].sure = d >= c->band - 1e-7;
                n++;
            }
        }
    }
    return n;
}

static void fail(const Case *c, const char *what, int query, const double p[3], double got, unsigned code) {
    if (failures++ < 12) {
        fprintf(stderr, "%s: %s (query %d) at local (%g, %g, %g): got %g, 0x%04X\n", c->name, what, query, p[0], p[1],
                p[2], got, code);
    }
}

/* One question, and whether the game's answer is one the faces allow. */
static void ask(const Case *c, void *resource, const double p[3], int query, const Under *faces, int n) {
    State state;
    double world[3], hit[3][3], height, best = 0;
    Vec point;
    int i, k, found, must = 0, may = 0;
    const double slack = 0.01; /* a point this close to a face's height may be above or below it */

    to_world(c, p, world);
    point.x = (float)world[0], point.y = (float)world[1], point.z = (float)world[2];
    memset(&state, 0, sizeof(state));
    state.query = (uint16_t)query;
    state.corners[0].x = NAN;
    found = ground_test_position(resource, &point, &state);
    /* The nearest query answers 1 and writes nothing outside the grid and in empty cells. */
    if (isnan(state.corners[0].x)) {
        found = 0;
    }
    queries++;

    for (i = 0; i < n; i++) {
        double key;
        if (query == AT_OR_BELOW && faces[i].height > p[1] + slack) {
            continue;
        }
        may++;
        if (!faces[i].sure || (query == AT_OR_BELOW && faces[i].height > p[1] - slack)) {
            continue;
        }
        key = query == NEAREST ? -fabs(faces[i].height - p[1]) : faces[i].height;
        if (!must || key > best) {
            best = key;
        }
        must = 1;
    }
    if (!found) {
        if (must) {
            fail(c, "no floor where there is one", query, p, 0, 0);
        }
        return;
    }
    hits++;
    for (k = 0; k < 3; k++) {
        to_local(c, &state.corners[k], hit[k]);
    }
    height = plane_height((const double(*)[3])hit, p[0], p[2]);
    if (!may) {
        fail(c, "a floor where there is none", query, p, height, state.flags);
        return;
    }
    for (i = 0; i < n; i++) {
        double key = query == NEAREST ? -fabs(faces[i].height - p[1]) : faces[i].height;
        if (query == AT_OR_BELOW && faces[i].height > p[1] + slack) {
            continue;
        }
        if (fabs(faces[i].height - height) <= c->tolerance && faces[i].code == state.flags &&
            (!must || key >= best - c->tolerance)) {
            return;
        }
    }
    fail(c, "the wrong height or flags", query, p, height, state.flags);
}

static void probe(const Case *c, void *resource, int grid, double x, double z) {
    Under faces[MAX_UNDER];
    double ys[16];
    double p[3] = {x, 0, z};
    int n = faces_at(c, x, z, faces), count = 0, i;

    if (n < 0) {
        skipped++;
        return;
    }
    ys[count++] = 1e4;
    ys[count++] = -1e4;
    ys[count++] = 0.25;
    for (i = 0; i < n && count + 2 <= 16; i++) {
        ys[count++] = faces[i].height + 0.5;
        ys[count++] = faces[i].height - 0.5;
    }
    ask(c, resource, p, UNDER, faces, n);
    for (i = 0; i < count; i++) {
        p[1] = ys[i];
        ask(c, resource, p, AT_OR_BELOW, faces, n);
        if (grid) {
            ask(c, resource, p, NEAREST, faces, n);
        }
    }
}

static unsigned char *load(const char *path) {
    FILE *f = fopen(path, "rb");
    unsigned char *block;
    long length;
    GuestPtr guest;
    if (f == NULL || fseek(f, 0, SEEK_END) != 0 || (length = ftell(f)) < 0x20) {
        fprintf(stderr, "cannot read %s\n", path);
        exit(1);
    }
    /* the tracked arena's header, which gives the loader the block's size */
    block = arena_allocate_tracked((uint32_t)length + 0x20);
    guest = GUEST(block + 0x20);
    memcpy(block, &guest, 4);
    memcpy(block + 4, &(uint32_t){(uint32_t)length}, 4);
    rewind(f);
    if (fread(block + 0x20, 1, (size_t)length, f) != (size_t)length) {
        fprintf(stderr, "short read of %s\n", path);
        exit(1);
    }
    fclose(f);
    return block + 0x20;
}

static void run(Case *c) {
    unsigned char *file, *stack;
    unsigned char *resource, *entry;
    const unsigned char *grid = NULL;
    double low[3] = {1e30, 1e30, 1e30}, high[3] = {-1e30, -1e30, -1e30};
    double step, x, z;
    GuestPtr address;
    int16_t kind, slot;
    int i, k, a;
    long before = hits, failed = failures;

    arena_used = 0;
    memset(pools, 0, sizeof(pools));
    stack = arena_allocate_tracked(0x30 * 32 + 32);
    fn_80238B00((void *)identity_matrix);
    render_matrix_stack_setup(stack, 30);
    file = load(c->file);
    model_load_relocate_mld(file);
    slot = ground_pool_register(1, file);
    if (slot < 0) {
        fprintf(stderr, "%s: no floor was registered\n", c->name);
        failures++;
        return;
    }
    resource = HOST(pools[slot].resources);
    memcpy(&address, resource + 8, 4); /* the record's first floor: {body, kind, index} */
    entry = HOST(address);
    memcpy(&kind, entry + 4, 2);
    memcpy(&address, entry, 4);
    if (kind == 1) {
        grid = HOST(address);
    }

    record_matrix(c);
    for (i = 0; i < c->count; i++) {
        Triangle *t = &c->triangles[i];
        double u[3], v[3], n[3];
        for (a = 0; a < 3; a++) {
            u[a] = t->p[1][a] - t->p[0][a];
            v[a] = t->p[2][a] - t->p[0][a];
            for (k = 0; k < 3; k++) {
                low[a] = fmin(low[a], t->p[k][a]);
                high[a] = fmax(high[a], t->p[k][a]);
            }
        }
        n[0] = u[1] * v[2] - u[2] * v[1];
        n[1] = u[2] * v[0] - u[0] * v[2];
        n[2] = u[0] * v[1] - u[1] * v[0];
        t->up = n[1] / sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    }

    /* A lattice over the floor and a margin, in half units when it is small. */
    step = ceil(fmax(high[0] - low[0], high[2] - low[2]) / 48) / 2;
    step = step < 0.5 ? 0.5 : step;
    for (x = floor(low[0]) - 3; x <= high[0] + 3; x += step) {
        for (z = floor(low[2]) - 3; z <= high[2] + 3; z += step) {
            probe(c, resource, grid != NULL, x, z);
        }
    }
    /* Every corner, edge and face, shared ones among them. */
    for (i = 0; i < c->count; i += 1 + c->count / 500) {
        const Triangle *t = &c->triangles[i];
        for (k = 0; k < 3; k++) {
            const double *p = t->p[k], *q = t->p[(k + 1) % 3];
            probe(c, resource, grid != NULL, p[0], p[2]);
            probe(c, resource, grid != NULL, (p[0] + q[0]) / 2, (p[2] + q[2]) / 2);
        }
        probe(c, resource, grid != NULL, (t->p[0][0] + t->p[1][0] + t->p[2][0]) / 3,
              (t->p[0][2] + t->p[1][2] + t->p[2][2]) / 3);
    }
    /* The grid's cell edges, a hair to each side of them, and well outside the grid. */
    if (grid != NULL) {
        float origin[2];
        int16_t shape[4]; /* columns, rows, cell width, cell depth */
        memcpy(origin, grid + 8, 8);
        memcpy(shape, grid + 0x10, 8);
        for (i = 0; i <= shape[0]; i += 1 + shape[0] / 40) {
            for (k = 0; k <= shape[1]; k += 1 + shape[1] / 40) {
                double edge_x = origin[0] + (double)i * shape[2], edge_z = origin[1] + (double)k * shape[3];
                probe(c, resource, 1, edge_x, edge_z);
                probe(c, resource, 1, edge_x + 0.125, edge_z - 0.125);
                probe(c, resource, 1, edge_x - 0.125, edge_z + 0.125);
            }
        }
        probe(c, resource, 1, low[0] - 500, low[2] - 500);
        probe(c, resource, 1, high[0] + 500, high[2] + 500);
    }
    printf("%-22s %s %5d faces  %7ld hits%s\n", c->name, grid ? "GRND" : "GOBJ", c->count, hits - before,
           failures > failed ? "  FAILED" : "");
    if (hits - before == 0) {
        fprintf(stderr, "%s: nothing was ever found\n", c->name);
        failures++;
    }
}

int main(int argc, char **argv) {
    char word[32], path[600];
    FILE *list;
    Case c;
    int cases = 0, room = 0;

    if (argc != 2) {
        fprintf(stderr, "usage: ground_tests <folder of ground_cases.py>\n");
        return 2;
    }
    skies_mem1_host = malloc(ARENA_SIZE);
    snprintf(path, sizeof(path), "%s/cases.txt", argv[1]);
    list = fopen(path, "r");
    if (skies_mem1_host == NULL || list == NULL) {
        fprintf(stderr, "cannot read %s\n", path);
        return 1;
    }
    memset(&c, 0, sizeof(c));
    while (fscanf(list, "%31s", word) == 1) {
        if (strcmp(word, "case") == 0) {
            char file[128];
            c.count = 0;
            if (fscanf(list, "%63s %127s %lf %lf", c.name, file, &c.band, &c.tolerance) != 4) {
                return 1;
            }
            snprintf(c.file, sizeof(c.file), "%s/%s", argv[1], file);
        } else if (strcmp(word, "record") == 0) {
            if (fscanf(list, "%lf %lf %lf %lf %lf %lf %lf %lf %lf", &c.position[0], &c.position[1], &c.position[2],
                       &c.rotation[0], &c.rotation[1], &c.rotation[2], &c.scale[0], &c.scale[1], &c.scale[2]) != 9) {
                return 1;
            }
        } else if (strcmp(word, "tri") == 0) {
            Triangle *t;
            int k;
            if (c.count == room) {
                room = room ? 2 * room : 256;
                c.triangles = realloc(c.triangles, (size_t)room * sizeof(*c.triangles));
                if (c.triangles == NULL) {
                    return 1;
                }
            }
            t = &c.triangles[c.count++];
            for (k = 0; k < 3; k++) {
                if (fscanf(list, "%lf %lf %lf", &t->p[k][0], &t->p[k][1], &t->p[k][2]) != 3) {
                    return 1;
                }
            }
            if (fscanf(list, "%d", &t->flags) != 1) {
                return 1;
            }
        } else if (strcmp(word, "end") == 0) {
            run(&c);
            cases++;
        } else {
            return 1;
        }
    }
    fclose(list);
    free(c.triangles);
    free(skies_mem1_host);
    printf("%d cases, %ld questions, %ld hits, %ld points on a wall's line left out, %d wrong\n", cases, queries, hits,
           skipped, failures);
    return failures != 0 || cases == 0;
}
