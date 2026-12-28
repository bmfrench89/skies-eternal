/*
 * motion: playing a Ninja motion on an object tree.
 *
 * An object tree (NjObject: flags, a model, position, rotation, scale, first child,
 * next sibling) is drawn by walking it: for each node, push the matrix, apply the
 * node's position, rotation and scale, draw its model through the current model
 * drawer (node_render_dispatch->callback), walk its children, pop. A motion replaces the
 * node's own position, rotation and scale with values read from its key tables at
 * the current frame.
 *
 * The nine functions at the top are what game code calls: each picks a model drawer
 * by the tree's flags (0x4000: chunk models rather than basic ones; 0x8000 with
 * draw_pass: whether to draw at all) and walks the tree with one motion
 * (motion_set_callback_and_walk), a link of two motions blended (motion_setup_linked_and_walk) or a motion with a
 * shape motion (motion_draw_tree_optionally_streamed).
 *
 * A motion's state is a dispatch record (SkiesNjDispatch in njmotion.h, two of them
 * at motion_dispatch_records, the current one at motion_dispatch): motion_setup_active_record sets it up for a
 * motion and a frame, choosing a reader for each of position, rotation and scale by
 * the motion's type flags, and motion_resolve_node calls the readers for one node, then
 * motion_step_record steps the record to the next node. A reader (motion_read_s16_nearest to
 * motion_read_f32_vector) takes the node's next channel and hands its keys to an interpolator
 * (motion_f32_vector_spline_at to motion_quaternion_at), which finds the two keys around the frame
 * (motion_find_keys_16bit for 16-bit frame numbers, motion_find_keys_32bit for 32-bit) and blends them.
 * With two motions linked, motion_apply_node_linked resolves the node from both records and
 * blends the results by motion_link_blend.
 *
 * A motion whose type has 0x8000 also carries a visibility channel: motion_has_visibility is
 * set, and the walk hides a node (flag 8) for the draw when the channel says so,
 * putting the node back afterwards.
 *
 * A model can also blend its vertices from a vertex stream while it is drawn (a sky
 * fish with an extra animation on the world map): motion_draw_tree_optionally_streamed walks the tree with
 * vertex_stream_draw_tree, which before each model's draw blends the model's vertex chunks
 * between the two keys around the stream's frame (vertex_stream_blend_chunks, vertex_stream_blend_attribute_chunk,
 * vertex_stream_blend_between_keys) and then steps the stream (vertex_stream_step). The stream's state is
 * SkiesNjStreamState (njmotion.h, two at vertex_stream_states, the current one at
 * vertex_stream_active).
 *
 * The functions are in retail address order (0x80292C74 to 0x80296680) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source.
 */

#include "float_convert.h"
#include "guest.h"
#include "njmotion.h"
#include "njobject.h"
#include "render_light.h"
#include "scene_hooks.h" /* port: the 2.0 scene path (off by default) */
#include "vec3f.h"

typedef float f32;
typedef int s32;
typedef unsigned int u32;
typedef signed short s16;
typedef unsigned char u8;
typedef unsigned short u16;

/* A motion's header; default_motion_header is the one used when a caller passes none. */
typedef struct MotionHeader {
    u32 nodes;          /* the node records' address */
    u32 frame_count;
    u16 type;           /* which channels a node has: 1 position, 2 angles, 4 scale ... */
    u16 interpolation;  /* low bits: channels per node; 0xC0: spline */
} MotionHeader;

typedef void (*RenderNodeCallback)(void *node);

/* What motion_sample_vectors_and_angles samples for render_camera_look_through: two vectors and two angles. */
typedef struct Values {
    Vec3f first;
    Vec3f second;
    s16 first_short;
    s16 second_short;
    int mode;
} Values;

/* Keys: a frame number, then the value. */
typedef struct ShortKey {
    u16 frame;
    u16 value;
} ShortKey;

typedef struct ShortAnglesKey {
    s16 frame;
    s16 x, y, z;
} ShortAnglesKey;

typedef struct AngleKey {
    u32 frame;
    s32 value;
} AngleKey;

typedef struct AnglesKey {
    u32 frame;
    s32 value[3];
} AnglesKey;

typedef struct VectorKey {
    u32 frame;
    f32 value[3];
} VectorKey;

typedef struct QuaternionKey {
    u32 frame;
    f32 value[4];
} QuaternionKey;

/* A vertex stream's input: its pairs' address and a word the state keeps. */
typedef struct InputRecord {
    GuestPtr word0;
    u32 word4;
} InputRecord;

/* A record of the stream's current pair: +6 is the stream number. */
typedef struct StreamRecord {
    u8 field_00[6];
    u16 stream;
} StreamRecord;

/* A blend slot of the work area vertex_stream_work_area: the two keys' values and the weight. */
typedef struct BlendSlot {
    u32 generation;
    u32 first;
    u32 second;
    f32 weight;
} BlendSlot;

typedef struct StreamResource {
    GuestPtr streams;
    u32 metadata;
} StreamResource;

_Static_assert(sizeof(StreamResource) == 8, "resource entries keep their retail 8 bytes (vertex_stream_blend_chunks reads +4)");

extern SkiesNjDispatch motion_dispatch_records[2];
extern SkiesNjStreamState vertex_stream_states[2];
extern StreamResource **vertex_blend_resource;
extern BlendSlot *vertex_stream_work_area;
extern void *motion_tree_motion; /* the motion vertex_stream_draw_tree poses nodes from, or null */
extern MotionHeader default_motion_header;
extern u32 motion_vector_interpolators[2];
extern u32 motion_s32_angle_interpolators[2];
extern u32 motion_one_angle_interpolators;
extern u32 motion_s16_angle_readers[2];
extern RenderNodeCallback node_draw_hook;
extern s32 motion_angle_no_wrap; /* nonzero: blend s32 angles without wrapping to 16 bits */
extern f32 motion_link_blend; /* the blend between two linked motions */
extern s32 motion_has_visibility; /* the motion has a visibility channel */
extern u16 motion_node_visibility; /* the visibility channel's value for this node */
extern s32 draw_pass;
extern s32 motion_tree_scan_enabled;

extern u32 fn_8025A1A4(f32 value);
extern void chunk_scan_note_tree_features(void *state);
extern void DCFlushRange(void *addr, unsigned int length);
extern void render_camera_look_through(Values *value);

/* The model drawers (their own sources declare what they take). */
extern void chunk_gpu_draw_model_simple_light1(void);
extern void chunk_cpu_draw_model_plain(void);
extern void chunk_cpu_draw_model_lit_bank1(void);
extern void chunk_gpu_draw_model_bank1(void);
extern void chunk_gpu_draw_model_simple_light2(void);
extern void chunk_cpu_draw_model_effect(void);
extern void chunk_gpu_draw_model_bank2(void);
extern void chunk_cpu_draw_model_lit_bank2(void);

/* matrix.c */
extern void vector_blend(const f32 *first, const f32 *second, f32 *output, f32 blend);
extern void quaternion_from_euler(s32 *angles, f32 *out);
extern void quaternion_from_euler_other_order(s32 *angles, f32 *out);
extern s32 render_matrix_pop(void);
extern s32 render_matrix_push(void);
extern void render_matrix_current_rotate_quaternion(void *src);
extern void render_matrix_current_rotate_axis_angle(f32 *axis, f32 w);
extern void render_matrix_current_rotate_euler(s32 *angles, s32 repeat_z);
extern void render_matrix_current_scale(f32 *src);
extern void render_matrix_current_translate(f32 *src);

void motion_sample_vector_halfword_record(Values *source, void *value, void **outputs, f32 scale);
void motion_find_keys_16bit(u8 *keys, u32 stride, u32 count, void *lower_out, void *upper_out, f32 *fraction, f32 time);
void motion_find_keys_32bit(u8 *keys, u32 stride, u32 count, void *lower_out, void *upper_out, f32 *fraction, f32 time);
u32 motion_search_last_key(u32 *base, u32 stride, u32 high, u32 key);
void motion_select_dispatch_record(s32 index);
void motion_start_record(MotionHeader *input, f32 value);
void motion_step_record(void);
u32 motion_read_s16_nearest(void *arg);
u32 motion_read_quaternion(void *arg);
u32 motion_read_s16_angles(void *arg);
u32 motion_read_s32_angles(void *arg);
u32 motion_read_s16_interpolated(void *arg);
u32 motion_read_f32_vector(void *arg);
void motion_s16_nearest_at(void *item, u32 value, u16 *out, f32 scale);
void motion_s16_value_at(void *item, u32 value, s16 *out, f32 scale);
void motion_quaternion_at(void *item, u32 value, f32 *out, f32 scale);
void motion_apply_node_linked(void *item);
void motion_setup_linked_records(SkiesNjMotionLink *pair, f32 value);
void motion_walk_tree_linked(NjObject *node);
void motion_setup_linked_and_walk(void *object_tree, void *motion_link, void (*callback)(void), f32 value);
void motion_apply_visibility(u32 *flags);
int motion_missing_angles_reader(void);
int motion_missing_vector_reader(void);
s32 motion_resolve_node(NjObject *node, f32 *pos, s32 *angles, f32 *scale, f32 *rot);
void motion_apply_node(void *item);
void motion_setup_active_record(void *object, f32 value);
void motion_setup_first_record(void *object, f32 value);
void motion_walk_tree(NjObject *node);
void motion_set_callback_and_walk(void *object_tree, void *motion, void (*callback)(void), f32 value);
void vertex_stream_blend_chunks(void *chunk_model);
void vertex_stream_select_state(u32 index);
void vertex_stream_start(InputRecord *input, float value);
void vertex_stream_step(void);
void vertex_stream_draw_tree(NjObject *node);
void motion_draw_tree_optionally_streamed(NjObject *node, void *motion, InputRecord *input, void (*callback)(void), f32 scale, f32 value);
void vertex_stream_blend_between_keys(u8 *dst, u8 *src0, u8 *src1, f32 weight, s32 format_count);
void vertex_stream_blend_attribute_chunk(void *destination, int format_wide);

static inline void copy_vec3(Vec3f *dst, const Vec3f *src) {
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* --- 0x80292C74: draw a tree with a motion --- */

void motion_draw_tree(void *object_tree, void *motion, f32 value) {
    u32 flags;

    if (motion_tree_scan_enabled != 0) {
        flags = *(u32 *)object_tree;
        if (!(flags & 0x10000)) {
            chunk_scan_note_tree_features(object_tree);
        }
    }

    flags = *(u32 *)object_tree;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                motion_set_callback_and_walk(object_tree, motion, chunk_gpu_draw_model_simple_light1, value);
                break;
            }
        } else {
            motion_set_callback_and_walk(object_tree, motion, chunk_gpu_draw_model_simple_light1, value);
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            motion_set_callback_and_walk(object_tree, motion, chunk_cpu_draw_model_plain, value);
            break;
        }
    } else {
        motion_set_callback_and_walk(object_tree, motion, chunk_cpu_draw_model_plain, value);
    }
}

/* --- 0x80292D88: draw a tree with a motion (second drawer set) --- */

void motion_draw_tree_set2(void *object_tree, void *motion, f32 value) {
    u32 flags;

    if (skies_scene_live != 0 &&
        skies_scene_take_tree(object_tree, motion, 0, value, SKIES_SCENE_TREE_SET2, __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    light_bank1.lit = 1;

    if (motion_tree_scan_enabled != 0) {
        flags = *(u32 *)object_tree;
        if (!(flags & 0x10000)) {
            chunk_scan_note_tree_features(object_tree);
        }
    }

    flags = *(u32 *)object_tree;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                motion_set_callback_and_walk(object_tree, motion, chunk_gpu_draw_model_bank1, value);
                break;
            }
        } else {
            motion_set_callback_and_walk(object_tree, motion, chunk_gpu_draw_model_bank1, value);
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            motion_set_callback_and_walk(object_tree, motion, chunk_cpu_draw_model_lit_bank1, value);
            break;
        }
    } else {
        motion_set_callback_and_walk(object_tree, motion, chunk_cpu_draw_model_lit_bank1, value);
    }
}

/* --- 0x80292EA8: draw a tree with two linked motions --- */

void motion_draw_tree_linked(void *object_tree, void *motion_link, f32 value) {
    u32 flags;

    if (motion_tree_scan_enabled != 0) {
        flags = *(u32 *)object_tree;
        if (!(flags & 0x10000)) {
            chunk_scan_note_tree_features(object_tree);
        }
    }

    flags = *(u32 *)object_tree;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                motion_setup_linked_and_walk(object_tree, motion_link, chunk_gpu_draw_model_simple_light1, value);
                break;
            }
        } else {
            motion_setup_linked_and_walk(object_tree, motion_link, chunk_gpu_draw_model_simple_light1, value);
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            motion_setup_linked_and_walk(object_tree, motion_link, chunk_cpu_draw_model_plain, value);
            break;
        }
    } else {
        motion_setup_linked_and_walk(object_tree, motion_link, chunk_cpu_draw_model_plain, value);
    }
}

/* --- 0x80292FBC: draw a tree with two linked motions (second drawer set) --- */

void motion_draw_tree_linked_set2(void *object_tree, void *motion_link, f32 value) {
    u32 flags;

    light_bank1.lit = 1;

    if (motion_tree_scan_enabled != 0) {
        flags = *(u32 *)object_tree;
        if (!(flags & 0x10000)) {
            chunk_scan_note_tree_features(object_tree);
        }
    }

    flags = *(u32 *)object_tree;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                motion_setup_linked_and_walk(object_tree, motion_link, chunk_gpu_draw_model_bank1, value);
                break;
            }
        } else {
            motion_setup_linked_and_walk(object_tree, motion_link, chunk_gpu_draw_model_bank1, value);
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            motion_setup_linked_and_walk(object_tree, motion_link, chunk_cpu_draw_model_lit_bank1, value);
            break;
        }
    } else {
        motion_setup_linked_and_walk(object_tree, motion_link, chunk_cpu_draw_model_lit_bank1, value);
    }
}

/* --- 0x802930DC: draw a tree with two linked motions (third drawer set) --- */

void motion_draw_tree_linked_set3(void *object_tree, void *motion_link, f32 value) {
    u32 flags;

    if (motion_tree_scan_enabled != 0) {
        flags = *(u32 *)object_tree;
        if (!(flags & 0x10000)) {
            chunk_scan_note_tree_features(object_tree);
        }
    }

    flags = *(u32 *)object_tree;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                motion_setup_linked_and_walk(object_tree, motion_link, chunk_gpu_draw_model_simple_light2, value);
                break;
            }
        } else {
            motion_setup_linked_and_walk(object_tree, motion_link, chunk_gpu_draw_model_simple_light2, value);
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            motion_setup_linked_and_walk(object_tree, motion_link, chunk_cpu_draw_model_effect, value);
            break;
        }
    } else {
        motion_setup_linked_and_walk(object_tree, motion_link, chunk_cpu_draw_model_effect, value);
    }
}

/* --- 0x802931F0: draw a tree with two linked motions (fourth drawer set) --- */

void motion_draw_tree_linked_set4(void *object_tree, void *motion_link, f32 value) {
    u32 flags;

    light_bank2.lit = 1;

    if (motion_tree_scan_enabled != 0) {
        flags = *(u32 *)object_tree;
        if (!(flags & 0x10000)) {
            chunk_scan_note_tree_features(object_tree);
        }
    }

    flags = *(u32 *)object_tree;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                motion_setup_linked_and_walk(object_tree, motion_link, chunk_gpu_draw_model_bank2, value);
                break;
            }
        } else {
            motion_setup_linked_and_walk(object_tree, motion_link, chunk_gpu_draw_model_bank2, value);
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            motion_setup_linked_and_walk(object_tree, motion_link, chunk_cpu_draw_model_lit_bank2, value);
            break;
        }
    } else {
        motion_setup_linked_and_walk(object_tree, motion_link, chunk_cpu_draw_model_lit_bank2, value);
    }
}

/* --- 0x80293310: draw a tree with a motion (third drawer set) --- */

void motion_draw_tree_set3(void *object_tree, void *motion, f32 value) {
    u32 flags;

    if (skies_scene_live != 0 &&
        skies_scene_take_tree(object_tree, motion, 0, value, SKIES_SCENE_TREE_SET3, __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    if (motion_tree_scan_enabled != 0) {
        flags = *(u32 *)object_tree;
        if (!(flags & 0x10000)) {
            chunk_scan_note_tree_features(object_tree);
        }
    }

    flags = *(u32 *)object_tree;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                motion_set_callback_and_walk(object_tree, motion, chunk_gpu_draw_model_simple_light2, value);
                break;
            }
        } else {
            motion_set_callback_and_walk(object_tree, motion, chunk_gpu_draw_model_simple_light2, value);
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            motion_set_callback_and_walk(object_tree, motion, chunk_cpu_draw_model_effect, value);
            break;
        }
    } else {
        motion_set_callback_and_walk(object_tree, motion, chunk_cpu_draw_model_effect, value);
    }
}

/* --- 0x80293424: draw a tree with a motion (fourth drawer set) --- */

void motion_draw_tree_set4(void *object_tree, void *motion, f32 value) {
    u32 flags;

    light_bank2.lit = 1;

    if (motion_tree_scan_enabled != 0) {
        flags = *(u32 *)object_tree;
        if (!(flags & 0x10000)) {
            chunk_scan_note_tree_features(object_tree);
        }
    }

    flags = *(u32 *)object_tree;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                motion_set_callback_and_walk(object_tree, motion, chunk_gpu_draw_model_bank2, value);
                break;
            }
        } else {
            motion_set_callback_and_walk(object_tree, motion, chunk_gpu_draw_model_bank2, value);
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            motion_set_callback_and_walk(object_tree, motion, chunk_cpu_draw_model_lit_bank2, value);
            break;
        }
    } else {
        motion_set_callback_and_walk(object_tree, motion, chunk_cpu_draw_model_lit_bank2, value);
    }
}

/* --- 0x80293544: draw a tree with a motion and a shape motion --- */

void motion_draw_tree_with_shape(void *object_tree, void *motion, void *shape_motion, f32 value) {
    u32 flags;

    if (skies_scene_live != 0 &&
        skies_scene_take_tree(object_tree, motion, shape_motion, value, SKIES_SCENE_TREE_SHAPED, __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    light_bank1.lit = 1;

    if (motion_tree_scan_enabled != 0) {
        flags = *(u32 *)object_tree;
        if (!(flags & 0x10000)) {
            chunk_scan_note_tree_features(object_tree);
        }
    }

    flags = *(u32 *)object_tree;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                motion_draw_tree_optionally_streamed(object_tree, motion, shape_motion, chunk_gpu_draw_model_bank1, value, value);
                break;
            }
        } else {
            motion_draw_tree_optionally_streamed(object_tree, motion, shape_motion, chunk_gpu_draw_model_bank1, value, value);
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            motion_draw_tree_optionally_streamed(object_tree, motion, shape_motion, chunk_cpu_draw_model_lit_bank1, value, value);
            break;
        }
    } else {
        motion_draw_tree_optionally_streamed(object_tree, motion, shape_motion, chunk_cpu_draw_model_lit_bank1, value, value);
    }
}

/* --- 0x80293690: sample two vectors and two angles from a motion and hand them on --- */

/* The caller-owned input cannot overlap this call's fresh result and output
 * pointer array; state that non-overlap contract as in render_camera_look_through. */
void motion_sample_vectors_and_angles(Values *__restrict source, void *value, f32 scale)
{
    Values result;
    void *outputs[4];

    outputs[0] = &result.first;
    outputs[1] = &result.second;
    outputs[2] = &result.first_short;
    outputs[3] = &result.second_short;
    result.mode = source->mode;
    motion_sample_vector_halfword_record(source, value, outputs, scale);
    render_camera_look_through(&result);
}

/* --- 0x802936E4: sample a two-vector, two-halfword record from a motion --- */

/*
 * Override for src/matching/fn_802936E4.c (sample a two-vector, two-halfword record
 * from a motion): the dispatch record keeps its retail layout (njmotion.h); the
 * decomp's pointer members moved its flags and channel index on the host.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Selects dispatch record 0 and initialises it from the motion and frame
 * (motion_start_record). Flag 1 reads the first vector (motion_read_f32_vector) and flag 0x40 or 8 the
 * second; flags 2/0x20/0x2000, 4 and 0x8000 skip a channel each. Flag 0x80 reads
 * the first halfword and flag 0x100 the second (motion_read_s16_interpolated). A vector or halfword
 * whose channel has no keys, or whose flag is clear, comes from the source record,
 * except the first halfword, which a clear flag 0x80 leaves unwritten.
 */

void motion_sample_vector_halfword_record(Values *source, void *value, void **outputs, f32 scale) {
    u32 flags;
    Vec3f *first = (Vec3f *)outputs[0];
    Vec3f *second = (Vec3f *)outputs[1];
    s16 *first_short = (s16 *)outputs[2];
    s16 *second_short = (s16 *)outputs[3];

    motion_select_dispatch_record(0);
    motion_start_record(value, scale);

    flags = motion_dispatch->flags_20;
    if (flags & 1) {
        if (motion_read_f32_vector(first) == 0) {
            copy_vec3(first, &source->first);
        }
    } else {
        copy_vec3(first, &source->first);
    }

    if ((flags & 2) || (flags & 0x20) || (flags & 0x2000)) {
        motion_dispatch->index_1C++;
    }
    if (flags & 4) {
        motion_dispatch->index_1C++;
    }

    if (flags & 0x40) {
        if (motion_read_f32_vector(second) == 0) {
            copy_vec3(second, &source->second);
        }
    } else if (flags & 8) {
        if (motion_read_f32_vector(second) == 0) {
            copy_vec3(second, &source->second);
        }
    } else {
        copy_vec3(second, &source->second);
    }

    if (flags & 0x8000) {
        motion_dispatch->index_1C++;
    }

    if (flags & 0x80) {
        if (motion_read_s16_interpolated(first_short) == 0) {
            *first_short = source->first_short;
        }
    }

    if (flags & 0x100) {
        if (motion_read_s16_interpolated(second_short) == 0) {
            *second_short = source->second_short;
        }
    } else {
        *second_short = source->second_short;
    }
}

/* --- 0x802938C0: set the per-node callback of the walk --- */

void motion_set_node_callback(RenderNodeCallback callback) {
    node_draw_hook = callback;
}

/* --- 0x802938C8: find the keys around a frame, 16-bit frame numbers --- */

/* Binary search over u16-keyed records (stride bytes apart) for the pair bracketing time;
   returns both records and the fraction between them. */

void motion_find_keys_16bit(u8 *keys, u32 stride, u32 count, void *lower_out, void *upper_out, f32 *fraction, f32 time)
{
    u32 mid;
    u32 high;
    u32 low;
    u16 *lower;
    u16 *upper;
    s16 span;

    high = count;
    low = 0;
    while (high - low > 1) {
        mid = (low + high) >> 1;
        if ((u16)time >= *(u16 *)(keys + mid * stride)) {
            low = mid;
        } else {
            high = mid;
        }
    }
    lower = (u16 *)(keys + low * stride);
    upper = (u16 *)keys;
    if (low < count - 1) {
        upper = (u16 *)(keys + (low + 1) * stride);
    }
    *(u16 **)lower_out = lower;
    *(u16 **)upper_out = upper;
    span = (s16)*upper - (s16)*lower;
    if (span > 0) {
        *fraction = (time - (f32)*lower) / (f32)span;
    } else {
        *fraction = time - (f32)*lower;
    }
}

/* --- 0x802939C4: find the keys around a frame, 32-bit frame numbers --- */

/* Keyframe track helpers: records are stride bytes apart and start with a u32 frame time. */
static inline u32 *KeyAt(u8 *keys, s32 stride, u32 index)
{
    return (u32 *)(keys + index * stride);
}

/* Binary search for the last record whose time is <= key (index 0 when key precedes all). */
static inline u32 FindKey(u8 *keys, s32 stride, u32 count, u32 key)
{
    u32 low;
    u32 high;
    u32 mid;

    high = count;
    low = 0;
    while (high - low > 1) {
        mid = (low + high) >> 1;
        if (key >= *KeyAt(keys, stride, mid)) {
            low = mid;
        } else {
            high = mid;
        }
    }
    return low;
}

/* Bracket time in a u32-keyed track: returns both records and the fraction between them. */
void motion_find_keys_32bit(u8 *keys, u32 stride, u32 count, void *lower_out, void *upper_out, f32 *fraction, f32 time)
{
    u32 low;
    u32 *lower;
    u32 *upper;
    s32 span;

    low = FindKey(keys, stride, count, ppc_fp2unsigned(time)); /* skies: retail __cvt_fp2unsigned */
    lower = KeyAt(keys, stride, low);
    if (low < count - 1) {
        upper = KeyAt(keys, stride, low + 1);
    } else {
        upper = (u32 *)keys;
    }
    *(u32 **)lower_out = lower;
    *(u32 **)upper_out = upper;
    span = *upper - *lower;
    if (span > 0) {
        *fraction = (time - (f32)*lower) / (f32)span;
    } else {
        *fraction = time - (f32)*lower;
    }
}

/* --- 0x80293AF4: binary search for the last key at or before a frame --- */

u32 motion_search_last_key(u32 *base, u32 stride, u32 high, u32 key) {
    u32 low = 0;

    while (high - low > 1) {
        u32 mid = (low + high) >> 1;
        u32 value = *(u32 *)((u8 *)base + mid * stride);

        if (key >= value) {
            low = mid;
        } else {
            high = mid;
        }
    }

    return low;
}

/* --- 0x80293B34: select a dispatch record --- */

void motion_select_dispatch_record(s32 index) {
    index *= sizeof(SkiesNjDispatch);
    motion_dispatch = (SkiesNjDispatch *)((u8 *)motion_dispatch_records + index);
}

/* --- 0x80293B4C: start the selected record on a motion at a frame --- */

static inline void finish_state(u32 selector)
{
    u32 first;

    first = motion_dispatch->node_00;
    motion_dispatch->keys_0C = first;
    motion_dispatch->counts_10 = first + motion_dispatch->keys_size_04;
    motion_dispatch->index_1C = 0;
    motion_dispatch->interpolate_24 = motion_vector_interpolators[selector];
    motion_dispatch->interpolate_28 = motion_s32_angle_interpolators[selector];
    motion_dispatch->interpolate_2C = motion_one_angle_interpolators;
    motion_dispatch->interpolate_30 = motion_s16_angle_readers[selector];
}

void motion_start_record(MotionHeader *input, f32 value)
{
    u32 step;
    u32 selector;

    if (input == 0) {
        input = &default_motion_header;
    }
    selector = (input->interpolation & 0xC0) > 0;

    motion_dispatch->node_00 = input->nodes;
    motion_dispatch->frame_count_18 = input->frame_count;
    motion_dispatch->flags_20 = input->type;
    motion_dispatch->frame_14 = value;
    motion_dispatch->index_1C = 0;
    step = (input->interpolation & ~0xC0) * 4;
    motion_dispatch->keys_size_04 = step;
    motion_dispatch->node_size_08 = step + step;
    finish_state(selector);
}

/* --- 0x80293C2C: step the record to the next node's channels --- */

void motion_step_record(void) {
    SkiesNjDispatch *state = motion_dispatch;
    u32 zero = 0;
    u32 node;

    node = state->node_00;
    node += state->node_size_08;
    state->node_00 = node;
    motion_dispatch->keys_0C = node;
    state = motion_dispatch;
    state->counts_10 = node + state->keys_size_04;
    motion_dispatch->index_1C = zero;
}

/* --- 0x80293C68: read the next motion channel as one s16 value, nearest key --- */

/*
 * Override for src/matching/fn_80293C68.c (read the next motion channel as one s16
 * value, nearest key): the dispatch record keeps its retail layout (njmotion.h), so
 * the key and count cursors are guest addresses, as are the key array addresses
 * they lead to (the POF0 relocation resolved them).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Takes the next channel of the active dispatch record (motion_dispatch): with keys,
 * motion_s16_nearest_at writes the halfword of the bracketing key nearer the frame, the
 * channel index advances and the result is 1; without keys the index advances and
 * the result is 0.
 */

u32 motion_read_s16_nearest(void *arg) {
    SkiesNjDispatch *state = motion_dispatch;
    u32 index = state->index_1C;
    void *item = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);

    if (item != 0) {
        motion_s16_nearest_at(item, ((u32 *)HOST(state->counts_10))[index], arg, state->frame_14);
        motion_dispatch->index_1C++;
        return 1;
    }

    state->index_1C = index + 1;
    return 0;
}

/* --- 0x80293CD8: read the next motion channel as a quaternion --- */

/*
 * Override for src/matching/fn_80293CD8.c (read the next motion channel as a
 * quaternion): the dispatch record keeps its retail layout (njmotion.h), so the key
 * and count cursors are guest addresses, as are the key array addresses they lead
 * to (the POF0 relocation resolved them).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Takes the next channel of the active dispatch record (motion_dispatch): with keys,
 * motion_quaternion_at blends the two bracketing quaternion keys (vector_blend) at the frame,
 * the channel index advances and the result is 1; without keys the index advances
 * and the result is 0.
 */

u32 motion_read_quaternion(void *arg) {
    SkiesNjDispatch *state = motion_dispatch;
    u32 index = state->index_1C;
    void *item = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);

    if (item != 0) {
        motion_quaternion_at(item, ((u32 *)HOST(state->counts_10))[index], arg, state->frame_14);
        motion_dispatch->index_1C++;
        return 1;
    }

    state->index_1C = index + 1;
    return 0;
}

/* --- 0x80293D48: read the next motion channel as s16 angles --- */

/*
 * Override for src/matching/fn_80293D48.c (read the next motion channel as s16
 * angles): the dispatch record keeps its retail layout (njmotion.h), so the key and
 * count cursors are guest addresses, as are the key array addresses they lead to
 * (the POF0 relocation resolved them); the interpolator slot +0x30 holds the
 * function's retail address and is called through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Takes the next channel of the active dispatch record (motion_dispatch): with keys,
 * the record's s16-angle interpolator (+0x30, motion_s16_angles_at) fills the three angles
 * at the frame, the channel index advances and the result is 1; without keys the
 * index advances and the result is 0.
 */

u32 motion_read_s16_angles(void *arg) {
    SkiesNjDispatch *state = motion_dispatch;
    u32 index = state->index_1C;
    void *item = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);

    if (item != 0) {
        ((SkiesNjInterpolator)HOST(state->interpolate_30))(item, ((u32 *)HOST(state->counts_10))[index],
            arg, state->frame_14);
        motion_dispatch->index_1C++;
        return 1;
    }

    state->index_1C = index + 1;
    return 0;
}

/* --- 0x80293DC0: read the next motion channel as s32 angles --- */

/*
 * Override for src/matching/fn_80293DC0.c (read the next motion channel as s32
 * angles): the dispatch record keeps its retail layout (njmotion.h), so the key and
 * count cursors are guest addresses, as are the key array addresses they lead to
 * (the POF0 relocation resolved them); the interpolator slot +0x28 holds the
 * function's retail address and is called through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Takes the next channel of the active dispatch record (motion_dispatch): with keys,
 * the record's angle interpolator (+0x28, motion_s32_angles_at) fills the three angles at
 * the frame, the channel index advances and the result is 1; without keys the index
 * advances and the result is 0.
 */

u32 motion_read_s32_angles(void *arg) {
    SkiesNjDispatch *state = motion_dispatch;
    u32 index = state->index_1C;
    void *item = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);

    if (item != 0) {
        ((SkiesNjInterpolator)HOST(state->interpolate_28))(item, ((u32 *)HOST(state->counts_10))[index],
            arg, state->frame_14);
        motion_dispatch->index_1C++;
        return 1;
    }

    state->index_1C = index + 1;
    return 0;
}

/* --- 0x80293E38: read the next motion channel as one s16 value, interpolated --- */

/*
 * Override for src/matching/fn_80293E38.c (read the next motion channel as one s16
 * value, interpolated): the dispatch record keeps its retail layout (njmotion.h),
 * so the key and count cursors are guest addresses, as are the key array addresses
 * they lead to (the POF0 relocation resolved them).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Takes the next channel of the active dispatch record (motion_dispatch): with keys,
 * motion_s16_value_at interpolates the halfword of the bracketing keys at the frame, the
 * channel index advances and the result is 1; without keys the index advances and
 * the result is 0.
 */

u32 motion_read_s16_interpolated(void *arg) {
    SkiesNjDispatch *state = motion_dispatch;
    u32 index = state->index_1C;
    void *item = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);

    if (item != 0) {
        motion_s16_value_at(item, ((u32 *)HOST(state->counts_10))[index], arg, state->frame_14);
        motion_dispatch->index_1C++;
        return 1;
    }

    state->index_1C = index + 1;
    return 0;
}

/* --- 0x80293EA8: read the next motion channel as an f32 vector --- */

/*
 * Override for src/matching/fn_80293EA8.c (read the next motion channel as an f32
 * vector): the dispatch record keeps its retail layout (njmotion.h), so the key and
 * count cursors are guest addresses, as are the key array addresses they lead to
 * (the POF0 relocation resolved them); the interpolator slot +0x24 holds the
 * function's retail address and is called through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Takes the next channel of the active dispatch record (motion_dispatch): with keys,
 * the record's vector interpolator (+0x24: motion_f32_vector_at linear, motion_f32_vector_spline_at spline)
 * fills the three floats at the frame, the channel index advances and the result is
 * 1; without keys the index advances and the result is 0.
 */

u32 motion_read_f32_vector(void *arg) {
    SkiesNjDispatch *state = motion_dispatch;
    u32 index = state->index_1C;
    void *item = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);

    if (item != 0) {
        ((SkiesNjInterpolator)HOST(state->interpolate_24))(item, ((u32 *)HOST(state->counts_10))[index],
            arg, state->frame_14);
        motion_dispatch->index_1C++;
        return 1;
    }

    state->index_1C = index + 1;
    return 0;
}

/* --- 0x80293F20: f32 vector at a frame, spline through four keys --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline VectorKey *VectorKeyAt(VectorKey *keys, u32 index)
{
    return &keys[index];
}

/*
 * posed_unseen_by_ticks (port; the 2.0 scene path, SKIES_SCENE=poses=1).
 * Game: a model drawn posed half way between two ticks (skies_scene_posing), at a frame between
 *   two keys.
 * In: the two keys' frames and how far between them the pose's frame is.
 * Out: 1 when neither tick's frame lies between the keys: the game never shows what its blend
 *   gives there. With keys further apart than the ticks it does, and the pose must blend as it does.
 * Side effects: none.
 * Confirmed: Vyse in Rain of Swords (battles.py moves card40 7 83 --lineup 0,1,4,5, tick 30838,
 *   2026-12-25): an arm's keys three frames and 74 degrees apart, one frame a tick; turned the
 *   short way half way between them, the arm left the way it goes and its sword hung below it.
 */
static int posed_unseen_by_ticks(s32 first, s32 second, f32 fraction)
{
    const f32 span = second > first ? (f32)(second - first) : 1.0f; /* the last key leads to the first over a frame */
    const f32 reach = 0.5f * skies_scene_posing_step + 0.001f;
    return fraction * span <= reach && (1.0f - fraction) * span <= reach;
}

/*
 * posed_past_a_jump (port; the 2.0 scene path, SKIES_SCENE=poses=1).
 * Game: a node's place while its model is drawn posed half way between two ticks
 *   (skies_scene_posing), at a frame the game never asks for. The curve through four keys leans
 *   away from a jump beside it, by a sixteenth of the jump half way. The game doesn't show it
 *   where it stops on each key.
 * In: the four keys in order: the frame lies between the second and the third.
 * Out: 1 when the step before or after is a jump, more than four times the other two steps
 *   together: the place then goes straight from the second key to the third.
 * Side effects: none.
 * Confirmed: a bird enemy of Glacia (battles.py zone card40 --zone 2 --policy cover, tick 2737,
 *   2026-12-25): its root stands from frame 17 to 18 and is 16.4 higher at 19; posed at 17.5 it
 *   was 1.15 too low, its feet in the floor.
 */
static int posed_past_a_jump(const f32 *previous, const f32 *current, const f32 *next, const f32 *following)
{
    const f32 *const keys[4] = {previous, current, next, following};
    f32 step[3];
    int i;
    for (i = 0; i < 3; i++) {
        const f32 x = keys[i + 1][0] - keys[i][0];
        const f32 y = keys[i + 1][1] - keys[i][1];
        const f32 z = keys[i + 1][2] - keys[i][2];
        step[i] = __builtin_sqrtf(x * x + y * y + z * z);
    }
    return step[2] > 4.0f * (step[0] + step[1]) || step[0] > 4.0f * (step[1] + step[2]);
}

/* Cyclic cubic interpolation over four neighboring keys. Nonpositive signed
   time spans use a unit denominator, as recorded in the retail scale pair. */
void motion_f32_vector_spline_at(VectorKey *keys, u32 count, f32 *out, f32 frame)
{
    VectorKey *current;
    VectorKey *next;
    VectorKey *previous;
    VectorKey *following;
    f32 scales[2] = { 1.0f, 1.0f };
    u32 index;
    s32 delta;
    f32 t;
    f32 t2;
    f32 t3;
    f32 previous_weight;
    f32 current_weight;
    f32 next_weight;
    f32 following_weight;

    index = motion_search_last_key((u32 *)keys, 0x10, count, fn_8025A1A4(frame));
    previous = VectorKeyAt(keys, (index + count - 1) % count);
    next = VectorKeyAt(keys, (index + 1) % count);
    current = VectorKeyAt(keys, index);
    following = VectorKeyAt(keys, (index + 2) % count);
    delta = next->frame - current->frame;
    scales[1] = (u32)delta;
    t = (frame - current->frame) / scales[delta > 0];
    if (skies_scene_posing != 0 && posed_unseen_by_ticks((s32)current->frame, (s32)next->frame, t) &&
        posed_past_a_jump(previous->value, current->value, next->value, following->value)) {
        out[0] = current->value[0] + t * (next->value[0] - current->value[0]);
        out[1] = current->value[1] + t * (next->value[1] - current->value[1]);
        out[2] = current->value[2] + t * (next->value[2] - current->value[2]);
        return; /* port */
    }
    t2 = t * t;
    t3 = t2 * t;
    previous_weight = 0.5f * ((-t3 + 2.0f * t2) - t);
    current_weight = 1.0f + (1.5f * t3 - 2.5f * t2);
    next_weight = 0.5f * t + (-1.5f * t3 + 2.0f * t2);
    following_weight = 0.5f * (t3 - t2);
    out[0] = previous_weight * previous->value[0] + current_weight * current->value[0] +
             next_weight * next->value[0] + following_weight * following->value[0];
    out[1] = previous_weight * previous->value[1] + current_weight * current->value[1] +
             next_weight * next->value[1] + following_weight * following->value[1];
    out[2] = previous_weight * previous->value[2] + current_weight * current->value[2] +
             next_weight * next->value[2] + following_weight * following->value[2];
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80294100: s16 value at a frame, nearest key --- */

void motion_s16_nearest_at(void *item, u32 value, u16 *out, f32 scale)
{
    f32 metric;
    ShortKey *first;
    ShortKey *second;

    motion_find_keys_16bit(item, 4, value, &first, &second, &metric, scale);
    if (metric <= 1.0f) {
        *out = first->value;
    } else {
        *out = second->value;
    }
}

/* --- 0x80294170: s16 value at a frame --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void motion_s16_value_at(void *item, u32 value, s16 *out, f32 scale)
{
    f32 metric;
    s16 first_value;
    s16 second_value;
    s16 difference;
    void *first;
    void *second;

    motion_find_keys_16bit(item, 4, value, &first, &second, &metric, scale);
    first_value = *(s16 *)((char *)first + 2);
    second_value = *(s16 *)((char *)second + 2);
    difference = second_value - first_value;
    *out = first_value + metric * difference;
}

#pragma STDC FP_CONTRACT OFF

/*
 * posed_keys_note, posed_turn (port; the 2.0 scene path, SKIES_SCENE=poses=1).
 * Game: a node's rotation while its model is drawn posed half way between two ticks
 *   (skies_scene_posing, scene_hooks.h), at a frame the game never asks for.
 *   A motion's angle keys are blended angle by angle. Two keys can hold nearly one rotation in
 *   quite different angles (a half turn on two axes for one on the third); half way between
 *   those is another rotation altogether, and a walker folds over for one picture. The game
 *   doesn't show it, since such keys lie a frame apart and it stops on each of them.
 * In: the two keys' angles and how far between them the frame is; then the angles they blended
 *   to and their order (motion_resolve_node's result). Keys the ticks stop between are left
 *   to the game's blend (posed_unseen_by_ticks).
 * Out: posed_turn: 1 with the rotation in `rot` when the blended angles are away from the turn
 *   that leads from one key to the other; 0 when they are good. Between keys half a turn apart
 *   nothing says which way round it goes, so there it is the later key's rotation.
 * Side effects: none outside a pose.
 * Confirmed: every vertex of every pose of three sessions measured against the line between the
 *   ticks (2026-12-24): Blackbeard's story, ticks 6956 to 6989 (motion frames 2.5, 4.5, 8.5 and
 *   35.5), was up to 19.9 units off where its vertices moved 2. Eternes' ice (moves0145, tick
 *   16569): 27 shards, pointed at both ends, whose keys turn some of them end for end (3.141 radians or
 *   more, 14 joints), so the ticks look alike and any turn between the keys lies on its side. A turn a little
 *   short of that has a way round: Aika's hand goes 2.903 radians in a tick (zone 2 of the late game, tick
 *   45502), and held at the tick's turn on an arm half way, its boomerang hung in the air beside it.
 */
static struct {
    s32 first[3], second[3];
    f32 fraction;
    int known;
} posed_keys;

static void posed_keys_note(const s32 *first, const s32 *second, f32 fraction, int unseen)
{
    int i;
    for (i = 0; i < 3; i++) {
        posed_keys.first[i] = first[i];
        posed_keys.second[i] = second[i];
    }
    posed_keys.fraction = fraction;
    posed_keys.known = unseen;
}

static f32 quaternion_dot(const f32 *a, const f32 *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

/* The angle between two rotations, in radians. */
static f32 turn_between(const f32 *a, const f32 *b)
{
    f32 dot = __builtin_fabsf(quaternion_dot(a, b));
    return dot < 1.0f ? 2.0f * __builtin_acosf(dot) : 0.0f;
}

static s32 posed_turn(s32 *blended, s32 order, f32 *rot)
{
    void (*const from_angles)(s32 *, f32 *) =
        order == 0 ? quaternion_from_euler : quaternion_from_euler_other_order;
    f32 first[4], second[4], had[4], between[4];
    f32 turn, half, scale, limit, a, b;
    long long apart;
    int i;

    if (posed_keys.known == 0 || posed_keys.fraction <= 0.0f || posed_keys.fraction >= 1.0f) {
        return 0;
    }
    /* Keys whose angles differ by 0.3 radians in all (3128 of 65536) blend within 0.003 of the turn, whatever the
     * angles are, and the limit below is 0.02 at least: most joints, most ticks. */
    apart = 0;
    for (i = 0; i < 3; i++) {
        s32 difference = posed_keys.second[i] - posed_keys.first[i];
        difference = motion_angle_no_wrap != 0 ? difference : (s16)difference;
        apart += difference < 0 ? -(long long)difference : difference;
    }
    if (apart <= 3128) {
        return 0;
    }
    from_angles(posed_keys.first, first);
    from_angles(posed_keys.second, second);
    from_angles(blended, had);
    turn = turn_between(first, second);
    if (turn > 3.1f) { /* half a turn, but for what the angles' 16 bits lose */
        for (i = 0; i < 4; i++) {
            rot[i] = second[i];
        }
        return 1;
    }
    half = 0.5f * turn;
    a = 1.0f - posed_keys.fraction;
    b = posed_keys.fraction;
    if (turn > 0.01f) {
        scale = 1.0f / __builtin_sinf(half);
        a = __builtin_sinf(a * half) * scale;
        b = __builtin_sinf(b * half) * scale;
    }
    if (quaternion_dot(first, second) < 0.0f) {
        b = -b;
    }
    for (i = 0; i < 4; i++) {
        between[i] = a * first[i] + b * second[i];
    }
    limit = 0.25f * turn < 0.15f ? 0.25f * turn + 0.02f : 0.17f;
    if (turn_between(had, between) <= limit) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        rot[i] = between[i];
    }
    return 1;
}

/* --- 0x80294210: s16 angles at a frame --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void motion_s16_angles_at(void *item, u32 value, s16 *out, f32 scale)
{
    f32 metric;
    s16 first_value;
    s16 second_value;
    s16 difference;
    ShortAnglesKey *first;
    ShortAnglesKey *second;

    motion_find_keys_16bit(item, 8, value, &first, &second, &metric, scale);
    if (skies_scene_posing != 0) { /* port: posed_turn */
        const s32 from[3] = {first->x, first->y, first->z}, to[3] = {second->x, second->y, second->z};
        posed_keys_note(from, to, metric, posed_unseen_by_ticks(first->frame, second->frame, metric));
    }
    first_value = first->x;
    second_value = second->x;
    difference = second_value - first_value;
    out[0] = first_value + metric * difference;

    first_value = first->y;
    second_value = second->y;
    difference = second_value - first_value;
    out[1] = first_value + metric * difference;

    first_value = first->z;
    second_value = second->z;
    difference = second_value - first_value;
    out[2] = first_value + metric * difference;
}

#pragma STDC FP_CONTRACT OFF

/* --- 0x80294360: s32 angles at a frame --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void motion_s32_angles_at(void *item, u32 value, s32 *out, f32 scale)
{
    f32 metric;
    AnglesKey *first;
    AnglesKey *second;

    motion_find_keys_32bit(item, 0x10, value, &first, &second, &metric, scale);
    if (skies_scene_posing != 0) { /* port: posed_turn */
        posed_keys_note(first->value, second->value, metric,
                        posed_unseen_by_ticks((s32)first->frame, (s32)second->frame, metric));
    }
    if (motion_angle_no_wrap != 0) {
        out[0] = first->value[0] + metric * (second->value[0] - first->value[0]);
        out[1] = first->value[1] + metric * (second->value[1] - first->value[1]);
        out[2] = first->value[2] + metric * (second->value[2] - first->value[2]);
    } else {
        s16 difference;

        difference = second->value[0] - first->value[0];
        out[0] = first->value[0] + metric * difference;
        difference = second->value[1] - first->value[1];
        out[1] = first->value[1] + metric * difference;
        difference = second->value[2] - first->value[2];
        out[2] = first->value[2] + metric * difference;
    }
}

#pragma STDC FP_CONTRACT OFF

/* --- 0x802945C4: one s32 angle at a frame --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void motion_s32_angle_at(void *item, u32 value, s32 *out, f32 scale)
{
    f32 metric;
    AngleKey *first;
    AngleKey *second;

    motion_find_keys_32bit(item, 8, value, &first, &second, &metric, scale);
    if (motion_angle_no_wrap != 0) {
        *out = first->value + metric * (second->value - first->value);
    } else {
        s16 difference;

        difference = second->value - first->value;
        *out = first->value + metric * difference;
    }
}

#pragma STDC FP_CONTRACT OFF

/* --- 0x802946D0: f32 vector at a frame --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void motion_f32_vector_at(void *item, u32 value, f32 *out, f32 scale)
{
    f32 metric;
    VectorKey *first;
    VectorKey *second;

    motion_find_keys_32bit(item, 0x10, value, &first, &second, &metric, scale);
    out[0] = first->value[0] + metric * (second->value[0] - first->value[0]);
    out[1] = first->value[1] + metric * (second->value[1] - first->value[1]);
    out[2] = first->value[2] + metric * (second->value[2] - first->value[2]);
}

#pragma STDC FP_CONTRACT OFF

/* --- 0x80294770: quaternion at a frame --- */

void motion_quaternion_at(void *item, u32 value, f32 *out, f32 scale)
{
    f32 metric;
    QuaternionKey *first;
    QuaternionKey *second;

    motion_find_keys_32bit(item, 0x14, value, &first, &second, &metric, scale);
    vector_blend(first->value, second->value, out, metric);
}

/* --- 0x802947CC: set whether s32 angles blend unwrapped --- */

void motion_set_unwrapped_blend(int value) {
    motion_angle_no_wrap = value;
}

/* --- 0x802947D4: apply a node's transform blended from two linked motions --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void motion_apply_node_linked(void *item) {
    f32 pos_out[3];
    f32 scale_out[3];
    f32 rot_out[4];
    f32 rot1[4];
    s32 angles1[3];
    f32 scale1[3];
    f32 pos1[3];
    f32 rot0[4];
    s32 angles0[3];
    f32 scale0[3];
    f32 pos0[3];
    f32 inverse_blend;
    f32 blend;
    u16 saved_flags;
    s32 kind1;
    s32 kind0;

    blend = motion_link_blend;
    inverse_blend = 1.0f - blend;

    motion_select_dispatch_record(1);
    kind1 = motion_resolve_node(item, pos1, angles1, scale1, rot1);
    if (motion_has_visibility != 0) {
        saved_flags = motion_node_visibility;
    }

    motion_select_dispatch_record(0);
    kind0 = motion_resolve_node(item, pos0, angles0, scale0, rot0);
    if (motion_has_visibility != 0) {
        if (blend < 1.0f) {
            motion_node_visibility = saved_flags;
        }
    }

    if (kind0 != 2) {
        if (kind0 == 0) {
            quaternion_from_euler(angles0, rot0);
        } else {
            quaternion_from_euler_other_order(angles0, rot0);
        }
    }

    if (kind1 != 2) {
        if (kind1 == 0) {
            quaternion_from_euler(angles1, rot1);
        } else {
            quaternion_from_euler_other_order(angles1, rot1);
        }
    }

    pos_out[0] = (pos0[0] * inverse_blend) + (pos1[0] * blend);
    pos_out[1] = (pos0[1] * inverse_blend) + (pos1[1] * blend);
    pos_out[2] = (pos0[2] * inverse_blend) + (pos1[2] * blend);
    scale_out[0] = (scale0[0] * inverse_blend) + (scale1[0] * blend);
    scale_out[1] = (scale0[1] * inverse_blend) + (scale1[1] * blend);
    scale_out[2] = (scale0[2] * inverse_blend) + (scale1[2] * blend);

    vector_blend(rot0, rot1, rot_out, blend);
    render_matrix_current_translate(pos_out);
    render_matrix_current_rotate_quaternion(rot_out);
    render_matrix_current_scale(scale_out);
}

#pragma STDC FP_CONTRACT OFF

/* --- 0x802949A4: set up both motion dispatch records from a link of two motions --- */

/*
 * Override for src/matching/fn_802949A4.c (set up both motion dispatch records from a
 * link of two motions): the link keeps its retail 0x10 bytes (SkiesNjMotionLink,
 * njmotion.h), so its two motion words are guest addresses, read through HOST();
 * model_draw_blended_motions passes the link route_object_draw_blended built.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Sets up dispatch record 1 from the second motion at the second frame and record 0
 * from the first at the first frame (motion_select_dispatch_record, motion_setup_active_record), then keeps the
 * blend weight in motion_link_blend.
 */

void motion_setup_linked_records(SkiesNjMotionLink *pair, f32 value) {
    motion_select_dispatch_record(1);
    motion_setup_active_record(HOST(pair->second_04), pair->second_frame_0C);
    motion_select_dispatch_record(0);
    motion_setup_active_record(HOST(pair->first_00), pair->first_frame_08);
    motion_link_blend = value;
}

/* --- 0x80294A0C: walk and draw a tree with two linked motions --- */

void motion_walk_tree_linked(NjObject *node) {
    NjObject *node0;
    NjObject *node1;
    NjObject *node2;
    NjObject *node3;
    NjObject *node4;
    void *field_4;
    NjObject saved0;
    NjObject saved1;
    NjObject saved2;
    NjObject saved3;
    NjObject saved4;

    node0 = node;
    do {
        render_matrix_push();
        motion_apply_node_linked(node0);
        if (motion_has_visibility != 0) {
            saved0 = *node0;
            motion_apply_visibility(&node0->flags);
        }
        if (node_draw_hook != 0) {
            node_draw_hook(node0);
        }
        field_4 = ((void *)skies_host_address(node0->model));
        if (field_4 != 0 && !(node0->flags & 8)) {
            node_render_dispatch->callback(field_4);
        }
        if (motion_has_visibility != 0) {
            *node0 = saved0;
        }

        node1 = ((NjObject *)skies_host_address(node0->child));
        if (node1 != 0) {
            do {
                render_matrix_push();
                motion_apply_node_linked(node1);
                if (motion_has_visibility != 0) {
                    saved1 = *node1;
                    motion_apply_visibility(&node1->flags);
                }
                if (node_draw_hook != 0) {
                    node_draw_hook(node1);
                }
                field_4 = ((void *)skies_host_address(node1->model));
                if (field_4 != 0 && !(node1->flags & 8)) {
                    node_render_dispatch->callback(field_4);
                }
                if (motion_has_visibility != 0) {
                    *node1 = saved1;
                }

                node2 = ((NjObject *)skies_host_address(node1->child));
                if (node2 != 0) {
                    do {
                        render_matrix_push();
                        motion_apply_node_linked(node2);
                        if (motion_has_visibility != 0) {
                            saved2 = *node2;
                            motion_apply_visibility(&node2->flags);
                        }
                        if (node_draw_hook != 0) {
                            node_draw_hook(node2);
                        }
                        field_4 = ((void *)skies_host_address(node2->model));
                        if (field_4 != 0 && !(node2->flags & 8)) {
                            node_render_dispatch->callback(field_4);
                        }
                        if (motion_has_visibility != 0) {
                            *node2 = saved2;
                        }

                        node3 = ((NjObject *)skies_host_address(node2->child));
                        if (node3 != 0) {
                            do {
                                render_matrix_push();
                                motion_apply_node_linked(node3);
                                if (motion_has_visibility != 0) {
                                    saved3 = *node3;
                                    motion_apply_visibility(&node3->flags);
                                }
                                if (node_draw_hook != 0) {
                                    node_draw_hook(node3);
                                }
                                field_4 = ((void *)skies_host_address(node3->model));
                                if (field_4 != 0 && !(node3->flags & 8)) {
                                    node_render_dispatch->callback(field_4);
                                }
                                if (motion_has_visibility != 0) {
                                    *node3 = saved3;
                                }

                                node4 = ((NjObject *)skies_host_address(node3->child));
                                if (node4 != 0) {
                                    do {
                                        render_matrix_push();
                                        motion_apply_node_linked(node4);
                                        if (motion_has_visibility != 0) {
                                            saved4 = *node4;
                                            motion_apply_visibility(&node4->flags);
                                        }
                                        if (node_draw_hook != 0) {
                                            node_draw_hook(node4);
                                        }
                                        field_4 = ((void *)skies_host_address(node4->model));
                                        if (field_4 != 0 && !(node4->flags & 8)) {
                                            node_render_dispatch->callback(field_4);
                                        }
                                        if (motion_has_visibility != 0) {
                                            *node4 = saved4;
                                        }
                                        if (node4->child != 0) {
                                            motion_walk_tree_linked(((NjObject *)skies_host_address(node4->child)));
                                        }
                                        render_matrix_pop();
                                        node4 = ((NjObject *)skies_host_address(node4->next));
                                    } while (node4 != 0);
                                }
                                render_matrix_pop();
                                node3 = ((NjObject *)skies_host_address(node3->next));
                            } while (node3 != 0);
                        }
                        render_matrix_pop();
                        node2 = ((NjObject *)skies_host_address(node2->next));
                    } while (node2 != 0);
                }
                render_matrix_pop();
                node1 = ((NjObject *)skies_host_address(node1->next));
            } while (node1 != 0);
        }
        render_matrix_pop();
        node0 = ((NjObject *)skies_host_address(node0->next));
    } while (node0 != 0);
}

/* --- 0x80295140: set up two linked motions and a model drawer, then walk a tree --- */

void motion_setup_linked_and_walk(void *object_tree, void *motion_link, void (*callback)(void), f32 value) {
    motion_setup_linked_records(motion_link, value);
    node_render_dispatch->callback = (void (*)(void *))callback;
    motion_walk_tree_linked(object_tree);
}

/* --- 0x8029518C: hide or show a node by the motion's visibility channel --- */

void motion_apply_visibility(u32 *flags) {
    if (motion_has_visibility == 0) {
        return;
    }

    if ((motion_node_visibility & 1) != 0) {
        *flags |= 8;
        return;
    }

    *flags &= ~8u;
}

/* --- 0x802951C4: a reader for a channel the motion lacks: angles --- */

int motion_missing_angles_reader(void) {
    return 0;
}

/* --- 0x802951CC: a reader for a channel the motion lacks: position or scale --- */

int motion_missing_vector_reader(void) {
    return 0;
}

/* --- 0x802951D4: resolve a node's position, rotation and scale from the active motion --- */

/*
 * Override for src/matching/fn_802951D4.c (resolve a node's position, rotation and
 * scale from the active motion): the dispatch record keeps its retail layout
 * (njmotion.h), so its five readers at +0x34..+0x44 are 32-bit slots holding the
 * functions' retail addresses (motion_setup_active_record stores them) and are called through
 * HOST(); the decomp's function pointers read them at host offsets, which held NULL.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * The result starts as node flag 0x20 >> 5. With flag 0x40 clear it tries the
 * position reader, then the angle reader, the s16 angle reader (widened to s32) or
 * the quaternion reader, then the scale reader; each falls back to the node's
 * position, quaternion (flag 0x400, result 2) or angles, and scale. With
 * motion_has_visibility set, a failed motion_read_s16_nearest(&motion_node_visibility) copies node flag 8 into bit
 * 0 of motion_node_visibility; motion_step_record then moves to the next node. With flag 0x40 set the
 * node's own values are copied.
 */

s32 motion_resolve_node(NjObject *node, f32 *pos, s32 *angles, f32 *scale, f32 *rot) {
    SkiesNjDispatch *state;
    s32 (*read_angles)(s32 *);
    s32 (*read_short_angles)(s16 *);
    s32 (*read_rot)(f32 *);
    s16 short_angles[3];
    s32 result;

    result = (s32)((node->flags & 0x20) >> 5);

    if ((node->flags & 0x40) == 0) {
        if (((s32 (*)(f32 *))HOST(motion_dispatch->read_pos_34))(pos) == 0) {
            pos[0] = node->pos[0];
            pos[1] = node->pos[1];
            pos[2] = node->pos[2];
        }

        state = motion_dispatch;
        read_angles = (s32 (*)(s32 *))HOST(state->read_angles_38);
        if (read_angles != 0) {
            posed_keys.known = 0;
            if (read_angles(angles) != 0) {
                result = (s32)((node->flags & 0x20) >> 5);
                if (skies_scene_posing != 0 && posed_turn(angles, result, rot) != 0) {
                    result = 2; /* port: a pose between two ticks */
                }
            } else if ((node->flags & 0x400) != 0) {
                result = 2;
                rot[3] = node->quat_w;
                rot[0] = node->rot.quat[0];
                rot[1] = node->rot.quat[1];
                rot[2] = node->rot.quat[2];
            } else {
                angles[0] = node->rot.angles[0];
                angles[1] = node->rot.angles[1];
                angles[2] = node->rot.angles[2];
                result = (s32)((node->flags & 0x20) >> 5);
            }
        } else if ((read_short_angles = (s32 (*)(s16 *))HOST(state->read_short_angles_44)) != 0) {
            posed_keys.known = 0;
            if (read_short_angles(short_angles) != 0) {
                angles[0] = short_angles[0];
                angles[1] = short_angles[1];
                angles[2] = short_angles[2];
                result = (s32)((node->flags & 0x20) >> 5);
                if (skies_scene_posing != 0 && posed_turn(angles, result, rot) != 0) {
                    result = 2; /* port: a pose between two ticks */
                }
            } else if ((node->flags & 0x400) != 0) {
                result = 2;
                rot[3] = node->quat_w;
                rot[0] = node->rot.quat[0];
                rot[1] = node->rot.quat[1];
                rot[2] = node->rot.quat[2];
            } else {
                angles[0] = node->rot.angles[0];
                angles[1] = node->rot.angles[1];
                angles[2] = node->rot.angles[2];
                result = (s32)((node->flags & 0x20) >> 5);
            }
        } else if ((read_rot = (s32 (*)(f32 *))HOST(state->read_rot_40))(rot) != 0) {
            result = 2;
        } else if ((node->flags & 0x400) != 0) {
            result = 2;
            rot[3] = node->quat_w;
            rot[0] = node->rot.quat[0];
            rot[1] = node->rot.quat[1];
            rot[2] = node->rot.quat[2];
        } else {
            angles[0] = node->rot.angles[0];
            angles[1] = node->rot.angles[1];
            angles[2] = node->rot.angles[2];
            result = (s32)((node->flags & 0x20) >> 5);
        }

        if (((s32 (*)(f32 *))HOST(motion_dispatch->read_scale_3C))(scale) == 0) {
            scale[0] = node->scale[0];
            scale[1] = node->scale[1];
            scale[2] = node->scale[2];
        }

        if (motion_has_visibility != 0) {
            if (motion_read_s16_nearest(&motion_node_visibility) == 0) {
                if ((node->flags & 8) != 0) {
                    motion_node_visibility |= 1;
                } else {
                    motion_node_visibility &= ~1u;
                }
            }
        }

        motion_step_record();
    } else {
        pos[0] = node->pos[0];
        pos[1] = node->pos[1];
        pos[2] = node->pos[2];
        scale[0] = node->scale[0];
        scale[1] = node->scale[1];
        scale[2] = node->scale[2];

        if ((node->flags & 0x400) != 0) {
            result = 2;
            rot[3] = node->quat_w;
            rot[0] = node->rot.quat[0];
            rot[1] = node->rot.quat[1];
            rot[2] = node->rot.quat[2];
        } else {
            angles[0] = node->rot.angles[0];
            angles[1] = node->rot.angles[1];
            angles[2] = node->rot.angles[2];
            result = (s32)((node->flags & 0x20) >> 5);
        }
    }

    if (skies_scene_turned != 0) { /* port: SKIES_SCENE=turns=1 */
        f32 turned[4];
        if (result == 2) {
            skies_scene_turned(node, rot);
        } else {
            (result == 0 ? quaternion_from_euler : quaternion_from_euler_other_order)(angles, turned);
            skies_scene_turned(node, turned);
        }
    }
    return result;
}

/* --- 0x802954EC: apply a node's transform from the active motion --- */

/*
 * A character with see-through strips is drawn twice by scene_render_layered_pass
 * (src/engine/graphics/draw_command.c), from the same tree, motion, frame and matrix: the second
 * walk takes each node's matrix and visibility as the first left them instead of reading the
 * motion and multiplying again. Only between the two draws of one call, where nothing moves.
 */
int skies_layered_call; /* not 0 inside scene_render_layered_pass, another number each time */
enum { POSES_MAX = 128 };
typedef struct {
    f32 matrix[3][4];
    u32 visibility;
} Pose;
static struct {
    Pose poses[POSES_MAX];
    f32 root[3][4];
    void *tree, *motion;
    f32 frame;
    int call, count, at, mode; /* mode: 0 neither, 1 keeping, 2 taking */
} kept_poses;
extern f32 (*matrix_stack_top)[4];
extern s32 loaded_position_matrix;

static void poses_begin(void *tree, void *motion, f32 frame) {
    kept_poses.at = 0;
    if (skies_layered_call == 0) {
        kept_poses.mode = 0;
        return;
    }
    if (kept_poses.call == skies_layered_call && kept_poses.tree == tree && kept_poses.motion == motion &&
        kept_poses.frame == frame && __builtin_memcmp(kept_poses.root, matrix_stack_top, sizeof(kept_poses.root)) == 0) {
        kept_poses.mode = 2;
        return;
    }
    kept_poses.mode = 1;
    kept_poses.call = 0;
    kept_poses.tree = tree;
    kept_poses.motion = motion;
    kept_poses.frame = frame;
    __builtin_memcpy(kept_poses.root, matrix_stack_top, sizeof(kept_poses.root));
}

static void poses_end(void) {
    if (kept_poses.mode == 1 && kept_poses.at <= POSES_MAX) {
        kept_poses.call = skies_layered_call;
    }
    kept_poses.mode = 0;
}

/*
 * Game: poses one joint of an animated model for the frame.
 * In: the node and the active motion record (motion_resolve_node).
 * Out: none.
 * Side effects: translates, rotates and scales the current matrix; sets motion_node_visibility.
 *   Port: in a character's second draw of one layered pass it loads the matrix and visibility
 *   the first draw kept instead (kept_poses, above).
 * Confirmed: the replay suite against main (2026-12-17): RNG, captures and cards the same in all
 *   27 sessions; docs/perf.md, "The Vita branch's speed-ups on Android".
 */
void motion_apply_node(void *item) {
    f32 pos[3];
    f32 scale[3];
    s32 angles[3];
    f32 rot[4];
    s32 kind;

    if (kept_poses.mode == 2) {
        const Pose *pose = &kept_poses.poses[kept_poses.at++];
        __builtin_memcpy(matrix_stack_top, pose->matrix, sizeof(pose->matrix));
        motion_node_visibility = pose->visibility;
        loaded_position_matrix = 5; /* as the calls below leave it */
        return;
    }
    kind = motion_resolve_node(item, pos, angles, scale, rot);
    render_matrix_current_translate(pos);
    switch (kind) {
    case 0:
        render_matrix_current_rotate_euler(angles, 0);
        break;
    case 1:
        render_matrix_current_rotate_euler(angles, 1);
        break;
    default:
        render_matrix_current_rotate_quaternion(rot);
        break;
    }
    render_matrix_current_scale(scale);
    if (kept_poses.mode == 1) {
        if (kept_poses.at < POSES_MAX) {
            Pose *pose = &kept_poses.poses[kept_poses.at];
            __builtin_memcpy(pose->matrix, matrix_stack_top, sizeof(pose->matrix));
            pose->visibility = motion_node_visibility;
        }
        kept_poses.at++;
    }
}

/* --- 0x8029557C: set up the active dispatch record for a motion --- */

/*
 * Override for src/matching/fn_8029557C.c (set up the active dispatch record for a
 * motion): the record keeps its retail layout (njmotion.h), so its five reader slots
 * at +0x34..+0x44 hold the readers' retail addresses, stored with GUEST(); the
 * decomp's function pointers wrote them at host offsets, where motion_resolve_node does not
 * look.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Initialises the record from the motion and frame (motion_start_record), then chooses the
 * readers from the motion type: position motion_read_f32_vector with flag 1, else none
 * (motion_missing_vector_reader); rotation motion_read_s32_angles (angles) with flag 2, motion_read_s16_angles (s16 angles)
 * with 0x20, motion_read_quaternion (quaternion) with 0x2000, else none (motion_missing_angles_reader); scale
 * motion_read_f32_vector with flag 4, else none. Flag 8 or 0x40 skips a channel.
 * motion_has_visibility (the per-node flag channel) becomes 1 with flag 0x8000, else 0, and
 * motion_node_visibility is cleared.
 */

void motion_setup_active_record(void *object, f32 value) {
    SkiesNjDispatch *state;
    u32 flags;

    motion_start_record(object, value);
    state = motion_dispatch;
    flags = state->flags_20;

    if (flags & 1) {
        state->read_pos_34 = GUEST((void *)motion_read_f32_vector);
    } else {
        state->read_pos_34 = GUEST((void *)motion_missing_vector_reader);
    }

    if (flags & 2) {
        motion_dispatch->read_angles_38 = GUEST((void *)motion_read_s32_angles);
        motion_dispatch->read_rot_40 = 0;
        motion_dispatch->read_short_angles_44 = 0;
    } else if (flags & 0x20) {
        motion_dispatch->read_angles_38 = 0;
        motion_dispatch->read_rot_40 = 0;
        motion_dispatch->read_short_angles_44 = GUEST((void *)motion_read_s16_angles);
    } else if (flags & 0x2000) {
        motion_dispatch->read_angles_38 = 0;
        motion_dispatch->read_rot_40 = GUEST((void *)motion_read_quaternion);
        motion_dispatch->read_short_angles_44 = 0;
    } else {
        motion_dispatch->read_angles_38 = GUEST((void *)motion_missing_angles_reader);
        motion_dispatch->read_rot_40 = 0;
        motion_dispatch->read_short_angles_44 = 0;
    }

    if (flags & 4) {
        motion_dispatch->read_scale_3C = GUEST((void *)motion_read_f32_vector);
    } else {
        motion_dispatch->read_scale_3C = GUEST((void *)motion_missing_vector_reader);
    }

    if ((flags & 8) || (flags & 0x40)) {
        motion_dispatch->index_1C++;
    }

    if (flags & 0x8000) {
        motion_has_visibility = 1;
        motion_node_visibility = 0;
    } else {
        motion_has_visibility = 0;
        motion_node_visibility = 0;
    }
}

/* --- 0x802956F0: set up the first dispatch record for a motion --- */

void motion_setup_first_record(void *object, f32 value) {
    motion_select_dispatch_record(0);
    motion_setup_active_record(object, value);
}

/* --- 0x80295738: walk and draw a Ninja object tree --- */

void motion_walk_tree(NjObject *node) {
    NjObject *node0;
    NjObject *node1;
    NjObject *node2;
    NjObject *node3;
    NjObject *node4;
    void *field_4;
    NjObject saved0;
    NjObject saved1;
    NjObject saved2;
    NjObject saved3;
    NjObject saved4;

    node0 = node;
    do {
        render_matrix_push();
        motion_apply_node(node0);
        if (motion_has_visibility != 0) {
            saved0 = *node0;
            motion_apply_visibility(&node0->flags);
        }
        if (node_draw_hook != 0) {
            node_draw_hook(node0);
        }
        field_4 = ((void *)skies_host_address(node0->model));
        if (field_4 != 0 && !(node0->flags & 8)) {
            node_render_dispatch->callback(field_4);
        }
        if (motion_has_visibility != 0) {
            *node0 = saved0;
        }

        node1 = ((NjObject *)skies_host_address(node0->child));
        if (node1 != 0) {
            do {
                render_matrix_push();
                motion_apply_node(node1);
                if (motion_has_visibility != 0) {
                    saved1 = *node1;
                    motion_apply_visibility(&node1->flags);
                }
                if (node_draw_hook != 0) {
                    node_draw_hook(node1);
                }
                field_4 = ((void *)skies_host_address(node1->model));
                if (field_4 != 0 && !(node1->flags & 8)) {
                    node_render_dispatch->callback(field_4);
                }
                if (motion_has_visibility != 0) {
                    *node1 = saved1;
                }

                node2 = ((NjObject *)skies_host_address(node1->child));
                if (node2 != 0) {
                    do {
                        render_matrix_push();
                        motion_apply_node(node2);
                        if (motion_has_visibility != 0) {
                            saved2 = *node2;
                            motion_apply_visibility(&node2->flags);
                        }
                        if (node_draw_hook != 0) {
                            node_draw_hook(node2);
                        }
                        field_4 = ((void *)skies_host_address(node2->model));
                        if (field_4 != 0 && !(node2->flags & 8)) {
                            node_render_dispatch->callback(field_4);
                        }
                        if (motion_has_visibility != 0) {
                            *node2 = saved2;
                        }

                        node3 = ((NjObject *)skies_host_address(node2->child));
                        if (node3 != 0) {
                            do {
                                render_matrix_push();
                                motion_apply_node(node3);
                                if (motion_has_visibility != 0) {
                                    saved3 = *node3;
                                    motion_apply_visibility(&node3->flags);
                                }
                                if (node_draw_hook != 0) {
                                    node_draw_hook(node3);
                                }
                                field_4 = ((void *)skies_host_address(node3->model));
                                if (field_4 != 0 && !(node3->flags & 8)) {
                                    node_render_dispatch->callback(field_4);
                                }
                                if (motion_has_visibility != 0) {
                                    *node3 = saved3;
                                }

                                node4 = ((NjObject *)skies_host_address(node3->child));
                                if (node4 != 0) {
                                    do {
                                        render_matrix_push();
                                        motion_apply_node(node4);
                                        if (motion_has_visibility != 0) {
                                            saved4 = *node4;
                                            motion_apply_visibility(&node4->flags);
                                        }
                                        if (node_draw_hook != 0) {
                                            node_draw_hook(node4);
                                        }
                                        field_4 = ((void *)skies_host_address(node4->model));
                                        if (field_4 != 0 && !(node4->flags & 8)) {
                                            node_render_dispatch->callback(field_4);
                                        }
                                        if (motion_has_visibility != 0) {
                                            *node4 = saved4;
                                        }
                                        if (node4->child != 0) {
                                            motion_walk_tree(((NjObject *)skies_host_address(node4->child)));
                                        }
                                        render_matrix_pop();
                                        node4 = ((NjObject *)skies_host_address(node4->next));
                                    } while (node4 != 0);
                                }
                                render_matrix_pop();
                                node3 = ((NjObject *)skies_host_address(node3->next));
                            } while (node3 != 0);
                        }
                        render_matrix_pop();
                        node2 = ((NjObject *)skies_host_address(node2->next));
                    } while (node2 != 0);
                }
                render_matrix_pop();
                node1 = ((NjObject *)skies_host_address(node1->next));
            } while (node1 != 0);
        }
        render_matrix_pop();
        node0 = ((NjObject *)skies_host_address(node0->next));
    } while (node0 != 0);
}

/* --- 0x80295E6C: set the dispatch callback and walk a tree --- */

/*
 * Game: draws an animated model: sets the motion and frame, the per-node callback, and walks the tree.
 * In: the tree (object_tree), the motion (motion), the callback and the frame (value).
 * Out: none.
 * Side effects: draws the tree. Port: poses_begin and poses_end keep the joints of a layered
 *   pass's first draw for its second (motion_apply_node).
 * Confirmed: the replay suite against main (2026-12-17): RNG, captures and cards the same in all
 *   27 sessions; docs/perf.md, "The Vita branch's speed-ups on Android".
 */
void motion_set_callback_and_walk(void *object_tree, void *motion, void (*callback)(void), f32 value) {
    motion_setup_first_record(motion, value);
    node_render_dispatch->callback = (void (*)(void *))callback;
    poses_begin(object_tree, motion, value); /* skies: a character's second pass takes the first's joints */
    motion_walk_tree(object_tree);
    poses_end();
}

/* --- 0x80295EB8: blend a model's vertex chunks by the active vertex stream --- */

/*
 * Override for src/matching/fn_80295EB8.c (blend a model's vertex chunks by the
 * active vertex stream): the stream state keeps its retail layout (njmotion.h), so
 * its record cursor at +0x10 is a guest address, as is the key array address each
 * 8-byte record holds (file data), both read through HOST(); the model's vertex list
 * word is a guest address (model file data). The decomp declared the cursor as a
 * pointer, which moved +0x14 and +0x18.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * For each of the state's records (+0x0C of them): looks up the record's blend slot
 * through its first key's value and the resource table vertex_blend_resource, keeps it at
 * +0x18, and when the slot's generation differs from the state's (+0x14) brackets
 * the frame in the record's keys (motion_find_keys_32bit, 8-byte keys, u16 count at +4) and
 * stores the generation, both keys' values and the weight in the slot. Then blends
 * the next vertex chunk of the model's list into place (vertex_stream_blend_attribute_chunk) and steps to
 * the next record.
 */

void vertex_stream_blend_chunks(void *chunk_model) {
    SkiesNjStreamState *state;
    s32 index;
    u32 *cursor;

    index = 0;
    cursor = (u32 *)HOST(*(GuestPtr *)chunk_model);
    while (index < (state = vertex_stream_active)->count_0C) {
        u32 value;
        u32 table_offset;
        u32 offset;

        table_offset = *(u32 *)((u8 *)HOST(*(GuestPtr *)HOST(state->records_10)) + 4);
        table_offset <<= 3;
        value = *(u16 *)((u8 *)*vertex_blend_resource + table_offset + 4);
        state->index_18 = value;
        offset = value << 4;

        state = vertex_stream_active;
        if (state->uses_14 != *(u32 *)((u8 *)vertex_stream_work_area + offset)) {
            f32 metric;
            void *second;
            void *first;

            motion_find_keys_32bit(HOST(*(GuestPtr *)HOST(state->records_10)), 8,
                        *(u16 *)((u8 *)HOST(state->records_10) + 4),
                        &first, &second, &metric, state->frame_04);
            *(u32 *)((u8 *)vertex_stream_work_area + offset) = vertex_stream_active->uses_14;
            *(u32 *)((u8 *)vertex_stream_work_area + offset + 4) = ((u32 *)first)[1];
            *(u32 *)((u8 *)vertex_stream_work_area + offset + 8) = ((u32 *)second)[1];
            *(f32 *)((u8 *)vertex_stream_work_area + offset + 12) = metric;
        }

        {
            u32 packed;

            packed = *cursor;
            cursor += 2;
            vertex_stream_blend_attribute_chunk(cursor, packed & 0xFF);
            cursor += ((packed >> 16) - 1);
        }
        index++;
        state = vertex_stream_active;
        state->records_10 += 8;
    }
}

/* --- 0x80295FEC: set the blend slots' work area --- */

/* Records `buffer` as the current work area, then stores zero to its first
 * word size / 16 times (retail never advances the pointer). */
void vertex_stream_set_work_area(u32 *buffer, s32 size)
{
    s32 i;

    vertex_stream_work_area = (BlendSlot *)buffer;
    size = (u32)size >> 4;
    for (i = 0; i < size; i++) {
        *buffer = 0;
    }
}

/* --- 0x80296090: select a vertex stream state --- */

void vertex_stream_select_state(u32 index) {
    index *= sizeof(SkiesNjStreamState);
    vertex_stream_active = (SkiesNjStreamState *)((u8 *)vertex_stream_states + index);
}

/* --- 0x802960A8: start the active vertex stream state --- */

/*
 * Override for src/matching/fn_802960A8.c (start the active vertex stream state):
 * the state keeps its retail layout (njmotion.h) and the input record (file data)
 * its retail words, so the stream address is a guest address, read through HOST();
 * the decomp read through the u32 word as a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Stores input word 0 (the pair stream) at +0x00, input word 4 at +0x08 and the
 * float at +0x04, counts the use at +0x14, then copies the second and first words
 * of the first pair into +0x0C and +0x10.
 */

void vertex_stream_start(InputRecord *input, float value) {
    SkiesNjStreamState *state;

    state = vertex_stream_active;
    state->pairs_00 = input->word0;

    vertex_stream_active->word_08 = input->word4;
    vertex_stream_active->frame_04 = value;
    vertex_stream_active->uses_14++;

    state = vertex_stream_active;
    state->count_0C = *(u32 *)((char *)HOST(state->pairs_00) + 4);

    state = vertex_stream_active;
    state->records_10 = *(u32 *)HOST(state->pairs_00);
}

/* --- 0x802960FC: step the vertex stream to its next pair --- */

/*
 * Override for src/matching/fn_802960FC.c (advance the active vertex stream state):
 * the state keeps its retail layout (njmotion.h), so the stream address is a guest
 * address, stepped as one (it walks file data) and read through HOST(); the decomp
 * read through the u32 word as a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Steps the stream to the next 8-byte pair and copies its second and first words
 * into +0x0C and +0x10. There is no end-of-stream check.
 */

/*
 * vertex_stream_step: steps the active vertex stream to its next pair.
 *
 * Game: one step per drawn model while a streamed model is drawn, such as a sky fish with an
 *   extra animation on the world map (vertex_stream_draw_tree calls it after each model).
 * In: none. The active stream state vertex_stream_active (retail layout, njmotion.h: pair cursor
 *   +0x00 as a guest address).
 * Out: nothing.
 * Side effects: moves the cursor on 8 bytes and copies the new pair's second word to +0x0C and
 *   its first to +0x10; no end-of-stream check.
 * Confirmed: flying south from Pirate Isle the port crashed at frame 2,432 as a sky fish school
 *   came into view: the render dispatch render_dispatch had no storage of its own and sat 0x10
 *   bytes before the stream state, so each step here moved the dispatch's callback by 8; a
 *   temporary check after each call showed it (PR #88; the development notes "A curated host
 *   layout only takes effect where linkgen gives the object its own storage").
 */
void vertex_stream_step(void) {
    SkiesNjStreamState *state;
    u32 *words;

    state = vertex_stream_active;
    state->pairs_00 += 8;

    state = vertex_stream_active;
    words = (u32 *)HOST(state->pairs_00);
    state->count_0C = words[1];

    state = vertex_stream_active;
    words = (u32 *)HOST(state->pairs_00);
    state->records_10 = words[0];
}

/* --- 0x80296130: draw a Ninja object tree with a vertex stream --- */

/*
 * Override for src/matching/fn_80296130.c (walk a Ninja object tree with a vertex
 * stream): the nodes (NJS_OBJECT, model file data) keep their retail layout, so the
 * model, child and sibling words hold guest addresses read through HOST(), as in
 * motion_walk_tree; the vertex stream state keeps its retail layout (njmotion.h), and its
 * stream address is a guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * For each node along the sibling chain: pushes the matrix (render_matrix_push). With a
 * motion (motion_tree_motion) poses the node from it (motion_apply_node) and, with motion_has_visibility
 * set, saves the node and applies the flag channel (motion_apply_visibility); without one
 * applies the node's own translation, rotation and scale unless flags 1, 2, 4. Calls
 * node_draw_hook with the node when set. Without flag 0x80, a model without flag 8 is
 * blended by the stream (vertex_stream_blend_chunks, when the current pair's first word is set) and
 * drawn by the render dispatch callback, and the stream steps to the next pair
 * (vertex_stream_step); with flag 0x80 the model is only drawn. Restores a saved node,
 * walks the children and pops the matrix (render_matrix_pop).
 */

/*
 * vertex_stream_draw_tree: draws a Ninja object tree with a vertex stream (the streamed model draw).
 *
 * Game: draws models that blend their vertices from an input stream, such as a sky fish with
 *   an extra animation (animation_10) on the world map; plain fish go through motion_walk_tree.
 * In: node, the tree's first node (retail layout, 0x38 bytes: flags +0x00, model +0x04, child
 *   +0x2C, sibling +0x30, guest addresses). Reads the motion motion_tree_motion, motion_has_visibility, the
 *   node hook node_draw_hook and the render dispatch node_render_dispatch's callback.
 * Out: nothing.
 * Side effects: per node pushes and pops the matrix, poses it from the motion (motion_apply_node,
 *   flag channel motion_apply_visibility) or its own transform; without flag 0x80, a model without flag 8
 *   is blended by the stream (vertex_stream_blend_chunks) and drawn by the dispatch callback, then the stream
 *   steps (vertex_stream_step); with flag 0x80 the model is only drawn; recurses into children.
 * Confirmed: the sky fish crash at frame 2,432 south of Pirate Isle (SIGSEGV at pc
 *   0x91a8be44) was this function calling a dispatch callback the stream steps had
 *   overwritten (PR #88; the development notes "A curated host layout only takes effect
 *   where linkgen gives the object its own storage"; docs/game/world-map.md "Sky fish").
 */
void vertex_stream_draw_tree(NjObject *node) {
    NjObject saved;
    void *field_4;
    u32 flags;

    do {
        render_matrix_push();

        if (motion_tree_motion != 0) {
            motion_apply_node(node);
            if (motion_has_visibility != 0) {
                saved = *node;
                motion_apply_visibility(&node->flags);
            }
        } else {
            if (!(node->flags & 1)) {
                render_matrix_current_translate(node->pos);
            }

            flags = node->flags;
            if (!(flags & 2)) {
                if (flags & 0x400) {
                    render_matrix_current_rotate_axis_angle(node->rot.quat, node->quat_w);
                } else {
                    render_matrix_current_rotate_euler(node->rot.angles, flags & 0x20);
                }
            }

            if (!(node->flags & 4)) {
                render_matrix_current_scale(node->scale);
            }
        }

        if (node_draw_hook != 0) {
            node_draw_hook(node);
        }

        flags = node->flags;
        if (!(flags & 0x80)) {
            field_4 = HOST(node->model);
            if (field_4 != 0 && !(flags & 8)) {
                if (*(u32 *)HOST(vertex_stream_active->pairs_00) != 0) {
                    vertex_stream_blend_chunks(field_4);
                }
                node_render_dispatch->callback(field_4);
            }
            vertex_stream_step();
        } else {
            field_4 = HOST(node->model);
            if (field_4 != 0 && !(flags & 8)) {
                node_render_dispatch->callback(field_4);
            }
        }

        if (motion_tree_motion != 0 && motion_has_visibility != 0) {
            *node = saved;
        }

        if (node->child != 0) {
            vertex_stream_draw_tree(HOST(node->child));
        }

        render_matrix_pop();
        node = HOST(node->next);
    } while (node != 0);
}

/* --- 0x8029638C: draw an object tree with a motion, optionally streamed --- */

/*
 * Override for src/matching/fn_8029638C.c (draw a Ninja object tree with a motion,
 * optionally with an input stream): the decomp takes the model callback as a u32 and
 * stores it in a u32 slot, which loses a host pointer's upper half. The callback
 * keeps its pointer type, in the position its only caller motion_draw_tree_with_shape
 * (src/matching/fn_80292C74.c) passes it (the fourth argument, before the two
 * floats), and goes into the render dispatch's callback slot as the other units
 * declare it (motion_set_callback_and_walk, motion_walk_tree, vertex_stream_draw_tree).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Records the motion in motion_tree_motion and, when there is one, sets up dispatch record
 * 0 from it with the first float (motion_setup_first_record). Stores the model callback, then
 * without an input record walks the tree with motion_walk_tree; with one, selects stream
 * state 0 (vertex_stream_select_state), loads the record and the second float into it
 * (vertex_stream_start) and walks the tree with vertex_stream_draw_tree.
 */

/*
 * motion_draw_tree_optionally_streamed: draws a Ninja object tree with a motion, optionally through a vertex stream.
 *
 * Game: the draw behind motion_draw_tree_with_shape, used for a sky fish with an extra animation on the world
 *   map (sky_fish_single_task): with an input record the fish is drawn through the stream
 *   (vertex_stream_draw_tree), without one through the plain tree walk (motion_walk_tree).
 * In: node, the tree; motion, the motion (or null); input, the stream's input record (or null);
 *   callback, the model draw callback (chunk_gpu_draw_model_bank1 or chunk_cpu_draw_model_lit_bank1); scale, for the motion;
 *   value, for the stream.
 * Out: nothing.
 * Side effects: sets motion_tree_motion to the motion and sets up dispatch record 0 from it
 *   (motion_setup_first_record); stores the callback in the render dispatch node_render_dispatch; with input,
 *   selects stream state 0 (vertex_stream_select_state) and loads it (vertex_stream_start).
 * Confirmed: the sky fish crash south of Pirate Isle: every model drawn with an input stream
 *   stepped the stream cursor over the dispatch's callback (PR #88; the development notes "A
 *   curated host layout only takes effect where linkgen gives the object its own storage";
 *   docs/game/world-map.md "Sky fish").
 */
void motion_draw_tree_optionally_streamed(NjObject *node, void *motion, InputRecord *input, void (*callback)(void), f32 scale,
                 f32 value) {
    motion_tree_motion = motion;

    if (motion != 0) {
        motion_setup_first_record(motion, scale);
    }

    node_render_dispatch->callback = (void (*)(void *))callback;

    if (input == 0) {
        motion_walk_tree(node);
    } else {
        vertex_stream_select_state(0);
        vertex_stream_start(input, value);
        vertex_stream_draw_tree(node);
    }
}

/* --- 0x80296424: blend vertices between two key streams by a weight --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void vertex_stream_blend_between_keys(u8 *dst, u8 *src0, u8 *src1, f32 weight, s32 format_count) {
    u8 *out = dst;
    f32 inverse = 1.0f - weight;
    s32 format = format_count >> 16;
    s32 count = format_count & 0xFFFF;

    do {
        if (format & 0x1) {
            if (format & 0x10) {
                ((f32 *)out)[0] = ((f32 *)src0)[0] * inverse + ((f32 *)src1)[0] * weight;
                ((f32 *)out)[1] = ((f32 *)src0)[1] * inverse + ((f32 *)src1)[1] * weight;
                ((f32 *)out)[2] = ((f32 *)src0)[2] * inverse + ((f32 *)src1)[2] * weight;
                src1 += 12;
                src0 += 12;
            }
            out += 12;
        }

        if (format & 0x2) {
            if (format & 0x20) {
                ((f32 *)out)[0] = ((f32 *)src0)[0] * inverse + ((f32 *)src1)[0] * weight;
                ((f32 *)out)[1] = ((f32 *)src0)[1] * inverse + ((f32 *)src1)[1] * weight;
                ((f32 *)out)[2] = ((f32 *)src0)[2] * inverse + ((f32 *)src1)[2] * weight;
                src1 += 12;
                src0 += 12;
            }
            out += 12;
        }

        if (format & 0x4) {
            if (format & 0x40) {
                out[0] = (u8)(src0[0] * inverse + src1[0] * weight);
                out[1] = (u8)(src0[1] * inverse + src1[1] * weight);
                out[2] = (u8)(src0[2] * inverse + src1[2] * weight);
                out[3] = (u8)(src0[3] * inverse + src1[3] * weight);
                src1 += 4;
                src0 += 4;
            }
            out += 4;
        }

        if (format & 0x8) {
            out += 4;
        }
        } while (--count != 0);

    DCFlushRange(dst, out - dst);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80296680: blend one vertex attribute chunk between two key streams --- */

/*
 * Override for src/matching/fn_80296680.c (blend one vertex attribute chunk between
 * two key streams): the vertex stream state keeps its retail layout (njmotion.h), so
 * its record cursor at +0x10 is a guest address read through HOST() (the decomp's
 * pointer moved +0x18, the blend slot index); the resource entries keep their
 * retail 8 bytes, so their stream table address and the stream addresses in it are
 * guest addresses too.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Takes the blend slot vertex_stream_work_area[state +0x18] and the stream number (the u16 at
 * +6 of the current record), and the two source streams from the resource table
 * vertex_blend_resource. The destination format 0x22/0x23/0x24/0x29/0x2A/0x2B/0x2C selects
 * flags 1/5/9/3/7/11/11 (others return); the first stream's header (u16 element
 * count, u16 source format) adds the source flags and stride (formats 0x22, 0x23,
 * 0x29, 0x2A, 0x80..0x82; others return), and vertex_stream_blend_between_keys blends count / stride
 * elements by the slot's weight.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void vertex_stream_blend_attribute_chunk(void *destination, int format_wide)
{
    u8 format = (u8)format_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 flags;
    s32 stride;
    s32 count;
    s32 packed;
    BlendSlot *blend = &vertex_stream_work_area[vertex_stream_active->index_18];
    s32 sourceFormat;
    u32 stream = ((StreamRecord *)HOST(vertex_stream_active->records_10))->stream;
    u16 *first = (u16 *)HOST(((GuestPtr *)HOST((*vertex_blend_resource)[blend->first].streams))[stream]);
    u16 *second = (u16 *)HOST(((GuestPtr *)HOST((*vertex_blend_resource)[blend->second].streams))[stream]);

    switch (format) {
    case 0x22: flags = 1; break;
    case 0x23: flags = 5; break;
    case 0x24: flags = 9; break;
    case 0x29: flags = 3; break;
    case 0x2A: flags = 7; break;
    case 0x2B: flags = 11; break;
    case 0x2C: flags = 11; break;
    default: return;
    }

    count = *first++;
    sourceFormat = *first++ & 0xFF;
    switch (sourceFormat) {
    case 0x22: flags |= 0x10; stride = 3; break;
    case 0x23: flags |= 0x50; stride = 4; break;
    case 0x29: flags |= 0x30; stride = 6; break;
    case 0x2A: flags |= 0x70; stride = 7; break;
    case 0x82: flags |= 0x40; stride = 1; break;
    case 0x80: flags |= 0x20; stride = 3; break;
    case 0x81: flags |= 0x60; stride = 4; break;
    default: return;
    }

    packed = count / stride;
    packed |= flags << 16;
    vertex_stream_blend_between_keys(destination, (u8 *)first, (u8 *)(second + 2), blend->weight, packed);
}
