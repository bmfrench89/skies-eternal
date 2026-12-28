/*
 * chunk_edit: editing a Ninja model's chunks in place.
 *
 * A Ninja object's model is a vertex list and a polygon list of chunks (material,
 * texture, strip). chunk_edit_find_next_chunk, chunk_edit_find_nth_chunk and chunk_edit_find_chunk find chunks by kind.
 * On them: chunk_edit_material_words_count_save_restore counts, saves or restores material words and chunk_edit_write_material_words,
 * chunk_edit_write_material_list write them; chunk_edit_set_texture_flags_list, chunk_edit_set_texture_flag_object and chunk_edit_strip_header_bits set texture and
 * strip flags; chunk_edit_scroll_strip_texcoords scrolls a strip's texture coordinates. chunk_edit_set_texture_flags_tree,
 * chunk_edit_write_material_tree and chunk_edit_set_texture_flag_tree do an edit across a whole object tree, and
 * chunk_edit_set_texture_flags_file, chunk_edit_write_material_file and chunk_edit_set_texture_flag_file take a model file and step over its
 * header first. The vertex functions (chunk_edit_describe_vertex_chunk describes the vertex chunk)
 * copy, measure and wave a model's vertices along a path record.
 */

#include "model_data.h"
#include "guest.h"
#include "scene_hooks.h" /* port: the 2.0 scene path (off by default) */
#include "vec3f.h"

typedef signed char s8;

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;
typedef float f32;

typedef struct ChunkEditFindNextChunkRecords {
    GuestPtr primary_00;        /* vertex list: 32-bit words */
    GuestPtr secondary_04;      /* polygon list: 16-bit units */
} ChunkEditFindNextChunkRecords;

typedef struct NinjaModel {
    u8 pad_00[4];
    GuestPtr records_04;
} NinjaModel;

typedef struct NinjaNode {
    char pad_00[0x2C];
    GuestPtr child_2c;
    GuestPtr sibling_30;
} NinjaNode;

typedef struct ChunkEditWaveVerticesInput {
    u32 field_00;
    GuestPtr data_04;
} ChunkEditWaveVerticesInput;

typedef struct ChunkEditWaveVerticesDescriptor {
    s16 kind;
    s16 count;
    s16 field_04;
    u8 pad_06[2];
    f32 *values;
    ChunkEditWaveVerticesInput *owner;
} ChunkEditWaveVerticesDescriptor;

typedef struct ChunkEditWaveVerticesPayload {
    f32 field_00;
    f32 center_y_04;
    f32 center_z_08;
    f32 phase_0C;
    f32 scale_10;
    GuestPtr samples_14;
    f32 min_18;
    f32 max_1C;
    GuestPtr table_20;
    u8 pad_24;
    s8 mode_25;
    u8 pad_26[6];
    f32 speed_2C;
    f32 lower_30;
    f32 upper_34;
    f32 limit_x_38;
    f32 limit_z_3C;
} ChunkEditWaveVerticesPayload;

typedef struct ChunkEditReadVertexPositionInput {
    u8 pad_00[4];
    void *data_04;
} ChunkEditReadVertexPositionInput;

typedef struct ChunkEditReadVertexPositionDescriptor {
    s16 kind;
    s16 count;
    s16 field_04;
    u8 pad_06[2];
    f32 *values;
} ChunkEditReadVertexPositionDescriptor;

typedef struct ChunkEditDescribeVertexChunkInput {
    u8 pad_00[4];
    GuestPtr data_04;
} ChunkEditDescribeVertexChunkInput;

typedef struct ChunkEditDescribeVertexChunkDescriptor {
    s16 kind;
    s16 count;
    s16 field_04;
    u8 pad_06[2];
    void* values;
} ChunkEditDescribeVertexChunkDescriptor;

typedef struct ChunkEditCopyVertexPositionsPayload {
    u8 pad_00[0x20];
    GuestPtr points_20;
} ChunkEditCopyVertexPositionsPayload;

typedef struct ChunkEditMeasureVertexDistancesPath {
    f32 x_00;
    f32 y_04;
    f32 z_08;
    u8 pad_0C[8];
    GuestPtr distances_14;
    u8 pad_18[0x0C];
    s8 mode_24;
} ChunkEditMeasureVertexDistancesPath;

typedef struct ChunkEditTestVertexBandsObject {
    f32 x;
    u8 pad_04[4];
    f32 z;
    u8 pad_0C[12];
    f32 lower;
    f32 upper;
    GuestPtr points;
    u8 pad_24[12];
    f32 y_lower;
    f32 y_upper;
    f32 x_limit;
    f32 z_limit;
} ChunkEditTestVertexBandsObject;

_Static_assert(sizeof(ChunkEditFindNextChunkRecords) == 8, "the chunk model keeps retail layout");
_Static_assert(sizeof(NinjaModel) == 8, "the Ninja object's model word is at retail +0x04");
_Static_assert(__builtin_offsetof(NinjaNode, child_2c) == 0x2C, "child at retail +0x2C");
_Static_assert(__builtin_offsetof(NinjaNode, sibling_30) == 0x30, "sibling at retail +0x30");
_Static_assert(__builtin_offsetof(ChunkEditWaveVerticesPayload, mode_25) == 0x25 && __builtin_offsetof(ChunkEditWaveVerticesPayload, limit_z_3C) == 0x3C, "the path record keeps retail offsets");
_Static_assert(__builtin_offsetof(ChunkEditMeasureVertexDistancesPath, mode_24) == 0x24, "the path record keeps retail offsets");
_Static_assert(__builtin_offsetof(ChunkEditTestVertexBandsObject, y_lower) == 0x30 && __builtin_offsetof(ChunkEditTestVertexBandsObject, z_limit) == 0x3C, "the path record keeps retail offsets");

extern u8 vertex_chunk_stride_words[];
extern const u8 model_file_magic;
extern const u8 model_file_magic_other;

extern void *arena_allocate_tracked(int size);
extern void fn_80232E94(void *start, u32 length);
extern void fn_8024DA8C(void);
extern int fn_8025EF48(const u8 *left, const u8 *right, u32 count);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);

int chunk_edit_material_words_count_save_restore(void *object, void *buffer, int mode_wide, int reverse_wide);
void chunk_edit_write_material_words(void *object, int value, u32 compare, int flag_wide, int mode_wide, int hint_wide);
s32 chunk_edit_find_next_chunk(int kind_wide, NinjaModel *input, s16 **out, s16 **next_out, int restart_wide, int lo_wide, int hi_wide);
void chunk_edit_set_texture_flags_file(void *object, int mode);
void chunk_edit_set_texture_flags_tree(NinjaNode *node, s32 mode);
void chunk_edit_set_texture_flags_list(void *object, int mode);
void chunk_edit_set_flag_4000_file(void* object);
void chunk_edit_write_material_file_forward(void* object, int index, int enabled);
void chunk_edit_write_material_file(void *object, int index, int enabled);
void chunk_edit_write_material_tree(NinjaNode *node, s32 value, int mode_wide);
void chunk_edit_write_material_list(void *object, int value, int mode_wide);
void chunk_edit_strip_header_bits(void *object, int value, int mode_wide);
void chunk_edit_set_texture_flag_file(void *object, int size);
void chunk_edit_set_texture_flag_tree(NinjaNode *node, s32 value);
void chunk_edit_set_texture_flag_object(void *object, int value);
int chunk_edit_wave_vertices(ChunkEditWaveVerticesInput *target, ChunkEditWaveVerticesPayload *payload, f32 value);
s32 chunk_edit_read_vertex_position(Vec3f *out, const ChunkEditReadVertexPositionInput *input, int index_wide);
s32 chunk_edit_describe_vertex_chunk(const ChunkEditDescribeVertexChunkInput* input, ChunkEditDescribeVertexChunkDescriptor* descriptor);
int chunk_edit_copy_vertex_positions(ChunkEditDescribeVertexChunkInput *input, ChunkEditCopyVertexPositionsPayload *payload);
s32 chunk_edit_measure_vertex_distances(const ChunkEditDescribeVertexChunkInput *input, ChunkEditMeasureVertexDistancesPath *path);
void *chunk_edit_first_drawable_forward(void *target, void *payload, int mode);
void *chunk_edit_first_drawable_chunk(u8 *target, u8 *payload, u8 *result);
void chunk_edit_scroll_strip_texcoords(s16 *cursor, s16 *offset);
s32 chunk_edit_find_nth_chunk(int kind_wide, NinjaModel *input, u16 **out, int remaining_wide);
s32 chunk_edit_find_chunk(int kind_wide, NinjaModel *input, s16 **out);
int chunk_edit_test_vertex_bands(ChunkEditTestVertexBandsObject* object, int index, f32 value);

/* Port: the object's strip list is about to be written; the 2.0 scene may still have to draw
 * the model as it is (decision 0054). */
static inline void writes_strips(const void *object)
{
    if (skies_scene_live != 0 && ((const NinjaModel *)object)->records_04 != 0) {
        const ChunkEditFindNextChunkRecords *records = HOST(((const NinjaModel *)object)->records_04);
        if (records->secondary_04 != 0) {
            skies_scene_edit_strips(HOST(records->secondary_04));
        }
    }
}

/* --- 0x8022E258: count, save or restore the selected material words of a Ninja object's polygon list --- */

/*
 * Departure from the decomp: The material words at +0x04/+0x08/+0x0C of a chunk are in the polygon list's
 * host-order 16-bit units (model_data.h), so they are read and written as retail words
 * with skies_material_word / skies_set_material_word (a native u32 access swaps the
 * halves material_apply_material_chunk reads as a pair). The caller's buffer is a
 * host block of native u32 words (battle_command_freeze_node_channels_task).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For kinds 0x10..0x1F, walks every chunk of the kind (chunk_edit_find_nth_chunk) and, for the words
 * the mode selects (mode 0: +4 of 0x11/0x13/0x15/0x17; mode 1: +8 of 0x13/0x17, +4 of
 * 0x12/0x16; mode 2: +0xC of 0x17, +4 of 0x14, +8 of 0x15/0x16), counts them and, with a
 * buffer, copies each to the buffer or, with `reverse`, back from it. Returns the
 * count.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int chunk_edit_material_words_count_save_restore(void *object, void *buffer, int mode_wide, int reverse_wide)
{
    u8 mode = (u8)mode_wide; s8 reverse = (s8)reverse_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor = 0;
    int index;
    u16 kind;
    int count = 0;

    if (buffer != 0 && reverse != 0) {
        writes_strips(object);
    }
    for (kind = 0x10; kind < 0x20; kind++) {
        index = 1;

        do {
            chunk_edit_find_nth_chunk((u8)kind, object, (u16 **)&cursor, index);
            if (cursor == 0) {
                break;
            }

            switch (mode) {
            case 0:
                switch (kind) {
                case 0x11:
                case 0x13:
                case 0x15:
                case 0x17:
                    cursor += 4;
                    count++;
                    if (buffer != 0) {
                        if (reverse != 0) {
                            skies_set_material_word(cursor, *(u32 *)buffer);
                        } else {
                            *(u32 *)buffer = skies_material_word(cursor);
                        }
                        buffer = (u8 *)buffer + 4;
                    }
                    break;
                default:
                    break;
                }
                break;
            case 1:
                switch (kind) {
                case 0x13:
                case 0x17:
                    cursor += 8;
                    count++;
                    if (buffer != 0) {
                        if (reverse != 0) {
                            skies_set_material_word(cursor, *(u32 *)buffer);
                        } else {
                            *(u32 *)buffer = skies_material_word(cursor);
                        }
                        buffer = (u8 *)buffer + 4;
                    }
                    break;
                case 0x12:
                case 0x16:
                    cursor += 4;
                    count++;
                    if (buffer != 0) {
                        if (reverse != 0) {
                            skies_set_material_word(cursor, *(u32 *)buffer);
                        } else {
                            *(u32 *)buffer = skies_material_word(cursor);
                        }
                        buffer = (u8 *)buffer + 4;
                    }
                    break;
                default:
                    break;
                }
                break;
            case 2:
                switch (kind) {
                case 0x17:
                    cursor += 12;
                    count++;
                    if (buffer != 0) {
                        if (reverse != 0) {
                            skies_set_material_word(cursor, *(u32 *)buffer);
                        } else {
                            *(u32 *)buffer = skies_material_word(cursor);
                        }
                        buffer = (u8 *)buffer + 4;
                    }
                    break;
                case 0x14:
                    cursor += 4;
                    count++;
                    if (buffer != 0) {
                        if (reverse != 0) {
                            skies_set_material_word(cursor, *(u32 *)buffer);
                        } else {
                            *(u32 *)buffer = skies_material_word(cursor);
                        }
                        buffer = (u8 *)buffer + 4;
                    }
                    break;
                case 0x15:
                case 0x16:
                    cursor += 8;
                    count++;
                    if (buffer != 0) {
                        if (reverse != 0) {
                            skies_set_material_word(cursor, *(u32 *)buffer);
                        } else {
                            *(u32 *)buffer = skies_material_word(cursor);
                        }
                        buffer = (u8 *)buffer + 4;
                    }
                    break;
                default:
                    break;
                }
                break;
            default:
                break;
            }

            index++;
        } while (1);
    }

    return count;
}

/* --- 0x8022E4CC: write a value into the selected material words of a Ninja object's polygon list --- */

/*
 * Departure from the decomp: The material words at +0x04/+0x08/+0x0C of a chunk are in the polygon list's
 * host-order 16-bit units (model_data.h), so they are read and written as retail words
 * with skies_material_word / skies_set_material_word (a native u32 access swaps the
 * halves material_apply_material_chunk reads as a pair).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For kinds 0x10..0x1F (modes 0-2) or the kind `hint` (modes 3-5), walks every chunk of
 * the kind (chunk_edit_find_nth_chunk) and writes `value` into the word the mode selects (modes 0/3:
 * +4 of 0x11/0x13/0x15/0x17; 1/4: +8 of 0x13/0x17, +4 of 0x12/0x16; 2/5: +0xC of 0x17,
 * +4 of 0x14, +8 of 0x15/0x16); with `flag` clear only where the word differs from
 * `compare`.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void StoreValue(u8 *cursor, int value, u32 compare, int flag_wide)
{
    s8 flag = (s8)flag_wide; /* skies: narrowed on entry, as on PowerPC */
    if (flag == 0) {
        if (skies_material_word(cursor) != compare) {
            skies_set_material_word(cursor, value);
        }
    } else {
        skies_set_material_word(cursor, value);
    }
}

/* Write value into a mode/kind-selected word of every record of kinds
 * 0x10..0x1F (modes 0-2) or of kind hint (modes 3-5). A zero flag writes
 * only when the word differs from compare. */
void chunk_edit_write_material_words(void *object, int value, u32 compare, int flag_wide, int mode_wide, int hint_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s8 flag = (s8)flag_wide;
    u8 mode = (u8)mode_wide;
    u8 hint = (u8)hint_wide;
    u8 *cursor = 0;
    int index;
    u8 kind;
    u8 end;

    writes_strips(object);
    if (mode >= 3) {
        end = hint + 1;
    } else {
        hint = 0x10; /* retail overwrites the parameter */
        end = 0x20;
    }
    kind = hint;
    for (; kind < end; kind++) {
        index = 1;
        do {
            chunk_edit_find_nth_chunk(kind, object, (u16 **)&cursor, index);
            if (cursor == 0) {
                break;
            }
            switch (mode) {
            case 0:
            case 3:
                switch (kind) {
                case 0x11:
                case 0x13:
                case 0x15:
                case 0x17:
                    cursor = cursor + 4;
                    StoreValue(cursor, value, compare, flag);
                    break;
                default:
                    break;
                }
                break;
            case 1:
            case 4:
                switch (kind) {
                case 0x13:
                case 0x17:
                    cursor = cursor + 8;
                    StoreValue(cursor, value, compare, flag);
                    break;
                case 0x12:
                case 0x16:
                    cursor = cursor + 4;
                    StoreValue(cursor, value, compare, flag);
                    break;
                default:
                    break;
                }
                break;
            case 2:
            case 5:
                switch (kind) {
                case 0x17:
                    cursor = cursor + 12;
                    StoreValue(cursor, value, compare, flag);
                    break;
                case 0x14:
                    cursor = cursor + 4;
                    StoreValue(cursor, value, compare, flag);
                    break;
                case 0x15:
                case 0x16:
                    cursor = cursor + 8;
                    StoreValue(cursor, value, compare, flag);
                    break;
                default:
                    break;
                }
                break;
            default:
                break;
            }
            index++;
        } while (1);
    }
}

/* --- 0x8022E734: find the next chunk of a kind in a Ninja object's model --- */

/*
 * Departure from the decomp: the object and its chunk model keep their retail layout
 * (model_data.h): the object's model word (+0x04) and the model's vertex and
 * polygon list words (+0x00, +0x04) are guest addresses, read through HOST(). The
 * vertex list (kinds 0x20..0x37) is host-order 32-bit words, so each retail
 * halfword of a vertex chunk header is the host's other halfword of the same word
 * (index ^ 1); the polygon list is host-order 16-bit units and reads as retail
 * does. Cursors in and out stay host pointers.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Without a chunk model stores 0 in *out and returns 0. Starts at the head of the
 * vertex list (kinds 0x20..0x37) or of the polygon list when `restart` is set,
 * else at *out; walks the chunks (ops below 8 one unit, 8..0xF two, 0x10 and up a
 * count of units; only the first chunk of the vertex list) until the 0xFF end.
 * A chunk of the kind (or in [lo, hi] when lo < hi) is stored in *out, the next
 * chunk in *next_out, and returns 1; at the end stores 0 in both and returns 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 chunk_edit_find_next_chunk(int kind_wide, NinjaModel *input, s16 **out, s16 **next_out, int restart_wide, int lo_wide, int hi_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    u8 kind = (u8)kind_wide;
    s8 restart = (s8)restart_wide;
    u8 lo = (u8)lo_wide;
    u8 hi = (u8)hi_wide;
    ChunkEditFindNextChunkRecords *records;
    s16 *record;
    s16 code;
    u16 count;
    u8 step;
    u8 c;
    u8 found;
    s32 swapped;
    s32 vertex;

    step = 1;
    found = 0;
    records = HOST(input->records_04);
    swapped = 0;
    /* Vertex list words: retail halfword h is host halfword h ^ 1. */
    vertex = (kind >= 0x20 && kind < 0x38);
    if (records == 0) {
        *out = 0;
        return 0;
    }
    if (restart != 0) {
        if (kind >= 0x20 && kind < 0x38) {
            record = HOST(records->primary_00);
            swapped = 1;
        } else {
            record = HOST(records->secondary_04);
            swapped = 0;
        }
    } else {
        record = *out;
    }
    if (record == 0) {
        return 0;
    }
    if (kind >= 0x20 && kind < 0x38) {
        step = 2;
    }
    if (swapped) {
        code = record[1 ^ vertex];
    } else {
        code = record[0 ^ vertex];
    }
    while ((code & 0xFF) != 0xFF) {
        if (swapped) {
            count = record[0 ^ vertex];
            code = record[1 ^ vertex];
            record += 2;
        } else {
            count = record[1 ^ vertex];
            code = record[0 ^ vertex];
            record += 2;
        }
        if (lo < hi) {
            c = code;
            if (lo <= c && hi >= c) {
                *out = record - 2;
                found = 1;
            }
        } else if ((u8)code == kind) {
            *out = record - 2;
            found = 1;
        }
        if (step > 1) {
            return 0;
        }
        c = code;
        if (c < 1) {
            record -= 1;
        } else if (c < 8) {
            record -= 1;
        } else if (c >= 0x10) {
            count *= step;
            while (count != 0) {
                record += 1;
                count--;
            }
        }
        if (found) {
            *next_out = record;
            return 1;
        }
    }
    *out = 0;
    *next_out = 0;
    return 0;
}

/* --- 0x8022E8F8: set the texture chunk flags of a model file's tree --- */

void chunk_edit_set_texture_flags_file(void *object, int mode) {
    if ((*(u32 *)object & 0x80000000) == 0) {
        if (fn_8025EF48(object, &model_file_magic, 4) == 0) {
            object = (u8 *)object + 8;
        } else {
            return;
        }
    }

    chunk_edit_set_texture_flags_tree(object, mode);
}

/* --- 0x8022E964: set the texture chunk flags of a whole Ninja object tree --- */

/*
 * Departure from the decomp: the objects keep their retail layout (model_data.h), so the child
 * and sibling links (+0x2C, +0x30) are guest addresses, followed with HOST(); host
 * pointers put them at +0x30 and +0x38. The inline chunk_edit_set_texture_flags_list is `static inline` as the
 * build's transform makes it (overrides are compiled without the transforms).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For each object, sets bits 12-15 of every texture (kind 8) chunk header of its
 * polygon list to `mode` (chunk_edit_set_texture_flags_list, inlined), then recurses into the child and the
 * sibling.
 */

void chunk_edit_set_texture_flags_tree(NinjaNode *node, s32 mode) {
    chunk_edit_set_texture_flags_list(node, mode);

    if (node->child_2c != 0) {
        chunk_edit_set_texture_flags_tree(HOST(node->child_2c), mode);
    }
    if (node->sibling_30 != 0) {
        chunk_edit_set_texture_flags_tree(HOST(node->sibling_30), mode);
    }
}

/* --- 0x8022EF58: set the texture chunk flags of a Ninja object's polygon list --- */

void chunk_edit_set_texture_flags_list(void *object, int mode) {
    s16 *current;
    s16 *next;

    writes_strips(object);
    current = 0;
    if (chunk_edit_find_next_chunk(8, object, &current, &next, 1, 0, 0) != 0) {
        do {
            *current &= 0x0FFF;
            *current |= mode;
            current = next;
        } while (chunk_edit_find_next_chunk(8, object, &current, &next, 0, 0, 0) != 0);
    }
}

/* --- 0x8022F00C: set texture flag 0x4000 across a model file's tree --- */

void chunk_edit_set_flag_4000_file(void* object) {
    chunk_edit_set_texture_flag_file(object, 0x4000);
}

/* --- 0x8022F030: write a material word across a model file's tree (forwarder) --- */

/* Forward an indexed enable-state update to chunk_edit_write_material_file. */
void chunk_edit_write_material_file_forward(void* object, int index, int enabled) {
    chunk_edit_write_material_file(object, index, enabled);
}

/* --- 0x8022F050: write a material word across a model file's tree --- */

void chunk_edit_write_material_file(void *object, int index, int enabled) {
    if ((*(u32 *)object & 0x80000000) == 0) {
        if (fn_8025EF48(object, &model_file_magic, 4) == 0) {
            object = (u8 *)object + 8;
        } else {
            return;
        }
    }

    chunk_edit_write_material_tree(object, index, enabled);
}

/* --- 0x8022F0CC: write a material word across a whole Ninja object tree --- */

/*
 * Departure from the decomp: the objects keep their retail layout (model_data.h), so the child
 * and sibling links (+0x2C, +0x30) are guest addresses, followed with HOST(); host
 * pointers put them at +0x30 and +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Applies chunk_edit_write_material_list(node, value, mode) to the object, then recurses into the child
 * and the sibling.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void chunk_edit_write_material_tree(NinjaNode *node, s32 value, int mode_wide) {
    u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    chunk_edit_write_material_list(node, value, mode);

    if (node->child_2c != 0) {
        chunk_edit_write_material_tree(HOST(node->child_2c), value, mode);
    }
    if (node->sibling_30 != 0) {
        chunk_edit_write_material_tree(HOST(node->sibling_30), value, mode);
    }
}

/* --- 0x8022F408: write a value into the selected material words of a Ninja object's polygon list --- */

/*
 * Departure from the decomp: The material words at +0x04/+0x08/+0x0C of a chunk are in the polygon list's
 * host-order 16-bit units (model_data.h), so they are read and written as retail words
 * with skies_material_word / skies_set_material_word (a native u32 access swaps the
 * halves material_apply_material_chunk reads as a pair).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For kinds 0x10..0x1F, walks every chunk of the kind (chunk_edit_find_nth_chunk) and writes `value`
 * into the word the mode selects (mode 0: +4 of 0x11/0x13/0x15/0x17; mode 1: +8 of
 * 0x13/0x17, +4 of 0x12/0x16; mode 2: +0xC of 0x17, +4 of 0x14, +8 of 0x15/0x16).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void chunk_edit_write_material_list(void *object, int value, int mode_wide)
{
    u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor = 0;
    int index;
    u16 kind;

    writes_strips(object);
    for (kind = 0x10; kind < 0x20; kind++) {
        index = 1;

        do {
            chunk_edit_find_nth_chunk((u8)kind, object, (u16 **)&cursor, index);
            if (cursor == 0) {
                break;
            }

            switch (mode) {
            case 0:
                switch (kind) {
                case 0x11:
                case 0x13:
                case 0x15:
                case 0x17:
                    cursor = cursor + 4;
                    skies_set_material_word(cursor, value);
                    break;
                default:
                    break;
                }
                break;
            case 1:
                switch (kind) {
                case 0x13:
                case 0x17:
                    cursor = cursor + 8;
                    skies_set_material_word(cursor, value);
                    break;
                case 0x12:
                case 0x16:
                    cursor = cursor + 4;
                    skies_set_material_word(cursor, value);
                    break;
                default:
                    break;
                }
                break;
            case 2:
                switch (kind) {
                case 0x17:
                    cursor = cursor + 12;
                    skies_set_material_word(cursor, value);
                    break;
                case 0x14:
                    cursor = cursor + 4;
                    skies_set_material_word(cursor, value);
                    break;
                case 0x15:
                case 0x16:
                    cursor = cursor + 8;
                    skies_set_material_word(cursor, value);
                    break;
                default:
                    break;
                }
                break;
            default:
                break;
            }

            index++;
        } while (1);
    }
}

/* --- 0x8022F580: apply a bit operation to the strip chunk headers of a Ninja object's polygon list --- */

/*
 * Departure from the decomp: chunk_edit_find_next_chunk stores its chunk cursors as
 * host pointers, which overran the decomp's u32 cursor locals and were truncated
 * before the store through them; they are pointers to the polygon list's 16-bit units
 * here (host order, model_data.h, so the header unit reads as retail does).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For every chunk of kinds 0x40..0x49 that chunk_edit_find_next_chunk finds, ORs (mode 0, 1 and
 * others), ANDs (2) or XORs (3) `value` into its header unit.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void chunk_edit_strip_header_bits(void *object, int value, int mode_wide)
{
    u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 *cursor;
    s16 *next_cursor;
    int first = 1;

    writes_strips(object);
    cursor = 0;
    while (chunk_edit_find_next_chunk(0x40, object, &cursor, &next_cursor,
                       first, 0x40, 0x49) != 0) {
        switch (mode) {
        default:
            *cursor |= value;
            break;
        case 2:
            *cursor &= value;
            break;
        case 3:
            *cursor ^= value;
            break;
        }
        first = 0;
        cursor = next_cursor;
    }
}

/* --- 0x8022F64C: set a texture flag across a model file's tree --- */

void chunk_edit_set_texture_flag_file(void *object, int size) {
    if ((*(u32 *)object & 0x80000000) == 0) {
        if (fn_8025EF48(object, &model_file_magic, 4) == 0) {
            object = (u8 *)object + 8;
        } else {
            return;
        }
    }

    chunk_edit_set_texture_flag_tree(object, size);
}

/* --- 0x8022F6B8: set a texture flag across a whole Ninja object tree --- */

/*
 * Departure from the decomp: the objects keep their retail layout (model_data.h), so the child and
 * sibling links (+0x2C, +0x30) are guest addresses, followed with HOST(); host pointers
 * put them at +0x30 and +0x38. The inline chunk_edit_set_texture_flag_object keeps its chunk cursors as
 * pointers to the polygon list's 16-bit units (chunk_edit_find_next_chunk stores host pointers, which
 * overran the decomp's u32 locals), stepping one unit where retail adds 2 bytes, and is
 * `static inline` as the build's transform makes it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For each object, clears bit 12 of the unit after every texture (kind 8) chunk header
 * of its polygon list and ORs `value` into it (chunk_edit_set_texture_flag_object, inlined), then recurses into
 * the child and the sibling.
 */

void chunk_edit_set_texture_flag_tree(NinjaNode *node, s32 value) {
    chunk_edit_set_texture_flag_object(node, value);

    if (node->child_2c != 0) {
        chunk_edit_set_texture_flag_tree(HOST(node->child_2c), value);
    }
    if (node->sibling_30 != 0) {
        chunk_edit_set_texture_flag_tree(HOST(node->sibling_30), value);
    }
}

/* --- 0x8022FCE4: set a texture flag on a Ninja object's texture chunks --- */

/*
 * Departure from the decomp: chunk_edit_find_next_chunk stores its chunk cursors as host pointers, which overran
 * the decomp's u32 cursor locals and were truncated before the store through them; they
 * are pointers to the polygon list's 16-bit units here (host order, model_data.h),
 * stepping one unit where retail adds 2 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For every texture (kind 8) chunk of the object's polygon list, clears bit 12 of the
 * unit after its header and ORs `value` into it.
 */

void chunk_edit_set_texture_flag_object(void *object, int value)
{
    s16 *cursor;
    s16 *next_cursor;

    writes_strips(object);
    cursor = 0;
    if (chunk_edit_find_next_chunk(8, object, &cursor, &next_cursor,
                    1, 0, 0) != 0) {
        do {
            cursor += 1;            /* retail: 2 bytes, one unit */
            *cursor &= 0xEFFF;
            *cursor |= value;
            cursor = next_cursor;
        } while (chunk_edit_find_next_chunk(8, object, &cursor, &next_cursor,
                              0, 0, 0) != 0);
    }
}

/* --- 0x8022FDA0: wave a Ninja object's vertices along a path record --- */

/*
 * Departure from the decomp: the path record keeps its retail layout (a retail work record holds
 * it), so its distance and point arrays (+0x14, +0x20) are guest addresses (host
 * pointers would move the mode at +0x25 and everything after it), read through
 * HOST(); the object's model word (+0x04) is a guest address (model_data.h), passed
 * on to chunk_edit_describe_vertex_chunk.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Finds the object's vertex chunk (chunk_edit_describe_vertex_chunk; none returns 2). For each vertex
 * with a distance: a vertex inside the distance band, height band and x/z limits
 * (chunk_edit_test_vertex_bands's test) is set to its saved point displaced on the mode's axis
 * (default y, 1 x, 2 z) by scale * sin(phase * (distance + value)), weighted by its
 * place in the band; any other vertex is reset to its saved point. Missing points
 * return 2. Flushes (fn_8024DA8C) and returns 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/*
 * Same-TU chunk_edit_test_vertex_bands, auto-inlined by retail: 1 when the sample lies in
 * [min, max] and the table point passes the height band and X/Z distance
 * limits. Body as the accepted chunk_edit_test_vertex_bands source; `u16 index` (instead of
 * `int index` + `(u16)` casts) also matches chunk_edit_test_vertex_bands standalone.
 */
static inline int vertex_valid(ChunkEditWaveVerticesPayload *object, int index_wide, f32 value) {
    u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    int result = 1;

    if (value < object->min_18 || value > object->max_1C) {
        result = 0;
    }
    if (object->table_20 != 0) {
        if (object->lower_30 != object->upper_34) {
            if (object->lower_30 > ((Vec3f *)HOST(object->table_20))[index].y ||
                object->upper_34 < ((Vec3f *)HOST(object->table_20))[index].y) {
                result = 0;
            }
        }
        if (object->limit_x_38 != object->limit_z_3C) {
            f32 difference = object->field_00 - ((Vec3f *)HOST(object->table_20))[index].x;
            if (difference < 0.0f) {
                difference = -1.0f * difference;
            }
            if (difference > object->limit_x_38) {
                result = 0;
            }
            difference = object->center_z_08 - ((Vec3f *)HOST(object->table_20))[index].z;
            if (difference < 0.0f) {
                difference = -1.0f * difference;
            }
            if (difference > object->limit_z_3C) {
                result = 0;
            }
        }
    }
    return result;
}

/* Writes one XYZ point into the stream (stride from the kind table, as chunk_edit_read_vertex_position reads it). */
static inline void set_point(ChunkEditWaveVerticesDescriptor *descriptor, int index_wide,
                             f32 x, f32 y, f32 z) {
    u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 *point = descriptor->values;

    point += vertex_chunk_stride_words[(u8)descriptor->kind - 0x20] * index;
    point[0] = x;
    point[1] = y;
    point[2] = z;
}

/* 65536/360 angle units per degree. */
static inline s32 degrees_to_angle(f32 degrees) {
    degrees = 182.04445f * degrees;
    return (s32)degrees;
}

int chunk_edit_wave_vertices(ChunkEditWaveVerticesInput *target,
                ChunkEditWaveVerticesPayload *payload,
                f32 value)
{
    ChunkEditWaveVerticesDescriptor descriptor;
    u16 index;
    f32 weight;

    if (chunk_edit_describe_vertex_chunk(target, &descriptor) == 0) {
        return 2;
    }

    descriptor.owner = target;
    if (skies_scene_live != 0) { /* port: as writes_strips */
        skies_scene_edit_vertices(HOST(((ChunkEditFindNextChunkRecords *)HOST(target->data_04))->primary_00));
    }
    for (index = 0; index < descriptor.count; index++) {
        if (payload->samples_14 != 0) {
            f32 sample = ((f32 *)HOST(payload->samples_14))[index];
            f32 x, y, z;
            int valid = vertex_valid(payload, index, sample);

            if (valid != 0) {
                f32 sine;

                if (payload->speed_2C > 0.0f) {
                    weight = (payload->max_1C - sample) /
                             (payload->max_1C * payload->speed_2C);
                    if (weight >= 1.0f) {
                        weight = 1.0f;
                    }
                } else if (payload->speed_2C < 0.0f) {
                    weight = sample /
                             (payload->max_1C * (f32)__fabs(payload->speed_2C));
                    if (weight >= 1.0f) {
                        weight = 1.0f;
                    }
                } else {
                    weight = 1.0f;
                }

                sample += value;
                sine = angle_sine_16bit(degrees_to_angle(sample * payload->phase_0C));
                if (payload->table_20 != 0) {
                    Vec3f *table = HOST(payload->table_20);
                    switch (payload->mode_25) {
                    default:
                        x = table[index].x;
                        y = table[index].y + weight * (sine * payload->scale_10);
                        z = table[index].z;
                        break;
                    case 1:
                        x = table[index].x + weight * (sine * payload->scale_10);
                        y = table[index].y;
                        z = table[index].z;
                        break;
                    case 2:
                        x = table[index].x;
                        y = table[index].y;
                        z = table[index].z + weight * (sine * payload->scale_10);
                        break;
                    }
                    set_point(&descriptor, index, x, y, z);
                } else {
                    return 2;
                }
            } else {
                if (payload->table_20 != 0) {
                    Vec3f *table = HOST(payload->table_20);
                    x = table[index].x;
                    y = table[index].y;
                    z = table[index].z;
                    set_point(&descriptor, index, x, y, z);
                } else {
                    return 2;
                }
            }
        }
    }

    fn_8024DA8C();
    return 0;
}

/* --- 0x802300F0: read one vertex position of a Ninja object --- */

s32 chunk_edit_read_vertex_position(Vec3f *out, const ChunkEditReadVertexPositionInput *input, int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    ChunkEditReadVertexPositionDescriptor descriptor;
    const f32 *point;

    if (chunk_edit_describe_vertex_chunk(input, &descriptor) == 0) {
        return 0;
    }
    if (descriptor.count <= index) {
        return 0;
    }
    point = descriptor.values;
    point += vertex_chunk_stride_words[(u8)descriptor.kind - 0x20] * index;
    out->x = point[0];
    out->y = point[1];
    out->z = point[2];
    return 1;
}

/* --- 0x802301A0: describe a Ninja object's vertex chunk --- */

/*
 * Departure from the decomp: the object keeps its retail layout (model_data.h), so its model word (+0x04) is a
 * guest address, compared with 0 and passed on. The vertex list is host-order
 * 32-bit words (model_data.h), so retail's halfword loads of a chunk header (+0x00,
 * +0x02, +0x04) are the high and low halves of its first word and the high half of
 * its second.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Finds the model's first vertex chunk (kinds 0x20..0x37, chunk_edit_find_chunk) and fills
 * the descriptor with its size, kind, the high half of its second word (the count,
 * as retail reads it) and its data; returns 0 without a model or a vertex chunk,
 * else 1.
 */

s32 chunk_edit_describe_vertex_chunk(const ChunkEditDescribeVertexChunkInput* input,
                ChunkEditDescribeVertexChunkDescriptor* descriptor) {
    u16 kind;
    s16* cursor;

    if (input->data_04 == 0) {
        return 0;
    }

    for (kind = 0x20; kind < 0x38; kind++) {
        if (chunk_edit_find_chunk((u8)kind, (NinjaModel *)input, &cursor) != 0) {
            kind = 0x39;
        }
    }
    if (kind == 0x38) {
        return 0;
    }

    descriptor->field_04 = (s16)(((unsigned int *)cursor)[0] >> 16);
    descriptor->kind = (s16)(((unsigned int *)cursor)[0] & 0xFFFF);
    descriptor->count = (s16)(((unsigned int *)cursor)[1] >> 16);
    cursor += 4;
    descriptor->values = cursor;
    return 1;
}

/* --- 0x80230280: copy a Ninja object's vertex positions into a path record --- */

/*
 * Departure from the decomp: the path record keeps its retail layout (it lives in a
 * retail work record, battle_stage_vector_stream_task), so its point array (+0x20) is a guest address;
 * the object's model word (+0x04) is a guest address (model_data.h), compared with
 * 0. The vertex list is host-order 32-bit words (model_data.h), so retail's
 * halfword loads of a chunk header (+0x00, +0x02, +0x04) are the high and low
 * halves of its first word and the high half of its second. Retail leaves the
 * cursor, kind and count unassigned when the points already exist; here the count
 * starts at 0, so nothing is copied then.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010; "Retail bugs the port must
 * handle" (chunk_edit_copy_vertex_positions).
 *
 * Without a model returns 0. When the record has no points, finds the model's first
 * vertex chunk (kinds 0x20..0x37, chunk_edit_find_chunk; none returns 0) and allocates 0xC
 * bytes per vertex. Copies each vertex position (the chunk's stride from
 * vertex_chunk_stride_words) into the points and returns 1.
 */

/*
 * Copies every point of the first vector stream (kinds 0x20..0x37) in `input` into a newly
 * allocated Vec3 array at payload->points_20. Returns 1 when the points were copied, else 0.
 * Retail reads cursor, tag and count unassigned when points_20 is already set on entry.
 */
int chunk_edit_copy_vertex_positions(ChunkEditDescribeVertexChunkInput *input, ChunkEditCopyVertexPositionsPayload *payload) {
    s16 *cursor = 0;
    u16 kind;
    s16 tag = 0x20;
    s16 count = 0;
    u16 index;
    f32 *point;

    if (input->data_04 == 0) {
        return 0;
    }

    if (payload->points_20 == 0) {
        for (kind = 0x20; kind < 0x38; kind++) {
            if (chunk_edit_find_chunk((u8)kind, (NinjaModel *)input, &cursor) != 0) {
                kind = 0x39;
            }
        }
        if (kind == 0x38) {
            return 0;
        }

        tag = (s16)(((unsigned int *)cursor)[0] & 0xFFFF);
        count = (s16)(((unsigned int *)cursor)[1] >> 16);
        cursor += 4;
        payload->points_20 = GUEST(arena_allocate_tracked(count * 0xC));
    }

    if (payload->points_20 == 0) {
        return 0;
    }

    point = (f32 *)cursor;
    for (index = 0; index < count; index++) {
        u8 stride = vertex_chunk_stride_words[(u8)tag - 0x20];

        ((Vec3f *)HOST(payload->points_20))[index].x = *point++;
        ((Vec3f *)HOST(payload->points_20))[index].y = *point++;
        ((Vec3f *)HOST(payload->points_20))[index].z = *point++;
        point += stride - 3;
    }

    return 1;
}

/* --- 0x80230634: measure a Ninja object's vertex distances from a path origin --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the path record keeps its retail layout (it lives
 * in a retail work record, battle_stage_vector_stream_task), so its distance array (+0x14) is a guest
 * address (a host pointer would move the mode at +0x24); the object's model word
 * (+0x04) is a guest address (model_data.h), compared with 0. The vertex list is
 * host-order 32-bit words (model_data.h), so retail's halfword loads of a chunk
 * header (+0x00, +0x02, +0x04) are the high and low halves of its first word and
 * the high half of its second. Retail leaves the cursor, kind and count unassigned
 * when the distances already exist (as chunk_edit_copy_vertex_positions does); here the
 * count starts at 0, so nothing is measured then.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010; "Retail bugs the port must
 * handle" (chunk_edit_copy_vertex_positions, the same pattern).
 *
 * Without a model returns 0. When the record has no distances, finds the model's
 * first vertex chunk (kinds 0x20..0x37, chunk_edit_find_chunk; none returns 0) and allocates
 * 4 bytes per vertex. For each vertex, first moves the origin onto it on the axes
 * the mode names (1: y, z; 2: x, y; 3: x, z; 4: none; else y), then stores its
 * distance from the origin (math_signed_sqrt). Returns 1.
 */

s32 chunk_edit_measure_vertex_distances(const ChunkEditDescribeVertexChunkInput *input, ChunkEditMeasureVertexDistancesPath *path) {
    u16 i;
    s16 count = 0;
    s16 kind = 0x20;
    u16 scan;
    f32 *point;
    s16 *cursor = 0;
    f32 x;
    f32 y;
    f32 z;
    f32 dx;
    f32 dy;
    f32 dz;

    if (input->data_04 == 0) {
        return 0;
    }

    if (path->distances_14 == 0) {
        for (scan = 0x20; scan < 0x38; scan++) {
            if (chunk_edit_find_chunk((u8)scan, (NinjaModel *)input, &cursor) != 0) {
                scan = 0x39;
            }
        }
        if (scan == 0x38) {
            return 0;
        }
        kind = (s16)(((unsigned int *)cursor)[0] & 0xFFFF);
        count = (s16)(((unsigned int *)cursor)[1] >> 16);
        cursor += 4;
        path->distances_14 = GUEST(arena_allocate_tracked(count << 2));
    }

    if (path->distances_14 == 0) {
        return 0;
    }

    point = (f32 *)cursor;
    for (i = 0; i < count; i++) {
        x = *point++;
        y = *point++;
        z = *point++;
        point += vertex_chunk_stride_words[(u8)kind - 0x20] - 3;
        switch (path->mode_24) {
        case 1:
            path->z_08 = z;
            path->y_04 = y;
            break;
        case 2:
            path->x_00 = x;
            path->y_04 = y;
            break;
        case 3:
            path->x_00 = x;
            path->z_08 = z;
            break;
        case 4:
            break;
        default:
            path->y_04 = y;
            break;
        }
        dx = x - path->x_00;
        dy = y - path->y_04;
        dz = z - path->z_08;
        ((f32 *)HOST(path->distances_14))[i] = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
    }
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802307EC: find a model's first drawable chunk (forwarder) --- */

/* The third argument is an int here and the result pointer in chunk_edit_first_drawable_chunk, as in
   retail; both callers pass 0. */
void *chunk_edit_first_drawable_forward(void *target, void *payload, int mode) {
    return ((void * (*)(void *, void *, int))chunk_edit_first_drawable_chunk)(target, payload, mode);
}

/* --- 0x8023080C: find a model's first drawable chunk --- */

void *chunk_edit_first_drawable_chunk(u8 *target, u8 *payload, u8 *result) {
    u16 kind;
    u8 *cursor;
    u8 *object = target;

    if (fn_8025EF48(object, &model_file_magic, 4) == 0) {
        object = object + 8;
    } else if (fn_8025EF48(object, &model_file_magic_other, 4) == 0) {
        return result;
    }

    cursor = result;
    if (result == 0) {
        for (kind = 0x40; kind < 0xFF; kind++) {
            switch (kind) {
            case 0x40:
            case 0x43:
            case 0x46:
                break;
            default:
                if (chunk_edit_find_chunk((u8)kind, object, &cursor) != 0) {
                    kind = 0x100;
                }
                break;
            }
        }
        if (kind == 0xFF) {
            return 0;
        }
    }

    chunk_edit_scroll_strip_texcoords(cursor, payload);
    if (result == 0) {
        return cursor;
    }
    return result;
}

/* --- 0x80230920: scroll a strip chunk's texture coordinates (battle effects, stage objects) --- */

/*
 * Departure from the decomp: the texture units of strips 0x41/0x42 stay big-endian in the polygon
 * list (GX reads them as an array, model_data.h), so each is loaded big-endian,
 * offset, and stored big-endian. The bodies of strips 0x43 and up are never
 * converted, so their strip counts are big-endian too. The chunk's opcode and header
 * (cursor[0], cursor[2]) and the strip counts of 0x41/0x42 are host order. The offset
 * pair is the caller's host s16 pair (battle_attached_effect_tweaked_task copies it from the effect's config;
 * the stage objects battle_stage_delayed_motion_task and battle_stage_node_colour_animation_task pass their work record's +0x04, read
 * in host order like the record's counter and limit).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * The decomp's `p[1] += offset[0]` on the host added to the byte-swapped unit, so the
 * carry ran from the unit's high byte into its low byte: Electrum's green swirl
 * (battle_attached_effect_tweaked_task's pair_07C) left every vertex whose low byte didn't carry one texture
 * width (0x100 at 8 fractional bits) off, and the ground's tiles overlapped
 * (the development notes).
 */

/* A texture unit of a strip (and a strip count of 0x43 and up) is big-endian. */
static inline s16 LoadUnit(const s16 *unit) {
    const unsigned char *bytes = (const unsigned char *)unit;
    return (s16)(bytes[0] << 8 | bytes[1]);
}

static inline void StoreUnit(s16 *unit, s32 value) {
    unsigned char *bytes = (unsigned char *)unit;
    bytes[0] = (unsigned char)(value >> 8);
    bytes[1] = (unsigned char)value;
}

/* A strip's vertex count: host order in 0x41/0x42, big-endian in the others. */
static inline s16 StripCount(const s16 *unit, s32 kind) {
    return kind <= 0x42 ? *unit : LoadUnit(unit);
}

/*
 * chunk_edit_scroll_strip_texcoords: adds an offset to every texture coordinate of a strip chunk.
 *
 * Game: scrolls a battle effect's texture across its model each frame (Electrum's
 *   swirling ground, battle_attached_effect_tweaked_task through chunk_edit_first_drawable_chunk).
 * In: cursor, the strip chunk (opcode 0x41, 0x42, 0x44, 0x45, 0x47 or 0x48; others are
 *   left alone); offset, {u step, v step} in host order.
 * Out: nothing.
 * Side effects: adds the steps to each vertex's u and v units. When a step took any
 *   unit to 0x200 or past it (-0x200 for a negative step), every unit on that axis
 *   moves back by 0x200 (two texture widths at 8 fractional bits), so the coordinates
 *   stay small. Flushes the chunk (fn_80232E94) and calls fn_8024DA8C.
 * Confirmed: session 30's Electrum (pad30, frame 176156; the swirl runs to ~176400)
 *   and the battle at frame 93013: a write watch on the effect's model file named this
 *   function; the centre vertex (disc 0x0063, 0xFF7D) and a ring vertex (0x0000) came
 *   out 0x0161 and 0x01FE where the ring sits 0x63 left of the centre, i.e. 0x00FE.
 */
void chunk_edit_scroll_strip_texcoords(s16 *cursor, s16 *offset)
{
    s32 kind;
    s16 *start;
    s16 count;
    s16 i;
    s16 length;
    s16 stride;
    s16 n;
    s16 m;
    s8 wrap_y;
    s8 wrap_x;
    s16 *p;

    if (skies_scene_live != 0) { /* port: as writes_strips; the header's second unit is the body's size */
        skies_scene_edit(cursor, ((u16)cursor[1] + 2u) * 2u);
    }
    p = cursor + 3;
    count = cursor[2] & 0x3FFF;
    stride = (u8)(cursor[2] >> 14);
    kind = (u8)cursor[0];
    wrap_y = 0;
    start = p;
    wrap_x = 0;
    n = count;
    m = count;
    switch (kind) {
    case 0x41:
    case 0x42:
    case 0x44:
    case 0x45:
    case 0x47:
    case 0x48:
        for (; n != 0; n--) {
            length = StripCount(p++, kind);
            if (length < 0) {
                length *= -1;
            }
            for (i = 0; i < length; i++) {
                StoreUnit(&p[1], LoadUnit(&p[1]) + offset[0]);
                if (offset[0] > 0 && LoadUnit(&p[1]) >= 0x200) {
                    wrap_x = -1;
                } else if (offset[0] < 0 && LoadUnit(&p[1]) <= -0x200) {
                    wrap_x = 1;
                }
                StoreUnit(&p[2], LoadUnit(&p[2]) + offset[1]);
                if (offset[1] > 0 && LoadUnit(&p[2]) >= 0x200) {
                    wrap_y = -1;
                } else if (offset[1] < 0 && LoadUnit(&p[2]) <= -0x200) {
                    wrap_y = 1;
                }
                p += 3;
                switch (kind) {
                case 0x44:
                case 0x45:
                    p += 3;
                    break;
                case 0x47:
                case 0x48:
                    p += 2;
                    break;
                }
                if (i >= 2) {
                    p += stride;
                }
            }
        }
        break;
    }
    if (wrap_x != 0 || wrap_y != 0) {
        p = start;
        switch (kind) {
        case 0x41:
        case 0x42:
        case 0x44:
        case 0x45:
        case 0x47:
        case 0x48:
            for (; m != 0; m--) {
                length = StripCount(p++, kind);
                if (length < 0) {
                    length *= -1;
                }
                for (i = 0; i < length; i++) {
                    StoreUnit(&p[1], LoadUnit(&p[1]) + wrap_x * 0x200);
                    StoreUnit(&p[2], LoadUnit(&p[2]) + wrap_y * 0x200);
                    p += 3;
                    switch (kind) {
                    case 0x44:
                    case 0x45:
                        p += 3;
                        break;
                    case 0x47:
                    case 0x48:
                        p += 2;
                        break;
                    }
                    if (i >= 2) {
                        p += stride;
                    }
                }
            }
            break;
        }
    }
    fn_80232E94(start, (u8 *)p - (u8 *)start);
    fn_8024DA8C();
}

/* --- 0x80230BD4: find the n-th chunk of a kind in a Ninja object's model --- */

/*
 * Departure from the decomp: the object and its chunk model keep their retail layout
 * (model_data.h): the object's model word (+0x04) and the model's vertex and
 * polygon list words (+0x00, +0x04) are guest addresses, read through HOST(). The
 * vertex list is host-order 32-bit words, so the chunk header's type (retail
 * halfword +0x02) is the low half of its first word, the host's halfword 0, and its
 * size (retail +0x00) the high half, halfword 1; the polygon list is host-order
 * 16-bit units and reads as retail does.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Without a chunk model stores 0 and returns 0. Kinds 0x20..0x37 are looked up in
 * the vertex list, where only the first chunk is tested; other kinds walk the
 * polygon list (ops below 8 one unit, 8..0xF two, 0x10 and up a count of units)
 * until the 0xFF end. The `remaining`-th chunk of the kind is stored in *out (its
 * header) and returns 1; otherwise 0 (with *out 0 at the end of the polygon list).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 chunk_edit_find_nth_chunk(int kind_wide, NinjaModel *input, u16 **out, int remaining_wide) {
    u8 kind = (u8)kind_wide; u16 remaining = (u16)remaining_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 c;
    ChunkEditFindNextChunkRecords *records;
    u16 *record;
    u16 code;
    u16 count;
    s32 swapped;
    u8 step;

    records = HOST(input->records_04);
    step = 1;
    if (records == 0) {
        *out = 0;
        return 0;
    }
    if (kind >= 0x20 && kind < 0x38) {
        record = HOST(records->primary_00);
        step = 2;
        swapped = 1;
    } else {
        record = HOST(records->secondary_04);
        swapped = 0;
    }
    if (record == 0) {
        return 0;
    }
    /* Vertex list words: retail halfword 1 is host halfword 0. */
    if (swapped) {
        code = record[0];
    } else {
        code = record[0];
    }
    while ((code & 0xFF) != 0xFF) {
        if (swapped) {
            count = record[1];
            code = record[0];
            record += 2;
        } else {
            code = record[0];
            count = record[1];
            record += 2;
        }
        c = code;
        if (c == kind) {
            remaining--;
            if (remaining == 0) {
                *out = record - 2;
                return 1;
            }
        }
        if (step > 1) {
            return 0;
        }
        if ((u8)c < 1) {
            record -= 1;
        } else if ((u8)c < 8) {
            record -= 1;
        } else if ((u8)c >= 0x10) {
            count *= step;
            while (count != 0) {
                record += 1;
                count--;
            }
        }
    }
    *out = 0;
    return 0;
}

/* --- 0x80230D10: find a chunk of a kind in a Ninja object's model --- */

/*
 * Departure from the decomp: the object and its chunk model keep their retail layout
 * (model_data.h): the object's model word (+0x04) and the model's vertex and
 * polygon list words (+0x00, +0x04) are guest addresses, read through HOST(). The
 * vertex list is host-order 32-bit words, so the chunk header's type (retail
 * halfword +0x02) is the low half of its first word, the host's halfword 0, and its
 * size (retail +0x00) the high half, halfword 1; the polygon list is host-order
 * 16-bit units and reads as retail does.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Without a chunk model stores 0 and returns 0. Kinds 0x20..0x37 are looked up in
 * the vertex list, where only the first chunk is tested; other kinds walk the
 * polygon list (ops below 8 one unit, 8..0xF two, 0x10 and up a count of units)
 * until the 0xFF end. A chunk of the kind is stored in *out (its header) and
 * returns 1; otherwise 0 (with *out 0 at the end of the polygon list).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 chunk_edit_find_chunk(int kind_wide, NinjaModel *input, s16 **out) {
    u8 kind = (u8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    ChunkEditFindNextChunkRecords *records;
    s16 *record;
    s16 code;
    s32 swapped;
    u8 step;
    u16 count;
    u8 c;

    records = HOST(input->records_04);
    step = 1;
    if (records == 0) {
        *out = 0;
        return 0;
    }
    if (kind >= 0x20 && kind < 0x38) {
        record = HOST(records->primary_00);
        step = 2;
        swapped = 1;
    } else {
        record = HOST(records->secondary_04);
        swapped = 0;
    }
    if (record == 0) {
        return 0;
    }
    /* Vertex list words: retail halfword 1 is host halfword 0. */
    if (swapped) {
        code = record[0];
    } else {
        code = record[0];
    }
    while ((code & 0xFF) != 0xFF) {
        if (swapped) {
            count = record[1];
            code = record[0];
            record += 2;
        } else {
            count = record[1];
            code = record[0];
            record += 2;
        }
        c = code;
        if (c == kind) {
            *out = record - 2;
            return 1;
        }
        if (step > 1) {
            return 0;
        }
        if ((u8)c < 1) {
            record -= 1;
        } else if ((u8)c < 8) {
            record -= 1;
        } else if ((u8)c >= 0x10) {
            count = count * step;
            while (count != 0) {
                record += 1;
                count--;
            }
        }
    }
    *out = 0;
    return 0;
}

/* --- 0x80230E48: test a vertex against a path record's bands --- */

/*
 * Departure from the decomp: the path record keeps its retail layout (a retail work record holds it),
 * so its point array (+0x20) is a guest address (a host pointer would move the
 * bands and limits at +0x30..+0x3C), read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Returns 1 when the distance lies in [lower, upper] and, with points, the vertex's
 * saved point lies in the height band (when it is not empty) and within the x and z
 * limits of the record's origin (when they differ); else 0.
 */

int chunk_edit_test_vertex_bands(ChunkEditTestVertexBandsObject* object, int index, f32 value) {
    int result = 1;

    if (value < object->lower || value > object->upper) {
        result = 0;
    }
    if (object->points != 0) {
        if (object->y_lower != object->y_upper) {
            if (object->y_lower > ((Vec3f *)HOST(object->points))[(u16)index].y ||
                object->y_upper < ((Vec3f *)HOST(object->points))[(u16)index].y) {
                result = 0;
            }
        }
        if (object->x_limit != object->z_limit) {
            f32 difference = object->x - ((Vec3f *)HOST(object->points))[(u16)index].x;
            if (difference < 0.0f) {
                difference = -1.0f * difference;
            }
            if (difference > object->x_limit) {
                result = 0;
            }
            difference = object->z - ((Vec3f *)HOST(object->points))[(u16)index].z;
            if (difference < 0.0f) {
                difference = -1.0f * difference;
            }
            if (difference > object->z_limit) {
                result = 0;
            }
        }
    }
    return result;
}
