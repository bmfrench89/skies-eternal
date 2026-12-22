/*
 * vertex_set: a model's vertices gathered into a set that effects move.
 *
 * vertex_set_build walks an object tree and builds a set: a 0x50-byte header, one record
 * for each vertex list and a 0x1C-byte entry for each vertex (vertex_set.h).
 * 0x801DFA9C to 0x801DFDB0 copy positions between the set and the model and move
 * them along their waves (water, cloth). 0x801DFE48 to 0x801E0CB8 are the two
 * projection effects: each vertex inside a box is pulled towards its projection on
 * a point's line or on a plane.
 */

#include "vertex_set.h"
#include "vec3f.h"

typedef signed int s32;

typedef signed short s16;
typedef unsigned short u16;
typedef float f32;
typedef unsigned char u8;

typedef struct VertexSetOwner {
    char pad_00[2];
    s16 field_02;
    char pad_04[0x48];
    GuestPtr records_4C;
} VertexSetOwner;

typedef struct VertexSetHeader {
    u16 field_00;
    u16 field_02;
    f32 field_04;
    f32 field_08;
    f32 field_0C;
    f32 field_10;
    f32 field_14;
    f32 field_18;
    f32 field_1C;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2C;
    f32 field_30;
    f32 field_34;
    f32 field_38;
    f32 field_3C;
    f32 field_40;
    f32 field_44;
    GuestPtr tree_48;
    GuestPtr records_4C;
} VertexSetHeader;

typedef struct WaveEntry {
    f32 phase;
    f32 base[3];
    f32 amplitude[3];
} WaveEntry;

typedef struct WaveScale {
    f32 frequency;
    f32 amplitude;
} WaveScale;

typedef struct WaveSet {
    u8 pad_00[2];
    s16 field_02;
    u8 pad_04[0x18];
    float field_1C;
    float field_20;
    float field_24;
    u8 pad_28[0x24];
    GuestPtr records_4C;
} WaveSet;

typedef struct Box {
    Vec3f min;
    Vec3f max;
    f32 radius;
} Box;

typedef struct Plane {
    Vec3f point;
    Vec3f normal;
} Plane;

typedef struct ProjectedVertex {
    f32 distance;
    Vec3f position;
    Vec3f direction;
} ProjectedVertex;

typedef struct ProjectionPoint {
    Vec3f position;
    Vec3f direction;
} ProjectionPoint;

typedef struct ProjectionBounds {
    Vec3f minimum;
    Vec3f maximum;
    f32 radius;
} ProjectionBounds;

typedef struct ProjectionSet {
    u8 pad_00[4];
    u8 field_04[0x28];
    u8 field_2C[0x1C];
    GuestPtr tree_48;
    GuestPtr records_4C;
} ProjectionSet;

typedef struct PlaneBounds {
    Vec3f min;
    Vec3f max;
    f32 scale;
} PlaneBounds;

_Static_assert(sizeof(VertexSetOwner) == VERTEX_SET_HEADER, "a vertex set's header is 0x50 bytes");
_Static_assert(sizeof(VertexSetHeader) == VERTEX_SET_HEADER, "a vertex set's header is 0x50 bytes");
_Static_assert(sizeof(WaveEntry) == VERTEX_SET_ENTRY, "a vertex set entry is 0x1C bytes");
_Static_assert(sizeof(WaveSet) == VERTEX_SET_HEADER, "a vertex set's header is 0x50 bytes");
_Static_assert(sizeof(ProjectedVertex) == VERTEX_SET_ENTRY, "a vertex set entry is 0x1C bytes");
_Static_assert(sizeof(ProjectionSet) == VERTEX_SET_HEADER, "a vertex set's header is 0x50 bytes");

extern Plane box_attenuation_face_planes[];

extern s32 ninja_vertex_stride_words(s32 type);
extern void *ninja_find_first_vertex_chunk(void *list);
extern s32 ninja_count_vertices(void *list);
extern void arena_free_list0_clone(void *object);
extern void *arena_allocate_tracked(s32 size);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 geometry_parallel_planes_distance(const Plane *ray, const Plane *plane, Vec3f *out);
extern f32 geometry_point_line_distance(Vec3f *point, Plane *plane, Vec3f *intersection);
extern void geometry_point_plane_distance(Vec3f *input, Vec3f *matrix, Vec3f *output);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(const void *matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_transform_direction(void *matrix, f32 *source, Vec3f *destination);
extern void render_matrix_copy_current_out(f32 matrix[4][4]);
extern s32 render_matrix_invert(f32 matrix[4][4]);
extern void render_matrix_rotate_zyx(s32 matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(int matrix);
extern f32 vector_normalise(f32 *vector);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);

void *vertex_set_fill_from_tree(VertexSetNode *node, VertexSetRecord **cursor, void *destination);
void vertex_set_count(VertexSetNode *node, s32 *index, s32 *count);
void vertex_set_free(VertexSetOwner *object);
void *vertex_set_build(VertexSetNode *tree);
s32 vertex_set_write_back(VertexSetRecord *records, s32 count);
s32 vertex_set_copy_positions(VertexSetRecord *records, s32 count);
void vertex_set_move_along_waves(WaveScale *scale, VertexSetRecord *records, s32 count, f32 offset);
void vertex_set_advance_wave(WaveSet *state);
f32 vertex_set_box_attenuation(const Vec3f *point, const Box *box);
void vertex_set_move_toward_point(ProjectedVertex *output, ProjectionPoint *point, void *matrix, ProjectionBounds *bounds);
VertexSetRecord *vertex_set_second_projection_walk(Plane *plane, VertexSetNode *node, VertexSetRecord *output, void *bounds);
void vertex_set_run_second_projection(ProjectionSet *state);
void vertex_set_move_toward_plane(ProjectedVertex *result, Plane *plane, void *matrix, PlaneBounds *bounds);
VertexSetRecord *vertex_set_projection_walk(Plane *plane, VertexSetNode *node, VertexSetRecord *output, void *bounds);
void vertex_set_run_projection(ProjectionSet *state);

/* --- 0x801DF500: fill a vertex set from an object tree --- */

/*
 * Departure from the decomp: the tree and the set keep their retail layouts (vertex_set.h), so the
 * records are 0xC bytes with guest addresses, where the decomp's 24-byte host records
 * at a 0xC stride overlapped one another and the vertex entries.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * For each object with a vertex list (in tree order: the object, its children unless
 * flag 0x10, its siblings), points the next record at the list's first vertex chunk
 * and at `destination`, copies the list's positions into the entries (vertex_set_copy_positions),
 * clears the record's count and moves `destination` past the list's vertices.
 * Returns the next free entry.
 */

/*
 * vertex_set_fill_from_tree: fills a vertex set's records from a Ninja object tree.
 *
 * Game: builds the movable copy of a model's vertices that a wave and a projection effect move
 *   (arriving at Shrine Island builds one; the development notes).
 * In: node, the object tree (retail layout); cursor, the next record; destination, the next
 *   free vertex entry.
 * Out: the next free entry.
 * Side effects: for each object with a vertex list, sets a 0xC-byte record (list's first chunk,
 *   destination), copies positions (vertex_set_copy_positions), clears the record's count.
 * Confirmed: the decomp wrote 24-byte records at a 0xC stride; Shrine Island's arrival now
 *   matches Dolphin from the same save (PR #75, the development notes, "A unit family that
 *   never ran on the host can hide behind one fault";
 *   the development notes).
 */
void *vertex_set_fill_from_tree(VertexSetNode *node, VertexSetRecord **cursor, void *destination) {
    if ((node->flags_00 & 8) == 0 && node->model_04 != 0) {
        s32 count = ninja_count_vertices(vertex_set_list(node));

        if (count != 0) {
            VertexSetRecord *record = *cursor;

            record->chunk_00 = GUEST(ninja_find_first_vertex_chunk(vertex_set_list(node)));
            record->entries_04 = GUEST(destination);
            vertex_set_copy_positions(record, 1);
            record->count_08 = 0;
            destination = (char *)destination + count * VERTEX_SET_ENTRY;
            *cursor = record + 1;
        }
    }

    if (node->child_2C != 0 && (node->flags_00 & 0x10) == 0) {
        destination = vertex_set_fill_from_tree((VertexSetNode *)HOST(node->child_2C), cursor, destination);
    }

    if (node->sibling_30 != 0) {
        destination = vertex_set_fill_from_tree((VertexSetNode *)HOST(node->sibling_30), cursor, destination);
    }

    return destination;
}

/* --- 0x801DF600: count a vertex set --- */

/*
 * Departure from the decomp: the tree is a relocated model
 * file's, retail layout with guest addresses (vertex_set.h). The layout transform made
 * the object's slots guest addresses but read the model's vertex list as an 8-byte
 * pointer, two words of the model at once; Shrine Island's approach (A beside the
 * island, from a save next to it) faulted on it in ninja_count_vertices.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 */

/*
 * vertex_set_count: counts the vertex lists and vertices under a Ninja object tree.
 *
 * Game: sizes the vertex set vertex_set_build builds for a model a wave and a projection effect
 *   move (arriving at Shrine Island builds one).
 * In: node, the tree (retail layout, guest addresses); index and count, the running totals.
 * Out: nothing (the totals through index and count).
 * Side effects: none beyond the totals.
 * Confirmed: faulted in ninja_count_vertices reading a model's first two words as one 8-byte pointer
 *   when approaching Shrine Island (A beside the island, from Endymion's save); after the fix
 *   the arrival matches Dolphin from the same save (PR #75, the development notes).
 */
void vertex_set_count(VertexSetNode *node, s32 *index, s32 *count) {
    s32 value;

    if ((node->flags_00 & 0x8) == 0 && node->model_04 != 0) {
        value = ninja_count_vertices(vertex_set_list(node));
        if (value != 0) {
            *count += value;
            *index += 1;
        }
    }

    if (node->child_2C != 0 && (node->flags_00 & 0x10) == 0) {
        vertex_set_count((VertexSetNode *)HOST(node->child_2C), index, count);
    }

    if (node->sibling_30 != 0) {
        vertex_set_count((VertexSetNode *)HOST(node->sibling_30), index, count);
    }
}

/* --- 0x801DF94C: free a vertex set --- */

/*
 * Departure from the decomp: the set's header keeps
 * its retail 0x50-byte layout (vertex_set.h), its records at +0x4C a guest address,
 * where the decomp's pointer view put the slot at +0x50, the first record.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Writes the set's positions back into its vertex lists (vertex_set_write_back), so the model is
 * left as loaded, then frees the set.
 */

void vertex_set_free(VertexSetOwner *object) {
    vertex_set_write_back((VertexSetRecord *)HOST(object->records_4C), object->field_02);
    arena_free_list0_clone(object);
}

/* --- 0x801DF988: build a model's vertex set --- */

static const f32 angle_most = 32768.0f;

static const f32 wave_degrees = 45.0f;

static const f32 wave_quarter = 0.25f;

static const f32 wave_one = 1.0f;

static const f32 angle_least = -32768.0f;

static const f32 wave_zero = 0.0f;

/*
 * Departure from the decomp: the set is one heap block in retail layout (vertex_set.h), a 0x50-byte header
 * whose tree and records slots (+0x48, +0x4C) hold guest addresses, then the 0xC-byte
 * records, then the 0x1C-byte entries. The decomp's 8-byte pointers made the header
 * 0x58 bytes on the host, so the records it placed at +0x50 overwrote its records slot.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Counts the tree's vertex lists and vertices (vertex_set_count); with none, returns 0.
 * Otherwise allocates the set, fills the records and entries (vertex_set_fill_from_tree) and sets
 * the header's parameters to retail's defaults; returns the set, or 0 when the
 * allocation fails.
 */

/*
 * vertex_set_build: builds a vertex set for a model, the vertex copy an effect moves.
 *
 * Game: made for an actor whose model a wave or projection effect deforms; arriving at Shrine
 *   Island builds one. Built by the actor effect commands effect_cmd_vertex_projection, effect_cmd_vertex_second_projection and
 *   light_effect_record_create and kept at actor +0x25C.
 * In: tree, a relocated model file's Ninja object tree (retail layout, guest-address links).
 * Out: the set (one heap block: a 0x50-byte header, a 0xC-byte record per vertex list, a
 *   0x1C-byte entry per vertex), or 0 when the tree has no vertices or the allocation fails.
 * Side effects: allocates the block; counts lists and vertices (vertex_set_count -> ninja_count_vertices),
 *   fills records and entries (vertex_set_fill_from_tree); sets the header's list count (+0x02), tree
 *   (+0x48) and records (+0x4C) and its float parameters to retail's defaults (0, -32768, 1,
 *   0.25, 45, 32768).
 * Confirmed: Endymion's session crashed beside Shrine Island; reproduced from his save, then
 *   the header found grown to 0x58 bytes on the host, its records overwriting the records
 *   slot; with the vertex-set family's twelve overrides the arrival matches Dolphin from the
 *   same save (PR #75; the development notes "A unit family that never ran on the host can
 *   hide behind one fault").
 */
void *vertex_set_build(VertexSetNode *tree) {
    s32 index = 0;
    s32 count = 0;
    VertexSetHeader *object;

    vertex_set_count(tree, &index, &count);
    if (count == 0) {
        return 0;
    }

    object = arena_allocate_tracked(VERTEX_SET_HEADER + index * (s32)sizeof(VertexSetRecord) + count * VERTEX_SET_ENTRY);
    if (object != 0) {
        VertexSetRecord *records = (VertexSetRecord *)((char *)object + VERTEX_SET_HEADER);
        VertexSetRecord *cursor = records;

        object->field_02 = (u16)index;
        object->tree_48 = GUEST(tree);
        object->records_4C = GUEST(records);
        vertex_set_fill_from_tree(tree, &cursor, records + index);

        object->field_00 = 0;
        object->field_0C = wave_zero;
        object->field_04 = wave_zero;
        object->field_08 = angle_least;
        object->field_18 = wave_zero;
        object->field_10 = wave_zero;
        object->field_14 = wave_one;
        object->field_1C = wave_zero;
        object->field_20 = wave_quarter;
        object->field_24 = wave_degrees;
        object->field_28 = wave_one;
        object->field_34 = angle_least;
        object->field_30 = angle_least;
        object->field_2C = angle_least;
        object->field_40 = angle_most;
        object->field_3C = angle_most;
        object->field_38 = angle_most;
        object->field_44 = wave_zero;
    }

    return object;
}

/* --- 0x801DFA9C: write a vertex set's positions back into its vertex lists --- */

/*
 * Departure from the decomp: the records are the set's 0xC-byte retail records with guest
 * addresses, and the vertex lists are in host order as 32-bit words (vertex_set.h), so
 * the chunk headers come from their words. The positions are floats, written in place.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * For each of `count` records with a chunk, walks the chunks to the end chunk (0xFF);
 * for each chunk whose type has an element stride (ninja_vertex_stride_words), writes the next
 * entry's +0x04..+0x0C over each vertex's position. Returns the vertices written.
 */

s32 vertex_set_write_back(VertexSetRecord *records, s32 count) {
    s32 total = 0;

    if (count == 0) {
        return 0;
    }
    do {
        u8 *destination = (u8 *)HOST(records->chunk_00);

        if (destination != 0) {
            float *source = (float *)HOST(records->entries_04);
            s32 type;

            do {
                s32 advance = (s32)vertex_chunk_size(destination);
                s32 stride;

                type = (s32)vertex_chunk_type(destination);
                stride = ninja_vertex_stride_words(type);
                if (stride < 0) {
                    advance = stride & 0xFFFF;
                }
                if (stride > 0) {
                    s32 element_count = (s32)vertex_chunk_count(destination);
                    float *output = (float *)(destination + 8);

                    total += element_count;
                    do {
                        output[0] = source[1];
                        output[1] = source[2];
                        output[2] = source[3];
                        element_count--;
                        source = (float *)((u8 *)source + VERTEX_SET_ENTRY);
                        output += stride;
                    } while (element_count > 0);
                }
                destination += 4 + advance * 4;
            } while (type != 0xFF);
        }
        records++;
        count--;
    } while (count > 0);
    return total;
}

/* --- 0x801DFB7C: copy vertex positions into a vertex set's entries --- */

/*
 * Departure from the decomp: the records are the set's 0xC-byte retail records with guest addresses,
 * and the vertex lists are in host order as 32-bit words (vertex_set.h), so the chunk
 * headers come from their words. The positions are floats, read in place.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * For each of `count` records with a chunk, walks the chunks to the end chunk (0xFF);
 * for each chunk whose type has an element stride (ninja_vertex_stride_words), copies each vertex's
 * position into the next entry's +0x04..+0x0C. Returns the vertices copied.
 */

s32 vertex_set_copy_positions(VertexSetRecord *records, s32 count) {
    s32 total = 0;

    if (count == 0) {
        return 0;
    }
    do {
        u8 *source = (u8 *)HOST(records->chunk_00);

        if (source != 0) {
            float *destination = (float *)HOST(records->entries_04);
            s32 type;

            do {
                s32 advance = (s32)vertex_chunk_size(source);
                s32 stride;

                type = (s32)vertex_chunk_type(source);
                stride = ninja_vertex_stride_words(type);
                if (stride < 0) {
                    advance = stride & 0xFFFF;
                }
                if (stride > 0) {
                    s32 element_count = (s32)vertex_chunk_count(source);
                    float *input = (float *)(source + 8);

                    total += element_count;
                    do {
                        destination[1] = input[0];
                        destination[2] = input[1];
                        destination[3] = input[2];
                        element_count--;
                        input += stride;
                        destination = (float *)((u8 *)destination + VERTEX_SET_ENTRY);
                    } while (element_count > 0);
                }
                source += 4 + advance * 4;
            } while (type != 0xFF);
        }
        records++;
        count--;
    } while (count > 0);
    return total;
}

/* --- 0x801DFC5C: move a vertex set's vertices along their waves --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the records are the set's 0xC-byte retail records with guest addresses, and
 * the vertex lists are in host order as 32-bit words (vertex_set.h), so the chunk
 * headers come from their words. The positions are floats, written in place.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * For each of `count` records whose count is nonzero, walks its chunks to the end
 * chunk (0xFF); each vertex of a chunk with an element stride (ninja_vertex_stride_words) is set to
 * its entry's base plus its amplitude times amplitude * sin(frequency * (phase +
 * offset)), the angle in degrees (angle_sine_16bit takes 65536 to a turn).
 */

/* One animated vertex: phase input, rest position, amplitude. */

/* 65536 / 360: degrees to binary angle units. */

void vertex_set_move_along_waves(WaveScale *scale, VertexSetRecord *records, s32 count, f32 offset) {
    f32 frequency;
    f32 amplitude;

    if (count == 0) {
        return;
    }
    frequency = scale->frequency;
    amplitude = scale->amplitude;
    do {
        if (records->count_08 != 0) {
            u8 *command = (u8 *)HOST(records->chunk_00);
            WaveEntry *source = (WaveEntry *)HOST(records->entries_04);
            s32 type;

            do {
                s32 advance = (s32)vertex_chunk_size(command);
                s32 stride;

                type = (s32)vertex_chunk_type(command);
                stride = ninja_vertex_stride_words(type);
                if (stride < 0) {
                    advance = stride & 0xFFFF;
                }
                if (stride > 0) {
                    s32 element_count = (s32)vertex_chunk_count(command);
                    f32 *payload = (f32 *)(command + 8);
                    f32 degrees_to_angle = 182.04445f;

                    do {
                        f32 wave = amplitude *
                                   angle_sine_16bit((s32)(degrees_to_angle * (frequency * (source->phase + offset))));
                        payload[0] = source->base[0] + source->amplitude[0] * wave;
                        payload[1] = source->base[1] + source->amplitude[1] * wave;
                        payload[2] = source->base[2] + source->amplitude[2] * wave;
                        element_count--;
                        source++;
                        payload += stride;
                    } while (element_count > 0);
                }
                command += 4 + advance * 4;
            } while (type != 0xFF);
        }
        records++;
        count--;
    } while (count > 0);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801DFDB0: advance a vertex set's wave and move its vertices --- */

/*
 * Departure from the decomp: the set's header keeps its retail 0x50-byte layout (vertex_set.h), its
 * records at +0x4C a guest address, where the decomp's pointer view put the slot at
 * +0x50, the first record.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Adds the step (+0x20) to the phase (+0x1C), wraps the phase by lbl_8034BF44 / the
 * frequency (+0x24), and moves the vertices (vertex_set_move_along_waves) with the frequency and
 * amplitude at +0x24/+0x28.
 */

void vertex_set_advance_wave(WaveSet *state) {
    float position;
    float scale;
    s32 wraps;

    state->field_1C += state->field_20;
    position = state->field_1C;
    scale = state->field_24;
    wraps = (s32)(position * scale / 360.0f);
    if (wraps != 0) {
        state->field_1C = position - 360.0f * wraps / scale;
    }
    vertex_set_move_along_waves(&state->field_24, (VertexSetRecord *)HOST(state->records_4C), state->field_02, state->field_1C);
}

/* --- 0x801DFE48: a point's attenuation inside a box --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Axis-aligned box: minimum corner, maximum corner, attenuation radius. */

/* A point and a direction (ray) or a point and a normal (plane). */

/*
 * Six face planes of the box. The table's normals are fixed; the planes are
 * re-anchored at the box corners on every call. Entries 0-3 are the x/z faces
 * (min x, min z, max x, max z), entries 4-5 the y faces (min y, max y).
 */

/* Linear falloff of the distance between point and the face hit over radius. */
static inline f32 attenuation(const Vec3f *point, f32 x, f32 y, f32 z, const Box *box)
{
    f32 dy;
    f32 dz;
    f32 dx;
    f32 distance;

    dx = point->x - x;
    dy = point->y - y;
    dz = point->z - z;
    distance = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
    if (box->radius > distance) {
        return (box->radius - distance) / box->radius;
    }
    return 0.0f;
}

/* Same falloff for a y-face hit; the vertical difference is written inline. */
static inline f32 attenuation_y(const Vec3f *point, f32 x, f32 y, f32 z, const Box *box)
{
    f32 dz;
    f32 dx;
    f32 distance;

    dx = point->x - x;
    dz = point->z - z;
    distance = math_signed_sqrt(dx * dx + (point->y - y) * (point->y - y) + dz * dz);
    if (box->radius > distance) {
        return (box->radius - distance) / box->radius;
    }
    return 0.0f;
}

/*
 * Casts a ray from point away from the box centre and returns the falloff
 * factor for the first box face it crosses, or 0 when point is not in front of
 * any face within bounds.
 */
f32 vertex_set_box_attenuation(const Vec3f *point, const Box *box)
{
    Plane ray;
    Vec3f hit;
    Plane *plane;
    const Vec3f *corner;
    s32 count;

    ray.point.x = point->x;
    ray.point.y = point->y;
    ray.point.z = point->z;
    plane = box_attenuation_face_planes;
    ray.normal.x = -((box->min.x + box->max.x) / 2.0f - point->x);
    ray.normal.y = -((box->min.y + box->max.y) / 2.0f - point->y);
    ray.normal.z = -((box->min.z + box->max.z) / 2.0f - point->z);
    corner = &box->min;
    count = 2;
    do {
        plane->point.x = corner->x;
        plane->point.y = corner->y;
        plane->point.z = corner->z;
        if (-0.001f <= plane->normal.x * (point->x - corner->x) +
                plane->normal.z * (point->z - corner->z) &&
            0.0f == geometry_parallel_planes_distance(&ray, plane, &hit) &&
            box->min.y <= hit.y && box->max.y >= hit.y &&
            box->min.z <= hit.z && box->max.z >= hit.z) {
            return attenuation(point, hit.x, hit.y, hit.z, box);
        }

        plane[1].point.x = corner->x;
        plane[1].point.y = corner->y;
        plane[1].point.z = corner->z;
        if (-0.001f <= plane[1].normal.x * (point->x - corner->x) +
                plane[1].normal.z * (point->z - corner->z) &&
            0.0f == geometry_parallel_planes_distance(&ray, &plane[1], &hit) &&
            box->min.y <= hit.y && box->max.y >= hit.y &&
            box->min.x <= hit.x && box->max.x >= hit.x) {
            return attenuation(point, hit.x, hit.y, hit.z, box);
        }
        plane += 2;
        corner++;
        count--;
    } while (count > 0);

    corner = &box->min;
    count = 2;
    do {
        plane->point.x = corner->x;
        plane->point.y = corner->y;
        plane->point.z = corner->z;
        if (-0.001f <= plane->normal.y * (point->y - corner->y) &&
            0.0f == geometry_parallel_planes_distance(&ray, plane, &hit) &&
            box->min.x <= hit.x && box->max.x >= hit.x &&
            box->min.z <= hit.z && box->max.z >= hit.z) {
            return attenuation_y(point, hit.x, hit.y, hit.z, box);
        }
        plane++;
        corner++;
        count--;
    } while (count > 0);

    return 0.0f;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */
#pragma STDC FP_CONTRACT OFF

/* --- 0x801E0204: move a vertex towards a point's projection --- */

void vertex_set_move_toward_point(ProjectedVertex *output, ProjectionPoint *point, void *matrix,
                 ProjectionBounds *bounds)
{
    Vec3f transformed;
    Vec3f intersection;
    f32 delta[3];
    f32 scale;

    render_matrix_transform_point(0, &output->position, &transformed);
    if (transformed.x > bounds->minimum.x &&
        transformed.y > bounds->minimum.y &&
        transformed.z > bounds->minimum.z &&
        transformed.x < bounds->maximum.x &&
        transformed.y < bounds->maximum.y &&
        transformed.z < bounds->maximum.z) {
        geometry_point_plane_distance(&transformed, &point->position, &intersection);

        delta[0] = intersection.x - point->position.x;
        delta[1] = intersection.y - point->position.y;
        delta[2] = intersection.z - point->position.z;
        output->distance = math_signed_sqrt(delta[0] * delta[0] +
                                       delta[1] * delta[1] +
                                       delta[2] * delta[2]);

        delta[0] = transformed.x - intersection.x;
        delta[1] = transformed.y - intersection.y;
        delta[2] = transformed.z - intersection.z;
        if (delta[0] == 0.0f && delta[1] == 0.0f && delta[2] == 0.0f) {
            delta[0] = point->direction.x;
            delta[1] = point->direction.y;
            delta[2] = point->direction.z;
        }
        vector_normalise(delta);
        render_matrix_transform_direction(matrix, delta, &output->direction);
    } else {
        if (0.0f == bounds->radius) {
            output->direction.z = 0.0f;
            output->direction.y = 0.0f;
            output->direction.x = 0.0f;
            return;
        }

        scale = vertex_set_box_attenuation(&transformed, bounds);
        if (0.0f == scale) {
            output->direction.z = 0.0f;
            output->direction.y = 0.0f;
            output->direction.x = 0.0f;
            return;
        }

        geometry_point_plane_distance(&transformed, &point->position, &intersection);
        delta[0] = intersection.x - point->position.x;
        delta[1] = intersection.y - point->position.y;
        delta[2] = intersection.z - point->position.z;
        output->distance = math_signed_sqrt(delta[0] * delta[0] +
                                       delta[1] * delta[1] +
                                       delta[2] * delta[2]);

        delta[0] = transformed.x - intersection.x;
        delta[1] = transformed.y - intersection.y;
        delta[2] = transformed.z - intersection.z;
        if (delta[0] == 0.0f && delta[1] == 0.0f && delta[2] == 0.0f) {
            delta[0] = point->direction.x;
            delta[1] = point->direction.y;
            delta[2] = point->direction.z;
        }
        vector_normalise(delta);
        delta[0] *= scale;
        delta[1] *= scale;
        delta[2] *= scale;
        render_matrix_transform_direction(matrix, delta, &output->direction);
    }
}

/* --- 0x801E04E8: the second projection's walk over a vertex set's tree --- */

/*
 * Departure from the decomp: the
 * tree is a relocated model file's and the records the set's, both retail layout with
 * guest addresses, and the vertex lists are in host order as 32-bit words
 * (vertex_set.h), so the chunk headers come from their words.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Pushes the object's transform (translation, rotation, scale unless flags 1, 2, 4).
 * When the object has a vertex list whose first vertex chunk is the next record's,
 * takes the current matrix and runs vertex_set_move_toward_point for each of the list's vertices, on the
 * record's entries, counting them into the record, and moves to the next record.
 * Then the children (unless flag 0x10), the matrix popped, and the siblings. Returns
 * the next record.
 */

VertexSetRecord *vertex_set_second_projection_walk(Plane *plane, VertexSetNode *node, VertexSetRecord *output, void *bounds)
{
    f32 matrix[4][4];
    Plane local;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (!(node->flags_00 & 1)) {
        render_matrix_translate(0, node->translation_08[0], node->translation_08[1], node->translation_08[2]);
    }
    if (!(node->flags_00 & 2)) {
        render_matrix_rotate_zyx(0, node->rotation_14[0], node->rotation_14[1], node->rotation_14[2]);
    }
    if (!(node->flags_00 & 4)) {
        render_matrix_scale(0, node->scale_20[0], node->scale_20[1], node->scale_20[2]);
    }
    if (!(node->flags_00 & 8) && node->model_04 != 0) {
        u8 *command = (u8 *)ninja_find_first_vertex_chunk(vertex_set_list(node));

        if ((u8 *)HOST(output->chunk_00) == command) {
            ProjectedVertex *result = (ProjectedVertex *)HOST(output->entries_04);
            s32 type;

            render_matrix_copy_current_out(matrix);
            render_matrix_invert(matrix);
            local = *plane;
            output->count_08 = 0;
            do {
                s32 length = (s32)vertex_chunk_size(command);
                s32 stride;

                type = (s32)vertex_chunk_type(command);
                stride = ninja_vertex_stride_words(type);
                if (stride < 0) {
                    length = stride & 0xFFFF;
                }
                if (stride > 0) {
                    s32 count = (s32)vertex_chunk_count(command);

                    output->count_08 += count;
                    do {
                        vertex_set_move_toward_point(result, &local, matrix, bounds);
                        count--;
                        result++;
                    } while (count > 0);
                }
                command += 4 + length * 4;
            } while (type != 0xFF);
            output++;
        }
    }
    if (node->child_2C != 0 && !(node->flags_00 & 0x10)) {
        output = vertex_set_second_projection_walk(plane, (VertexSetNode *)HOST(node->child_2C), output, bounds);
    }
    render_matrix_pop();
    if (node->sibling_30 != 0) {
        output = vertex_set_second_projection_walk(plane, (VertexSetNode *)HOST(node->sibling_30), output, bounds);
    }
    return output;
}

/* --- 0x801E06E0: run the second projection over a vertex set --- */

/*
 * Departure from the decomp: the set's
 * header keeps its retail 0x50-byte layout (vertex_set.h), its tree and records at
 * +0x48/+0x4C guest addresses, which the decomp passed on as 32-bit values to a walk
 * that takes pointers.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Resets the matrix stack, loads the camera matrix (render_matrix_set_identity(0)) and walks the set's
 * tree (vertex_set_second_projection_walk) with its plane (+0x04) and bounds (+0x2C).
 */

void vertex_set_run_second_projection(ProjectionSet *state)
{
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    vertex_set_second_projection_walk(state->field_04, (VertexSetNode *)HOST(state->tree_48), (VertexSetRecord *)HOST(state->records_4C),
        state->field_2C);
    render_matrix_pop();
}

/* --- 0x801E0734: move a vertex towards a plane's projection --- */

void vertex_set_move_toward_plane(ProjectedVertex *result, Plane *plane,
                 void *matrix, PlaneBounds *bounds)
{
    Vec3f transformed;
    Vec3f intersection;
    Vec3f delta;
    f32 scale;

    render_matrix_transform_point(0, &result->position, &transformed);

    if (transformed.x > bounds->min.x && transformed.y > bounds->min.y &&
        transformed.z > bounds->min.z && transformed.x < bounds->max.x &&
        transformed.y < bounds->max.y && transformed.z < bounds->max.z) {
        geometry_point_line_distance(&transformed, plane, &intersection);

        delta.x = intersection.x - plane->point.x;
        delta.y = intersection.y - plane->point.y;
        delta.z = intersection.z - plane->point.z;
        result->distance = math_signed_sqrt(delta.x * delta.x +
                                       delta.y * delta.y +
                                       delta.z * delta.z);

        if (0.0f >= delta.x * plane->normal.x &&
            0.0f >= delta.y * plane->normal.y &&
            0.0f >= delta.z * plane->normal.z) {
            result->distance *= -1.0f;
        }

        delta.x = transformed.x - intersection.x;
        delta.y = transformed.y - intersection.y;
        delta.z = transformed.z - intersection.z;
        if (delta.x == 0.0f && delta.y == 0.0f && delta.z == 0.0f) {
            result->direction.z = 0.0f;
            result->direction.y = 0.0f;
            result->direction.x = 0.0f;
        } else {
            vector_normalise(&delta);
            render_matrix_transform_direction(matrix, &delta, &result->direction);
        }
        return;
    }

    if (0.0f == bounds->scale) {
        result->direction.z = 0.0f;
        result->direction.y = 0.0f;
        result->direction.x = 0.0f;
        return;
    }

    scale = vertex_set_box_attenuation(&transformed, bounds);
    if (0.0f == scale) {
        result->direction.z = 0.0f;
        result->direction.y = 0.0f;
        result->direction.x = 0.0f;
        return;
    }

    geometry_point_line_distance(&transformed, plane, &intersection);

    delta.x = intersection.x - plane->point.x;
    delta.y = intersection.y - plane->point.y;
    delta.z = intersection.z - plane->point.z;
    result->distance = math_signed_sqrt(delta.x * delta.x +
                                   delta.y * delta.y +
                                   delta.z * delta.z);

    if (0.0f >= delta.x * plane->normal.x &&
        0.0f >= delta.y * plane->normal.y &&
        0.0f >= delta.z * plane->normal.z) {
        result->distance *= -1.0f;
    }

    delta.x = transformed.x - intersection.x;
    delta.y = transformed.y - intersection.y;
    delta.z = transformed.z - intersection.z;
    if (delta.x == 0.0f && delta.y == 0.0f && delta.z == 0.0f) {
        result->direction.z = 0.0f;
        result->direction.y = 0.0f;
        result->direction.x = 0.0f;
        return;
    }

    vector_normalise(&delta);
    delta.x *= scale;
    delta.y *= scale;
    delta.z *= scale;
    render_matrix_transform_direction(matrix, &delta, &result->direction);
}

/* --- 0x801E0AC0: the projection's walk over a vertex set's tree --- */

/*
 * Departure from the decomp: the
 * tree is a relocated model file's and the records the set's, both retail layout with
 * guest addresses, and the vertex lists are in host order as 32-bit words
 * (vertex_set.h), so the chunk headers come from their words.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Pushes the object's transform (translation, rotation, scale unless flags 1, 2, 4).
 * When the object has a vertex list whose first vertex chunk is the next record's,
 * takes the current matrix and runs vertex_set_move_toward_plane for each of the list's vertices, on the
 * record's entries, counting them into the record, and moves to the next record.
 * Then the children (unless flag 0x10), the matrix popped, and the siblings. Returns
 * the next record.
 */

VertexSetRecord *vertex_set_projection_walk(Plane *plane, VertexSetNode *node, VertexSetRecord *output, void *bounds)
{
    f32 matrix[4][4];
    Plane local;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (!(node->flags_00 & 1)) {
        render_matrix_translate(0, node->translation_08[0], node->translation_08[1], node->translation_08[2]);
    }
    if (!(node->flags_00 & 2)) {
        render_matrix_rotate_zyx(0, node->rotation_14[0], node->rotation_14[1], node->rotation_14[2]);
    }
    if (!(node->flags_00 & 4)) {
        render_matrix_scale(0, node->scale_20[0], node->scale_20[1], node->scale_20[2]);
    }
    if (!(node->flags_00 & 8) && node->model_04 != 0) {
        u8 *command = (u8 *)ninja_find_first_vertex_chunk(vertex_set_list(node));

        if ((u8 *)HOST(output->chunk_00) == command) {
            ProjectedVertex *result = (ProjectedVertex *)HOST(output->entries_04);
            s32 type;

            render_matrix_copy_current_out(matrix);
            render_matrix_invert(matrix);
            local = *plane;
            output->count_08 = 0;
            do {
                s32 length = (s32)vertex_chunk_size(command);
                s32 stride;

                type = (s32)vertex_chunk_type(command);
                stride = ninja_vertex_stride_words(type);
                if (stride < 0) {
                    length = stride & 0xFFFF;
                }
                if (stride > 0) {
                    s32 count = (s32)vertex_chunk_count(command);

                    output->count_08 += count;
                    do {
                        vertex_set_move_toward_plane(result, &local, matrix, bounds);
                        count--;
                        result++;
                    } while (count > 0);
                }
                command += 4 + length * 4;
            } while (type != 0xFF);
            output++;
        }
    }
    if (node->child_2C != 0 && !(node->flags_00 & 0x10)) {
        output = vertex_set_projection_walk(plane, (VertexSetNode *)HOST(node->child_2C), output, bounds);
    }
    render_matrix_pop();
    if (node->sibling_30 != 0) {
        output = vertex_set_projection_walk(plane, (VertexSetNode *)HOST(node->sibling_30), output, bounds);
    }
    return output;
}

/* --- 0x801E0CB8: run the projection effect over a vertex set --- */

/*
 * Departure from the decomp: the set's
 * header keeps its retail 0x50-byte layout (vertex_set.h), its tree and records at
 * +0x48/+0x4C guest addresses, which the decomp passed on as 32-bit values to a walk
 * that takes pointers.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Resets the matrix stack, loads the camera matrix (render_matrix_set_identity(0)) and walks the set's
 * tree (vertex_set_projection_walk) with its plane (+0x04) and bounds (+0x2C).
 */

/*
 * vertex_set_run_projection: runs the projection effect over an actor's vertex set for a frame.
 *
 * Game: one of the two effects that move a model's vertex set (the other is the wave,
 *   vertex_set_advance_wave); used by the actor effect command effect_cmd_vertex_projection, among the effects seen
 *   arriving at Shrine Island.
 * In: state, the vertex set header (retail layout: plane +0x04, bounds +0x2C, tree +0x48 and
 *   records +0x4C as guest addresses).
 * Out: nothing.
 * Side effects: resets the matrix stack, loads the camera matrix (render_matrix_set_identity(0)) and walks the
 *   tree (vertex_set_projection_walk), which projects each vertex list into the set's entries and stores the
 *   count reached in each record (+0x08).
 * Confirmed: part of the Shrine Island vertex-set fix: it passed the header's 32-bit slots to a
 *   walk that takes pointers; after the fix the arrival matches Dolphin from Endymion's save
 *   (PR #75; the development notes "A unit family that never ran on the host can hide behind
 *   one fault"). What the projection looks like in the game is not recorded.
 */
void vertex_set_run_projection(ProjectionSet *state)
{
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    vertex_set_projection_walk(state->field_04, (VertexSetNode *)HOST(state->tree_48), (VertexSetRecord *)HOST(state->records_4C),
        state->field_2C);
    render_matrix_pop();
}
