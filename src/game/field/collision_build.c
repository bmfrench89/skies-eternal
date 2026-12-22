/*
 * collision_build: building a collision volume list from a Ninja object tree..
 */

#include "guest.h"
#include "vec3f.h"

typedef signed int s32;
typedef float f32;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct Payload {
    GuestPtr geometry;
    GuestPtr attributes;
} Payload;

typedef struct Node {
    u32 flags;
    GuestPtr payload;
    Vec3f position;
    s32 rotation_x;
    s32 rotation_y;
    s32 rotation_z;
    Vec3f scale;
    GuestPtr child;
    GuestPtr next;
} Node;

typedef struct Header {
    u8 pad_00[0xC];
    s16 count_0C;
    u8 pad_0E[8];
    s16 size_16;
    u8 pad_18[0x1C];
} Header;

typedef struct Sphere {
    s32 kind;
    Vec3f center;
    f32 radius;
    u8 pad_14[0x10];
} Sphere;

typedef struct Capsule {
    s32 kind;
    Vec3f first;
    Vec3f second;
    f32 radius;
    u8 pad_20[0x1C];
} Capsule;

typedef struct Box {
    s32 kind;
    Vec3f corners[8];
    u8 pad_64[0x60];
} Box;

_Static_assert(sizeof(Payload) == 0x8, "Ninja models keep their retail layout");
_Static_assert(sizeof(Node) == 0x34, "Ninja objects keep their retail 0x34 bytes");

extern double __fabs(double value);
extern s32 ninja_count_vertices(void *geometry);
extern s32 ninja_gather_distinct_positions(Vec3f *points, void *geometry, s32 count);
extern s32 ninja_copy_positions(Vec3f *points, void *geometry, s32 count);
extern s16 *ninja_find_chunk_in_range(s16 *attributes, s16 minimum, s16 maximum);
extern void *arena_allocate_counted_flagged_list0(s32 heap, s32 size);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_transform_point(void *matrix, Vec3f *in, Vec3f *out);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_clear_rotation(void *matrix);
extern void render_matrix_clear_translation(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void *memset(void *destination, s32 value, u32 size);

void box_corners_sort_twin(Vec3f *records);
void *collision_list_from_tree(Node *parent);

/* --- 0x801C7A2C: sort a box's eight corners into the canonical order (twin) --- */

#define SWAP_WITH_TEMP(temp, left, right) \
    do { \
        (temp) = *(left); \
        *(left) = *(right); \
        *(right) = (temp); \
    } while (0)

/*
 * box_corners_sort_twin: sort a box's eight corners into the canonical order (twin).
 *
 * Game: the same code as box_corners_sort: by descending y, each half of four by ascending x, then
 *   four pair swaps on z.
 * In: eight points.
 * Out: none.
 * Side effects: reorders the points.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void box_corners_sort_twin(Vec3f *records)
{
    Vec3f temp[7];
    s32 i;
    s32 j;

    for (i = 0; i < 7; i++) {
        for (j = i + 1; j < 8; j++) {
            if (records[i].y < records[j].y) {
                SWAP_WITH_TEMP(temp[6], &records[j], &records[i]);
            }
        }
    }

    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 4; j++) {
            if (records[i].x > records[j].x) {
                SWAP_WITH_TEMP(temp[0], &records[j], &records[i]);
            }
        }
    }

    for (i = 4; i < 7; i++) {
        for (j = i + 1; j < 8; j++) {
            if (records[i].x > records[j].x) {
                SWAP_WITH_TEMP(temp[1], &records[j], &records[i]);
            }
        }
    }

    if (records[0].z < records[1].z) {
        SWAP_WITH_TEMP(temp[2], &records[1], &records[0]);
    }
    if (records[2].z > records[3].z) {
        SWAP_WITH_TEMP(temp[3], &records[3], &records[2]);
    }
    if (records[4].z < records[5].z) {
        SWAP_WITH_TEMP(temp[4], &records[5], &records[4]);
    }
    if (records[6].z > records[7].z) {
        SWAP_WITH_TEMP(temp[5], &records[7], &records[6]);
    }
}

/* --- 0x801C7D0C: build a collision volume list from a Ninja object tree --- */

/*
 * Departure from the decomp: the model file keeps its retail layout: an object's model,
 * child and sibling and a model's vertex and polygon lists are guest addresses
 * (model_chunk_apply_pof0), read with HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Counts the parent's children whose model has eight positions (eight vertices, or
 * 24 with eight distinct ones: ninja_count_vertices, ninja_gather_distinct_positions) by the attribute kind in
 * their polygon list (ninja_find_chunk_in_range: 1 sphere, 2 capsule, else box), allocates a
 * zeroed list of 0x34 bytes plus 0x24, 0x3C or 0xC4 per volume (arena_allocate_counted_flagged_list0; 0 when
 * none or on failure) with the count and size in its header, then under the
 * parent's and each child's transform writes each volume: a sphere's centre and
 * radius, a capsule's two ends and radius, or a box's eight corners. Returns the
 * list.
 */

static inline void collision_list_from_tree_box(Box *box, Vec3f *points)
{
    s32 i;

    box->kind = i = 0;
    for (; i < 8; i++) {
        render_matrix_transform_point(0, &points[i], &box->corners[i]);
    }
}

void *collision_list_from_tree(Node *parent)
{
    Header *result;
    s32 size;
    s32 other;
    Payload *payload;
    s32 one;
    s32 two;
    Node *node;
    Vec3f center;
    Vec3f points[9];
    Vec3f endpoint;
    u8 *cursor;
    s16 *attribute;
    u32 kind;
    s32 type;
    Node *child;

    two = 0;
    one = 0;
    other = 0;
    node = (Node *)HOST(parent->child);
    while (node != 0) {
        payload = (Payload *)HOST(node->payload);
        if (payload != 0) {
            type = ninja_count_vertices(HOST(payload->geometry));
            if (type == 0x18) {
                type = ninja_gather_distinct_positions(points, HOST(payload->geometry), 9);
            }
            if (type == 8) {
                attribute = ninja_find_chunk_in_range((s16 *)HOST(payload->attributes), 0x11, 0x17);
                kind = attribute != 0 ? (u32)(*attribute >> 11) & 7 : 0;
                if (kind == 1) {
                    one++;
                } else if (kind == 2) {
                    two++;
                } else {
                    other++;
                }
            }
        }
        node = (Node *)HOST(node->next);
    }

    size = other * 0xC4;
    size += two * 0x3C;
    size += one * 0x24;
    if (size == 0) {
        return 0;
    }
    cursor = arena_allocate_counted_flagged_list0(1, size + 0x34);
    if (cursor == 0) {
        return 0;
    }
    memset(cursor, 0, size + 0x34);
    ((Header *)cursor)->count_0C = other;
    ((Header *)cursor)->count_0C += one;
    ((Header *)cursor)->count_0C += two;
    ((Header *)cursor)->size_16 = size + 0x34;
    result = (Header *)cursor;
    cursor = (u8 *)result + 0x34;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_translate(0, parent->position.x, parent->position.y, parent->position.z);
    render_matrix_rotate_zyx(0, parent->rotation_x, parent->rotation_y, parent->rotation_z);
    render_matrix_scale(0, parent->scale.x, parent->scale.y, parent->scale.z);
    for (child = (Node *)HOST(parent->child); child != 0; child = (Node *)HOST(child->next)) {
        payload = (Payload *)HOST(child->payload);
        if (payload == 0) {
            continue;
        }
        type = ninja_count_vertices(HOST(payload->geometry));
        if (type == 8) {
            ninja_copy_positions(points, HOST(payload->geometry), 8);
        } else if (type == 0x18) {
            type = ninja_gather_distinct_positions(points, HOST(payload->geometry), 9);
        }
        if (type != 8) {
            continue;
        }
        box_corners_sort_twin(points);
        attribute = ninja_find_chunk_in_range((s16 *)HOST(payload->attributes), 0x11, 0x17);
        kind = attribute != 0 ? (u32)(*attribute >> 11) & 7 : 0;
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_translate(0, child->position.x, child->position.y, child->position.z);
        render_matrix_rotate_zyx(0, child->rotation_x, child->rotation_y, child->rotation_z);
        render_matrix_scale(0, child->scale.x, child->scale.y, child->scale.z);
        if (kind == 1) {
            Sphere *sphere = (Sphere *)cursor;

            cursor += sizeof(Sphere);
            sphere->kind = 1;
            sphere->radius = __fabs(points[3].x - points[0].x);
            sphere->radius *= 0.5f;
            center.x = points[0].x + sphere->radius;
            center.y = points[0].y - sphere->radius;
            center.z = points[0].z - sphere->radius;
            render_matrix_transform_point(0, &center, &sphere->center);
            render_matrix_clear_translation(0);
            render_matrix_clear_rotation(0);
            center.x = sphere->radius;
            center.z = 0.0f;
            center.y = 0.0f;
            render_matrix_transform_point(0, &center, points);
            sphere->radius = points[0].x;
        } else if (kind == 2) {
            Capsule *capsule = (Capsule *)cursor;

            capsule->kind = 2;
            capsule->radius = __fabs(points[3].x - points[0].x);
            capsule->radius *= 0.5f;
            cursor += sizeof(Capsule);
            endpoint.x = points[0].x + capsule->radius;
            endpoint.y = points[0].y;
            endpoint.z = points[0].z - capsule->radius;
            render_matrix_transform_point(0, &endpoint, &capsule->first);
            endpoint.x = points[4].x + capsule->radius;
            endpoint.y = points[4].y;
            endpoint.z = points[4].z - capsule->radius;
            render_matrix_transform_point(0, &endpoint, &capsule->second);
        } else {
            Box *box = (Box *)cursor;

            cursor += sizeof(Box);
            collision_list_from_tree_box(box, points);
        }
        render_matrix_pop();
    }
    render_matrix_pop();
    return result;
}
