/*
 * motion_keys: the motion sampler, a Ninja motion read a node at a time.
 *
 * motion_sampler_select selects a motion and a frame (the state motion_sampler_state,
 * motion_state.h); then for each node of the model, in order, the drawer reads the
 * node's position, rotation and scale channels (motion_sampler_position_channel, motion_sampler_rotation_channel,
 * motion_sampler_scale_channel) and steps to the next node (motion_sampler_next_node). Keys are interpolated
 * linearly (motion_keys_linear_s32, motion_keys_linear_f32) or by a Catmull-Rom spline (motion_keys_spline_s32,
 * motion_keys_spline_f32). The actor model's tracks in model_anim.c are a retail copy of the
 * same sampler over another state.
 */

#include "motion_state.h"
#include "vec3f.h"

typedef unsigned int u32;

typedef signed int s32;
typedef float f32;
typedef unsigned short u16;

typedef struct AngleKey {
    u32 time;
    s32 x;
    s32 y;
    s32 z;
} AngleKey;

typedef union KeySpan {
    u32 word;
    f32 value;
} KeySpan;

typedef struct FloatKey {
    u32 time;
    f32 x;
    f32 y;
    f32 z;
} FloatKey;

typedef struct TrackEntry {
    u32 value;
    char pad_04[0xC];
} TrackEntry;

typedef void (*MotionSamplerScaleChannelCallback)(TrackEntry *table, u32 index,
                                   u32 count, Vec3f *out);

typedef void (*MotionSamplerRotationChannelCallback)(TrackEntry *table, u32 index,
                                   u32 count, void *out);

typedef struct MotionHeader {
    u32 tracks_00;
    u32 frame_count_04;
    u16 channel_mask_08;
    u16 flags_0A;
} MotionHeader;

extern MotionSamplerScaleChannelCallback motion_f32_interpolators[];
extern MotionSamplerRotationChannelCallback motion_s32_interpolators[2];
extern u16 motion_alternate_keys;
extern u16 motion_channel_mask;
extern u16 motion_cursor_kind;
extern u32 linear_f32_key_scale_a;
extern u32 linear_f32_key_scale_b;
extern u32 linear_s32_key_scale_a;
extern u32 linear_s32_key_scale_b;
extern u32 spline_f32_key_scale_a;
extern u32 spline_f32_key_scale_b;
extern u32 spline_s32_key_scale_a;
extern u32 spline_s32_key_scale_b;

extern u32 fn_8025A1A4(f32 value);
extern void render_matrix_multiply(int channel, void *callback_data);

void motion_keys_spline_s32(AngleKey *keys, u32 index, u32 count, s32 *out);
void motion_keys_spline_f32(FloatKey *keys, u32 index, u32 count, f32 *out);
void motion_keys_linear_s32(AngleKey *keys, u32 index, u32 count, s32 *out);
void motion_keys_linear_f32(FloatKey *keys, u32 index, u32 count, f32 *out);
void motion_sampler_next_node(void);
s32 motion_sampler_scale_channel(Vec3f *out, s32 callback_index);
s32 motion_sampler_rotation_channel(void *out, s32 callback_index);
s32 motion_sampler_position_channel(Vec3f *out, s32 callback_index);
void motion_sampler_select(MotionHeader *anim, f32 frame);

/* --- 0x80006618: interpolate s32 motion keys by a Catmull-Rom spline --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void motion_keys_spline_s32(AngleKey *keys, u32 index, u32 count, s32 *out) {
    AngleKey *current;
    AngleKey *next;
    AngleKey *previous;
    AngleKey *following;
    KeySpan scales[2];
    s32 delta;
    f32 t;
    f32 t2;
    f32 t3;
    f32 previous_weight;
    f32 current_weight;
    f32 next_weight;
    f32 following_weight;

    scales[0].word = spline_s32_key_scale_a;
    scales[1].word = spline_s32_key_scale_b;
    previous = &keys[(index + count - 1) % count];
    next = &keys[(index + 1) % count];
    current = &keys[index];
    following = &keys[(index + 2) % count];
    scales[1].value = (f32)(next->time - current->time);
    delta = next->time;
    delta -= current->time;
    t = (motion_sampler_state.frame_0C - (f32)current->time) / scales[delta > 0].value;
    t2 = t * t;
    t3 = t2 * t;
    previous_weight = 0.5f * ((-t3 + 2.0f * t2) - t);
    current_weight = 1.0f + (1.5f * t3 - 2.5f * t2);
    next_weight = 0.5f * t + (-1.5f * t3 + 2.0f * t2);
    following_weight = 0.5f * (t3 - t2);

    out[0] = (s32)(previous_weight * (f32)previous->x + current_weight * (f32)current->x +
                   next_weight * (f32)next->x + following_weight * (f32)following->x);
    out[1] = (s32)(previous_weight * (f32)previous->y + current_weight * (f32)current->y +
                   next_weight * (f32)next->y + following_weight * (f32)following->y);
    out[2] = (s32)(previous_weight * (f32)previous->z + current_weight * (f32)current->z +
                   next_weight * (f32)next->z + following_weight * (f32)following->z);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800068C4: interpolate f32 motion keys by a Catmull-Rom spline --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void motion_keys_spline_f32(FloatKey *keys, u32 index, u32 count, f32 *out) {
    FloatKey *current;
    FloatKey *next;
    FloatKey *previous;
    FloatKey *following;
    KeySpan scales[2];
    s32 delta;
    f32 t;
    f32 t2;
    f32 t3;
    f32 previous_weight;
    f32 current_weight;
    f32 next_weight;
    f32 following_weight;

    scales[0].word = spline_f32_key_scale_a;
    scales[1].word = spline_f32_key_scale_b;
    previous = &keys[(index + count - 1) % count];
    next = &keys[(index + 1) % count];
    current = &keys[index];
    following = &keys[(index + 2) % count];
    delta = next->time - current->time;
    scales[1].value = (f32)(u32)delta;
    t = (motion_sampler_state.frame_0C - (f32)current->time) /
        scales[delta > 0].value;
    t2 = t * t;
    t3 = t2 * t;
    previous_weight = 0.5f * ((-t3 + 2.0f * t2) - t);
    current_weight = 1.0f +
                     (1.5f * t3 - 2.5f * t2);
    next_weight = 0.5f * t +
                  (-1.5f * t3 + 2.0f * t2);
    following_weight = 0.5f * (t3 - t2);

    out[0] = previous_weight * previous->x + current_weight * current->x +
             next_weight * next->x + following_weight * following->x;
    out[1] = previous_weight * previous->y + current_weight * current->y +
             next_weight * next->y + following_weight * following->y;
    out[2] = previous_weight * previous->z + current_weight * current->z +
             next_weight * next->z + following_weight * following->z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80006A70: interpolate s32 motion keys linearly --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: retail parks the next key's
 * address in the u32 `count` before loading it, which truncates a host pointer; the
 * address goes straight into `next`.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Linear interpolation between the key at `index` and the next one (wrapping at
 * `count`) by the current frame's position between their frames, into three s32 values.
 */

void motion_keys_linear_s32(AngleKey *keys, u32 index, u32 count, s32 *out) {
    AngleKey *current;
    AngleKey *next;
    KeySpan scales[2];
    u32 next_index;
    u32 current_offset;
    s32 delta;
    f32 t;
    f32 inverse;

    scales[0].word = linear_s32_key_scale_a;
    scales[1].word = linear_s32_key_scale_b;
    next_index = index + 1;
    current_offset = index << 4;
    current = (AngleKey *)((char *)keys + current_offset);
    next = &keys[next_index % count];
    delta = next->time - current->time;
    scales[1].value = (f32)(u32)delta;
    t = (motion_sampler_state.frame_0C - (f32)current->time) /
        scales[delta > 0].value;
    inverse = 1.0f - t;

    out[0] = (s32)((f32)current->x * inverse + (f32)next->x * t);
    out[1] = (s32)((f32)current->y * inverse + (f32)next->y * t);
    out[2] = (s32)((f32)current->z * inverse + (f32)next->z * t);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80006C00: interpolate f32 motion keys linearly --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: retail parks the next key's
 * address in the u32 `count` before loading it, which truncates a host pointer; the
 * address goes straight into `next`.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Linear interpolation between the key at `index` and the next one (wrapping at
 * `count`) by the current frame's position between their frames, into three floats.
 */

void motion_keys_linear_f32(FloatKey *keys, u32 index, u32 count, f32 *out) {
    FloatKey *current;
    FloatKey *next;
    KeySpan scales[2];
    u32 next_index;
    u32 current_offset;
    s32 delta;
    f32 t;
    f32 inverse;

    scales[0].word = linear_f32_key_scale_a;
    scales[1].word = linear_f32_key_scale_b;
    next_index = index + 1;
    current_offset = index << 4;
    current = (FloatKey *)((char *)keys + current_offset);
    next = &keys[next_index % count];
    delta = next->time - current->time;
    scales[1].value = (f32)(u32)delta;
    t = (motion_sampler_state.frame_0C - (f32)current->time) /
        scales[delta > 0].value;
    inverse = 1.0f - t;

    out[0] = current->x * inverse + next->x * t;
    out[1] = current->y * inverse + next->y * t;
    out[2] = current->z * inverse + next->z * t;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80006CE0: step the motion sampler to the next node --- */

/*
 * Departure from the decomp: the sampler state keeps its retail layout (motion_state.h), so the payload
 * at +0x18 is a guest address read with HOST(); the decomp's 8-byte read covered
 * the next word too.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Advances the node cursor by one {keys[n]; counts[n]} record (8 bytes per channel,
 * one to four channels) and submits a non-null payload through render_matrix_multiply(0, payload).
 */

void motion_sampler_next_node(void)
{
    void *callback_data;

    switch (motion_cursor_kind) {
    case 1:
        motion_sampler_state.base_00 += 8;
        break;
    case 2:
        motion_sampler_state.base_00 += 0x10;
        break;
    case 3:
        motion_sampler_state.base_00 += 0x18;
        break;
    case 4:
        motion_sampler_state.base_00 += 0x20;
        break;
    }
    callback_data = HOST(motion_sampler_state.callback_18);
    if (callback_data != 0) {
        render_matrix_multiply(0, callback_data);
    }
}

/* --- 0x80006DA0: sample the current node's scale channel --- */

/*
 * Departure from the decomp: the sampler state keeps its retail layout (motion_state.h), so the table
 * cursors are guest addresses, as are the key array addresses they lead to (the POF0
 * relocation resolved them); the interpolator table motion_f32_interpolators holds two host
 * function pointers (config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Points the cursors at the node's record for its channel count, takes the scale keys
 * (after a position and a rotation channel when the type has them), binary-searches
 * the key at or before the current frame and interpolates with motion_f32_interpolators[index]
 * into three floats. Without keys the output is lbl_80348038 and the result 0.
 */

s32 motion_sampler_scale_channel(Vec3f *out, s32 callback_index) {
    u32 selector;
    TrackEntry *table;
    u32 count;
    u32 low;
    u32 high;
    u32 value;
    u32 midpoint;

    selector = 0;
    if (motion_channel_mask & 1) {
        selector = 1;
    }
    if (motion_channel_mask & 2) {
        selector++;
    }
    skies_motion_cursors(motion_cursor_kind);

    low = 0;
    table = (TrackEntry *)HOST(((u32 *)HOST(motion_sampler_state.table_a_04))[selector]);
    count = ((u32 *)HOST(motion_sampler_state.table_b_08))[selector];
    high = count;
    value = fn_8025A1A4(motion_sampler_state.frame_0C);

    while (high - low > 1) {
        midpoint = (low + high) >> 1;
        if (value >= table[midpoint].value) {
            low = midpoint;
        } else {
            high = midpoint;
        }
    }

    if (table != 0) {
        motion_f32_interpolators[callback_index](table, low, count, out);
        return 1;
    }

    out->x = 1.0f;
    out->y = 1.0f;
    out->z = 1.0f;
    return 0;
}

/* --- 0x80006F1C: sample the current node's rotation channel --- */

/*
 * Departure from the decomp: the sampler state keeps its retail layout (motion_state.h), so the table
 * cursors are guest addresses, as are the key array addresses they lead to (the POF0
 * relocation resolved them); the interpolator table motion_s32_interpolators holds two host
 * function pointers (config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Points the cursors at the node's record for its channel count, takes the rotation
 * keys (the second channel when the type has a position channel), binary-searches the
 * key at or before the current frame and interpolates with motion_s32_interpolators[index] into
 * three s32 angles. Without keys the output is zero and the result 0.
 */

s32 motion_sampler_rotation_channel(void *out, s32 callback_index) {
    u32 selector;
    TrackEntry *table;
    u32 count;
    u32 low;
    u32 high;
    u32 value;
    u32 midpoint;

    selector = motion_channel_mask & 1;
    skies_motion_cursors(motion_cursor_kind);

    low = 0;
    table = (TrackEntry *)HOST(((u32 *)HOST(motion_sampler_state.table_a_04))[selector]);
    count = ((u32 *)HOST(motion_sampler_state.table_b_08))[selector];
    high = count;
    value = fn_8025A1A4(motion_sampler_state.frame_0C);

    while (high - low > 1) {
        midpoint = (low + high) >> 1;
        if (value >= table[midpoint].value) {
            low = midpoint;
        } else {
            high = midpoint;
        }
    }

    if (table != 0) {
        motion_s32_interpolators[callback_index](table, low, count, out);
        return 1;
    }

    ((u32 *)out)[0] = 0;
    ((u32 *)out)[1] = 0;
    ((u32 *)out)[2] = 0;
    return 0;
}

/* --- 0x80007080: sample the current node's position channel --- */

/*
 * Departure from the decomp: the sampler state keeps its retail layout (motion_state.h), so the table
 * cursors are guest addresses, as are the key array addresses they lead to (the POF0
 * relocation resolved them); the interpolator table motion_f32_interpolators holds two host
 * function pointers (config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Points the cursors at the node's record for its channel count, takes the first
 * channel's keys, binary-searches the key at or before the current frame and
 * interpolates with motion_f32_interpolators[index] into three floats. Without keys the output is
 * lbl_80348058 and the result 0.
 */

s32 motion_sampler_position_channel(Vec3f *out, s32 callback_index) {
    TrackEntry *table;
    u32 count;
    u32 low;
    u32 high;
    u32 value;
    u32 midpoint;
    TrackEntry *entry;

    skies_motion_cursors(motion_cursor_kind);

    low = 0;
    table = (TrackEntry *)HOST(((u32 *)HOST(motion_sampler_state.table_a_04))[0]);
    count = ((u32 *)HOST(motion_sampler_state.table_b_08))[0];
    high = count;
    value = fn_8025A1A4(motion_sampler_state.frame_0C);

    while (high - low > 1) {
        entry = &table[(low + high) >> 1];
        midpoint = (low + high) >> 1;
        if (value >= entry->value) {
            low = midpoint;
        } else {
            high = midpoint;
        }
    }

    if (table != 0) {
        motion_f32_interpolators[callback_index](table, low, count, out);
        return 1;
    }

    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    return 0;
}

/* --- 0x800071D8: select the motion and frame to sample --- */

void motion_sampler_select(MotionHeader *anim, f32 frame) {
    if (anim != 0) {
        if (frame >= (f32)anim->frame_count_04) {
            return;
        }
        motion_cursor_kind = anim->flags_0A & ~0xC0;
        {
            u32 active_flags = anim->flags_0A & 0xC0;
            motion_alternate_keys = ((-active_flags) & ~active_flags) >> 31;
        }
        motion_channel_mask = anim->channel_mask_08;
        motion_sampler_state.base_00 = anim->tracks_00;
        motion_sampler_state.frame_count_10 = anim->frame_count_04;
    } else {
        motion_cursor_kind = 0;
        motion_alternate_keys = 0;
        motion_channel_mask = 0;
    }
    motion_sampler_state.frame_0C = frame;
    motion_sampler_state.field_14 = 0;
    motion_sampler_state.callback_18 = 0;
}
