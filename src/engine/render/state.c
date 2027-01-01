/*
 * state: the fixed-function setups a draw chooses between.
 *
 * Three families. The TEV setups (0x80299BD8 to 0x8029AE38) program the texture
 * stages for a material kind; their argument says whether the material's alpha is
 * used, which mode2A of the render state (render_state.h) overrides when it is 1.
 * With alpha in use the stage takes alpha from texture times vertex and the first
 * alpha-test pair (alpha_compare_0..3C, z_compare_before_texture..5C); without, a constant alpha and
 * the second pair (z_compare_before_texture_no_alpha..48, alpha_ref_0_no_alpha..64). The vertex-descriptor setters
 * (0x8029AF68 to 0x8029B1E0) clear the descriptor (fn_8024D25C) and switch on the
 * attributes a strip drawer sends: 9 position, 10 normal, 11 colour, 13 the first
 * texture coordinate. primitive_apply_pipeline_preset is the preset the 2D primitives and effects use:
 * vertex format, channels and TEV in one call (0 textured, 1 textured with two
 * colours, 4 coloured, 5 lines, 7 lit). render_reset_vertex_formats declares the vertex formats once.
 *
 * The functions are in retail address order (0x80299BD8 to 0x8029B248, then
 * 0x8029CBD0) and still carry their address names.
 */

#include "render_state.h"
#include "scene_hooks.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

/* The alpha test with alpha in use: comparisons, references, operation, and the
 * constant-alpha selector. */
extern u32 alpha_compare_0;
extern u32 alpha_compare_1;
extern u32 z_compare_before_texture;
extern u8 alpha_ref_0;
extern u32 alpha_compare_op;
extern u8 alpha_ref_1;
/* The same without. */
extern u32 z_compare_before_texture_no_alpha;
extern u32 alpha_compare_0_no_alpha;
extern u32 alpha_compare_1_no_alpha;
extern u8 alpha_ref_0_no_alpha;
extern u32 alpha_compare_op_no_alpha;
extern u8 alpha_ref_1_no_alpha;
/* What is loaded (view.c): -1 forgets it. */
extern s32 primitive_preset_enabled;
extern s32 loaded_position_matrix;
extern s32 primitive_preset_current;

extern void fn_8024CD94(u32 attribute, u32 type);
extern void fn_8024D25C(void);
extern void fn_8024D294(u32 format, u32 attribute, s32 count, u32 type, u8 fraction);
extern void fn_8024DA9C(u32 stage, u32 color_operation, u32 alpha_operation, u32 color_input, u32 alpha_input,
                        u32 constant);
extern void fn_8024DD6C(u32 value);
extern void fn_8024FA9C(u32);
extern void fn_8024FAE0(u32, u32, u32, u32, u32, u32, u32);
extern void fn_80251138(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4);
extern void fn_8025117C(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4);
extern void fn_802511C0(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
extern void fn_80251228(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
extern void fn_802513DC(u32 stage, u32 raster_selection, u32 texture_selection);
extern void fn_80251430(u32 stage, u32 coordinate, u32 texture_map, u32 color_channel, u32 enable);
extern void fn_802514C8(u32 comparison_0, u8 reference_0, u32 operation, u32 comparison_1, u8 reference_1);
extern void fn_802515A0(u32 stage, u32 coordinate, u32 texture_map, u32 color_channel);
extern void fn_80251778(u32 value);
extern void fn_80251B38(u32 value);

/* --- 0x80299BD8: set the combiner for lit textured strips, five stages --- */

/*
 * tev_setup_lit_textured_five_stage: set the combiner for lit textured strips, five stages.
 *
 * Game: the model chunk walkers' combiner for textured geometry with the full light set: stage 0
 *   is texture times vertex colour, stages 1 to 4 add and scale the further lit colours, written
 *   twice as retail does. With alpha testing asked for (and the renderer mode word render_state_current
 *   +0x2A not 1) alpha is texture times vertex alpha with the alpha-test compare set; otherwise
 *   alpha is constant with the opaque compare set.
 * In: alpha_test (alpha testing).
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners,
 *   the depth compare location and the alpha compare.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_lit_textured_five_stage(int alpha_test) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    if (render_state_current.mode2A == 1) {
        alpha_test = 0;
    }

    fn_80251778(5);
    fn_802515A0(0, 0, 0, 4);
    fn_802515A0(1, 0xff, 0xff, 4);
    fn_802515A0(2, 0xff, 0xff, 4);
    fn_802515A0(3, 0xff, 0xff, 0xff);
    fn_802515A0(4, 0xff, 0xff, 0xff);

    fn_80251138(0, 15, 8, 10, 15);
    fn_802511C0(0, 0, 0, 1, 1, 0);
    fn_80251138(1, 10, 15, 15, 15);
    fn_802511C0(1, 0, 0, 1, 0, 1);
    fn_80251138(2, 10, 15, 15, 15);
    fn_802511C0(2, 0, 0, 1, 1, 2);
    fn_80251138(3, 4, 15, 15, 2);
    fn_802511C0(3, 1, 0, 0, 1, 1);
    fn_80251138(4, 2, 15, 15, 0);
    fn_802511C0(4, 0, 0, 0, 1, 0);

    if (alpha_test) {
        fn_8025117C(0, 7, 4, 5, 7);
        fn_8025117C(1, 7, 7, 7, 0);
        fn_80251228(1, 0, 0, 0, 1, 0);
        fn_8025117C(2, 7, 7, 7, 0);
        fn_80251228(2, 0, 0, 0, 1, 0);
        fn_8025117C(3, 7, 7, 7, 0);
        fn_80251228(3, 0, 0, 0, 1, 0);
        fn_8025117C(4, 7, 7, 7, 0);
        fn_80251228(4, 0, 0, 0, 1, 0);
        fn_80251B38(z_compare_before_texture & 0xff);
        fn_802514C8(alpha_compare_0, alpha_ref_0, alpha_compare_op,
                    alpha_compare_1, alpha_ref_1);
    } else {
        fn_8025117C(0, 6, 7, 7, 7);
        fn_80251B38(z_compare_before_texture_no_alpha & 0xff);
        fn_802514C8(alpha_compare_0_no_alpha, alpha_ref_0_no_alpha, alpha_compare_op_no_alpha,
                    alpha_compare_1_no_alpha, alpha_ref_1_no_alpha);
    }

    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_8025117C(1, 7, 7, 7, 0);
    fn_80251228(1, 0, 0, 0, 1, 0);
    fn_8025117C(2, 7, 7, 7, 0);
    fn_80251228(2, 0, 0, 0, 1, 0);
    fn_8025117C(3, 7, 7, 7, 0);
    fn_80251228(3, 0, 0, 0, 1, 0);
    fn_8025117C(4, 7, 7, 7, 0);
    fn_80251228(4, 0, 0, 0, 1, 0);
}

/* --- 0x80299FC8: set the combiner for two samples of texture 1 times vertex colour --- */

/*
 * tev_setup_dual_sample_lit: set the combiner for two samples of texture 1 times vertex colour.
 *
 * Game: three stages: two samples of texture map 1 through texture coordinates 0 and 1 (the second
 *   with swapped channels) added together, then multiplied by the vertex colour and doubled.
 * In: none.
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners,
 *   two texture coordinate generators and the swap table.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_dual_sample_lit(void) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    fn_8024DA9C(0, 1, 4, 60, 0, 125);
    fn_8024DA9C(1, 1, 5, 60, 0, 125);
    fn_8024DD6C(2);
    fn_80251778(3);
    fn_802515A0(0, 0, 1, 255);
    fn_802515A0(1, 1, 1, 255);
    fn_802515A0(2, 255, 255, 4);
    fn_80251430(1, 2, 0, 0, 1);
    fn_802513DC(1, 0, 1);
    fn_80251138(0, 15, 15, 15, 8);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    fn_80251138(1, 8, 15, 15, 0);
    fn_802511C0(1, 0, 0, 0, 1, 0);
    fn_80251138(2, 15, 10, 0, 15);
    fn_802511C0(2, 0, 0, 1, 1, 0);
    fn_8025117C(0, 7, 7, 7, 7);
    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_8025117C(1, 4, 7, 7, 0);
    fn_80251228(1, 0, 0, 0, 1, 0);
    fn_8025117C(2, 7, 7, 7, 0);
    fn_80251228(2, 0, 0, 0, 1, 0);
}

/* --- 0x8029A1C8: set the combiner for untextured strips, colour doubled --- */

/*
 * tev_setup_untextured_doubled: set the combiner for untextured strips, colour doubled.
 *
 * Game: one stage: vertex colour doubled; alpha is the vertex alpha when use_vertex_alpha is set, else
 *   constant. The lit chunk walkers use it.
 * In: use_vertex_alpha (use vertex alpha).
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_untextured_doubled(int use_vertex_alpha) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    fn_802515A0(0, 0xff, 0xff, 4);
    fn_80251778(1);
    fn_80251138(0, 10, 15, 15, 15);
    fn_802511C0(0, 0, 0, 1, 1, 0);
    if (use_vertex_alpha) {
        fn_8025117C(0, 5, 7, 7, 7);
    } else {
        fn_8025117C(0, 6, 7, 7, 7);
    }
    fn_80251228(0, 0, 0, 0, 1, 0);
}

/* --- 0x8029A298: set the combiner for two samples of texture 1 --- */

/*
 * tev_setup_dual_sample: set the combiner for two samples of texture 1.
 *
 * Game: two stages: two samples of texture map 1 through texture coordinates 0 and 1 (the second
 *   with swapped channels) added together.
 * In: none.
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners,
 *   two texture coordinate generators and the swap table.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_dual_sample(void) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    fn_8024DA9C(0, 1, 4, 60, 0, 125);
    fn_8024DA9C(1, 1, 5, 60, 0, 125);
    fn_8024DD6C(2);
    fn_80251778(2);
    fn_802515A0(0, 0, 1, 255);
    fn_802515A0(1, 1, 1, 255);
    fn_80251430(1, 2, 0, 0, 1);
    fn_802513DC(1, 0, 1);
    fn_80251138(0, 15, 15, 15, 8);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    fn_80251138(1, 8, 15, 15, 0);
    fn_802511C0(1, 0, 0, 0, 1, 0);
    fn_8025117C(0, 7, 7, 7, 7);
    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_8025117C(1, 4, 7, 7, 0);
    fn_80251228(1, 0, 0, 0, 1, 0);
}

/* --- 0x8029A41C: set the combiner for untextured strips --- */

/*
 * tev_setup_untextured: set the combiner for untextured strips.
 *
 * Game: one stage: vertex colour as is; alpha is the vertex alpha when use_vertex_alpha is set, else constant.
 *   The plain chunk walkers and the shadow volumes use it.
 * In: use_vertex_alpha (use vertex alpha).
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_untextured(int use_vertex_alpha) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    fn_802515A0(0, 0xff, 0xff, 4);
    fn_80251778(1);
    fn_80251138(0, 10, 15, 15, 15);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    if (use_vertex_alpha) {
        fn_8025117C(0, 5, 7, 7, 7);
    } else {
        fn_8025117C(0, 6, 7, 7, 7);
    }
    fn_80251228(0, 0, 0, 0, 1, 0);
}

/* --- 0x8029A4EC: set the combiner for textured strips with a second colour added --- */

/*
 * tev_setup_textured_plus_second_colour: set the combiner for textured strips with a second colour added.
 *
 * Game: two stages: texture times vertex colour, then the second vertex colour channel added (the
 *   highlight). With alpha testing asked for (and the renderer mode word render_state_current +0x2A not
 *   1) alpha is texture times vertex alpha with the alpha-test compare set; otherwise alpha is
 *   constant with the opaque compare set.
 * In: alpha_test (alpha testing).
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners,
 *   the depth compare location and the alpha compare.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_textured_plus_second_colour(int alpha_test) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    if (render_state_current.mode2A == 1) {
        alpha_test = 0;
    }

    fn_80251778(2);
    fn_802515A0(0, 0, 0, 4);
    fn_802515A0(1, 0xff, 0xff, 5);
    fn_80251138(0, 15, 8, 10, 15);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    fn_80251138(1, 10, 15, 15, 0);
    fn_802511C0(1, 0, 0, 0, 1, 0);
    if (alpha_test) {
        fn_8025117C(0, 7, 4, 5, 7);
        fn_80251B38(z_compare_before_texture & 0xFF);
        fn_802514C8(alpha_compare_0, alpha_ref_0, alpha_compare_op,
                    alpha_compare_1, alpha_ref_1);
    } else {
        fn_8025117C(0, 6, 7, 7, 7);
        fn_80251B38(z_compare_before_texture_no_alpha & 0xFF);
        fn_802514C8(alpha_compare_0_no_alpha, alpha_ref_0_no_alpha, alpha_compare_op_no_alpha,
                    alpha_compare_1_no_alpha, alpha_ref_1_no_alpha);
    }
    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_8025117C(1, 7, 7, 7, 0);
    fn_80251228(1, 0, 0, 0, 1, 0);
}

/* --- 0x8029A698: set the combiner for two samples of texture 1, vertex colour and texture 0 --- */

/*
 * tev_setup_dual_sample_lit_textured: set the combiner for two samples of texture 1, vertex colour and texture 0.
 *
 * Game: four stages: the two samples of texture map 1, times the vertex colour doubled, times
 *   texture map 0. coordinate_layout chooses where the three texture coordinates come from: 0 the vertex's
 *   coordinates 1, 2 and 0, otherwise coordinates 0 and 1 and a third generated from the normal
 *   (matrix 30). With alpha testing asked for (and the renderer mode word render_state_current +0x2A not
 *   1) alpha is texture times vertex alpha with the alpha-test compare set; otherwise alpha is
 *   constant with the opaque compare set.
 * In: alpha_test (alpha testing), coordinate_layout (the coordinate layout).
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners,
 *   three texture coordinate generators, the swap table and the alpha compare.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_dual_sample_lit_textured(int alpha_test, int coordinate_layout) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    if (render_state_current.mode2A == 1) {
        alpha_test = 0;
    }

    fn_8024DD6C(3);
    if (coordinate_layout == 0) {
        fn_8024DA9C(0, 1, 5, 60, 0, 125);
        fn_8024DA9C(1, 1, 6, 60, 0, 125);
        fn_8024DA9C(2, 1, 4, 60, 0, 125);
    } else {
        fn_8024DA9C(0, 1, 4, 60, 0, 125);
        fn_8024DA9C(1, 1, 5, 60, 0, 125);
        fn_8024DA9C(2, 0, 1, 30, 0, 125);
    }

    fn_80251778(4);
    fn_802515A0(0, 0, 1, 255);
    fn_802515A0(1, 1, 1, 255);
    fn_802515A0(2, 255, 255, 4);
    fn_802515A0(3, 2, 0, 255);
    fn_80251430(1, 2, 0, 0, 1);
    fn_802513DC(1, 0, 1);

    fn_80251138(0, 15, 15, 15, 8);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    fn_80251138(1, 8, 15, 15, 0);
    fn_802511C0(1, 0, 0, 0, 1, 0);
    fn_80251138(2, 15, 10, 0, 15);
    fn_802511C0(2, 0, 0, 1, 1, 0);
    fn_80251138(3, 15, 8, 0, 15);
    fn_802511C0(3, 0, 0, 0, 1, 0);

    if (alpha_test) {
        fn_80251B38(z_compare_before_texture & 0xFF);
        fn_802514C8(alpha_compare_0, alpha_ref_0, alpha_compare_op,
                    alpha_compare_1, alpha_ref_1);
    } else {
        fn_80251B38(z_compare_before_texture_no_alpha & 0xFF);
        fn_802514C8(alpha_compare_0_no_alpha, alpha_ref_0_no_alpha, alpha_compare_op_no_alpha,
                    alpha_compare_1_no_alpha, alpha_ref_1_no_alpha);
    }

    fn_8025117C(0, 7, 7, 7, 7);
    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_8025117C(1, 4, 7, 7, 0);
    fn_80251228(1, 0, 0, 0, 1, 0);
    fn_8025117C(2, 7, 7, 7, 0);
    fn_80251228(2, 0, 0, 0, 1, 0);
    fn_8025117C(3, 7, 4, 0, 7);
    fn_80251228(3, 0, 0, 0, 1, 0);
}

/* --- 0x8029AA14: set the combiner for textured strips, colour doubled --- */

/*
 * tev_setup_textured_doubled: set the combiner for textured strips, colour doubled.
 *
 * Game: one stage: texture times vertex colour, doubled. The lit chunk walkers use it. With alpha
 *   testing asked for (and the renderer mode word render_state_current +0x2A not 1) alpha is texture
 *   times vertex alpha with the alpha-test compare set; otherwise alpha is constant with the
 *   opaque compare set.
 * In: alpha_test (alpha testing).
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners,
 *   the depth compare location and the alpha compare.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_textured_doubled(int alpha_test) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    if (render_state_current.mode2A == 1) {
        alpha_test = 0;
    }

    fn_80251778(1);
    fn_802515A0(0, 0, 0, 4);
    fn_80251138(0, 15, 8, 10, 15);
    fn_802511C0(0, 0, 0, 1, 1, 0);
    if (alpha_test) {
        fn_8025117C(0, 7, 4, 5, 7);
        fn_80251B38(z_compare_before_texture & 0xff);
        fn_802514C8(alpha_compare_0, alpha_ref_0, alpha_compare_op,
                    alpha_compare_1, alpha_ref_1);
    } else {
        fn_8025117C(0, 6, 7, 7, 7);
        fn_80251B38(z_compare_before_texture_no_alpha & 0xff);
        fn_802514C8(alpha_compare_0_no_alpha, alpha_ref_0_no_alpha, alpha_compare_op_no_alpha,
                    alpha_compare_1_no_alpha, alpha_ref_1_no_alpha);
    }
    fn_80251228(0, 0, 0, 0, 1, 0);
}

/* --- 0x8029AB44: set the combiner for two samples of texture 1 times texture 0 --- */

/*
 * tev_setup_dual_sample_textured: set the combiner for two samples of texture 1 times texture 0.
 *
 * Game: three stages: the two samples of texture map 1 added, times texture map 0. coordinate_layout chooses
 *   the coordinate layout as in tev_setup_dual_sample_lit_textured. With alpha testing asked for (and the renderer mode
 *   word render_state_current +0x2A not 1) alpha is texture times vertex alpha with the alpha-test
 *   compare set; otherwise alpha is constant with the opaque compare set.
 * In: alpha_test (alpha testing), coordinate_layout (the coordinate layout).
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners,
 *   three texture coordinate generators, the swap table and the alpha compare.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_dual_sample_textured(int alpha_test, int coordinate_layout) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    if (render_state_current.mode2A == 1) {
        alpha_test = 0;
    }

    if (coordinate_layout == 0) {
        fn_8024DA9C(0, 1, 5, 60, 0, 125);
        fn_8024DA9C(1, 1, 6, 60, 0, 125);
        fn_8024DA9C(2, 1, 4, 60, 0, 125);
    } else {
        fn_8024DA9C(0, 1, 4, 60, 0, 125);
        fn_8024DA9C(1, 1, 5, 60, 0, 125);
        fn_8024DA9C(2, 0, 1, 30, 0, 125);
    }

    fn_8024DD6C(3);
    fn_80251778(3);
    fn_802515A0(0, 0, 1, 255);
    fn_802515A0(1, 1, 1, 255);
    fn_802515A0(2, 2, 0, 255);
    fn_80251430(1, 2, 0, 0, 1);
    fn_802513DC(1, 0, 1);
    fn_80251138(0, 15, 15, 15, 8);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    fn_80251138(1, 8, 15, 15, 0);
    fn_802511C0(1, 0, 0, 0, 1, 0);
    fn_80251138(2, 15, 8, 0, 15);
    fn_802511C0(2, 0, 0, 0, 1, 0);

    if (alpha_test) {
        fn_80251B38(z_compare_before_texture & 0xff);
        fn_802514C8(alpha_compare_0, alpha_ref_0, alpha_compare_op,
                    alpha_compare_1, alpha_ref_1);
    } else {
        fn_80251B38(z_compare_before_texture_no_alpha & 0xff);
        fn_802514C8(alpha_compare_0_no_alpha, alpha_ref_0_no_alpha, alpha_compare_op_no_alpha,
                    alpha_compare_1_no_alpha, alpha_ref_1_no_alpha);
    }

    fn_8025117C(0, 7, 7, 7, 7);
    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_8025117C(1, 4, 7, 7, 0);
    fn_80251228(1, 0, 0, 0, 1, 0);
    fn_8025117C(2, 7, 4, 0, 7);
    fn_80251228(2, 0, 0, 0, 1, 0);
}

/* --- 0x8029AE38: set the combiner for textured strips --- */

/*
 * tev_setup_textured: set the combiner for textured strips.
 *
 * Game: one stage: texture times vertex colour. With alpha testing asked for (and the renderer
 *   mode word render_state_current +0x2A not 1) alpha is texture times vertex alpha with the alpha-test
 *   compare set; otherwise alpha is constant with the opaque compare set.
 * In: alpha_test (alpha testing).
 * Out: none.
 * Side effects: sets the number of TEV stages, their orders and their colour and alpha combiners,
 *   the depth compare location and the alpha compare.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments; not compared on screen pass by pass
 */
void tev_setup_textured(int alpha_test) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    if (render_state_current.mode2A == 1) {
        alpha_test = 0;
    }

    fn_80251778(1);
    fn_802515A0(0, 0, 0, 4);
    fn_80251138(0, 15, 8, 10, 15);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    if (alpha_test) {
        fn_8025117C(0, 7, 4, 5, 7);
        fn_80251B38(z_compare_before_texture & 0xFF);
        fn_802514C8(alpha_compare_0, alpha_ref_0, alpha_compare_op,
                    alpha_compare_1, alpha_ref_1);
    } else {
        fn_8025117C(0, 6, 7, 7, 7);
        fn_80251B38(z_compare_before_texture_no_alpha & 0xFF);
        fn_802514C8(alpha_compare_0_no_alpha, alpha_ref_0_no_alpha, alpha_compare_op_no_alpha,
                    alpha_compare_1_no_alpha, alpha_ref_1_no_alpha);
    }
    fn_80251228(0, 0, 0, 0, 1, 0);
}

/* --- 0x8029AF68: declare a vertex of position --- */

/*
 * vertex_desc_set_position: declare a vertex of position.
 *
 * Game: clears the GX vertex description and declares the attributes a strip submitter is about to
 *   send: position. Each argument is the attribute's type (1 direct, 3 indexed by 16 bits).
 * In: one type per attribute, in that order.
 * Out: none.
 * Side effects: GXClearVtxDesc, then GXSetVtxDesc for attribute 9.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void vertex_desc_set_position(s32 value) {
    fn_8024D25C();
    fn_8024CD94(9, value);
}

/* --- 0x8029AFA0: declare a vertex of position, colour --- */

/*
 * vertex_desc_set_position_colour: declare a vertex of position, colour.
 *
 * Game: clears the GX vertex description and declares the attributes a strip submitter is about to
 *   send: position, colour. Each argument is the attribute's type (1 direct, 3 indexed by 16
 *   bits).
 * In: one type per attribute, in that order.
 * Out: none.
 * Side effects: GXClearVtxDesc, then GXSetVtxDesc for attributes 9, 11.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void vertex_desc_set_position_colour(u32 first, u32 second) {
    fn_8024D25C();
    fn_8024CD94(9, first);
    fn_8024CD94(11, second);
}

/* --- 0x8029AFF0: declare a vertex of position, normal, colour --- */

/*
 * vertex_desc_set_position_normal_colour: declare a vertex of position, normal, colour.
 *
 * Game: clears the GX vertex description and declares the attributes a strip submitter is about to
 *   send: position, normal, colour. Each argument is the attribute's type (1 direct, 3 indexed by
 *   16 bits).
 * In: one type per attribute, in that order.
 * Out: none.
 * Side effects: GXClearVtxDesc, then GXSetVtxDesc for attributes 9, 10, 11.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void vertex_desc_set_position_normal_colour(u32 first, u32 second, u32 third) {
    fn_8024D25C();
    fn_8024CD94(9, first);
    fn_8024CD94(10, second);
    fn_8024CD94(11, third);
}

/* --- 0x8029B058: declare a vertex of position, normal --- */

/*
 * vertex_desc_set_position_normal: declare a vertex of position, normal.
 *
 * Game: clears the GX vertex description and declares the attributes a strip submitter is about to
 *   send: position, normal. Each argument is the attribute's type (1 direct, 3 indexed by 16
 *   bits).
 * In: one type per attribute, in that order.
 * Out: none.
 * Side effects: GXClearVtxDesc, then GXSetVtxDesc for attributes 9, 10.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void vertex_desc_set_position_normal(u32 first, u32 second) {
    fn_8024D25C();
    fn_8024CD94(9, first);
    fn_8024CD94(10, second);
}

/* --- 0x8029B0A8: declare a vertex of position, colour, texture coordinate --- */

/*
 * vertex_desc_set_position_colour_uv: declare a vertex of position, colour, texture coordinate.
 *
 * Game: clears the GX vertex description and declares the attributes a strip submitter is about to
 *   send: position, colour, texture coordinate. Each argument is the attribute's type (1 direct,
 *   3 indexed by 16 bits).
 * In: one type per attribute, in that order.
 * Out: none.
 * Side effects: GXClearVtxDesc, then GXSetVtxDesc for attributes 9, 11, 13.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void vertex_desc_set_position_colour_uv(u32 first, u32 second, u32 third) {
    fn_8024D25C();
    fn_8024CD94(9, first);
    fn_8024CD94(11, second);
    fn_8024CD94(13, third);
}

/* --- 0x8029B110: declare a vertex of position, texture coordinate --- */

/*
 * vertex_desc_set_position_uv: declare a vertex of position, texture coordinate.
 *
 * Game: clears the GX vertex description and declares the attributes a strip submitter is about to
 *   send: position, texture coordinate. Each argument is the attribute's type (1 direct, 3
 *   indexed by 16 bits).
 * In: one type per attribute, in that order.
 * Out: none.
 * Side effects: GXClearVtxDesc, then GXSetVtxDesc for attributes 9, 13.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void vertex_desc_set_position_uv(u32 first, u32 second) {
    fn_8024D25C();
    fn_8024CD94(9, first);
    fn_8024CD94(13, second);
}

/* --- 0x8029B160: declare a vertex of position, normal, colour, texture coordinate --- */

/*
 * vertex_desc_set_position_normal_colour_uv: declare a vertex of position, normal, colour, texture coordinate.
 *
 * Game: clears the GX vertex description and declares the attributes a strip submitter is about to
 *   send: position, normal, colour, texture coordinate. Each argument is the attribute's type (1
 *   direct, 3 indexed by 16 bits).
 * In: one type per attribute, in that order.
 * Out: none.
 * Side effects: GXClearVtxDesc, then GXSetVtxDesc for attributes 9, 10, 11, 13.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void vertex_desc_set_position_normal_colour_uv(u32 first, u32 second, u32 third, u32 fourth) {
    fn_8024D25C();
    fn_8024CD94(9, first);
    fn_8024CD94(10, second);
    fn_8024CD94(11, third);
    fn_8024CD94(13, fourth);
}

/* --- 0x8029B1E0: declare a vertex of position, normal, texture coordinate --- */

/*
 * vertex_desc_set_position_normal_uv: declare a vertex of position, normal, texture coordinate.
 *
 * Game: clears the GX vertex description and declares the attributes a strip submitter is about to
 *   send: position, normal, texture coordinate. Each argument is the attribute's type (1 direct,
 *   3 indexed by 16 bits).
 * In: one type per attribute, in that order.
 * Out: none.
 * Side effects: GXClearVtxDesc, then GXSetVtxDesc for attributes 9, 10, 13.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void vertex_desc_set_position_normal_uv(u32 first, u32 second, u32 third) {
    fn_8024D25C();
    fn_8024CD94(9, first);
    fn_8024CD94(10, second);
    fn_8024CD94(13, third);
}

/* --- 0x8029B248: apply a pipeline preset for immediate primitives --- */

#define SHARED_ALPHA_SETUP(effective_enabled)                                \
    do {                                                                     \
        if (effective_enabled) {                                             \
            fn_8025117C(0, 7, 4, 5, 7);                                    \
            fn_80251B38(z_compare_before_texture & 0xFF);                               \
            fn_802514C8(alpha_compare_0, alpha_ref_0, alpha_compare_op,           \
                        alpha_compare_1, alpha_ref_1);                         \
        } else {                                                             \
            fn_8025117C(0, 6, 7, 7, 7);                                    \
            fn_80251B38(z_compare_before_texture_no_alpha & 0xFF);                               \
            fn_802514C8(alpha_compare_0_no_alpha, alpha_ref_0_no_alpha, alpha_compare_op_no_alpha,           \
                        alpha_compare_1_no_alpha, alpha_ref_1_no_alpha);                         \
        }                                                                    \
        fn_80251228(0, 0, 0, 0, 1, 0);                                     \
    } while (0)

#define DIRECT_ALPHA_SETUP(enabled)                                          \
    do {                                                                     \
        if (enabled) {                                                       \
            fn_8025117C(0, 5, 7, 7, 7);                                    \
        } else {                                                             \
            fn_8025117C(0, 6, 7, 7, 7);                                    \
        }                                                                    \
        fn_80251228(0, 0, 0, 0, 1, 0);                                     \
    } while (0)

#define APPLY_PRESET(preset, enabled)                                        \
    do {                                                                     \
        s32 effective_enabled;                                               \
        switch (preset) {                                                    \
        case 0:                                                              \
            fn_8024DA9C(0, 1, 4, 60, 0, 125);                              \
            fn_8024D25C();                                                   \
            fn_8024CD94(9, 1);                                              \
            fn_8024CD94(11, 1);                                             \
            fn_8024CD94(13, 1);                                             \
            fn_8024D294(0, 9, 1, 4, 0);                                    \
            fn_8024D294(0, 11, 1, 5, 0);                                   \
            fn_8024D294(0, 13, 1, 4, 0);                                   \
            fn_8024FA9C(1);                                                 \
            fn_8024FAE0(4, 0, 1, 1, 0, 0, 2);                              \
            fn_8024DD6C(1);                                                 \
            effective_enabled = enabled;                                    \
            if (render_state_current.mode2A == 1)                         \
                effective_enabled = 0;                                      \
            fn_80251778(1);                                                 \
            fn_802515A0(0, 0, 0, 4);                                       \
            fn_80251138(0, 15, 8, 10, 15);                                 \
            fn_802511C0(0, 0, 0, 0, 1, 0);                                 \
            SHARED_ALPHA_SETUP(effective_enabled);                           \
            break;                                                           \
        case 1:                                                              \
            fn_8024DA9C(0, 1, 4, 60, 0, 125);                              \
            fn_8024D25C();                                                   \
            fn_8024CD94(9, 1);                                              \
            fn_8024CD94(11, 1);                                             \
            fn_8024CD94(12, 1);                                             \
            fn_8024CD94(13, 1);                                             \
            fn_8024D294(0, 9, 1, 4, 0);                                    \
            fn_8024D294(0, 11, 1, 5, 0);                                   \
            fn_8024D294(0, 12, 1, 5, 0);                                   \
            fn_8024D294(0, 13, 1, 4, 0);                                   \
            fn_8024FA9C(2);                                                 \
            fn_8024FAE0(4, 0, 1, 1, 0, 0, 2);                              \
            fn_8024FAE0(5, 0, 1, 1, 0, 0, 2);                              \
            fn_8024DD6C(1);                                                 \
            effective_enabled = enabled;                                    \
            if (render_state_current.mode2A == 1)                         \
                effective_enabled = 0;                                      \
            fn_80251778(2);                                                 \
            fn_802515A0(0, 0, 0, 4);                                       \
            fn_802515A0(1, 0xFF, 0xFF, 5);                                 \
            fn_80251138(0, 15, 8, 10, 15);                                 \
            fn_802511C0(0, 0, 0, 0, 1, 0);                                 \
            fn_80251138(1, 10, 15, 15, 0);                                 \
            fn_802511C0(1, 0, 0, 0, 1, 0);                                 \
            SHARED_ALPHA_SETUP(effective_enabled);                           \
            fn_8025117C(1, 7, 7, 7, 0);                                    \
            fn_80251228(1, 0, 0, 0, 1, 0);                                 \
            break;                                                           \
        case 2:                                                              \
            fn_8024DA9C(0, 1, 4, 60, 0, 125);                              \
            fn_8024D25C();                                                   \
            fn_8024CD94(9, 1);                                              \
            fn_8024CD94(13, 1);                                             \
            fn_8024D294(0, 9, 1, 4, 0);                                    \
            fn_8024D294(0, 11, 1, 5, 0);                                   \
            fn_8024D294(0, 13, 1, 4, 0);                                   \
            fn_8024FA9C(1);                                                 \
            fn_8024FAE0(4, 0, 1, 0, 0, 0, 2);                              \
            fn_8024DD6C(1);                                                 \
            effective_enabled = enabled;                                    \
            if (render_state_current.mode2A == 1)                         \
                effective_enabled = 0;                                      \
            fn_80251778(1);                                                 \
            fn_802515A0(0, 0, 0, 4);                                       \
            fn_80251138(0, 15, 8, 10, 15);                                 \
            fn_802511C0(0, 0, 0, 0, 1, 0);                                 \
            SHARED_ALPHA_SETUP(effective_enabled);                           \
            break;                                                           \
        case 3:                                                              \
            fn_8024DA9C(0, 1, 4, 60, 0, 125);                              \
            fn_8024D25C();                                                   \
            fn_8024CD94(9, 1);                                              \
            fn_8024CD94(13, 1);                                             \
            fn_8024D294(0, 9, 1, 4, 0);                                    \
            fn_8024D294(0, 11, 1, 5, 0);                                   \
            fn_8024D294(0, 12, 1, 5, 0);                                   \
            fn_8024D294(0, 13, 1, 4, 0);                                   \
            fn_8024FA9C(2);                                                 \
            fn_8024FAE0(4, 0, 1, 0, 0, 0, 2);                              \
            fn_8024FAE0(5, 0, 0, 1, 0, 0, 2);                              \
            fn_8024DD6C(1);                                                 \
            effective_enabled = enabled;                                    \
            if (render_state_current.mode2A == 1)                         \
                effective_enabled = 0;                                      \
            fn_80251778(2);                                                 \
            fn_802515A0(0, 0, 0, 4);                                       \
            fn_802515A0(1, 0xFF, 0xFF, 5);                                 \
            fn_80251138(0, 15, 8, 10, 15);                                 \
            fn_802511C0(0, 0, 0, 0, 1, 0);                                 \
            fn_80251138(1, 10, 15, 15, 0);                                 \
            fn_802511C0(1, 0, 0, 0, 1, 0);                                 \
            SHARED_ALPHA_SETUP(effective_enabled);                           \
            fn_8025117C(1, 7, 7, 7, 0);                                    \
            fn_80251228(1, 0, 0, 0, 1, 0);                                 \
            break;                                                           \
        case 4:                                                              \
            fn_8024D25C();                                                   \
            fn_8024CD94(9, 1);                                              \
            fn_8024CD94(11, 1);                                             \
            fn_8024D294(0, 9, 1, 4, 0);                                    \
            fn_8024D294(0, 11, 1, 5, 0);                                   \
            fn_8024FA9C(1);                                                 \
            fn_8024FAE0(4, 0, 1, 1, 0, 0, 2);                              \
            fn_8024DD6C(0);                                                 \
            fn_802515A0(0, 0xFF, 0xFF, 4);                                 \
            fn_80251778(1);                                                 \
            fn_80251138(0, 10, 15, 15, 15);                                \
            fn_802511C0(0, 0, 0, 0, 1, 0);                                 \
            DIRECT_ALPHA_SETUP(enabled);                                    \
            break;                                                           \
        case 5:                                                              \
            fn_8024D25C();                                                   \
            fn_8024CD94(9, 1);                                              \
            fn_8024D294(0, 9, 1, 4, 0);                                    \
            fn_8024D294(0, 11, 1, 5, 0);                                   \
            fn_8024FA9C(1);                                                 \
            fn_8024FAE0(4, 0, 1, 0, 0, 0, 2);                              \
            fn_8024DD6C(0);                                                 \
            fn_802515A0(0, 0xFF, 0xFF, 4);                                 \
            fn_80251778(1);                                                 \
            fn_80251138(0, 10, 15, 15, 15);                                \
            fn_802511C0(0, 0, 0, 0, 1, 0);                                 \
            DIRECT_ALPHA_SETUP(enabled);                                    \
            break;                                                           \
        }                                                                    \
    } while (0)

/*
 * primitive_apply_pipeline_preset: apply a pipeline preset for immediate primitives.
 *
 * Game: the six GX setups of the immediate-mode primitives (lines, coloured and textured strips in
 *   2D and 3D, debug text): 0 position, colour and texture; 1 the same with a second colour
 *   added; 2 and 3 the same pair with the colour channel taken from the material instead of the
 *   vertex; 4 position and colour, untextured; 5 position only. Each sets the vertex description
 *   and formats, the channel and texture generator counts and the combiner.
 * In: preset (0 to 5), enabled (alpha testing, or vertex alpha for presets 4 and 5).
 * Out: none.
 * Side effects: writes GX state every call, and remembers the preset and the flag in primitive_preset_current
 *   and primitive_preset_enabled.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void primitive_apply_pipeline_preset(s32 preset, s32 enabled) {
    if (primitive_preset_current != preset) {
        APPLY_PRESET(preset, enabled);
        primitive_preset_current = preset;
        primitive_preset_enabled = enabled;
    } else {
        APPLY_PRESET(preset, enabled);
        primitive_preset_enabled = enabled;
    }
}

/* --- 0x8029CBD0: reset the vertex formats and forget the cached preset --- */

/*
 * render_reset_vertex_formats: reset the vertex formats and forget the cached preset.
 *
 * Game: when the renderer is set up for a screen size: forgets the cached primitive preset and
 *   declares the component formats of vertex formats 0 and 2 to 5 (float positions and normals,
 *   RGBA8 colours, float or 8- and 10-bit fixed point texture coordinates).
 * In: none.
 * Out: none.
 * Side effects: sets primitive_preset_current, loaded_position_matrix and primitive_preset_enabled to -1 and calls GXSetVtxAttrFmt
 *   26 times.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void render_reset_vertex_formats(void) {
    primitive_preset_current = -1;
    loaded_position_matrix = -1;
    primitive_preset_enabled = -1;

    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    fn_8024D294(0, 12, 1, 5, 0);
    fn_8024D294(0, 13, 1, 4, 0);
    fn_8024D294(0, 14, 1, 4, 0);

    fn_8024D294(2, 9, 1, 4, 0);
    fn_8024D294(2, 10, 0, 4, 0);
    fn_8024D294(2, 11, 1, 5, 0);
    fn_8024D294(2, 12, 1, 5, 0);
    fn_8024D294(2, 13, 1, 3, 8);

    fn_8024D294(3, 9, 1, 4, 0);
    fn_8024D294(3, 10, 0, 4, 0);
    fn_8024D294(3, 11, 1, 5, 0);
    fn_8024D294(3, 12, 1, 5, 0);
    fn_8024D294(3, 13, 1, 3, 10);

    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    fn_8024D294(4, 15, 1, 3, 8);

    fn_8024D294(5, 9, 1, 4, 0);
    fn_8024D294(5, 10, 0, 4, 0);
    fn_8024D294(5, 13, 1, 3, 10);
    fn_8024D294(5, 14, 1, 3, 8);
    fn_8024D294(5, 15, 1, 3, 8);
}
