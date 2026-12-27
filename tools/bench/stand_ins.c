/*
 * stand_ins.c: the data the game reads from the disc's own program, written here by meaning.
 *
 * With no disc, skies_retail_data_load never runs and every retail table is zeros
 * (link/skies_link.c defines them as zeroed writable data). These are the ones the harness's paths
 * need to be something else. Nothing here is copied from a disc: each value follows from the code
 * that reads it (the source comment named beside it) or from a public GX constant.
 */
#include "harness.h"

/* --- tasks (src/engine/task/task.c: each callback's comment says its entry) --- */
extern void *task_root_callbacks[];
extern void *task_root_callbacks_alternate[];
extern void task_root_layer0(void *), task_root_layer1(void *), task_root_layer2(void *), task_root_layer3(void *),
    task_root_layer4(void *), task_root_layer5(void *), task_root_layer6_flush_deferred(void *),
    task_root_layer7(void *), task_root_layer8(void *), task_alternate_root_layers_2_to_4(void *);

/* --- video, files, camera --- */
extern GXRenderModeObj ntsc_render_mode;
typedef struct ChunkKind {
    u32 tag;
    u32 zero;
    s16 kind;
    s16 pad;
} ChunkKind;
extern ChunkKind model_chunk_kinds[];
extern float camera_up_vector[];
extern u32 light_bank1_masks[], light_bank2_masks[];

extern char growth_file_name[];

/* --- textures (src/engine/resource/texture_load.c: "Handler table texture_list_handlers") --- */
extern void *texture_list_handlers[];
extern s32 texture_list_load_gvr(void *, u32), texture_list_load_from_memory(void *, u32),
    texture_list_load_descriptor(void *, u32), texture_list_load_by_key(void *, u32);

/* --- models (src/engine/resource/model_chunk.c: identifier_is_known) --- */
extern u32 ninja_chunk_tags[]; /* ended by 0; without it a model's 8-byte header is read as its root node */

/* --- render state --- */
extern float identity_matrix[3][4]; /* the matrix a new stack starts with; zeros collapse every model to a point */
extern s32 draw_pass;               /* 1 a one-pass frame; the display list calls set it again (display_list.c) */
extern u32 blend_factor_table[];
extern void material_set_draw_parameters(s32 a, u32 b, s32 c, s32 d, u32 e, s32 slot);
extern void material_set_pointer(void *value, s32 flag);
extern void *node_render_dispatch; /* motion.c, shape.c: the record whose callback draws each node */
static void *render_dispatch_record[16];

/* --- motions (motion_keys.c, model_anim.c: "linear, spline") --- */
extern void *motion_f32_interpolators[], *motion_s32_interpolators[];
extern void motion_keys_linear_f32(void), motion_keys_spline_f32(void), motion_keys_linear_s32(void),
    motion_keys_spline_s32(void);

/* the motion walk's tables hold guest addresses (motion.c: finish_state; config/names.json: linear, spline) */
extern u32 motion_vector_interpolators[2], motion_s32_angle_interpolators[2], motion_one_angle_interpolators,
    motion_s16_angle_readers[2];
extern void motion_f32_vector_at(), motion_f32_vector_spline_at(), motion_s32_angles_at(), motion_s32_angle_at(),
    motion_s16_angles_at();
/* the pose sampler's (model_anim.c: 0 linear, 1 Catmull-Rom) */
extern void *model_position_interpolators[], *model_rotation_interpolators[];
extern void model_anim_linear_f32_keys(), model_anim_spline_f32_keys(), model_anim_linear_s32_keys(),
    model_anim_spline_s32_keys();

/* the directions the camera and the actors turn by their angles (angles.c): zero, the view has no direction and the
 * matrix is not a number. The view looks down -z at angle 0: the yaw 0x2499 of a camera looking along (-28, -22.3)
 * gives that direction only from (0, 0, -1). */
extern float rotation_fixed_vector[3], rotation_turn_axis[3], rotation_turn_up_axis[3], chunk_draw_view_axis[4];

void harness_stand_ins(void) {
    static const u32 tags[8] = {0x4E4A434D, 0x4E4A424D, 0x4E4A544C, 0x4E4D444D,
                                0x474F424A, 0x674F424A, 0x47524E44, 0x67524E44};
    int i;

    task_root_callbacks[0] = task_root_layer0;
    task_root_callbacks[1] = task_root_layer1;
    task_root_callbacks[2] = task_root_layer2;
    task_root_callbacks[3] = task_root_layer3;
    task_root_callbacks[4] = task_root_layer4;
    task_root_callbacks[5] = task_root_layer5;
    task_root_callbacks[6] = task_root_layer6_flush_deferred;
    task_root_callbacks[7] = task_root_layer7;
    task_root_callbacks[8] = task_root_layer8;
    task_root_callbacks[9] = NULL;
    task_root_callbacks_alternate[0] = task_root_layer0;
    task_root_callbacks_alternate[1] = task_root_layer1;
    task_root_callbacks_alternate[2] = task_alternate_root_layers_2_to_4;
    task_root_callbacks_alternate[3] = NULL;

    memcpy(ninja_chunk_tags, "NJCMNJBMNMDM\0\0\0\0", 16); /* bytes: a chunk's tag stays as the file has it */
    texture_list_handlers[0] = texture_list_load_gvr;
    texture_list_handlers[1] = texture_list_load_from_memory;
    texture_list_handlers[2] = texture_list_load_descriptor;
    texture_list_handlers[3] = texture_list_load_by_key;
    for (i = 0; i < 3; i++) {
        identity_matrix[i][i] = 1.0f;
    }
    draw_pass = 1;
    for (i = 0; i < 8; i++) { /* material.c: Ninja's blend codes 0..7 are GX's factors 0..7 */
        blend_factor_table[i] = (u32)i;
    }
    /* material.c: the alpha compares. Slot 1 (strips with the alpha pass) is the pair the scene pass restores
     * (draw_command.c: material_set_draw_parameters(4, 0, 0, 7, 0, 1)): above 0. Slot 0 (without): always. */
    material_set_draw_parameters(4, 0, 0, 7, 0, 1);
    material_set_draw_parameters(7, 0, 0, 7, 0, 0);
    material_set_pointer(0, 1);
    material_set_pointer((void *)1, 0);
    node_render_dispatch = render_dispatch_record;
    motion_f32_interpolators[0] = motion_keys_linear_f32;
    motion_f32_interpolators[1] = motion_keys_spline_f32;
    motion_s32_interpolators[0] = motion_keys_linear_s32;
    motion_s32_interpolators[1] = motion_keys_spline_s32;
    rotation_fixed_vector[2] = -1.0f;
    rotation_turn_axis[2] = 1.0f;
    rotation_turn_up_axis[1] = 1.0f;
    chunk_draw_view_axis[2] = 1.0f;
    motion_vector_interpolators[0] = GUEST((void *)motion_f32_vector_at);
    motion_vector_interpolators[1] = GUEST((void *)motion_f32_vector_spline_at);
    motion_s32_angle_interpolators[0] = motion_s32_angle_interpolators[1] = GUEST((void *)motion_s32_angles_at);
    motion_one_angle_interpolators = GUEST((void *)motion_s32_angle_at);
    motion_s16_angle_readers[0] = motion_s16_angle_readers[1] = GUEST((void *)motion_s16_angles_at);
    model_position_interpolators[0] = model_anim_linear_f32_keys;
    model_position_interpolators[1] = model_anim_spline_f32_keys;
    model_rotation_interpolators[0] = model_anim_linear_s32_keys;
    model_rotation_interpolators[1] = model_anim_spline_s32_keys;
    /* party_data.c growth_tables_load: the level tables, 0xB74 bytes; the harness's folder has zeros. */
    strcpy(growth_file_name, "/harness/growth.bin");

    ntsc_render_mode = GXNtsc480IntDf; /* the SDK's 640x480 interlaced mode */
    for (i = 0; i < 8; i++) {          /* model_file.c, model_chunk.c: NJCM NJBM NJTL NMDM GOBJ gOBJ GRND gRND */
        model_chunk_kinds[i].tag = tags[i];
        model_chunk_kinds[i].kind = (s16)i;
    }
    camera_up_vector[0] = 0.0f; /* render/camera.c: "the up vector" */
    camera_up_vector[1] = 1.0f;
    camera_up_vector[2] = 0.0f;
    for (i = 0; i < 8; i++) { /* render/light.c: GX_LIGHT0..GX_LIGHT7 */
        light_bank1_masks[i] = 1u << i;
        light_bank2_masks[i] = 1u << i;
    }
}
