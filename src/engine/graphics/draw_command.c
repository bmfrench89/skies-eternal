/*
 * draw_command: the staged draw commands and the scene pass that runs them.
 *
 * A caller that wants a model, a motion pose or a shape drawn calls one of the 24
 * stagers (0x801CED24 to 0x801CF218). Each stores its command bit in staged_command,
 * its sources in staged_chunk_model to staged_link_shape_motion, a scalar in staged_scalar and the
 * caller's render flags in staged_render_flags, then runs the scene pass scene_render_layered_pass. The
 * pass works the flags out (render_flags_for_request), sets the area's exceptions (scene_set_area_exceptions)
 * and either draws at once through the dispatcher render_command_draw_staged or records the command
 * as a display list in the deferred arena and files it under a depth key
 * (deferred_register_list), then clears every staged global.
 *
 * Departure from the decomp, throughout: the staged sources are pointers, so the
 * stagers' parameters and the slots staged_chunk_model to staged_link_shape_motion are `void *`. The
 * decomp declares them unsigned int, which on a 64-bit host keeps the low half of a
 * pointer. Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 */

#include "deferred_draw.h"
#include "look_hooks.h"
#include "render_state.h"
#include "scene_hooks.h" /* port: the 2.0 scene path (off by default) */
#include "vec3f.h"

typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;

extern u32 event_flag_bits[];
extern s32 draw_pass;
extern unsigned int staged_command;
extern void *staged_chunk_model;
extern void *staged_object_tree;
extern void *staged_motion;
extern void *staged_shape_motion;
extern void *staged_motion_link;
extern void *staged_link_shape_motion;
extern float staged_scalar;
extern unsigned int staged_render_flags;
extern s32 scene_far_plane_override;
extern s32 main_mode;
extern s32 reset_in_progress;

extern void command_setup_9b94_with_8ab48(void *object, void *input, void *resource, f32 value);
extern void command_setup_9338_with_8ab48(void *object, void *input, void *resource, f32 value);
extern void command_setup_9b94_with_87c14(void *object, void *input, void *resource, f32 value);
extern void command_setup_9338_with_87c14(void *object, void *input, void *resource, f32 value);
extern void command_setup_9b94_with_873bc(void *object, void *input, void *resource, f32 value);
extern void command_setup_9338_with_873bc(void *object, void *input, void *resource, f32 value);
extern void command_setup_9b94_with_890a4(void *object, void *input, void *resource, f32 value);
extern void command_setup_9338_with_890a4(void *object, void *input, void *resource, f32 value);
extern void draw_context_choose_layer_path(void);
extern void chunk_draw_model_two_sided(void *arg);
extern void fn_8024DE18(void);
extern void fn_8024DE74(void);
extern void light_bank1_to_view_space(void);
extern void chunk_cpu_draw_tree_lit_bank1(void *object_tree);
extern void chunk_cpu_draw_model_lit_bank1(void *stream);
extern void chunk_cpu_draw_tree_effect(void *object_tree);
extern void chunk_cpu_draw_model_effect(void *state);
extern void chunk_cpu_draw_tree_plain(void *object_tree);
extern void chunk_cpu_draw_model_plain(void *chunk_model);
extern void chunk_cpu_draw_tree_lit_bank2(void *object_tree);
extern void chunk_cpu_draw_model_lit_bank2(void *stream);
extern void light_bank2_to_view_space(void);
extern void render_matrix_transform_point(void *matrix, void *input, Vec3f *output);
extern void render_matrix_scale(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void motion_draw_tree(void *object_tree, void *motion, f32 value);
extern void motion_draw_tree_set2(void *object_tree, void *motion, f32 value);
extern void motion_draw_tree_linked(void *object_tree, void *motion_link, f32 value);
extern void motion_draw_tree_linked_set2(void *object_tree, void *motion_link, f32 value);
extern void motion_draw_tree_linked_set3(void *object_tree, void *motion_link, f32 value);
extern void motion_draw_tree_linked_set4(void *object_tree, void *motion_link, f32 value);
extern void motion_draw_tree_set3(void *object_tree, void *motion, f32 value);
extern void motion_draw_tree_set4(void *object_tree, void *motion, f32 value);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void view_set_near_far(f32 first, f32 second);
extern void material_set_draw_parameters(s32 a, u8 b, s32 c, s32 d, u8 e, s32 slot);
extern void material_set_pointer(void *value, s32 flag);
extern void material_set_uses_default_texture(s32 value);
extern void display_list_close_recording(void);
extern void display_list_open_recording(void *destination, u32 length, s32 mode);
extern void display_list_open_first_recording(void *destination, u32 length, s32 mode);

void render_command_run_08000000(void *object_tree, void *motion_link, float scalar, void *link_shape_motion, unsigned int render_flags);
void render_command_run_04000000(void *object_tree, void *motion_link, float scalar, void *pair, unsigned int adjusted);
void render_command_run_02000000(void *object_tree, void *motion_link, float scalar, void *link_shape_motion, unsigned int render_flags);
void render_command_run_01000000(void *object_tree, void *motion_link, float scalar, void *link_shape_motion, unsigned int render_flags);
void render_command_run_00800000(void *first, void *second, u32 flags, f32 value);
void render_command_run_00400000(void *object_tree, void *motion_link, float scalar, unsigned int kind);
void render_command_run_00200000(void *object_tree, void *motion_link, float scalar, unsigned int render_flags);
void render_command_run_00100000(void *object_tree, void *motion_link, float scalar, unsigned int render_flags);
void render_command_run_00080000(void *object_tree, void *motion, void *shape_motion, float amount, unsigned int render_flags);
void render_command_run_00040000(void *object_tree, void *motion, void *shape_motion, float amount, unsigned int render_flags);
void render_command_run_00020000(void *object_tree, void *motion, void *shape_motion, float scalar, unsigned int render_flags);
void render_command_run_00010000(void *object_tree, void *motion, void *shape_motion, float amount, unsigned int render_flags);
void render_command_run_00008000(void *object_tree, void *motion, float scalar, unsigned int render_flags);
void render_command_run_00004000(void *object_tree, void *motion, float scalar, unsigned int render_flags);
void render_command_run_00002000(void *object_tree, void *motion, float amount, unsigned int render_flags);
void render_command_run_00001000(void *object_tree, void *motion, float amount, unsigned int render_flags);
void render_command_run_00000080(void *object_tree, unsigned int render_flags);
void render_command_run_00000040(void *object_tree, unsigned int render_flags);
void render_command_run_00000020(void *object_tree, unsigned int render_flags);
void render_command_run_00000010(void *object_tree, unsigned int render_flags);
void render_command_run_00000008(void *chunk_model, unsigned int render_flags);
void render_command_run_00000004(void *chunk_model, unsigned int render_flags);
void render_command_run_00000002(void *chunk_model, unsigned int render_flags);
void render_command_run_00000001(void *chunk_model, unsigned int render_flags);
void scene_render_layered_pass(void);
void scene_set_area_exceptions(void);
void render_command_draw_staged(void);
unsigned int render_flags_for_request(unsigned int request_flags);
void render_flags_clear_extra(void);
void render_flags_set_extra(int extra_flags);
int render_flags_read_word(void);
void render_flags_set_word(int flags_word);

/* --- 0x801CED24: stage and run renderer command 0x08000000 --- */

/*
 * Stages renderer command 0x08000000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to command_setup_9b94_with_8ab48; the last argument is
 * the render flags word.
 */
void render_command_run_08000000(void *object_tree, void *motion_link, float scalar, void *link_shape_motion, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x08000000;
    staged_motion_link = motion_link;
    staged_link_shape_motion = link_shape_motion;
    staged_scalar = scalar;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CED60: stage and run renderer command 0x04000000 --- */

/*
 * Stages renderer command 0x04000000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to command_setup_9b94_with_87c14; the last argument is
 * the render flags word.
 */
void render_command_run_04000000(void *object_tree, void *motion_link, float scalar, void *pair, unsigned int adjusted) {
    staged_object_tree = object_tree;
    staged_command = 0x04000000;
    staged_motion_link = motion_link;
    staged_link_shape_motion = pair;
    staged_scalar = scalar;
    staged_render_flags = adjusted;
    scene_render_layered_pass();
}

/* --- 0x801CED9C: stage and run renderer command 0x02000000 --- */

/*
 * Stages renderer command 0x02000000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to command_setup_9b94_with_873bc; the last argument is
 * the render flags word.
 */
void render_command_run_02000000(void *object_tree, void *motion_link, float scalar, void *link_shape_motion, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x02000000;
    staged_motion_link = motion_link;
    staged_link_shape_motion = link_shape_motion;
    staged_scalar = scalar;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CEDD8: stage and run renderer command 0x01000000 --- */

/*
 * Stages renderer command 0x01000000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to command_setup_9b94_with_890a4; the last argument is
 * the render flags word.
 */
void render_command_run_01000000(void *object_tree, void *motion_link, float scalar, void *link_shape_motion, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x01000000;
    staged_motion_link = motion_link;
    staged_link_shape_motion = link_shape_motion;
    staged_scalar = scalar;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CEE14: stage and run renderer command 0x800000 --- */

/*
 * Stages the first pointer in staged_object_tree, command 0x800000 in staged_command, the
 * second pointer in staged_motion_link, the value in staged_scalar and the flags word in
 * staged_render_flags, then runs the layered pass scene_render_layered_pass, which dispatches the command
 * to motion_draw_tree_linked_set4(first, second, value) and clears the staged globals.
 */

void render_command_run_00800000(void *first, void *second, u32 flags, f32 value) {
    staged_object_tree = first;
    staged_command = 0x800000;
    staged_motion_link = second;
    staged_scalar = value;
    staged_render_flags = flags;
    scene_render_layered_pass();
}

/* --- 0x801CEE4C: stage and run renderer command 0x00400000 --- */

/*
 * Stages renderer command 0x00400000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to motion_draw_tree_linked_set3; the last argument is
 * the render flags word.
 */
void render_command_run_00400000(void *object_tree, void *motion_link, float scalar, unsigned int kind) {
    staged_object_tree = object_tree;
    staged_command = 0x00400000;
    staged_motion_link = motion_link;
    staged_scalar = scalar;
    staged_render_flags = kind;
    scene_render_layered_pass();
}

/* --- 0x801CEE84: stage and run renderer command 0x00200000 --- */

/*
 * Stages renderer command 0x00200000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to motion_draw_tree_linked_set2; the last argument is
 * the render flags word.
 */
void render_command_run_00200000(void *object_tree, void *motion_link, float scalar, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00200000;
    staged_motion_link = motion_link;
    staged_scalar = scalar;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CEEBC: stage and run renderer command 0x00100000 --- */

/*
 * Stages renderer command 0x00100000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to motion_draw_tree_linked; the last argument is
 * the render flags word.
 */
void render_command_run_00100000(void *object_tree, void *motion_link, float scalar, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00100000;
    staged_motion_link = motion_link;
    staged_scalar = scalar;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CEEF4: stage and run renderer command 0x00080000 --- */

/*
 * Stages renderer command 0x00080000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to command_setup_9338_with_8ab48; the last argument is
 * the render flags word.
 */
void render_command_run_00080000(void *object_tree, void *motion, void *shape_motion, float amount, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00080000;
    staged_motion = motion;
    staged_shape_motion = shape_motion;
    staged_scalar = amount;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CEF30: stage and run renderer command 0x00040000 --- */

/*
 * Stages renderer command 0x00040000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to command_setup_9338_with_87c14; the last argument is
 * the render flags word.
 */
void render_command_run_00040000(void *object_tree, void *motion, void *shape_motion, float amount, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00040000;
    staged_motion = motion;
    staged_shape_motion = shape_motion;
    staged_scalar = amount;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CEF6C: stage and run renderer command 0x00020000 --- */

/*
 * Stages renderer command 0x00020000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to command_setup_9338_with_873bc; the last argument is
 * the render flags word.
 */
void render_command_run_00020000(void *object_tree, void *motion, void *shape_motion, float scalar, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00020000;
    staged_motion = motion;
    staged_shape_motion = shape_motion;
    staged_scalar = scalar;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CEFA8: stage and run renderer command 0x00010000 --- */

/*
 * Stages renderer command 0x00010000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to command_setup_9338_with_890a4; the last argument is
 * the render flags word.
 */
void render_command_run_00010000(void *object_tree, void *motion, void *shape_motion, float amount, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00010000;
    staged_motion = motion;
    staged_shape_motion = shape_motion;
    staged_scalar = amount;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CEFE4: stage and run renderer command 0x00008000 --- */

/*
 * Stages renderer command 0x00008000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to motion_draw_tree_set4; the last argument is
 * the render flags word.
 */
void render_command_run_00008000(void *object_tree, void *motion, float scalar, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00008000;
    staged_motion = motion;
    staged_scalar = scalar;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF020: stage and run renderer command 0x00004000 --- */

/*
 * Stages renderer command 0x00004000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to motion_draw_tree_set3; the last argument is
 * the render flags word.
 */
void render_command_run_00004000(void *object_tree, void *motion, float scalar, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00004000;
    staged_motion = motion;
    staged_scalar = scalar;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF058: stage and run renderer command 0x00002000 --- */

/*
 * Stages renderer command 0x00002000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to motion_draw_tree_set2; the last argument is
 * the render flags word.
 */
void render_command_run_00002000(void *object_tree, void *motion, float amount, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00002000;
    staged_motion = motion;
    staged_scalar = amount;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF090: stage and run renderer command 0x00001000 --- */

/*
 * Stages renderer command 0x00001000 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to motion_draw_tree(object, input, scale); the last argument is
 * the render flags word.
 */
void render_command_run_00001000(void *object_tree, void *motion, float amount, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x00001000;
    staged_motion = motion;
    staged_scalar = amount;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF0C8: stage and run renderer command 0x80 --- */

/*
 * Stages renderer command 0x80 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to chunk_cpu_draw_tree_lit_bank2(object); the last argument is
 * the render flags word.
 */
void render_command_run_00000080(void *object_tree, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x80;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF0F8: stage and run renderer command 0x40 --- */

/*
 * Stages renderer command 0x40 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to chunk_cpu_draw_tree_effect(object); the last argument is
 * the render flags word.
 */
void render_command_run_00000040(void *object_tree, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x40;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF128: stage and run renderer command 0x20 --- */

/*
 * Stages renderer command 0x20 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to chunk_cpu_draw_tree_lit_bank1(object); the last argument is
 * the render flags word.
 */
void render_command_run_00000020(void *object_tree, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x20;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF158: stage and run renderer command 0x10 --- */

/*
 * Stages renderer command 0x10 and its arguments in the shared globals,
 * then runs the layered pass scene_render_layered_pass, which clears them again.
 * render_command_draw_staged dispatches the command to chunk_cpu_draw_tree_plain(object) (chunk_draw_model_two_sided when scene_render_flags has 0x400000); the last argument is
 * the render flags word.
 */
void render_command_run_00000010(void *object_tree, unsigned int render_flags) {
    staged_object_tree = object_tree;
    staged_command = 0x10;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF188: stage and run renderer command 0x8 --- */

/*
 * Stages renderer command 0x8 with its handle in the second source slot
 * staged_chunk_model, then runs the layered pass scene_render_layered_pass. render_command_draw_staged
 * dispatches the command to chunk_cpu_draw_model_lit_bank2(handle); the last argument is the flags word.
 */
void render_command_run_00000008(void *chunk_model, unsigned int render_flags) {
    staged_chunk_model = chunk_model;
    staged_command = 0x8;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF1B8: stage and run renderer command 0x4 --- */

/*
 * Stages renderer command 0x4 with its handle in the second source slot
 * staged_chunk_model, then runs the layered pass scene_render_layered_pass. render_command_draw_staged
 * dispatches the command to chunk_cpu_draw_model_effect(handle); the last argument is the flags word.
 */
void render_command_run_00000004(void *chunk_model, unsigned int render_flags) {
    staged_chunk_model = chunk_model;
    staged_command = 0x4;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF1E8: stage and run renderer command 0x2 --- */

/*
 * Stages renderer command 0x2 with its handle in the second source slot
 * staged_chunk_model, then runs the layered pass scene_render_layered_pass. render_command_draw_staged
 * dispatches the command to chunk_cpu_draw_model_lit_bank1(handle); the last argument is the flags word.
 */
void render_command_run_00000002(void *chunk_model, unsigned int render_flags) {
    staged_chunk_model = chunk_model;
    staged_command = 0x2;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF218: stage and run renderer command 0x1 --- */

/*
 * Stages renderer command 0x1 with its handle in the second source slot
 * staged_chunk_model, then runs the layered pass scene_render_layered_pass. render_command_draw_staged
 * dispatches the command to chunk_cpu_draw_model_plain(handle); the last argument is the flags word.
 */
void render_command_run_00000001(void *chunk_model, unsigned int render_flags) {
    staged_chunk_model = chunk_model;
    staged_command = 1;
    staged_render_flags = render_flags;
    scene_render_layered_pass();
}

/* --- 0x801CF248: layered scene render pass --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Reads the render flags for staged_render_flags (render_flags_for_request), prepares the pass
 * (scene_set_area_exceptions) and draws the staged command through render_command_draw_staged. With the arena
 * present and deferred sorting on, the command is recorded as a display list at the
 * arena cursor and filed in a depth-sorted category list with deferred_register_list instead.
 * Afterwards it clears every staged global.
 *
 * Port: each call gets its own number in skies_layered_call (0 outside the pass), so a
 * character drawn twice in one call can take its joints from the first draw
 * (motion_set_callback_and_walk in src/engine/render/motion.c). While the 2.0 scene records
 * (off by default), the staged command is handed to it at the start instead (scene_hooks.h).
 *
 * Game: draws a staged model in the see-through layers (water, glass, glows, hair edges).
 * In: staged_render_flags, staged_command, staged_object_tree and the other staged globals.
 * Out: none.
 * Side effects: draws or records the command; clears the staged globals.
 * Confirmed: the replay suite against main (2026-12-17): RNG, captures and cards the same in all
 *   27 sessions; docs/perf.md, "The Vita branch's speed-ups on Android".
 */

/* Opens a GX display-list recording at `destination` (display_list_open_first_recording on the
   first recording after an arena reset, display_list_open_recording afterwards). */
static inline void begin_deferred_list(void *destination, u32 length, s32 mode)
{
    if (reset_in_progress != 0) {
        destination = (void *)0;
    }
    if (destination != 0) {
        fn_8024DE18();
        if (deferred_list_recorded == 0) {
            display_list_open_first_recording(destination, deferred_arena_size, mode);
            deferred_list_recorded = 1;
        } else {
            display_list_open_recording(destination, length, mode);
        }
        fn_8024DE74();
    } else {
        display_list_open_first_recording(destination, length, mode);
    }
}

extern const void *skies_filed_object; /* skies: src/engine/graphics/deferred.c */

/* port: the list about to be filed was recorded without depth writes (scene_render_layered_pass) */
static int filed_without_depth;
#define LATE_NEAR 300.0f /* farther off, a cloud may stand before it */

int skies_sky_sheet; /* port: what is drawn is a painted sky (look_hooks.h) */

/* Computes the depth-sort key for `category` from the object's view-space
   squared distance (or a fixed key for sort modes 1/2) and passes it to
   deferred_register_list. */
static inline void file_object_by_depth(u8 *object, s32 category)
{
    if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used && deferred_arena_exists != 0 && deferred_sorting_on != 0) {
        f32 key;
        Vec3f position;

        if (deferred_depth_key_mode == 1) {
            key = 1410055424.0f;
        } else if (deferred_depth_key_mode == 2) {
            key = 100.0f;
        } else {
            render_matrix_transform_point(0, object + 8, &position);
            key = position.x * position.x + position.y * position.y + position.z * position.z;
            if (key > 1410055424.0f) {
                key = 1410055424.0f;
            }
        }
        skies_filed_object = object; /* skies: --fps names what it draws (draw_names.h) */
        skies_list_after_clouds = skies_strips_wait == 1 && filed_without_depth && key < LATE_NEAR * LATE_NEAR; /* port */
        deferred_register_list(category, 10000.0f + key);
    }
}

static inline void file_by_depth(s32 category)
{
    if ((staged_command & 0xF) != 0) {
        file_object_by_depth((u8 *)staged_chunk_model, category);
    } else {
        file_object_by_depth((u8 *)staged_object_tree, category);
    }
}

static inline void clear_staged(void)
{
    staged_command = 0;
    staged_chunk_model = 0;
    staged_object_tree = 0;
    staged_motion = 0;
    staged_shape_motion = 0;
    staged_motion_link = 0;
    staged_link_shape_motion = 0;
    staged_scalar = 0.0f;
    staged_render_flags = 0;
}

/* Port: the staged command handed to the 2.0 scene (scene_hooks.h), which draws it later
 * through skies_scene_draw_staged. 0 when the scene does not take it. */
static int staged_to_scene(void *site)
{
    SkiesSceneStaged staged;
    __builtin_memset(&staged, 0, sizeof(staged));
    staged.command = staged_command;
    staged.render_flags = staged_render_flags;
    staged.scalar = staged_scalar;
    staged.object_tree = staged_object_tree;
    staged.chunk_model = staged_chunk_model;
    staged.motion = staged_motion;
    staged.shape_motion = staged_shape_motion;
    staged.motion_link = staged_motion_link;
    staged.link_shape_motion = staged_link_shape_motion;
    if (skies_scene_take_staged(&staged, site) == 0) {
        return 0;
    }
    clear_staged();
    return 1;
}

void skies_scene_draw_staged(const SkiesSceneStaged *staged)
{
    staged_command = staged->command;
    staged_render_flags = staged->render_flags;
    staged_scalar = staged->scalar;
    staged_object_tree = staged->object_tree;
    staged_chunk_model = staged->chunk_model;
    staged_motion = staged->motion;
    staged_shape_motion = staged->shape_motion;
    staged_motion_link = staged->motion_link;
    staged_link_shape_motion = staged->link_shape_motion;
    scene_render_layered_pass();
}

/* The branches of scene_render_layered_pass that matter here: 0x02000000 draws nothing, and
 * a layered command with 0x00100000 draws its solid parts, last, at 1.01 times the size.
 * The flags are worked out as render_flags_for_request does, without what it switches on. */
int skies_staged_last_draw(unsigned int render_flags)
{
    u32 flags = render_flags;

    if ((u32)scene_render_flags != 0x80000) {
        flags = (u32)scene_render_flags | (render_flags & 0x7F);
    }
    if (scene_render_flags_extra != 0 && (render_flags & 0xFFFFFF00) == 0) {
        flags |= scene_render_flags_extra | (render_flags & 0x7F);
    }
    if ((flags & 0x2000000) != 0) {
        return -1;
    }
    if ((flags & 0x8000000) != 0 || ((flags & 0x8000) == 0 && (flags & 0xFE000000) != 0)) {
        return (render_flags & 0x100000) != 0;
    }
    return 0;
}

/* The branches of scene_render_layered_pass again, for its depth writes. 0x1000 and the high bits but 0x01000000 and
 * 0x02000000 file the see-through part. */
int skies_staged_depth(unsigned int render_flags, unsigned int word, unsigned int extra)
{
    u32 flags = render_flags;

    if (word != 0x80000) {
        flags = word | (render_flags & 0x7F);
    }
    if (extra != 0 && (render_flags & 0xFFFFFF00) == 0) {
        flags |= extra | (render_flags & 0x7F);
    }
    if ((flags & 0xFE008000) != 0) {
        return SKIES_STAGED_DEPTH;
    }
    if ((flags & 0x1000000) != 0) {
        return (flags & 0x4000) != 0 ? SKIES_STAGED_NO_DEPTH : SKIES_STAGED_AS_SET;
    }
    return (flags & 0x1000) != 0 ? SKIES_STAGED_DEPTH : SKIES_STAGED_AS_SET;
}

void scene_render_layered_pass(void)
{
    u32 flags;
    s32 high;
    s32 pending;

    if (skies_scene_live != 0 && staged_to_scene(__builtin_return_address(0)) != 0) {
        return;
    }
    extern int skies_layered_call; /* src/engine/render/motion.c */
    static int calls;
    calls = (calls + 1) & 0x7FFFFFFF;
    skies_layered_call = calls | (calls == 0);
    flags = render_flags_for_request(staged_render_flags);
    scene_set_area_exceptions();
    if ((flags & 0xFF000000) != 0) {
        if ((flags & 0x2000000) == 0) {
            if ((flags & 0x8000000) != 0) {
                if ((flags & 0x200000) == 0) {
                    if (deferred_nodes_used < 0x400) {
                        if (deferred_arena_size > deferred_arena_used && deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                            s32 special;

                            special = main_mode == 6 && party_route.number == 0x74 && party_route.letter == 'a' ? 1 : 0;
                            if (special) {
                                begin_deferred_list(deferred_cursor, deferred_arena_size - deferred_arena_used, 6);
                            } else {
                                begin_deferred_list(deferred_cursor, deferred_arena_size - deferred_arena_used, 4);
                            }
                            draw_context_choose_layer_path();
                        }
                    }
                    {
                        s32 muted;

                        muted = flags & 0x4000;
                        if (muted) {
                            render_set_depth_test(1, 3, 0);
                        }
                        render_command_draw_staged();
                        if (muted) {
                            render_set_depth_test(1, 3, 1);
                        }
                    }
                    file_by_depth(5);
                }
                begin_deferred_list(0, 0, 2);
                if ((staged_render_flags & 0x100000) != 0) {
                    render_matrix_push();
                    light_bank1_to_view_space();
                    light_bank2_to_view_space();
                    render_matrix_scale(0, 1.01f, 1.01f, 1.01f);
                }
                render_command_draw_staged();
                if ((staged_render_flags & 0x100000) != 0) {
                    render_matrix_pop();
                }
                display_list_close_recording();
                draw_pass = 1;
            } else if ((flags & 0x8000) != 0) {
                material_set_pointer(0, 1);
                material_set_draw_parameters(6, draw_alpha_threshold, 0, 6, draw_alpha_threshold, 1);
                render_command_draw_staged();
                material_set_pointer(0, 1);
                material_set_draw_parameters(4, 0, 0, 7, 0, 1);
            } else {
                high = flags & 0xFE000000;
                if (high != 0) {
                    if ((flags & 0x200000) == 0) {
                        if (deferred_nodes_used < 0x400) {
                            if (deferred_arena_size > deferred_arena_used && deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                                s32 special;

                                special = main_mode == 6 && party_route.number == 0x74 && party_route.letter == 'a' ? 1 : 0;
                                if (special) {
                                    begin_deferred_list(deferred_cursor, deferred_arena_size - deferred_arena_used, 6);
                                } else {
                                    begin_deferred_list(deferred_cursor, deferred_arena_size - deferred_arena_used, 4);
                                }
                                draw_context_choose_layer_path();
                            }
                        }
                        {
                            s32 muted;

                            muted = flags & 0x4000;
                            if (muted) {
                                render_set_depth_test(1, 3, 0);
                            }
                            render_command_draw_staged();
                            if (muted) {
                                render_set_depth_test(1, 3, 1);
                            }
                        }
                        switch (high) {
                        case 0x10000000:
                        default:
                            high = 3;
                            break;
                        case 0x20000000:
                            high = 4;
                            break;
                        case 0x40000000:
                            high = 6;
                            break;
                        case 0x80000000:
                            high = 7;
                            break;
                        case 0x4000000:
                            high = 8;
                            break;
                        }
                        file_by_depth(high);
                    }
                    begin_deferred_list(0, 0, 2);
                    if ((staged_render_flags & 0x100000) != 0) {
                        render_matrix_push();
                        light_bank1_to_view_space();
                        light_bank2_to_view_space();
                        render_matrix_scale(0, 1.01f, 1.01f, 1.01f);
                    }
                    render_command_draw_staged();
                    if ((staged_render_flags & 0x100000) != 0) {
                        render_matrix_pop();
                    }
                    display_list_close_recording();
                    draw_pass = 1;
                } else if ((flags & 0x1000000) != 0) {
                    {
                        s32 muted;

                        muted = flags & 0x4000;
                        if (muted) {
                            render_set_depth_test(1, 3, 0);
                        }
                        render_command_draw_staged();
                        if (muted) {
                            render_set_depth_test(1, 3, 1);
                        }
                    }
                } else {
                    render_command_draw_staged();
                }
            }
        }
    } else if (deferred_depth_key_mode != 0) {
        if (deferred_nodes_used < 0x400) {
            if (deferred_arena_size > deferred_arena_used && deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                begin_deferred_list(deferred_cursor, deferred_arena_size - deferred_arena_used, 1);
                draw_context_choose_layer_path();
            }
        }
        render_command_draw_staged();
        if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used && deferred_arena_exists != 0 && deferred_sorting_on != 0) {
            f32 key;

            key = 0.0f;
            switch (deferred_depth_key_mode) {
            case 1:
                key = 1410055424.0f;
                break;
            case 2:
                key = 10000.0f;
                break;
            }
            deferred_register_list(2, 10000.0f + key);
        }
    } else {
        if ((flags & 0x8000) != 0) {
            material_set_pointer(0, 1);
            material_set_draw_parameters(6, draw_alpha_threshold, 0, 6, draw_alpha_threshold, 1);
            render_command_draw_staged();
            material_set_pointer(0, 1);
            material_set_draw_parameters(4, 0, 0, 7, 0, 1);
        } else {
            if (deferred_sorting_on != 0 && (flags & 0x1000) != 0) {
                if ((flags & 0x200000) == 0) {
                    if (deferred_nodes_used < 0x400) {
                        if (deferred_arena_size > deferred_arena_used && deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                            s32 special;

                            special = main_mode == 6 && party_route.number == 0x74 && party_route.letter == 'a' ? 1 : 0;
                            if (special) {
                                begin_deferred_list(deferred_cursor, deferred_arena_size - deferred_arena_used, 6);
                            } else {
                                begin_deferred_list(deferred_cursor, deferred_arena_size - deferred_arena_used, 4);
                            }
                            draw_context_choose_layer_path();
                        }
                    }
                    {
                        s32 muted;

                        muted = (flags & 0x4000) != 0 || skies_sky_sheet != 0;
                        if (muted) {
                            render_set_depth_test(1, 3, 0);
                        }
                        render_command_draw_staged();
                        if (muted) {
                            render_set_depth_test(1, 3, 1);
                        }
                    }
                    if ((flags & 0x800) != 0) {
                        file_by_depth(9);
                    } else {
                        /* not the cloud walls (0x400000, fld_storm1_wall_task): the ship flies close by their middle */
                        filed_without_depth = (flags & 0x404000) == 0x4000 && skies_sky_sheet == 0;
                        if ((flags & 0x80) != 0) {
                            file_by_depth(3);
                        } else {
                            file_by_depth(2);
                        }
                        filed_without_depth = 0;
                    }
                }
                if ((flags & 0x200) == 0) {
                    if ((flags & 0x100) != 0) {
                        if (deferred_nodes_used < 0x400) {
                            if (deferred_arena_size > deferred_arena_used && deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                                begin_deferred_list(deferred_cursor, deferred_arena_size - deferred_arena_used, 2);
                                draw_context_choose_layer_path();
                            }
                        }
                        render_command_draw_staged();
                        file_by_depth(0);
                    } else {
                        begin_deferred_list(0, 0, 2);
                        render_command_draw_staged();
                        display_list_close_recording();
                        draw_pass = 1;
                    }
                }
            } else {
                if (party_route.number == 0x217 && (flags & 0x4000) != 0) {
                    render_set_depth_test(1, 3, 0);
                }
                render_command_draw_staged();
                if (party_route.number == 0x217 && (flags & 0x4000) != 0) {
                    render_set_depth_test(1, 3, 1);
                }
            }
        }
    }
    skies_layered_call = 0;
    if ((flags & 0x2000) != 0) {
        material_set_uses_default_texture(0);
    }
    pending = scene_far_plane_override;
    clear_staged();
    switch (pending) {
    case 2:
        view_frustum.far_distance = 60000.0f;
        break;
    case 3:
        view_set_near_far(-1.0f, -60000.0f);
        break;
    case 1:
        view_set_near_far(-1.0f, -60000.0f);
        break;
    }
    scene_far_plane_override = 0;
    if (party_route.number == 0x11 && party_route.letter == 'a') {
        draw_alpha_threshold = 0x80;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D0680: set the area's exceptions for the pass --- */

void scene_set_area_exceptions(void) {
    scene_far_plane_override = 0;

    if (party_route.number == 0x74 && main_mode != 7) {
        if (party_route.letter == 'f') {
            scene_far_plane_override = 1;
            view_set_near_far(-1.0f, -1000000.0f);
        } else if (party_route.letter == 'a') {
            scene_far_plane_override = 2;
            view_frustum.far_distance = 1900.0f;
        } else if (party_route.letter == 'c' &&
                   (event_flag_bits[0x59] & 0x200) != 0) {
            scene_far_plane_override = 3;
            view_set_near_far(-1.0f, -400.0f);
        }
    }

    if (party_route.number == 0x11 && party_route.letter == 'a') {
        draw_alpha_threshold = 0xC0;
    }
}

/* --- 0x801D075C: draw the staged command --- */

/*
 * Port: in a layered pass (scene_render_flags without 0x400000) a tree none of whose parts has a
 * see-through strip is not drawn at all (skies_tree_draws, src/engine/render/chunk_scan.c), since
 * the pass would record nothing for it; skies_tree_begin and skies_tree_end bracket the draw so
 * the chunk drawers know whether idle parts may skip their vertex transform.
 *
 * Game: draws the staged model or tree for the current pass.
 * In: staged_command, staged_object_tree, staged_chunk_model, scene_render_flags.
 * Out: none.
 * Side effects: draws the staged command; in the layered pass, the tree's root gets the port's
 *   scan flags (0x10000000 and up), which loading the model anew clears.
 * Confirmed: the replay suite against main (2026-12-17): RNG, captures and cards the same in all
 *   27 sessions; docs/perf.md, "The Vita branch's speed-ups on Android".
 */

static void draw_staged(void);
void render_command_draw_staged(void) {
    int skies_tree_draws(void *root); /* these three in src/engine/render/chunk_scan.c */
    void skies_tree_begin(const void *root, int plain);
    void skies_tree_end(void);
    if ((scene_render_flags & 0x400000) == 0 && (staged_command & 0xF) == 0 && !skies_tree_draws(staged_object_tree)) {
        return;
    }
    skies_tree_begin((staged_command & 0xF) == 0 ? staged_object_tree : 0, (staged_command & 0x0F0F0000) == 0);
    draw_staged();
    skies_tree_end();
}

static void draw_staged(void) {
    if ((scene_render_flags & 0x400000) != 0 && (s32)staged_command == 0x10) {
        chunk_draw_model_two_sided(staged_object_tree);
    } else {
        switch ((s32)staged_command) {
        case 1:
            chunk_cpu_draw_model_plain(staged_chunk_model);
            break;
        case 2:
            chunk_cpu_draw_model_lit_bank1(staged_chunk_model);
            break;
        case 4:
            chunk_cpu_draw_model_effect(staged_chunk_model);
            break;
        case 8:
            chunk_cpu_draw_model_lit_bank2(staged_chunk_model);
            break;
        case 0x10:
            chunk_cpu_draw_tree_plain(staged_object_tree);
            break;
        case 0x20:
            chunk_cpu_draw_tree_lit_bank1(staged_object_tree);
            break;
        case 0x40:
            chunk_cpu_draw_tree_effect(staged_object_tree);
            break;
        case 0x80:
            chunk_cpu_draw_tree_lit_bank2(staged_object_tree);
            break;
        case 0x1000:
            motion_draw_tree(staged_object_tree, staged_motion, staged_scalar);
            break;
        case 0x2000:
            motion_draw_tree_set2(staged_object_tree, staged_motion, staged_scalar);
            break;
        case 0x4000:
            motion_draw_tree_set3(staged_object_tree, staged_motion, staged_scalar);
            break;
        case 0x8000:
            motion_draw_tree_set4(staged_object_tree, staged_motion, staged_scalar);
            break;
        case 0x10000:
            command_setup_9338_with_890a4(staged_object_tree, staged_motion, staged_shape_motion, staged_scalar);
            break;
        case 0x20000:
            command_setup_9338_with_873bc(staged_object_tree, staged_motion, staged_shape_motion, staged_scalar);
            break;
        case 0x40000:
            command_setup_9338_with_87c14(staged_object_tree, staged_motion, staged_shape_motion, staged_scalar);
            break;
        case 0x80000:
            command_setup_9338_with_8ab48(staged_object_tree, staged_motion, staged_shape_motion, staged_scalar);
            break;
        case 0x100000:
            motion_draw_tree_linked(staged_object_tree, staged_motion_link, staged_scalar);
            break;
        case 0x200000:
            motion_draw_tree_linked_set2(staged_object_tree, staged_motion_link, staged_scalar);
            break;
        case 0x400000:
            motion_draw_tree_linked_set3(staged_object_tree, staged_motion_link, staged_scalar);
            break;
        case 0x800000:
            motion_draw_tree_linked_set4(staged_object_tree, staged_motion_link, staged_scalar);
            break;
        case 0x1000000:
            command_setup_9b94_with_890a4(staged_object_tree, staged_motion_link, staged_link_shape_motion, staged_scalar);
            break;
        case 0x2000000:
            command_setup_9b94_with_873bc(staged_object_tree, staged_motion_link, staged_link_shape_motion, staged_scalar);
            break;
        case 0x4000000:
            command_setup_9b94_with_87c14(staged_object_tree, staged_motion_link, staged_link_shape_motion, staged_scalar);
            break;
        case 0x8000000:
            command_setup_9b94_with_8ab48(staged_object_tree, staged_motion_link, staged_link_shape_motion, staged_scalar);
            break;
        }
    }
}

/* --- 0x801D0AB4: work out the render flags for a request --- */

unsigned int render_flags_for_request(unsigned int request_flags) {
    unsigned int result;

    if ((u32)scene_render_flags == 0x80000) {
        result = request_flags;
    } else {
        result = (u32)scene_render_flags | (request_flags & 0x7F);
    }

    if (scene_render_flags_extra != 0 && (request_flags & 0xFFFFFF00) == 0) {
        result |= scene_render_flags_extra | (request_flags & 0x7F);
    }

    if ((result & 0x2000) != 0) {
        material_set_uses_default_texture(1);
    }

    return result;
}

/* --- 0x801D0B2C: clear the extra render flags --- */

/*
 * Clears the extra render-flag word that render_flags_for_request ORs into requests
 * whose value fits in the low byte.
 */
void render_flags_clear_extra(void) {
    scene_render_flags_extra = 0;
}

/* --- 0x801D0B38: set the extra render flags --- */

/*
 * Sets the extra render-flag word used by render_flags_for_request (title_leave_with_script_9730
 * passes 0x5000).
 */
void render_flags_set_extra(int extra_flags) {
    scene_render_flags_extra = extra_flags;
}

/* --- 0x801D0B40: read the render-flag word --- */

/*
 * Returns the global render-flag word (0x80000 = no override; see
 * render_flags_for_request and deferred_frame_reset).
 */
int render_flags_read_word(void) {
    return scene_render_flags;
}

/* --- 0x801D0B48: set the render-flag word --- */

/*
 * Sets the global render-flag word; fld_storm1_wall_task uses it to OR in
 * 0x00405000 temporarily and then restore the saved value.
 */
void render_flags_set_word(int flags_word) {
    scene_render_flags = flags_word;
}
