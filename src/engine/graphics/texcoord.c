/*
 * texcoord: moving the texture coordinates of a Ninja object tree.
 *
 * Texture animation by scrolling: texcoord_translate_ninja_tree translates every texture coordinate
 * of a tree (texcoord_translate_tree for an object, on one axis or both), texcoord_scroll_v_tree and
 * texcoord_scroll_u_tree scroll one coordinate. A texture coordinate table remembers a tree's
 * original coordinates so a scroll can be applied from them and undone:
 * texcoord_count_ninja_tree counts them, texcoord_record_ninja_tree records them, texcoord_table_build builds the table,
 * texcoord_table_apply applies an offset through it and texcoord_table_free frees it. texcoord_clear_ninja_tree_flags
 * clears texture flags 0x3000 through a tree.
 */

#include "guest.h"
#include "scene_hooks.h"

typedef unsigned char u8;

typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct TexcoordEntry {
    s32 count;
    s16 *data;
    s16 *offsets;
} TexcoordEntry;

typedef struct TexcoordList {
    s32 count;
    TexcoordEntry *entries;
} TexcoordList;

typedef struct TexcoordModel {
    u32 value_00;
    GuestPtr data_04;
} TexcoordModel;

typedef struct TexcoordNode {
    u32 flags_00;
    GuestPtr sequence_04;
    char pad_08[0x24];
    GuestPtr child_2c;
    GuestPtr child_30;
} TexcoordNode;

typedef struct OffsetRecord {
    s32 count;
    s16 *sequence;
    s16 *offsets;
} OffsetRecord;

typedef struct TexcoordTableBuildNode {
    s32 count;
    void *cursor;
    void *owner;
} TexcoordTableBuildNode;

typedef struct TexcoordClearNinjaTreeFlagsStream {
    u32 field_0;
    GuestPtr records;
} TexcoordClearNinjaTreeFlagsStream;

typedef struct TexcoordClearNinjaTreeFlagsNode {
    u32 flags;
    GuestPtr stream;
} TexcoordClearNinjaTreeFlagsNode;

typedef struct TexcoordClearNinjaTreeFlagsLinks {
    GuestPtr child;
    GuestPtr next;
} TexcoordClearNinjaTreeFlagsLinks;

_Static_assert(sizeof(TexcoordNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");

extern s32 ninja_chunk_length_words(s32 code);
extern s16 *ninja_find_chunk_after_first(s16 *cursor, s16 target);
extern s16 *ninja_find_first_chunk(void *input, s16 target);
extern void arena_free_list0_clone(void* handle);
extern void *arena_allocate_tracked(s32 size);
extern void fn_80231A18(void);
extern void fn_80232E94(void *address, s32 size);
extern void fn_80232EF0(void *address, u32 length);
extern void fn_8024DA8C(void);

void texcoord_clear_tree_flags(void* object);
void texcoord_translate_tree(void *object, int first, int second, int mode);
void texcoord_scroll_v_tree(TexcoordList *object, int delta_wide);
void texcoord_scroll_u_tree(TexcoordList *object, int delta_wide);
void texcoord_record_ninja_tree(TexcoordNode *object, OffsetRecord **record, s16 **offsets);
void texcoord_count_ninja_tree(TexcoordNode *object, s32 *recordCount, s32 *offsetCount);
void *texcoord_table_build(void *object_tree);
void texcoord_table_free(void* handle);
void texcoord_table_apply(TexcoordList *object, int x_wide, int y_wide);
void texcoord_clear_ninja_tree_flags(TexcoordClearNinjaTreeFlagsNode *input);
void texcoord_translate_ninja_tree(TexcoordNode *object, s32 x, s32 y);

/* --- 0x801E7DF0: clear the texture flags of an object's tree --- */

void texcoord_clear_tree_flags(void* object) {
    if (skies_scene_live != 0) {
        skies_scene_edit_tree_strips((u8 *)object + 8); /* port: perhaps not drawn yet (decision 0054) */
    }
    texcoord_clear_ninja_tree_flags((u8*)object + 8);
}

/* --- 0x801E7E14: translate the texture coordinates of an object's tree on one axis or both --- */

void texcoord_translate_tree(void *object, int first, int second, int mode) {
    if (mode == 0) {
        second = 0;
    } else if (mode == 1) {
        first = 0;
    }

    if (skies_scene_live != 0) {
        skies_scene_edit_tree_strips((u8 *)object + 8); /* port: perhaps not drawn yet (decision 0054) */
    }
    texcoord_translate_ninja_tree((TexcoordNode *)((u8 *)object + 8), first, second);
    fn_80231A18();
    fn_8024DA8C();
}

/* --- 0x801E7E5C: scroll the second (v) texture coordinate of a tree --- */

/*
 * Departure from the decomp: the texture units the table's runs hold are
 * copies of the polygon list's, still big-endian (ninja_tree_record_uvs, texcoord_record_ninja_tree; the
 * polygon list keeps them so for GX, model_data.h), so each is loaded and stored
 * big-endian around the same s16 arithmetic, overflow test and +-0x4000 correction.
 * The table is the host object model_uv_table_build or texcoord_table_build builds ({count; records;
 * owner}, records {count; polygon list; run} with host pointers), which the decomp's
 * structs already describe; each run's strip offsets and the polygon list units it
 * walks (opcode, strip header, strip counts) are host order.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Pass 1 adds delta to unit 1 of every vertex pair in every record's run and keeps
 * the last value <= -0x4000 or >= 0x800; when there was one, pass 2 adds 0x4000 to
 * the same units (that value below 0x4000) or -0x4000. texcoord_scroll_u_tree is the twin for the
 * other unit.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A texture unit of the polygon list (or its copy in the table) is big-endian. */
static inline s16 LoadUnit(const s16 *unit) {
    const unsigned char *bytes = (const unsigned char *)unit;
    return (s16)(bytes[0] << 8 | bytes[1]);
}

static inline void StoreUnit(s16 *unit, s32 value) {
    unsigned char *bytes = (unsigned char *)unit;
    bytes[0] = (unsigned char)(value >> 8);
    bytes[1] = (unsigned char)value;
}

static inline s16 ShiftV(TexcoordList *object, int delta_wide) {
    s16 delta = (s16)delta_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 last;
    TexcoordEntry *entry;
    s32 remaining;
    s32 outer_count;
    s16 *data;
    s16 *offsets;
    s16 *record;
    s32 record_count;
    s32 block_count;
    s32 step;

    last = 0;
    outer_count = object->count;
    entry = object->entries;
    do {
        remaining = entry->count - 1;
        data = entry->data;
        offsets = entry->offsets;
        do {
            record = data + *offsets;
            remaining--;
            offsets++;
            step = ninja_chunk_length_words(record[0] & 0xFF);
            block_count = record[2] & ~0xC000;
            record += 3;
            do {
                record_count = *record++;
                if ((s16)record_count < 0) {
                    record_count = -record_count;
                }
                /* skies: in 32 bits, as PowerPC adds it (an end marker's 0x80000000
                   step advances 0 bytes; src/engine/graphics/fn_801E85BC.c) */
                record = (s16 *)((char *)record + (s32)((unsigned int)step * (unsigned int)record_count << 1));
                remaining -= record_count * 2;
                do {
                    StoreUnit(&offsets[1], LoadUnit(&offsets[1]) + delta);
                    if (LoadUnit(&offsets[1]) <= -0x4000 || LoadUnit(&offsets[1]) >= 0x800) {
                        last = LoadUnit(&offsets[1]);
                    }
                    record_count--;
                    offsets += 2;
                } while (record_count > 0);
                block_count--;
            } while (block_count > 0);
        } while (remaining > 0);
        entry++;
        outer_count--;
    } while (outer_count > 0);
    return last;
}

static inline void WrapV(TexcoordList *object, int last_wide) {
    s16 last = (s16)last_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 *data;
    s32 remaining;
    s16 wrap;
    s16 *record;
    s32 record_count;
    s16 *offsets;
    TexcoordEntry *entry;
    s32 block_count;
    s32 outer_count;
    s32 step;

    outer_count = object->count;
    entry = object->entries;
    wrap = last < 0x4000 ? 0x4000 : -0x4000;
    do {
        remaining = entry->count - 1;
        data = entry->data;
        offsets = entry->offsets;
        do {
            record = data + *offsets;
            remaining--;
            offsets++;
            step = ninja_chunk_length_words(record[0] & 0xFF);
            block_count = record[2] & ~0xC000;
            record += 3;
            do {
                record_count = *record++;
                if ((s16)record_count < 0) {
                    record_count = -record_count;
                }
                /* skies: in 32 bits, as PowerPC adds it (an end marker's 0x80000000
                   step advances 0 bytes; src/engine/graphics/fn_801E85BC.c) */
                record = (s16 *)((char *)record + (s32)((unsigned int)step * (unsigned int)record_count << 1));
                remaining -= record_count * 2;
                do {
                    StoreUnit(&offsets[1], LoadUnit(&offsets[1]) + wrap);
                    record_count--;
                    offsets += 2;
                } while (record_count > 0);
                block_count--;
            } while (block_count > 0);
        } while (remaining > 0);
        entry++;
        outer_count--;
    } while (outer_count > 0);
}

/* Second-coordinate twin of texcoord_scroll_u_tree: scrolls and re-wraps offsets[1] of every pair. */
void texcoord_scroll_v_tree(TexcoordList *object, int delta_wide) {
    s16 delta = (s16)delta_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 last;
    last = ShiftV(object, delta);

    if (last != 0) {
        WrapV(object, last);
    }
}

/* --- 0x801E8004: scroll the first (u) texture coordinate of a tree --- */

/*
 * Departure from the decomp: the texture units the table's runs hold are
 * copies of the polygon list's, still big-endian (ninja_tree_record_uvs, texcoord_record_ninja_tree; the
 * polygon list keeps them so for GX, model_data.h), so each is loaded and stored
 * big-endian around the same s16 arithmetic, overflow test and +-0x4000 correction.
 * The table is the host object model_uv_table_build or texcoord_table_build builds ({count; records;
 * owner}, records {count; polygon list; run} with host pointers), which the decomp's
 * structs already describe; each run's strip offsets and the polygon list units it
 * walks (opcode, strip header, strip counts) are host order.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Pass 1 adds delta to unit 0 of every vertex pair in every record's run and keeps
 * the last value <= -0x4000 or >= 0x800; when there was one, pass 2 adds 0x4000 to
 * the same units (that value below 0x4000) or -0x4000. texcoord_scroll_v_tree is the twin for the
 * other unit.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A texture unit of the polygon list (or its copy in the table) is big-endian. */

static inline s16 ShiftU(TexcoordList *object, int delta_wide) {
    s16 delta = (s16)delta_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 last;
    TexcoordEntry *entry;
    s32 remaining;
    s32 outer_count;
    s16 *data;
    s16 *offsets;
    s16 *record;
    s32 record_count;
    s32 block_count;
    s32 step;

    last = 0;
    outer_count = object->count;
    entry = object->entries;
    do {
        remaining = entry->count - 1;
        data = entry->data;
        offsets = entry->offsets;
        do {
            record = data + *offsets;
            remaining--;
            offsets++;
            step = ninja_chunk_length_words(record[0] & 0xFF);
            block_count = record[2] & ~0xC000;
            record += 3;
            do {
                record_count = *record++;
                if ((s16)record_count < 0) {
                    record_count = -record_count;
                }
                /* skies: in 32 bits, as PowerPC adds it (an end marker's 0x80000000
                   step advances 0 bytes; src/engine/graphics/fn_801E85BC.c) */
                record = (s16 *)((char *)record + (s32)((unsigned int)step * (unsigned int)record_count << 1));
                remaining -= record_count * 2;
                do {
                    StoreUnit(&offsets[0], LoadUnit(&offsets[0]) + delta);
                    if (LoadUnit(&offsets[0]) <= -0x4000 || LoadUnit(&offsets[0]) >= 0x800) {
                        last = LoadUnit(&offsets[0]);
                    }
                    record_count--;
                    offsets += 2;
                } while (record_count > 0);
                block_count--;
            } while (block_count > 0);
        } while (remaining > 0);
        entry++;
        outer_count--;
    } while (outer_count > 0);
    return last;
}

static inline void WrapU(TexcoordList *object, int last_wide) {
    s16 last = (s16)last_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 *data;
    s32 remaining;
    s16 wrap;
    s16 *record;
    s32 record_count;
    s16 *offsets;
    TexcoordEntry *entry;
    s32 block_count;
    s32 outer_count;
    s32 step;

    outer_count = object->count;
    entry = object->entries;
    wrap = last < 0x4000 ? 0x4000 : -0x4000;
    do {
        remaining = entry->count - 1;
        data = entry->data;
        offsets = entry->offsets;
        do {
            record = data + *offsets;
            remaining--;
            offsets++;
            step = ninja_chunk_length_words(record[0] & 0xFF);
            block_count = record[2] & ~0xC000;
            record += 3;
            do {
                record_count = *record++;
                if ((s16)record_count < 0) {
                    record_count = -record_count;
                }
                /* skies: in 32 bits, as PowerPC adds it (an end marker's 0x80000000
                   step advances 0 bytes; src/engine/graphics/fn_801E85BC.c) */
                record = (s16 *)((char *)record + (s32)((unsigned int)step * (unsigned int)record_count << 1));
                remaining -= record_count * 2;
                do {
                    StoreUnit(&offsets[0], LoadUnit(&offsets[0]) + wrap);
                    record_count--;
                    offsets += 2;
                } while (record_count > 0);
                block_count--;
            } while (block_count > 0);
        } while (remaining > 0);
        entry++;
        outer_count--;
    } while (outer_count > 0);
}

void texcoord_scroll_u_tree(TexcoordList *object, int delta_wide) {
    s16 delta = (s16)delta_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 last;
    last = ShiftU(object, delta);

    if (last != 0) {
        WrapU(object, last);
    }
}

/* --- 0x801E81AC: record the texture coordinates of a Ninja object tree --- */

/*
 * Departure from the decomp: the Ninja objects and models are model file data at their retail
 * layout, so the model word (+0x04), the model's polygon list word (+0x04) and the
 * child and sibling links (+0x2C, +0x30) hold guest addresses (the POF0 relocation
 * model_chunk_apply_pof0 stores them so), read through HOST(). The table it fills is the host
 * object texcoord_table_build allocates, with host pointers in its records (as ninja_tree_record_uvs's).
 * Each run's strip offset and its closing -1 are host order; the two texture units
 * of each vertex are copied as they are, still big-endian (the polygon list keeps
 * them so for GX, model_data.h), and texcoord_scroll_v_tree, texcoord_scroll_u_tree and texcoord_table_apply read
 * them so.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * The twin of ninja_tree_record_uvs for texcoord_table_build: for each object texcoord_count_ninja_tree counted,
 * writes each strip's offset in the polygon list followed by its vertices' two
 * texture units, ends the run with -1 and fills one record {count, polygon list,
 * run}; descends unless flag 0x10, then walks the siblings.
 */

void texcoord_record_ninja_tree(TexcoordNode *object, OffsetRecord **record, s16 **offsets) {
    s32 opcode;
    s32 stride;
    s16 *command;
    s32 totalOffsets;
    s16 *start;
    s16 *cursor;
    s16 *output;

    if (object->sequence_04 != 0 && (object->flags_00 & 8) == 0) {
        s32 payloadCount;
        s32 step;

        cursor = (s16 *)HOST(((TexcoordModel *)HOST(object->sequence_04))->data_04);
        totalOffsets = 0;
        output = *offsets;
        start = cursor;
        do {
            command = cursor;
            opcode = *cursor & 0xFF;
            cursor++;
            step = ninja_chunk_length_words(opcode);
            if (step >= 0) {
                payloadCount = *cursor;
                cursor++;
            } else {
                payloadCount = step & 0xFFFF;
            }

            if (step > 0 && opcode != 0x46) {
                if (opcode < 0x46) {
                    if (opcode == 0x43) {
                        goto skip_handler;
                    }
                    if (opcode >= 0x43) {
                        goto process_handler;
                    }
                    if (opcode >= 0x41) {
                        goto process_handler;
                    }
                    goto skip_handler;
                } else if (opcode >= 0x49) {
                    goto skip_handler;
                }

            process_handler:
                {
                    s16 *block;
                    s32 blockCount;
                    stride = step * 2;
                    block = cursor + 1;

                    *output = (u32)((char *)command - (char *)start) >> 1;
                    totalOffsets++;
                    output++;
                    blockCount = *cursor & ~0xC000;
                    do {
                        s32 count;
                        count = *block++;

                        if (count >= 0) {
                        } else {
                            count = -count;
                        }
                        totalOffsets += count * 2;
                        do {
                            output[0] = block[1];
                            output[1] = block[2];
                            block = (s16 *)((char *)block + stride);
                            output += 2;
                            count--;
                        } while (count > 0);
                        blockCount--;
                    } while (blockCount > 0);
                }
            }

        skip_handler:
            cursor += payloadCount;
        } while (opcode != 0xFF);

        if (totalOffsets != 0) {
            *output = -1;
            (*record)->count = totalOffsets + 1;
            (*record)->sequence = start;
            (*record)->offsets = *offsets;
            *offsets = output + 1;
            (*record)++;
        }
    }

    if (object->child_2c != 0 && (object->flags_00 & 0x10) == 0) {
        texcoord_record_ninja_tree((TexcoordNode *)HOST(object->child_2c), record, offsets);
    }
    if (object->child_30 != 0) {
        texcoord_record_ninja_tree((TexcoordNode *)HOST(object->child_30), record, offsets);
    }
}

/* --- 0x801E8360: count the texture coordinates of a Ninja object tree --- */

/*
 * Departure from the decomp: the Ninja objects and models are model file data at their retail
 * layout, so the model word (+0x04), the model's polygon list word (+0x04) and the
 * child and sibling links (+0x2C, +0x30) hold guest addresses (the POF0 relocation
 * model_chunk_apply_pof0 stores them so), read through HOST(). The units it reads (opcodes,
 * lengths, strip headers and strip counts) are in host order (model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * The twin of ninja_tree_count_uvs for texcoord_table_build: walks each object with a model (and
 * without flag 8, not testing the polygon list word), counting the textured strips
 * (ops 0x41, 0x42, 0x44, 0x45, 0x47, 0x48) and two units per vertex of them; an
 * object with any adds a record and its count plus one. Descends unless flag 0x10,
 * then walks the siblings.
 */

void texcoord_count_ninja_tree(TexcoordNode *object, s32 *recordCount, s32 *offsetCount) {
    s32 opcode;
    s32 totalOffsets;
    s16 *cursor;

    if (object->sequence_04 != 0 && (object->flags_00 & 8) == 0) {
        s32 payloadCount;
        s32 step;

        cursor = (s16 *)HOST(((TexcoordModel *)HOST(object->sequence_04))->data_04);
        totalOffsets = 0;
        do {
            opcode = *cursor & 0xFF;
            cursor++;
            step = ninja_chunk_length_words(opcode);
            if (step >= 0) {
                payloadCount = *cursor;
                cursor++;
            } else {
                payloadCount = step & 0xFFFF;
            }

            if (step > 0 && opcode != 0x46) {
                if (opcode < 0x46) {
                    if (opcode == 0x43) {
                        goto skip_handler;
                    }
                    if (opcode >= 0x43) {
                        goto process_handler;
                    }
                    if (opcode >= 0x41) {
                        goto process_handler;
                    }
                    goto skip_handler;
                } else if (opcode >= 0x49) {
                    goto skip_handler;
                }

            process_handler:
                {
                    s32 blockCount = *cursor & ~0xC000;
                    s16 *block = cursor + 1;

                    totalOffsets++;
                    do {
                        s32 count = *block;

                        if (count >= 0) {
                        } else {
                            count = -count;
                        }
                        totalOffsets += count * 2;
                        block += step * count + 1;
                        blockCount--;
                    } while (blockCount > 0);
                }
            }

        skip_handler:
            cursor += payloadCount;
        } while (opcode != 0xFF);

        if (totalOffsets != 0) {
            *offsetCount += totalOffsets + 1;
            *recordCount += 1;
        }
    } else {
        totalOffsets = 0;
    }

    if (object->child_2c != 0 && (object->flags_00 & 0x10) == 0) {
        texcoord_count_ninja_tree((TexcoordNode *)HOST(object->child_2c), recordCount, offsetCount);
    }
    if (object->child_30 != 0) {
        texcoord_count_ninja_tree((TexcoordNode *)HOST(object->child_30), recordCount, offsetCount);
    }
}

/* --- 0x801E84C0: build a texture coordinate table --- */

/*
 * Departure from the decomp: the table is a host object, which its writer texcoord_record_ninja_tree and its readers
 * (texcoord_scroll_v_tree, texcoord_scroll_u_tree, texcoord_table_apply) all describe with host pointers: a header
 * {count; records; owner} and 12-byte retail records {count; polygon list; run},
 * each pointer 8 bytes on the host. Retail allocates 12 + 12 * records + 2 * units
 * bytes, which the host layout outgrows, so the block is sized from the host
 * structs, as model_uv_table_build's is; the runs of s16 units follow the records as in
 * retail.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Counts the records and units of the owner's object tree (texcoord_count_ninja_tree); with
 * neither returns 0. Otherwise allocates the table (arena_allocate_tracked), fills its header
 * and records the runs (texcoord_record_ninja_tree). Returns the table, or 0 when the allocation
 * fails.
 */

/*
 * texcoord_table_build: builds a model's texture coordinate table (for texture scrolling).
 *
 * Game: the per-model table a texture-scroll slot keeps (texture_slot_acquire), whose units texcoord_table_apply
 *   shifts to scroll a texture (e.g. scrolling water or effects; inferred).
 * In: object_tree, the owner (its object tree).
 * Out: the table, or 0 when there is nothing to scroll or the allocation fails.
 * Side effects: allocates the table from the tracked arena (arena_allocate_tracked), host-sized; records
 *   the runs (texcoord_record_ninja_tree).
 * Confirmed: read from code; its role in the texture-scroll slots is from
 *   the development notes (PR #46).
 */
void *texcoord_table_build(void *object_tree) {
    s32 count;
    s32 size;
    TexcoordTableBuildNode *result;
    void *cursor;
    void *end;

    size = 0;
    count = 0;
    texcoord_count_ninja_tree(object_tree, &count, &size);
    if (count == 0 || size == 0) {
        return 0;
    }

    result = arena_allocate_tracked((s32)(sizeof(TexcoordTableBuildNode) + count * sizeof(OffsetRecord) + size * sizeof(s16)));
    if (result != 0) {
        cursor = (unsigned char *)result + sizeof(TexcoordTableBuildNode);
        end = (unsigned char *)cursor + count * sizeof(OffsetRecord);
        result->count = count;
        result->cursor = cursor;
        result->owner = object_tree;
        texcoord_record_ninja_tree(object_tree, &cursor, &end);
    }

    return result;
}

/* --- 0x801E8580: reset and free a texture coordinate table --- */

void texcoord_table_free(void* handle) {
    texcoord_table_apply(handle, 0, 0);
    arena_free_list0_clone(handle);
}

/* --- 0x801E85BC: apply a texture coordinate table --- */

/*
 * Departure from the decomp: the texture units of strips 0x41/0x42 stay big-endian in the
 * polygon list (GX reads them as an array, model_data.h), and the table's runs hold
 * them copied as they are (ninja_tree_record_uvs, texcoord_record_ninja_tree), so each copy is loaded
 * big-endian, offset, and stored big-endian into the strip. The table is the host
 * object model_uv_table_build or texcoord_table_build builds ({count; records; owner}, records {count;
 * polygon list; run} with host pointers), which the decomp's structs already
 * describe; each run's strip offsets and the polygon list units it walks (opcode,
 * strip header, strip counts) are host order.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For every record, sets each vertex's two texture units to the run's pair plus x
 * and y, flushes the polygon list up to the last vertex touched (fn_80232E94), and
 * ends with fn_80231A18.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A texture unit of the polygon list (or its copy in the table) is big-endian. */

/*
 * texcoord_table_apply: writes a texture coordinate table's units, offset by (x, y), into its polygon
 * lists.
 *
 * Game: scrolls a model's texture; the field teardown resets the scroll through it (texcoord_table_free
 *   with 0, 0).
 * In: object, the table ({count; records; owner}); x_wide, y_wide (narrowed) offsets.
 * Out: nothing.
 * Side effects: writes big-endian texture units into the polygon lists' strips and flushes
 *   them (fn_80232E94, fn_80231A18).
 * Confirmed: ASan stopped here (use-after-poison) at the teardown after the crystal vision,
 *   frame ~30954 of opening-pirate-isle.txt: the table's polygon list was in a model file
 *   already freed (the development notes, PR #46). Retail writes
 *   into the freed file harmlessly.
 *   Leaving Pirate Isle after Valua (Endymion's pad16, 2026-10-11, teardown at frame
 *   ~45215), a strip's opcode read as an end marker, so ninja_chunk_length_words gave 0x80000000. The
 *   next write landed exactly 4 GB below the polygon list (0x70885af016 against data
 *   0x71885aeffc + 0x1A) and faulted. PowerPC's 32-bit add makes that step 0 bytes, so
 *   the step is now applied in 32 bits; the replay then reaches the world map.
 */
void texcoord_table_apply(TexcoordList *object, int x_wide, int y_wide) {
    s16 x = (s16)x_wide; s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 block_count;
    s32 record_count;
    s32 step;
    s16 *record;
    s16 *offsets;
    s16 *data;
    s32 outer_count;
    s32 remaining;
    TexcoordEntry *entry;

    outer_count = object->count;
    entry = object->entries;
    do {
        remaining = entry->count - 1;
        data = entry->data;
        offsets = entry->offsets;
        if (skies_scene_live != 0) {
            skies_scene_edit_strips(data); /* port: perhaps not drawn yet (decision 0054) */
        }
        do {
            record = data + *offsets;
            remaining--;
            offsets++;
            step = ninja_chunk_length_words(record[0] & 0xFF);
            block_count = record[2] & ~0xC000;
            record += 3;
            do {
                record_count = *record++;
                if ((s16)record_count < 0) {
                    record_count = -record_count;
                }
                remaining -= record_count * 2;
                do {
                    StoreUnit(&record[1], LoadUnit(offsets) + x);
                    record_count--;
                    offsets++;
                    StoreUnit(&record[2], LoadUnit(offsets) + y);
                    offsets++;
                    /* skies: the step is in halfwords, and ninja_chunk_length_words gives 0x80000000
                       (0x80000001) for an end or unknown opcode. PowerPC adds step * 2
                       bytes in 32 bits, so those advance 0 (2) bytes; a 64-bit host would
                       jump 4 GB. Advance as the console does. */
                    record = (s16 *)((char *)record + (s32)((unsigned int)step << 1));
                } while (record_count > 0);
                block_count--;
            } while (block_count > 0);
        } while (remaining > 0);
        entry++;
        fn_80232E94(data, (char *)record - (char *)data);
        outer_count--;
    } while (outer_count > 0);
    fn_80231A18();
}

/* --- 0x801E86A0: clear texture flags 0x3000 through a Ninja object tree --- */

#define NODE_LINKS(node) \
    ((TexcoordClearNinjaTreeFlagsLinks *)((u8 *)(node) + 0x2C))

/*
 * Departure from the decomp: the objects and models are model file data at their retail layout,
 * so the model word (+0x04), the model's polygon list word (+0x04) and the child and
 * sibling links (+0x2C, +0x30) hold guest addresses (the POF0 relocation model_chunk_apply_pof0
 * stores them so), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For each object with a model and without flag 8, clears bits 0x3000 of every
 * texture chunk (type 8) in its polygon list (ninja_find_first_chunk, ninja_find_chunk_after_first); descends to
 * children unless flag 0x10 and walks siblings, two levels unrolled as retail does.
 */

void texcoord_clear_ninja_tree_flags(TexcoordClearNinjaTreeFlagsNode *input) {
    TexcoordClearNinjaTreeFlagsNode *node = input;
    s16 *cursor;
    TexcoordClearNinjaTreeFlagsNode *node1;

    if (node->stream != 0 && (node->flags & 0x8U) == 0) {
        cursor = ninja_find_first_chunk(HOST(((TexcoordClearNinjaTreeFlagsStream *)HOST(node->stream))->records), 8);
        while (cursor != 0) {
            *cursor &= ~0x3000;
            cursor = ninja_find_chunk_after_first(cursor, 8);
        }
    }

    node1 = (TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node)->child);
    if (node1 != 0 && (node->flags & 0x10U) == 0) {
        TexcoordClearNinjaTreeFlagsNode *node2;
        TexcoordClearNinjaTreeFlagsNode *node3;

        if (node1->stream != 0 && (node1->flags & 0x8U) == 0) {
            cursor = ninja_find_first_chunk(HOST(((TexcoordClearNinjaTreeFlagsStream *)HOST(node1->stream))->records), 8);
            while (cursor != 0) {
                *cursor &= ~0x3000;
                cursor = ninja_find_chunk_after_first(cursor, 8);
            }
        }

        node2 = (TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node1)->child);
        if (node2 != 0 && (node1->flags & 0x10U) == 0) {
            if (node2->stream != 0 &&
                (node2->flags & 0x8U) == 0) {
                cursor = ninja_find_first_chunk(HOST(((TexcoordClearNinjaTreeFlagsStream *)HOST(node2->stream))->records), 8);
                while (cursor != 0) {
                    *cursor &= ~0x3000;
                    cursor = ninja_find_chunk_after_first(cursor, 8);
                }
            }

            if (NODE_LINKS(node2)->child != 0 &&
                (node2->flags & 0x10U) == 0) {
                texcoord_clear_ninja_tree_flags((TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node2)->child));
            }

            if (NODE_LINKS(node2)->next != 0) {
                texcoord_clear_ninja_tree_flags((TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node2)->next));
            }
        }

        node3 = (TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node1)->next);
        if (node3 != 0) {
            if (node3->stream != 0 &&
                (node3->flags & 0x8U) == 0) {
                cursor = ninja_find_first_chunk(HOST(((TexcoordClearNinjaTreeFlagsStream *)HOST(node3->stream))->records), 8);
                while (cursor != 0) {
                    *cursor &= ~0x3000;
                    cursor = ninja_find_chunk_after_first(cursor, 8);
                }
            }

            if (NODE_LINKS(node3)->child != 0 &&
                (node3->flags & 0x10U) == 0) {
                texcoord_clear_ninja_tree_flags((TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node3)->child));
            }

            if (NODE_LINKS(node3)->next != 0) {
                texcoord_clear_ninja_tree_flags((TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node3)->next));
            }
        }
    }

    node1 = (TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node)->next);
    if (node1 != 0) {
        TexcoordClearNinjaTreeFlagsNode *node2;
        TexcoordClearNinjaTreeFlagsNode *node3;

        if (node1->stream != 0 && (node1->flags & 0x8U) == 0) {
            cursor = ninja_find_first_chunk(HOST(((TexcoordClearNinjaTreeFlagsStream *)HOST(node1->stream))->records), 8);
            while (cursor != 0) {
                *cursor &= ~0x3000;
                cursor = ninja_find_chunk_after_first(cursor, 8);
            }
        }

        node2 = (TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node1)->child);
        if (node2 != 0 && (node1->flags & 0x10U) == 0) {
            if (node2->stream != 0 &&
                (node2->flags & 0x8U) == 0) {
                cursor = ninja_find_first_chunk(HOST(((TexcoordClearNinjaTreeFlagsStream *)HOST(node2->stream))->records), 8);
                while (cursor != 0) {
                    *cursor &= ~0x3000;
                    cursor = ninja_find_chunk_after_first(cursor, 8);
                }
            }

            if (NODE_LINKS(node2)->child != 0 &&
                (node2->flags & 0x10U) == 0) {
                texcoord_clear_ninja_tree_flags((TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node2)->child));
            }

            if (NODE_LINKS(node2)->next != 0) {
                texcoord_clear_ninja_tree_flags((TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node2)->next));
            }
        }

        node3 = (TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node1)->next);
        if (node3 != 0) {
            if (node3->stream != 0 &&
                (node3->flags & 0x8U) == 0) {
                cursor = ninja_find_first_chunk(HOST(((TexcoordClearNinjaTreeFlagsStream *)HOST(node3->stream))->records), 8);
                while (cursor != 0) {
                    *cursor &= ~0x3000;
                    cursor = ninja_find_chunk_after_first(cursor, 8);
                }
            }

            if (NODE_LINKS(node3)->child != 0 &&
                (node3->flags & 0x10U) == 0) {
                texcoord_clear_ninja_tree_flags((TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node3)->child));
            }

            if (NODE_LINKS(node3)->next != 0) {
                texcoord_clear_ninja_tree_flags((TexcoordClearNinjaTreeFlagsNode *)HOST(NODE_LINKS(node3)->next));
            }
        }
    }
}

/* --- 0x801E89D0: translate the texture coordinates of a Ninja object tree --- */

#define SEQUENCE_DATA(object) \
    ((s16 *)HOST(((TexcoordModel *)HOST((object)->sequence_04))->data_04))

/*
 * Departure from the decomp: the Ninja objects and models are model file data at their
 * retail layout, so the model word (+0x04), the model's polygon list word (+0x04)
 * and the child and sibling links (+0x2C, +0x30) hold guest addresses (the POF0
 * relocation model_chunk_apply_pof0 stores them so), read through HOST(). The two texture
 * units of each strip vertex stay big-endian in the polygon list (GX reads them as
 * an array, model_data.h), so each is loaded and stored big-endian around the same
 * s16 arithmetic, overflow test and +-0x4000 correction; the opcodes, lengths,
 * strip headers and strip counts it walks are host order.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For each object with a model (and polygon list) and without flag 8, adds x and y
 * to the two texture units of every vertex of the textured strips (ops 0x41..0x48
 * but 0x43 and 0x46), keeping the last value of each axis at or past +-0x4000; when
 * either overflowed, a second pass shifts that axis by 0x4000 (value below 0x4000)
 * or -0x4000. Stores the list range (fn_80232EF0) after each pass, then descends
 * unless flag 0x10 and walks the siblings.
 */

/* The object's polygon list, through its model word. */

/* A texture unit of the polygon list is big-endian (GX reads it as an array). */

void texcoord_translate_ninja_tree(TexcoordNode *object, s32 x, s32 y) {
    s32 opcode;
    s16 *cursor;
    s16 overflowX, overflowY;

    if (object->sequence_04 != 0 && (object->flags_00 & 8) == 0 &&
        ((TexcoordModel *)HOST(object->sequence_04))->data_04 != 0) {
        cursor = SEQUENCE_DATA(object);
        overflowY = 0;
        overflowX = 0;
        do {
            s32 step, payloadCount;

            opcode = *cursor & 0xFF;
            cursor++;
            step = ninja_chunk_length_words(opcode);
            if (step >= 0) {
                payloadCount = *cursor;
                cursor++;
            } else {
                payloadCount = step & 0xFFFF;
            }

            if (step > 0 && opcode != 0x46) {
                if (opcode < 0x46) {
                    if (opcode == 0x43) {
                        goto skip_translate;
                    }
                    if (opcode >= 0x43) {
                        goto translate;
                    }
                    if (opcode >= 0x41) {
                        goto translate;
                    }
                    goto skip_translate;
                } else if (opcode >= 0x49) {
                    goto skip_translate;
                }

            translate:
                {
                    s32 stride;
                    s32 blocks, count;
                    s16 *record;

                    blocks = *cursor & ~0xC000;
                    stride = (step - 1) * 2;
                    record = cursor + 1;
                    do {
                        count = *record;
                        if (count >= 0) {
                        } else {
                            count = -count;
                        }
                        record += 2;
                        do {
                            StoreUnit(record, LoadUnit(record) + x);
                            if (LoadUnit(record) <= -0x4000 || LoadUnit(record) >= 0x4000) {
                                overflowX = LoadUnit(record);
                            }
                            record++;
                            StoreUnit(record, LoadUnit(record) + y);
                            if (LoadUnit(record) <= -0x4000 || LoadUnit(record) >= 0x4000) {
                                overflowY = LoadUnit(record);
                            }
                            count--;
                            record = (s16 *)((char *)record + stride);
                        } while (count > 0);
                        blocks--;
                        record--;
                    } while (blocks > 0);
                }
            }

        skip_translate:
            cursor += payloadCount;
        } while (opcode != 0xFF);

        fn_80232EF0(SEQUENCE_DATA(object),
                    (char *)cursor - (char *)SEQUENCE_DATA(object));

        if (overflowX != 0 || overflowY != 0) {
            cursor = SEQUENCE_DATA(object);
            if (overflowX != 0) {
                overflowX = overflowX < 0x4000 ? 0x4000 : -0x4000;
            }
            if (overflowY != 0) {
                overflowY = overflowY < 0x4000 ? 0x4000 : -0x4000;
            }
            do {
                s32 step, payloadCount;

                opcode = *cursor & 0xFF;
                cursor++;
                step = ninja_chunk_length_words(opcode);
                if (step >= 0) {
                    payloadCount = *cursor;
                    cursor++;
                } else {
                    payloadCount = step & 0xFFFF;
                }

                if (step > 0 && opcode != 0x46) {
                    if (opcode < 0x46) {
                        if (opcode == 0x43) {
                            goto skip_correct;
                        }
                        if (opcode >= 0x43) {
                            goto correct;
                        }
                        if (opcode >= 0x41) {
                            goto correct;
                        }
                        goto skip_correct;
                    } else if (opcode >= 0x49) {
                        goto skip_correct;
                    }

                correct:
                    {
                        s32 stride;
                        s32 blocks;
                        s16 *record;
                        s32 count;

                        blocks = *cursor & ~0xC000;
                        stride = (step - 1) * 2;
                        record = cursor + 1;
                        do {
                            count = *record;
                            if (count >= 0) {
                            } else {
                                count = -count;
                            }
                            record += 2;
                            do {
                                StoreUnit(record, LoadUnit(record) + overflowX);
                                record++;
                                StoreUnit(record, LoadUnit(record) + overflowY);
                                count--;
                                record = (s16 *)((char *)record + stride);
                            } while (count > 0);
                            blocks--;
                            record--;
                        } while (blocks > 0);
                    }
                }

            skip_correct:
                cursor += payloadCount;
            } while (opcode != 0xFF);
        }

        fn_80232EF0(SEQUENCE_DATA(object),
                    (char *)cursor - (char *)SEQUENCE_DATA(object));
    }

    if (object->child_2c != 0 && (object->flags_00 & 0x10) == 0) {
        texcoord_translate_ninja_tree((TexcoordNode *)HOST(object->child_2c), x, y);
    }
    if (object->child_30 != 0) {
        texcoord_translate_ninja_tree((TexcoordNode *)HOST(object->child_30), x, y);
    }
}
