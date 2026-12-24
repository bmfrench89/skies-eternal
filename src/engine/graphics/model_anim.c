/*
 * model_anim: an actor model drawn through its animation tracks.
 *
 * actor_model_draw draws an actor model: it loads the per-kind track cursors
 * (anim_kind4_node_cursor..6C) from the actor's track descriptor, prepares the track at the
 * actor's frame (model_anim_begin_descriptor) and walks the model's node tree (model_walk_node_tree), which
 * samples a position, rotation and scale for each node that has a track
 * (model_anim_sample_scale, model_anim_sample_selected_track, model_anim_sample_first_track) and steps the track base (model_anim_advance_track_base).
 * The track being sampled is anim_track_state. Keys are (time, x, y, z) in s32 angles
 * or floats, and are interpolated linearly (model_anim_linear_s32_keys, model_anim_linear_f32_keys) or by a
 * Catmull-Rom spline (model_anim_spline_s32_keys, model_anim_spline_f32_keys), chosen through model_position_interpolators and
 * model_rotation_interpolators.
 */

#include "guest.h"
#include "vec3f.h"

typedef float f32;

typedef int s32;
typedef unsigned int u32;
typedef unsigned short u16;

typedef struct ActorTracks {
    u32 display_list;
    char pad_04[6];
    u16 flags_0A;
} ActorTracks;

typedef struct AnimatedActor {
    char pad_000[0xE4];
    GuestPtr display_root_E4;
    GuestPtr descriptor_E8;
    char pad_0EC[0xA0];
    f32 scale_18C;
} AnimatedActor;

typedef struct ModelNode {
    u32 flags;
    char pad_04[4];
    Vec3f position;
    s32 rotation[3];
    Vec3f scale;
    unsigned int child /* guest address: struct ModelNode * */;
    unsigned int next /* guest address: struct ModelNode * */;
} ModelNode;

typedef struct TrackEntry {
    u32 value;
    char pad_04[0xC];
} TrackEntry;

typedef void (*TrackInterpolator)(TrackEntry *table, u32 index, u32 count,
                                   void *out);

/* The track being sampled (anim_track_state). */
typedef struct TrackState {
    u32 base;
    GuestPtr table_a;
    GuestPtr table_b;
    f32 frame;
    u32 count;
    u32 pad_14;
    GuestPtr callback_data;
} TrackState;

typedef struct TrackDescriptor {
    u32 base;
    u32 count;
    unsigned short selector;
    unsigned short flags;
} TrackDescriptor;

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

_Static_assert(__builtin_offsetof(AnimatedActor, display_root_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(AnimatedActor, descriptor_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(AnimatedActor, scale_18C) == 0x18C, "actor frame is retail +0x18C");
_Static_assert(sizeof(AnimatedActor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(TrackState, frame) == 0xC, "track state's frame is at +0xC");
_Static_assert(sizeof(TrackState) == 0x1C, "track state keeps its retail layout");

extern TrackState anim_track_state;
extern TrackInterpolator model_position_interpolators[];
extern TrackInterpolator model_rotation_interpolators[2];
extern s32 model_walk_node_index;
extern s32 anim_track_alternate_keys;
extern u32 anim_track_selector;
extern s32 anim_track_mode;
extern s32 anim_interpolator_index;
extern s32 anim_node_cursor_kind;
extern u32 anim_kind4_node_cursor;
extern u32 anim_kind3_node_cursor;
extern u32 anim_kind2_node_cursor;
extern u32 anim_kind1_node_cursor;
extern u32 model_spline_f32_scale_a;
extern u32 model_spline_f32_scale_b;
extern u32 model_linear_f32_scale_a;
extern u32 model_linear_f32_scale_b;
extern u32 model_linear_s32_scale_a;
extern u32 model_linear_s32_scale_b;
extern u32 model_spline_s32_scale_a;
extern u32 model_spline_s32_scale_b;

extern u32 fn_8025A1A4(f32 value);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_get_translation(s32 matrix, Vec3f *out);
extern void render_matrix_multiply(s32 destination, void *source);
extern void render_matrix_rotate_y(void *matrix, s32 angle);
extern void render_matrix_set_identity(s32 matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_matrix_current_rotate_euler(s32 *angles, s32 repeat_z);
extern void render_matrix_current_scale(Vec3f *scale);
extern void render_matrix_current_translate(Vec3f *position);

void actor_model_draw(AnimatedActor *state, Vec3f *out, s32 flag);
void model_walk_node_tree(ModelNode *node, void *descriptor, f32 value, Vec3f *out);
s32 model_anim_sample_scale(void *out, s32 callback_index);
void model_anim_advance_track_base(void);
s32 model_anim_sample_selected_track(void *out, s32 callback_index);
s32 model_anim_sample_first_track(void *out, s32 callback_index);
void model_anim_begin_descriptor(TrackDescriptor *descriptor, f32 value);
s32 model_anim_component_has_data(TrackDescriptor *descriptor, s32 mask, s32 index);
void model_anim_spline_s32_keys(AngleKey *keys, u32 index, u32 count, s32 *out);
void model_anim_linear_s32_keys(AngleKey *keys, u32 index, u32 count, s32 *out);
void model_anim_linear_f32_keys(FloatKey *keys, u32 index, u32 count, f32 *out);
void model_anim_spline_f32_keys(FloatKey *keys, u32 index, u32 count, f32 *out);

/* --- 0x801E3874: draw an actor model --- */

#define DESCRIPTOR(state) ((ActorTracks *)HOST((state)->descriptor_E8))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its model
 * (+0xE4) and animation descriptor (+0xE8) slots hold guest addresses (guest.h), read
 * through HOST(). render_matrix_rotate_y is declared as it is defined, (void *matrix, s32
 * angle): the decomp passed the int `flag` through a `void *` parameter.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * With a descriptor, publishes its kind and display list (anim_node_cursor_kind/58 and the
 * per-kind anim_kind4_node_cursor..6C) and prepares it at the actor's frame (model_anim_begin_descriptor); then
 * sets up the matrix (rotated by `flag`), draws the model's root (+8) through
 * model_walk_node_tree and returns the position it computes in `out`.
 */

/* As render_matrix_rotate_y defines it (matrix, angle); the decomp declares the two swapped in kind. */

/*
 * actor_model_draw: draws an actor's model and reads back a position from its node tree.
 *
 * Game: draws a field actor's posed model (inferred from its callers).
 * In: state, the actor (0x270-byte retail-layout payload: model +0xE4, animation descriptor
 *   +0xE8 as guest addresses); out; flag, the rotation angle.
 * Out: nothing (the position in out).
 * Side effects: publishes the descriptor's kind and display list (anim_node_cursor_kind/58,
 *   anim_kind4_node_cursor..6C), prepares it (model_anim_begin_descriptor), sets up the matrix and walks the model's
 *   root through model_walk_node_tree.
 * Confirmed: read from code; named in the development notes as the
 *   way into model_walk_node_tree (PR #59). Override since the milestone 2 import (PR #44).
 */
void actor_model_draw(AnimatedActor *state, Vec3f *out, s32 flag) {
    void *display_root;
    Vec3f position;

    display_root = (char *)HOST(state->display_root_E4) + 8;
    if (state->descriptor_E8 != 0) {
        anim_node_cursor_kind = DESCRIPTOR(state)->flags_0A & 0xF;
        anim_interpolator_index = (s32)DESCRIPTOR(state)->flags_0A >> 6;

        switch (anim_node_cursor_kind) {
        case 1:
            anim_kind1_node_cursor = DESCRIPTOR(state)->display_list;
            break;
        case 2:
            anim_kind2_node_cursor = DESCRIPTOR(state)->display_list;
            break;
        case 3:
            anim_kind3_node_cursor = DESCRIPTOR(state)->display_list;
            break;
        case 4:
            anim_kind4_node_cursor = DESCRIPTOR(state)->display_list;
            break;
        }

        model_anim_begin_descriptor(DESCRIPTOR(state), state->scale_18C);
    }

    model_walk_node_index = 0;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, flag);
    model_walk_node_tree(display_root, DESCRIPTOR(state), state->scale_18C, &position);
    render_matrix_pop();

    out->x = position.x;
    out->y = position.y;
    out->z = position.z;
}

/* --- 0x801E39B4: walk a model's node tree --- */

void model_walk_node_tree(ModelNode *node, void *descriptor, f32 value,
                 Vec3f *out) {
    Vec3f position;
    s32 rotation[3];
    Vec3f scale;

    do {
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();

        if (model_anim_component_has_data(descriptor, 1, 0)) {
            model_anim_sample_first_track(&position, anim_interpolator_index);
        } else {
            position.x = node->position.x;
            position.y = node->position.y;
            position.z = node->position.z;
        }

        if (model_anim_component_has_data(descriptor, 2, 1)) {
            model_anim_sample_selected_track(rotation, anim_interpolator_index);
        } else {
            rotation[0] = node->rotation[0];
            rotation[1] = node->rotation[1];
            rotation[2] = node->rotation[2];
        }

        if (model_anim_component_has_data(descriptor, 4, 2)) {
            model_anim_sample_scale(&scale, anim_interpolator_index);
        } else {
            scale.x = node->scale.x;
            scale.y = node->scale.y;
            scale.z = node->scale.z;
        }

        render_matrix_current_translate(&position);
        render_matrix_current_rotate_euler(rotation, 0);
        render_matrix_current_scale(&scale);

        if (model_walk_node_index == 0x17) {
            render_matrix_get_translation(0, out);
        }

        if (descriptor != 0) {
            model_anim_advance_track_base();
            switch (anim_node_cursor_kind) {
            case 1:
                anim_kind1_node_cursor += 8;
                break;
            case 2:
                anim_kind2_node_cursor += 0x10;
                break;
            case 3:
                anim_kind3_node_cursor += 0x18;
                break;
            case 4:
                anim_kind4_node_cursor += 0x20;
                break;
            }
        }

        model_walk_node_index++;
        if (node->child != 0) {
            model_walk_node_tree(((struct ModelNode *)skies_host_address(node->child)), descriptor, value, out);
        }

        render_matrix_pop();
        node = ((struct ModelNode *)skies_host_address(node->next));
    } while (node != 0);
}

/* --- 0x801E3BB4: sample the scale animation track --- */

/*
 * Departure from the decomp: the
 * shared track state anim_track_state keeps its retail layout (base, two table cursors,
 * then the current frame at +0xC, which the interpolators model_anim_spline_s32_keys .. model_anim_spline_f32_keys
 * read there), so the cursors are 4-byte guest addresses (guest.h), as is the base and
 * every table word they reach: retail derives them by integer arithmetic on the
 * descriptor's 32-bit base word. The interpolator table model_position_interpolators holds two
 * entries (0 linear model_anim_linear_f32_keys, 1 Catmull-Rom model_anim_spline_f32_keys) and is indexed as such.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)", model_anim_sample_scale; Decision 0008.
 */

/*
 * Samples the scale animation track: picks the track slot after the
 * optional position/rotation tracks, binary-searches the key at the current
 * frame and dispatches the interval to interpolator model_position_interpolators[index].
 */
s32 model_anim_sample_scale(void *out, s32 callback_index) {
    u32 flags;
    u32 selector;
    TrackEntry *table;
    u32 count;
    u32 low;
    u32 high;
    u32 value;
    u32 midpoint;
    TrackEntry *entry;

    /* Slot = number of preceding optional tracks (flag bits 1 and 2). */
    selector = 0;
    flags = anim_track_selector;
    if (flags & 1) {
        selector = 1;
    }
    if (flags & 2) {
        selector++;
    }

    switch (anim_track_mode) {
    case 1: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 4;
        break;
    }
    case 2: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 8;
        break;
    }
    case 3: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 0xC;
        break;
    }
    case 4: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 0x10;
        break;
    }
    }

    low = 0;
    table = HOST(((u32 *)HOST(anim_track_state.table_a))[selector]);
    count = ((u32 *)HOST(anim_track_state.table_b))[selector];
    high = count;
    /* __cvt_fp2unsigned of the current frame. */
    value = fn_8025A1A4(anim_track_state.frame);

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
        /* 0 = linear (model_anim_linear_f32_keys), 1 = Catmull-Rom (model_anim_spline_f32_keys). */
        model_position_interpolators[callback_index](table, low, count, out);
        return 1;
    }
    return 0;
}

/* --- 0x801E3D20: advance the animation track base --- */

/*
 * Departure from the decomp: the shared
 * track state anim_track_state keeps its retail layout (the interpolators model_anim_spline_s32_keys ..
 * model_anim_spline_f32_keys read the frame at +0xC), so its table cursors and callback payload are
 * 4-byte guest addresses (guest.h), as is the base and every table word they reach:
 * retail derives them by integer arithmetic on the descriptor's 32-bit base word. The
 * mode cursors anim_kind4_node_cursor .. anim_kind1_node_cursor, which actor_model_draw loads from a
 * descriptor's 32-bit word and model_walk_node_tree advances by byte counts, are guest
 * addresses too; the decomp declares them u32 there and u32 * here. The interpolator
 * tables model_position_interpolators and model_rotation_interpolators hold two entries each and are indexed as such.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)", model_anim_sample_scale; Decision 0008.
 */

void model_anim_advance_track_base(void) {
    switch (anim_track_mode) {
    case 1:
        anim_track_state.base += 8;
        break;
    case 2:
        anim_track_state.base += 0x10;
        break;
    case 3:
        anim_track_state.base += 0x18;
        break;
    case 4:
        anim_track_state.base += 0x20;
        break;
    }

    if (anim_track_state.callback_data != 0) {
        render_matrix_multiply(0, HOST(anim_track_state.callback_data));
    }
}

/* --- 0x801E3DE0: sample the animation track the selector bit picks --- */

/*
 * model_anim_sample_selected_track: sample the animation track the selector bit picks.
 *
 * Game: finds by binary search the last key at or before the current frame in the key table chosen
 *   by bit 0 of anim_track_selector, and has the interpolator model_rotation_interpolators[callback] write the value.
 *   actor_model_draw uses it for a node's rotation. The track state is anim_track_state; modes 1 to 4
 *   (anim_track_mode) place the count array 4, 8, 12 or 16 bytes after the table array.
 * In: the output, the interpolator index.
 * Out: 1, or 0 when the table is null.
 * Side effects: writes the output and the track state's table cursors.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 model_anim_sample_selected_track(void *out, s32 callback_index) {
    u32 selector;
    TrackEntry *table;
    u32 count;
    u32 low;
    u32 high;
    u32 value;
    u32 midpoint;

    selector = anim_track_selector & 1;

    switch (anim_track_mode) {
    case 1: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 4;
        break;
    }
    case 2: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 8;
        break;
    }
    case 3: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 0xC;
        break;
    }
    case 4: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 0x10;
        break;
    }
    }

    low = 0;
    table = HOST(((u32 *)HOST(anim_track_state.table_a))[selector]);
    count = ((u32 *)HOST(anim_track_state.table_b))[selector];
    high = count;
    value = fn_8025A1A4(anim_track_state.frame);

    while (high - low > 1) {
        midpoint = (low + high) >> 1;
        if (value >= table[midpoint].value) {
            low = midpoint;
        } else {
            high = midpoint;
        }
    }

    if (table != 0) {
        model_rotation_interpolators[callback_index](table, low, count, out);
        return 1;
    }
    return 0;
}

/* --- 0x801E3F34: sample the first animation track --- */

/*
 * model_anim_sample_first_track: sample the first animation track.
 *
 * Game: as model_anim_sample_selected_track but always table 0 and the interpolators model_position_interpolators.
 *   actor_model_draw uses it for a node's position. The track state is anim_track_state; modes 1 to 4
 *   (anim_track_mode) place the count array 4, 8, 12 or 16 bytes after the table array.
 * In: the output, the interpolator index.
 * Out: 1, or 0 when the table is null.
 * Side effects: writes the output and the track state's table cursors.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 model_anim_sample_first_track(void *out, s32 callback_index) {
    TrackEntry *table;
    u32 count;
    u32 low;
    u32 high;
    u32 value;
    u32 midpoint;
    TrackEntry *entry;

    switch (anim_track_mode) {
    case 1: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 4;
        break;
    }
    case 2: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 8;
        break;
    }
    case 3: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 0xC;
        break;
    }
    case 4: {
        TrackState *state = &anim_track_state;
        u32 base = state->base;
        state->table_a = base;
        state->table_b = base + 0x10;
        break;
    }
    }

    low = 0;
    table = HOST(((u32 *)HOST(anim_track_state.table_a))[0]);
    count = ((u32 *)HOST(anim_track_state.table_b))[0];
    high = count;
    value = fn_8025A1A4(anim_track_state.frame);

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
        model_position_interpolators[callback_index](table, low, count, out);
        return 1;
    }
    return 0;
}

/* --- 0x801E407C: start sampling an animation descriptor at a frame --- */

/*
 * model_anim_begin_descriptor: start sampling an animation descriptor at a frame.
 *
 * Game: loads the shared track state from a 12-byte descriptor: the mode (its flags without bits
 *   0xC0), whether either of those bits was set (anim_track_alternate_keys), the selector, base and count;
 *   then stores the frame and clears the callback data. Returns without change when the frame is
 *   at or past the descriptor's count; a null descriptor clears the mode, flag and selector.
 * In: the descriptor, the frame.
 * Out: none.
 * Side effects: writes anim_track_state, anim_track_mode, anim_track_alternate_keys and anim_track_selector.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void model_anim_begin_descriptor(TrackDescriptor *descriptor, f32 value) {
    u32 flags;

    if (descriptor != 0) {
        if (value >= descriptor->count) {
            return;
        }

        anim_track_mode = (unsigned short)(descriptor->flags & ~0xC0);
        flags = descriptor->flags & 0xC0;
        anim_track_alternate_keys = ((-flags) & ~flags) >> 31;
        anim_track_selector = descriptor->selector;
        anim_track_state.base = descriptor->base;
        anim_track_state.count = descriptor->count;
    } else {
        anim_track_mode = 0;
        anim_track_alternate_keys = 0;
        anim_track_selector = 0;
    }

    anim_track_state.frame = value;
    anim_track_state.pad_14 = 0;
    anim_track_state.callback_data = 0;
}

/* --- 0x801E4128: whether a descriptor has data for a component in the active mode --- */

/*
 * model_anim_component_has_data: whether a descriptor has data for a component in the active mode.
 *
 * Game: true when the descriptor's selector has the mask bit and the active mode's cursor table
 *   (anim_kind1_node_cursor, 68, 64 or 60 for modes 1 to 4 of anim_node_cursor_kind) has a non-zero word at the
 *   index. model_walk_node_tree asks it for position (mask 1), rotation (2) and scale (4).
 * In: the descriptor, the mask, the index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 model_anim_component_has_data(TrackDescriptor *descriptor, s32 mask, s32 index) {
    if (descriptor != 0) {
        if ((descriptor->selector & mask) != 0) {
            switch (anim_node_cursor_kind) {
            case 1:
                if (((u32 *)HOST(anim_kind1_node_cursor))[index] != 0) {
                    return 1;
                }
                break;
            case 2:
                if (((u32 *)HOST(anim_kind2_node_cursor))[index] != 0) {
                    return 1;
                }
                break;
            case 3:
                if (((u32 *)HOST(anim_kind3_node_cursor))[index] != 0) {
                    return 1;
                }
                break;
            case 4:
                if (((u32 *)HOST(anim_kind4_node_cursor))[index] != 0) {
                    return 1;
                }
                break;
            }
        }
    }
    return 0;
}

/* --- 0x801E41E0: interpolate s32 track keys by a Catmull-Rom spline --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void model_anim_spline_s32_keys(AngleKey *keys, u32 index, u32 count, s32 *out) {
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

    scales[0].word = model_spline_s32_scale_a;
    scales[1].word = model_spline_s32_scale_b;
    previous = &keys[(index + count - 1) % count];
    next = &keys[(index + 1) % count];
    current = &keys[index];
    following = &keys[(index + 2) % count];
    scales[1].value = (f32)(next->time - current->time);
    delta = next->time;
    delta -= current->time;
    t = (anim_track_state.frame - (f32)current->time) /
        scales[delta > 0].value;
    t2 = t * t;
    t3 = t2 * t;
    previous_weight = 0.5f * ((-t3 + 2.0f * t2) - t);
    current_weight = 1.0f +
                     (1.5f * t3 - 2.5f * t2);
    next_weight = 0.5f * t +
                  (-1.5f * t3 + 2.0f * t2);
    following_weight = 0.5f * (t3 - t2);

    out[0] = (s32)(previous_weight * (f32)previous->x + current_weight * (f32)current->x +
                   next_weight * (f32)next->x + following_weight * (f32)following->x);
    out[1] = (s32)(previous_weight * (f32)previous->y + current_weight * (f32)current->y +
                   next_weight * (f32)next->y + following_weight * (f32)following->y);
    out[2] = (s32)(previous_weight * (f32)previous->z + current_weight * (f32)current->z +
                   next_weight * (f32)next->z + following_weight * (f32)following->z);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801E448C: interpolate s32 track keys linearly --- */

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

void model_anim_linear_s32_keys(AngleKey *keys, u32 index, u32 count, s32 *out) {
    AngleKey *current;
    AngleKey *next;
    KeySpan scales[2];
    u32 next_index;
    u32 current_offset;
    s32 delta;
    f32 t;
    f32 inverse;

    scales[0].word = model_linear_s32_scale_a;
    scales[1].word = model_linear_s32_scale_b;
    next_index = index + 1;
    current_offset = index << 4;
    current = (AngleKey *)((char *)keys + current_offset);
    next = &keys[next_index % count];
    delta = next->time - current->time;
    scales[1].value = (f32)(u32)delta;
    t = (anim_track_state.frame - (f32)current->time) /
        scales[delta > 0].value;
    inverse = 1.0f - t;

    out[0] = (s32)((f32)current->x * inverse + (f32)next->x * t);
    out[1] = (s32)((f32)current->y * inverse + (f32)next->y * t);
    out[2] = (s32)((f32)current->z * inverse + (f32)next->z * t);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801E461C: interpolate f32 track keys linearly --- */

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

void model_anim_linear_f32_keys(FloatKey *keys, u32 index, u32 count, f32 *out) {
    FloatKey *current;
    FloatKey *next;
    KeySpan scales[2];
    u32 next_index;
    u32 current_offset;
    s32 delta;
    f32 t;
    f32 inverse;

    scales[0].word = model_linear_f32_scale_a;
    scales[1].word = model_linear_f32_scale_b;
    next_index = index + 1;
    current_offset = index << 4;
    current = (FloatKey *)((char *)keys + current_offset);
    next = &keys[next_index % count];
    delta = next->time - current->time;
    scales[1].value = (f32)(u32)delta;
    t = (anim_track_state.frame - (f32)current->time) /
        scales[delta > 0].value;
    inverse = 1.0f - t;

    out[0] = current->x * inverse + next->x * t;
    out[1] = current->y * inverse + next->y * t;
    out[2] = current->z * inverse + next->z * t;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801E46FC: interpolate f32 track keys by a Catmull-Rom spline --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void model_anim_spline_f32_keys(FloatKey *keys, u32 index, u32 count, f32 *out) {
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

    scales[0].word = model_spline_f32_scale_a;
    scales[1].word = model_spline_f32_scale_b;
    previous = &keys[(index + count - 1) % count];
    next = &keys[(index + 1) % count];
    current = &keys[index];
    following = &keys[(index + 2) % count];
    delta = next->time - current->time;
    scales[1].value = (f32)(u32)delta;
    t = (anim_track_state.frame - (f32)current->time) /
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
