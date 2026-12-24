/*
 * fish_point: the fish-point texture cache and a model's texture coordinate tables.
 */

#include "guest.h"
#include "field_actor.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef signed int s32;
typedef float f32;
typedef signed short s16;

typedef struct AmbientLevelsSixSourcesFlags {
    u8 pad_00[0x88];
    u32 flags_88;
} AmbientLevelsSixSourcesFlags;

typedef struct NinjaTreeCountUvsSequence {
    u32 value_00;
    GuestPtr data_04;
} NinjaTreeCountUvsSequence;

typedef struct NinjaTreeCountUvsObject {
    u32 flags_00;
    GuestPtr sequence_04;
    char pad_08[0x24];
    GuestPtr child_2c;
    GuestPtr child_30;
} NinjaTreeCountUvsObject;

typedef struct Record { s32 count; s16 *source; s16 *offsets; } Record;

typedef struct ModelUvTableBuildBlock {
    s32 recordCount;
    void *records;
    void *owner;
} ModelUvTableBuildBlock;

typedef struct EffectChunkSelectTable {
    int count;
    GuestPtr items[];
} EffectChunkSelectTable;

typedef struct EffectChunkSelectContext {
    char pad0[0x1C];
    GuestPtr table;
} EffectChunkSelectContext;

_Static_assert(sizeof(NinjaTreeCountUvsObject) == 0x34, "a Ninja object keeps its retail 0x34 bytes");

extern f32 ambient_source_tables[];
extern s32 fish_point_popup_timers[6];
extern s32 fish_point_popup_counts[];
extern u32 fish_point_popup_textures[6];
extern s32 fish_point_popup_states[];
extern AmbientLevelsSixSourcesFlags event_flag_bits;
extern FieldActor *player_actor;

extern s32 table_find_fixed_width(void *table, void *key, s32 count, s32 width);
extern void number_popup_draw(u32 texture, s32 size, s32 count, s32 alpha, f32 x, f32 width, f32 height);
extern s32 ninja_chunk_length_words(s32 code);
extern void debug_print_compiled_out(char *format, ...);
extern void *arena_allocate_tracked(s32 size);
extern void texcoord_translate_tree(void* object, int first, int second, void* context);
extern u32 music_field_song_handle(void);
extern void fn_8026DD4C(u32 handle, int track, s32 mode, s32 value);

void ambient_levels_six_sources(void);
void ambient_levels_three_sources(void);
void fish_point_popups_draw(void);
void fish_point_popup_register(u32 texture);
void texcoord_translate_tree_forward(void* object, int first_wide, int second_wide, void* context);
void ninja_tree_count_uvs(NinjaTreeCountUvsObject *object, s32 *recordCount, s32 *offsetCount);
void ninja_tree_record_uvs(NinjaTreeCountUvsObject *object, Record **records, s16 **offsets);
ModelUvTableBuildBlock *model_uv_table_build(void *owner);
void effect_chunk_select(FieldActor *owner, int index);

/* --- 0x8009CBBC: ambient levels from six positional sound sources --- */

static f32 ambient_six_full_volume_z[6] = { 886.0f, 1000.0f, 1674.0f, 1660.0f, 1551.0f, 948.0f };

static f32 ambient_six_full_volume_x[6] = { 1433.0f, 1000.0f, 867.0f, 1002.0f, 1131.0f, 1736.0f };

static f32 ambient_six_silent_range_z[6] = { 1330.0f, 1500.0f, 2511.0f, 2490.0f, 2327.0f, 1422.0f };

static f32 ambient_six_silent_range_x[6] = { 2150.0f, 1500.0f, 1300.0f, 1503.0f, 1697.0f, 2605.0f };

static f32 ambient_six_source_z[6] = { -4800.0f, 600.0f, 4094.0f, 1007.0f, 2322.0f, 5489.0f };

static f32 ambient_six_source_x[6] = { 2840.0f, 1800.0f, -6766.0f, 5981.0f, -2596.0f, -89.0f };

static inline void ambient_levels_six_sources_body(void)
{
    s32 i;
    u32 handle;
    f32 *far_z;
    f32 *far_x;
    f32 *near_z;
    f32 *near_x;
    f32 *z;
    f32 *x;
    f32 dx;
    f32 dz;
    f32 wrap;
    f32 volume;
    f32 ratio_z;
    f32 one;
    f32 scale;
    f32 zero;
    f32 wrap_x;
    f32 wrap_z;

    handle = music_field_song_handle();
    if (handle == 0xFFFFFFFF) {
        return;
    }
    if (event_flag_bits.flags_88 & 0x40000) {
        return;
    }
    zero = 0.0f;
    wrap_x = 16800.0f;
    wrap_z = 14400.0f;
    scale = 127.0f;
    x = ambient_six_source_x;
    z = ambient_six_source_z;
    near_x = ambient_six_silent_range_x;
    near_z = ambient_six_silent_range_z;
    far_x = ambient_six_full_volume_x;
    far_z = ambient_six_full_volume_z;
    for (i = 0; i < 6; i++, x++, z++, near_x++, near_z++, far_x++, far_z++) {
        dx = player_actor->position.x - *x;
        if (dx < zero) {
            dx = -dx;
        }
        dz = player_actor->position.z - *z;
        if (dz < zero) {
            dz = -dz;
        }
        wrap = wrap_x - dx;
        dx = dx < wrap ? dx : wrap;
        wrap = wrap_z - dz;
        dz = dz < wrap ? dz : wrap;
        if (dx > *near_x || dz > *near_z) {
            volume = 0.0f;
        } else if (dx < *far_x) {
            if (dz < *far_z) {
                volume = 1.0f;
            } else {
                volume = 1.0f - (dz - *far_z) / *far_z;
            }
        } else if (dz < *far_z) {
            volume = 1.0f - (dx - *far_x) / *far_x;
        } else {
            dx -= *far_x;
            one = 1.0f;
            dx /= *far_x;
            ratio_z = (dz - *far_z) / *far_z;
            if (dx > ratio_z) {
                ratio_z = dx;
            }
            volume = one - ratio_z;
        }
        fn_8026DD4C(handle, (u8)(i + 10), 7, (s32)(scale * volume));
    }
}

void ambient_levels_six_sources(void)
{
    ambient_levels_six_sources_body();
}

/* --- 0x8009CDB8: ambient levels from three positional sound sources --- */

static f32 lbl_802E0E60[36] = {
    2840.0f, 1800.0f, -6766.0f, 5981.0f, -2596.0f, -89.0f,
    -4800.0f, 600.0f, 4094.0f, 1007.0f, 2322.0f, 5489.0f,
    2150.0f, 1500.0f, 1300.0f, 1503.0f, 1697.0f, 2605.0f,
    1330.0f, 1500.0f, 2511.0f, 2490.0f, 2327.0f, 1422.0f,
    1433.0f, 1000.0f, 867.0f, 1002.0f, 1131.0f, 1736.0f,
    886.0f, 1000.0f, 1674.0f, 1660.0f, 1551.0f, 948.0f,
};

static f32 ambient_three_full_volume_z[3] = { 1660.0f, 1551.0f, 948.0f };

static f32 ambient_three_full_volume_x[3] = { 1002.0f, 1131.0f, 1736.0f };

static f32 ambient_three_silent_range_z[3] = { 2490.0f, 2327.0f, 1422.0f };

static f32 ambient_three_silent_range_x[3] = { 1503.0f, 1697.0f, 2605.0f };

static f32 ambient_three_source_z[3] = { 1007.0f, 2322.0f, 5489.0f };

static inline void ambient_levels_three_sources_body(void)
{
    s32 i;
    u32 handle;
    f32 *far_z;
    f32 *far_x;
    f32 *near_z;
    f32 *near_x;
    f32 *z;
    f32 *x;
    f32 dx;
    f32 dz;
    f32 wrap;
    f32 volume;
    f32 ratio_z;
    s32 level;
    f32 one;
    f32 scale;
    f32 zero;
    f32 wrap_x;
    f32 wrap_z;

    handle = music_field_song_handle();
    if (handle == 0xFFFFFFFF) {
        return;
    }
    if (event_flag_bits.flags_88 & 0x40000) {
        return;
    }
    zero = 0.0f;
    wrap_x = 16800.0f;
    wrap_z = 14400.0f;
    scale = 127.0f;
    x = ambient_source_tables;
    z = ambient_three_source_z;
    near_x = ambient_three_silent_range_x;
    near_z = ambient_three_silent_range_z;
    far_x = ambient_three_full_volume_x;
    far_z = ambient_three_full_volume_z;
    for (i = 0; i < 3; i++, x++, z++, near_x++, near_z++, far_x++, far_z++) {
        dx = player_actor->position.x - *x;
        if (dx < zero) {
            dx = -dx;
        }
        dz = player_actor->position.z - *z;
        if (dz < zero) {
            dz = -dz;
        }
        wrap = wrap_x - dx;
        dx = dx < wrap ? dx : wrap;
        wrap = wrap_z - dz;
        dz = dz < wrap ? dz : wrap;
        if (dx > *near_x || dz > *near_z) {
            volume = 0.0f;
        } else if (dx < *far_x) {
            if (dz < *far_z) {
                volume = 1.0f;
            } else {
                volume = 1.0f - (dz - *far_z) / *far_z;
            }
        } else if (dz < *far_z) {
            volume = 1.0f - (dx - *far_x) / *far_x;
        } else {
            dx -= *far_x;
            one = 1.0f;
            dx /= *far_x;
            ratio_z = (dz - *far_z) / *far_z;
            if (dx > ratio_z) {
                ratio_z = dx;
            }
            volume = one - ratio_z;
        }
        level = (s32)(scale * volume);
        fn_8026DD4C(handle, (u8)(i + 12), 7, level);
        if (i == 2) {
            fn_8026DD4C(handle, (u8)(i + 15), 7, level);
        }
    }
}

void ambient_levels_three_sources(void)
{
    ambient_levels_three_sources_body();
}

/* --- 0x8009CFD8: animate the fish point popups --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Fish-point texture cache (owned by the fish_point_popup_register unit): timers, reference
 * counts, textures and animation states, translation-unit-local in retail. */

/* Matching-only emission-order aid: the unit's earlier functions touch the
 * tables in address order; the selector drops this text. */
void *fish_point_popups_draw_table(s32 which)
{
    switch (which) {
    case 0:
        return fish_point_popup_timers;
    case 1:
        return fish_point_popup_counts;
    case 2:
        return fish_point_popup_textures;
    default:
        return fish_point_popup_states;
    }
}

/*
 * fish_point_popups_draw: animate the fish point popups.
 *
 * Game: for each of six slots with time left: three frames growing in, then held with its count,
 *   fading and stretching away over the last frames.
 * In: none.
 * Out: none.
 * Side effects: draws; writes the slots.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fish_point_popups_draw(void)
{
    s32 *timer = fish_point_popup_timers;
    s32 *state = fish_point_popup_states;
    s32 *count = fish_point_popup_counts;
    u32 *texture = fish_point_popup_textures;
    s32 i;
    s32 x = 0x104;
    f32 width;
    f32 height;
    s32 size;
    s32 alpha;

    for (i = 0; i < 6; i++, x -= 0x23, timer++, state++, count++, texture++) {
        if (*timer > 0) {
            switch (*state) {
            case 0:
            case 1:
            case 2:
                width = 0.5f * (f32)(*state + 1);
                height = width;
                number_popup_draw(*texture, (*state + 1) * 0x32, *count, 0xFF, (f32)x, width, height);
                (*state)++;
                break;
            case 3:
                if (*timer > 0x2D) {
                    alpha = (*timer - 0x2D) * 0x32;
                } else {
                    alpha = 0;
                }
                if (*timer >= 5) {
                    size = 0xFF;
                    width = 1.5f;
                    height = 0.022222223f * (f32)(*timer - 5) + width;
                } else {
                    size = *timer * 0x32;
                    height = 0.3f * (f32)*timer;
                    width = height;
                }
                number_popup_draw(*texture, size, *count, alpha, (f32)x, width, height);
                (*timer)--;
                if (*timer == 0) {
                    *state = 0;
                }
                break;
            }
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8009D190: show or refresh a fish point popup --- */

/* Fish-point texture cache: six slots of timer, reference count and texture,
 * translation-unit-local in retail (one section base). */

/* Matching-only emission-order aid: the unit's earlier functions touch the
 * timers and counts before the textures; the selector drops this text. */
s32 *fish_point_popup_register_table(s32 which)
{
    return which == 0 ? fish_point_popup_timers : fish_point_popup_counts;
}

/*
 * fish_point_popup_register: show or refresh a fish point popup.
 *
 * Game: finds the texture among the six slots or takes a free one ("Fish Point Texture Error" when
 *   none), counts the catch and restarts the slot's 50 frames.
 * In: the texture id.
 * Out: none.
 * Side effects: writes the slots.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fish_point_popup_register(u32 texture)
{
    s32 slot;
    u32 empty;
    u32 key;

    key = texture;
    slot = table_find_fixed_width(fish_point_popup_textures, &key, 6, 4);
    if (slot == -1 || fish_point_popup_timers[slot] == 0) {
        empty = 0;
        slot = table_find_fixed_width(fish_point_popup_timers, &empty, 6, 4);
        if (slot == -1) {
            debug_print_compiled_out("Fish Point Texture Error");
        }
        fish_point_popup_textures[slot] = key;
        fish_point_popup_counts[slot] = 1;
    } else {
        fish_point_popup_counts[slot]++;
    }
    fish_point_popup_timers[slot] = 0x32;
}

/* --- 0x8009D274: forward to texcoord_translate_tree --- */

/* Forwards to texcoord_translate_tree. The fourth argument is used as an integer mode
 * (0 clears `second`, 1 clears `first`) by the callee and all callers. */
/*
 * texcoord_translate_tree_forward: forward to texcoord_translate_tree.
 *
 * Game: passes the object, two 16-bit amounts and the mode on.
 * In: object, first, second, mode.
 * Out: none.
 * Side effects: as texcoord_translate_tree.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void texcoord_translate_tree_forward(void* object, int first_wide, int second_wide, void* context) { short first = (short)first_wide; short second = (short)second_wide; /* skies: narrowed on entry, as on PowerPC */
    texcoord_translate_tree(object, first, second, context);
}

/* --- 0x8009D294: count the texture coordinates of a Ninja object tree --- */

/*
 * Departure from the decomp: the Ninja objects and models are model
 * file data at their retail layout, so the model word (+0x04), the model's polygon
 * list word (+0x04) and the child and sibling links (+0x2C, +0x30) hold guest
 * addresses (the POF0 relocation model_chunk_apply_pof0 stores them so), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Walks each object with a model (and without flag 8), counting the textured strips
 * (ops 0x41, 0x42, 0x44, 0x45, 0x47, 0x48) and two units per vertex of them; an object
 * with any adds a record and its count plus one. Descends unless flag 0x10, then
 * walks the siblings.
 */

void ninja_tree_count_uvs(NinjaTreeCountUvsObject *object, s32 *recordCount, s32 *offsetCount) {
    s32 opcode;
    s32 totalOffsets;
    s16 *cursor;

    if (object->sequence_04 != 0 && (object->flags_00 & 8) == 0 &&
        ((NinjaTreeCountUvsSequence *)HOST(object->sequence_04))->data_04 != 0) {
        s32 payloadCount;
        s32 step;

        cursor = (s16 *)HOST(((NinjaTreeCountUvsSequence *)HOST(object->sequence_04))->data_04);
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
        ninja_tree_count_uvs((NinjaTreeCountUvsObject *)HOST(object->child_2c), recordCount, offsetCount);
    }
    if (object->child_30 != 0) {
        ninja_tree_count_uvs((NinjaTreeCountUvsObject *)HOST(object->child_30), recordCount, offsetCount);
    }
}

/* --- 0x8009D400: record the texture coordinates of a Ninja object tree --- */

/*
 * Departure from the decomp: the Ninja objects and models are model
 * file data at their retail layout, so the model word (+0x04), the model's polygon
 * list word (+0x04) and the child and sibling links (+0x2C, +0x30) hold guest
 * addresses (the POF0 relocation model_chunk_apply_pof0 stores them so), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For each object ninja_tree_count_uvs counted, writes each strip's offset in the polygon
 * list followed by its vertices' two texture units, ends the run with -1 and fills
 * one record {count, polygon list, run}; descends unless flag 0x10, then walks the
 * siblings.
 */

void ninja_tree_record_uvs(NinjaTreeCountUvsObject *object, Record **records, s16 **offsets) {
    s32 opcode;
    s32 blockCount;
    s32 stride;
    s16 *block;
    s32 totalOffsets;
    s16 *cursor, *start, *write;

    if (object->sequence_04 != 0 && (object->flags_00 & 8) == 0 &&
        ((NinjaTreeCountUvsSequence *)HOST(object->sequence_04))->data_04 != 0) {
        s32 payloadCount;
        s32 step;

        start = (s16 *)HOST(((NinjaTreeCountUvsSequence *)HOST(object->sequence_04))->data_04);
        write = *offsets;
        cursor = start;
        totalOffsets = 0;
        do {
            s16 *command = cursor;
            opcode = *cursor & 0xFF;
            cursor++;
            step = ninja_chunk_length_words(opcode);
            if (step >= 0) {
                blockCount = *cursor;
                cursor++;
            } else {
                blockCount = step & 0xFFFF;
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
                    stride = step * 2;
                    block = cursor + 1;
                    *write = (u32)((char *)command - (char *)start) >> 1;
                    totalOffsets++;
                    write++;
                    payloadCount = *cursor & ~0xC000;
                    do {
                        s32 count = *block++;

                        if (count >= 0) {
                        } else {
                            count = -count;
                        }
                        totalOffsets += count * 2;
                        do {
                            write[0] = block[1];
                            write[1] = block[2];
                            write += 2;
                            block = (s16 *)((char *)block + stride);
                            count--;
                        } while (count > 0);
                        payloadCount--;
                    } while (payloadCount > 0);
                }
            }

        skip_handler:
            cursor += blockCount;
        } while (opcode != 0xFF);

        if (totalOffsets != 0) {
            *write = -1;
            (*records)->count = totalOffsets + 1;
            (*records)->source = start;
            (*records)->offsets = *offsets;
            *offsets = write + 1;
            (*records)++;
        }
    }

    if (object->child_2c != 0 && (object->flags_00 & 0x10) == 0) {
        ninja_tree_record_uvs((NinjaTreeCountUvsObject *)HOST(object->child_2c), records, offsets);
    }
    if (object->child_30 != 0) {
        ninja_tree_record_uvs((NinjaTreeCountUvsObject *)HOST(object->child_30), records, offsets);
    }
}

/* --- 0x8009D5BC: build a model's texture coordinate table --- */

/*
 * Departure from the decomp: the table is a host object, which its writer ninja_tree_record_uvs and its readers
 * (texcoord_scroll_v_tree, texcoord_scroll_u_tree, texcoord_record_ninja_tree, texcoord_table_apply) all describe with host
 * pointers: a header {count; records; owner} and 12-byte retail records {count;
 * polygon list; run}, each pointer 8 bytes on the host. Retail allocates
 * 12 + 12 * records + 2 * units bytes, which the host layout outgrows, so the block
 * is sized from the host structs; the runs of s16 units follow the records as in
 * retail.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Counts the records and units of the owner's object tree (ninja_tree_count_uvs); with
 * neither returns 0. Otherwise allocates the table (arena_allocate_tracked), fills its header
 * and records the runs (ninja_tree_record_uvs). Returns the table, or 0 when the allocation
 * fails.
 */

ModelUvTableBuildBlock *model_uv_table_build(void *owner) {
    s32 recordCount;
    s32 offsetCount;
    ModelUvTableBuildBlock *block;
    void *writeStart;
    void *writeEnd;

    offsetCount = 0;
    recordCount = 0;
    ninja_tree_count_uvs(owner, &recordCount, &offsetCount);
    if (recordCount == 0 || offsetCount == 0) {
        return 0;
    }
    block = arena_allocate_tracked((s32)(sizeof(ModelUvTableBuildBlock) + recordCount * sizeof(Record) +
                              offsetCount * sizeof(s16)));
    if (block != 0) {
        writeStart = block + 1;
        writeEnd = (u8 *)writeStart + recordCount * sizeof(Record);
        block->recordCount = recordCount;
        block->records = writeStart;
        block->owner = owner;
        ninja_tree_record_uvs(owner, &writeStart, &writeEnd);
    }
    return block;
}

/* --- 0x8009D67C: select an entry of the context's chunk list --- */

/*
 * Departure from the decomp: the owner (a 0x270-byte actor payload) keeps its retail layout, so its
 * context record (+0x1C8, the field record's shape) and its current resource (+0xEC)
 * slots hold guest addresses (guest.h); so do the record's +0x1C chunk list and its
 * items (model_data.h), which are copied as they are.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Publishes entry `index` of the owner's context table (+0x1C8 -> +0x1C, {count,
 * items[]}) at owner +0xEC, or 0 when out of range or empty.
 */

/* Publishes entry `index` of the owner's context table (+0x1C8 -> +0x1C,
 * {count, items[]}) at owner +0xEC, or null when out of range or empty. */
void effect_chunk_select(FieldActor *owner, int index) {
    EffectChunkSelectTable *table = (EffectChunkSelectTable *)HOST(((EffectChunkSelectContext *)HOST(owner->input))->table);
    GuestPtr selected;

    if (table->count > index) {
        selected = table->items[index];
    } else {
        selected = 0;
    }

    if (selected != 0) {
        owner->secondary_EC = selected;
        return;
    }

    owner->secondary_EC = 0;
}
