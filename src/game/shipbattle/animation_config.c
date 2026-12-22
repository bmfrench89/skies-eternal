/*
 * animation_config: animation config blocks and the row configurations their initialisers fill..
 */

#include "guest.h"
#include "vec3f.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;

typedef struct ShipSelectorDescriptorInitType20ATemp {
    u32 value_344;
    u32 value_340;
    u32 value_33C;
    u16 value_338;
    u8 value_33A;
} ShipSelectorDescriptorInitType20ATemp;

typedef struct ShipSelectorDescriptorInitMode3ATemp {
    u8 value_D468;
    u8 pad_01[3];
    u16 value_31C;
    u8 value_31E;
    u8 pad_07;
    u16 value_318;
    u8 value_31A;
    u8 pad_0B;
    u16 value_314;
    u8 value_316;
} ShipSelectorDescriptorInitMode3ATemp;

typedef struct ShipSelectorDescriptorInitModeBTemp {
    u16 value_2F8;
    u16 value_2FA;
    u16 value_2F0;
    u16 value_2FC;
    u16 value_2F4;
    u8 value_2F6;
} ShipSelectorDescriptorInitModeBTemp;

typedef struct ShipSelectorDescriptorInitMode2BTemp {
    u16 value_2EC;
    u16 value_2EE;
    u16 value_2E8;
    u16 value_2EA;
    u16 value_2E4;
} ShipSelectorDescriptorInitMode2BTemp;

typedef union Row5 {
    struct { u32 word; u8 last; } packed;
    u8 bytes[5];
} Row5;

typedef union Row6 {
    struct { u32 word; u16 last; } packed;
    u8 bytes[6];
} Row6;

typedef union Row8 {
    u32 words[2];
    u8 bytes[8];
} Row8;

typedef union Row10 {
    struct { u32 words[2]; u16 last; } packed;
    u8 bytes[10];
} Row10;

typedef struct OutputRow {
    u8 kind;
    u8 unknown_01;
    u8 values[12];
} OutputRow;

typedef struct ShipSelectorConfigInitTwoRowsObject {
    OutputRow rows[12];
    u8 unknown_A8[4];
    u8 value_AC;
    u8 value_AD;
    u8 unknown_AE[2];
    f32 value_B0;
    f32 value_B4;
    f32 unknown_B8;
    f32 value_BC;
    f32 value_C0;
    f32 value_C4;
} ShipSelectorConfigInitTwoRowsObject;

typedef struct ShipSelectorDescriptorInitMode4ATemp {
    u16 value_2AC;
    u8 value_2AE;
    u16 value_2A0;
    u8 value_2A2;
    u16 value_29C;
    u8 value_29E;
    u32 value_298;
    u32 value_2A4;
    u16 value_2A8;
} ShipSelectorDescriptorInitMode4ATemp;

typedef struct ShipSelectorDescriptorInitType2Temp {
    u16 value_284;
    u32 value_290;
    u16 value_294;
    u8 value_296;
    u32 value_288;
    u16 value_28C;
    u8 value_28E;
} ShipSelectorDescriptorInitType2Temp;

typedef struct ShipSelectorDescriptorInitMode4BTemp {
    u32 value_260;
    u32 value_27C;
    u16 value_280;
    u32 value_274;
    u16 value_278;
    u32 value_26C;
    u16 value_270;
    u8 value_272;
    u32 value_264;
    u16 value_268;
} ShipSelectorDescriptorInitMode4BTemp;

typedef struct ShipSelectorDescriptorInitMode3BTemp {
    u32 value_25C;
    u32 value_258;
    u32 value_254;
    u16 value_250;
    u8 value_252;
} ShipSelectorDescriptorInitMode3BTemp;

typedef struct ShipSelectorInitLastTemp {
    u16 value_240;
    u32 value_244;
    u32 value_248;
    u8 value_24C;
} ShipSelectorInitLastTemp;

typedef struct SharedDescriptor SharedDescriptor;

typedef struct SharedObject SharedObject;

typedef struct RouteWarpMenuState {
    int previous_route_id;
    int route_id;
    s8 route_letter;
} RouteWarpMenuState;

typedef struct RouteObject RouteObject;
typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    RouteObject *route_24;
} RouteTask;

typedef struct RouteGroupData {
    s32 count_00;
    u8 pad_04[0x38];
    u32 value_3C;
} RouteGroupData;

typedef struct RouteGroup {
    u8 pad_00[0x10];
    GuestPtr data_10;
    u8 pad_14[0xC];
    GuestPtr value_20;
} RouteGroup;

typedef struct RouteObject {
    u8 pad_00[0x1C8];
    GuestPtr group_1C8;
} RouteObject;

typedef struct RouteRecord {
    u32 value_00;
    u32 value_04;
} RouteRecord;

typedef struct ShipScriptedCameraAnim {
    GuestPtr tracks_00;
    u32 frame_count_04;
} ShipScriptedCameraAnim;

typedef struct ShipScriptedCameraController {
    u8 pad_00[0x44];
    Vec3f base_44;
} ShipScriptedCameraController;

typedef struct ShipScriptedCameraData {
    u8 pad_000[0x38];
    Vec3f offset_38;
    s32 rotation_44[3];
    u8 pad_050[0x98];
    GuestPtr anim_E8;
    u8 pad_0EC[0xDC];
    GuestPtr controller_1C8;
} ShipScriptedCameraData;

typedef struct ShipScriptedCameraObject {
    u8 pad_00[0x24];
    ShipScriptedCameraData *data_24;
} ShipScriptedCameraObject;

typedef struct ShipScriptedCameraCamera {
    GuestPtr anchor_00;
    u8 pad_04[0x8];
    Vec3f eye_0C;
    s32 rotation_18[3];
    u8 pad_24[0xC];
    s16 kind_30;
    s16 mode_32;
    f32 far_34;
    u8 pad_38[0x4];
    f32 near_3C;
    s32 flags_40;
    u8 pad_44[0x8];
    f32 shake_4C;
    f32 shake_50;
    f32 shake_54;
    s32 value_58;
    f32 fov_5C;
    u8 pad_60[0x10];
} ShipScriptedCameraCamera;

typedef struct ShipScriptedCameraTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    ShipScriptedCameraCamera *camera_24;
} ShipScriptedCameraTask;

typedef struct ShipScriptedCameraScene {
    u8 pad_00[0x4];
    GuestPtr actor_04;
    s32 mode_08;
} ShipScriptedCameraScene;

typedef struct ShipScriptedCameraRoot {
    u8 pad_00[0x24];
    ShipScriptedCameraScene *scene_24;
} ShipScriptedCameraRoot;

typedef struct {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    void *handle_24;
} ShipObjectLifecycleStepState;

_Static_assert(__builtin_offsetof(RouteTask, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteGroupData, value_3C) == 0x3C, "parameter word 14 is retail +0x3C");
_Static_assert(__builtin_offsetof(RouteGroup, data_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RouteGroup, value_20) == 0x20, "record +0x20 is retail +0x20");
_Static_assert(__builtin_offsetof(RouteObject, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(RouteRecord) == 8, "ship_route_records records are 8 bytes (ship_route_entries_register)");
_Static_assert(__builtin_offsetof(ShipScriptedCameraData, anim_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipScriptedCameraData, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipScriptedCameraData) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ShipScriptedCameraAnim) == 8, "the animation header is two words");
_Static_assert(__builtin_offsetof(ShipScriptedCameraTask, camera_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipScriptedCameraObject, data_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern Row10 ship_selector_row_template;
extern const char ship_warp_sound_bank[];
extern const char ship_route_warp_file_format[];
extern const s16 ship_route_warp_table[][3];
extern char ship_route_warp_file[];
extern RouteRecord ship_route_records[];
extern u8 camera_default_request[];
extern void *ship_route_warp_arg;
extern void *ship_route_warp_result;
extern SharedObject *ship_route_warp_loader;
extern s32 ship_route_record_count;
extern ShipScriptedCameraRoot *ship_scene_camera;
extern f32 ship_battle_clock;
extern u16 ship_selector_last_kinds;
extern u32 ship_selector_last_row0;
extern u32 ship_selector_last_row1;
extern u8 ship_selector_last_row1_rest;
extern u16 ship_selector_mode3_b_kinds;
extern u8 ship_selector_mode3_b_kinds_rest;
extern u32 ship_selector_mode3_b_row0;
extern u32 ship_selector_mode3_b_row1;
extern u32 ship_selector_mode3_b_row2;
extern u32 ship_selector_mode4_b_kinds;
extern u32 ship_selector_mode4_b_row0;
extern u16 ship_selector_mode4_b_row0_rest;
extern u32 ship_selector_mode4_b_row1;
extern u16 ship_selector_mode4_b_row1_rest;
extern u8 ship_selector_mode4_b_row1_rest2;
extern u32 ship_selector_mode4_b_row2;
extern u16 ship_selector_mode4_b_row2_rest;
extern u32 ship_selector_mode4_b_row3;
extern u16 ship_selector_mode4_b_row3_rest;
extern u16 ship_selector_type2_kinds;
extern u32 ship_selector_type2_row0;
extern u16 ship_selector_type2_row0_rest;
extern u8 ship_selector_type2_row0_rest2;
extern u32 ship_selector_type2_row1;
extern u16 ship_selector_type2_row1_rest;
extern u8 ship_selector_type2_row1_rest2;
extern u32 ship_selector_mode4_a_kinds;
extern u16 ship_selector_mode4_a_row0;
extern u8 ship_selector_mode4_a_row0_rest;
extern u16 ship_selector_mode4_a_row1;
extern u8 ship_selector_mode4_a_row1_rest;
extern u32 ship_selector_mode4_a_row2;
extern u16 ship_selector_mode4_a_row2_rest;
extern u16 ship_selector_mode4_a_row3;
extern u8 ship_selector_mode4_a_row3_rest;
extern u32 ship_selector_five_row_kinds;
extern u8 ship_selector_five_row_last_kind;
extern u32 ship_selector_five_row1;
extern u16 ship_selector_five_row1_rest;
extern u32 ship_selector_five_row2;
extern u16 ship_selector_five_row2_rest;
extern u32 ship_selector_five_row3;
extern u32 ship_selector_five_row3_rest;
extern u32 ship_selector_five_row4;
extern u32 ship_selector_five_row4_rest;
extern u16 ship_selector_mode2_b_kinds;
extern u16 ship_selector_mode2_b_row0;
extern u16 ship_selector_mode2_b_row1;
extern u16 ship_selector_mode1_b_kinds;
extern u16 ship_selector_mode1_b_row0;
extern u8 ship_selector_mode1_b_row0_rest;
extern u16 ship_selector_mode1_b_row1;
extern u16 ship_selector_type3_kinds;
extern u8 ship_selector_type3_kinds_rest;
extern u32 ship_selector_type3_row0;
extern u16 ship_selector_type3_row0_rest;
extern u32 ship_selector_type3_row1;
extern u16 ship_selector_type3_row1_rest;
extern u32 ship_selector_type3_row2;
extern u16 ship_selector_mode3_a_kinds;
extern u8 ship_selector_mode3_a_kinds_rest;
extern u16 ship_selector_mode3_a_row1;
extern u8 ship_selector_mode3_a_row1_rest;
extern u16 ship_selector_mode3_a_row2;
extern u8 ship_selector_mode3_a_row2_rest;
extern u16 ship_selector_mode2_a_kinds;
extern u16 ship_selector_mode2_a_row1;
extern u16 ship_selector_type20_b_kinds;
extern u8 ship_selector_type20_b_kinds_rest;
extern u32 ship_selector_type20_b_row0;
extern u32 ship_selector_type20_b_row1;
extern u32 ship_selector_type20_b_row2;
extern u16 ship_selector_type20_a_kinds;
extern u8 ship_selector_type20_a_kinds_rest;
extern u32 ship_selector_type20_a_row0;
extern u32 ship_selector_type20_a_row1;
extern u32 ship_selector_type20_a_row2;
extern u32 lbl_8034A348;
extern u16 lbl_8034A34C;
extern u8 ship_selector_mode3_a_row0;
extern u8 ship_selector_mode2_a_row0;
extern u8 ship_selector_first_kinds;
extern u8 ship_selector_first_row0;

extern void warp_head_parse_buffer(RouteWarpMenuState *state);
extern void route_task_release(RouteTask *task);
extern void ship_camera_forward_pose_history(Vec3f *destination, void *source, Vec3f *context);
extern void script_actor_step(void *handle);
extern void actor_script_state_free(void *handle);
extern void actor_script_state_create(ShipObjectLifecycleStepState *state);
extern int stepped_loader_state(SharedObject *object);
extern void stepped_loader_set_result(SharedObject *object, void *slot, void *arg1);
extern void stepped_loader_release_forward(SharedObject *object);
extern SharedObject *stepped_loader_open_forward(const char *descriptor);
extern void angle_pitch_and_yaw_of_vector(s32 rotation[3], Vec3f *vector);
extern void words_copy_block(void *destination, const void *source, s32 size);
extern u16 motion_sample_camera(ShipScriptedCameraAnim *anim, f32 frame, Vec3f *eye, Vec3f *target, s32 *track7_out, s32 *track8_out);
extern void sound_track_load_and_wait(SharedDescriptor *descriptor, void *first, void *second);
extern void sound_track_release_until(int index);
extern void sound_bank_load_and_wait(const char *path);
extern s32 camera_submit_request(Vec3f *position, void *context, const void *input);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern void render_matrix_transform_point(f32 matrix[4][4], Vec3f *source, Vec3f *destination);
extern void render_matrix_rotate_yxz(f32 matrix[4][4], s32 x, s32 y, s32 z);
extern void render_matrix_set_identity(f32 matrix[4][4]);

int ship_animation_config_init(void* object);
int ship_selector_init_first(void *object);
int ship_selector_descriptor_init_type20_a(void *object);
int ship_selector_descriptor_init_type20_b(void *object);
int ship_selector_descriptor_init_mode2_a(void *object);
int ship_selector_descriptor_init_mode3_a(void *object);
int ship_selector_descriptor_init_type3(void *object);
int ship_selector_descriptor_init_mode_b(void *object);
int ship_selector_descriptor_init_mode2_b(void *object);
u8 ship_selector_config_init_five_rows(void *object);
int ship_selector_config_init_two_rows(ShipSelectorConfigInitTwoRowsObject *object);
int ship_selector_descriptor_init_mode4_a(void *object);
int ship_selector_descriptor_init_type2(void *object);
int ship_selector_descriptor_init_mode4_b(void *object);
int ship_selector_descriptor_init_mode3_b(void *object);
int ship_selector_init_last(void *object);
int ship_shared_object_finalise_when_ready(void);
void ship_route_warp_load(void);
void ship_party_register_record_value(RouteTask *task);
void ship_scripted_camera(ShipScriptedCameraTask *self);
void ship_object_lifecycle_step(ShipObjectLifecycleStepState *state);

/* --- 0x80128108: initialises an animation config block (output +0x6C) --- */

/* Initialises an animation config block (output +0x6C): base record 0's
   first byte, four floats and the blend scale (+0xC0) used by ship_animation_transition_handoff. */
int ship_animation_config_init(void* object) {
    unsigned char* state = object;
    state[0] = 0;
    *(float*)(state + 0xB0) = 31.0f;
    *(float*)(state + 0xB4) = 40.0f;
    *(float*)(state + 0xBC) = 41.0f;
    *(float*)(state + 0xC0) = 1.0f; /* blend scale 1.0 */
    *(float*)(state + 0xC4) = 1.0f;
    return 1;
}

/* --- 0x8012813C: selector initialiser (first of 14) --- */

int ship_selector_init_first(void *object)
{
    u8 value[16];
    u8 *bytes = (u8 *)object;

    value[4] = ship_selector_first_kinds;
    value[0] = ship_selector_first_row0;
    *(u32 *)(value + 8) = lbl_8034A348;
    *(u16 *)(value + 12) = lbl_8034A34C;

    bytes[0x00] = value[4];
    bytes[0x02] = value[0];
    bytes[0x48] = value[8];
    bytes[0x49] = value[9];
    bytes[0x4A] = value[10];
    bytes[0x4B] = value[11];
    bytes[0x4C] = value[12];
    bytes[0x4D] = value[13];

    *(u16 *)(bytes + 0x4E) = 100;
    *(u32 *)(bytes + 0x54) = 0x2904;
    *(u16 *)(bytes + 0x5A) = 90;
    *(u16 *)(bytes + 0x50) = 60;
    *(f32 *)(bytes + 0xB0) = 31.0f;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 1;
}

/* --- 0x801281E8: initialise a selector descriptor (type20 a) --- */

/*
 * ship_selector_descriptor_init_type20_a: initialise a selector descriptor (type20 a).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 3.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_type20_a(void *object)
{
    ShipSelectorDescriptorInitType20ATemp value;
    u8 *bytes = (u8 *)object;

    value.value_338 = ship_selector_type20_a_kinds;
    value.value_33A = ship_selector_type20_a_kinds_rest;
    value.value_33C = ship_selector_type20_a_row0;
    value.value_340 = ship_selector_type20_a_row1;
    value.value_344 = ship_selector_type20_a_row2;

    bytes[0x00] = ((u8 *)&value.value_338)[0];
    bytes[0x0E] = ((u8 *)&value.value_338)[1];
    bytes[0x1C] = value.value_33A;
    bytes[0x02] = ((u8 *)&value.value_33C)[0];
    bytes[0x03] = ((u8 *)&value.value_33C)[1];
    bytes[0x04] = ((u8 *)&value.value_33C)[2];
    bytes[0x05] = ((u8 *)&value.value_33C)[3];
    bytes[0x10] = ((u8 *)&value.value_340)[0];
    bytes[0x11] = ((u8 *)&value.value_340)[1];
    bytes[0x12] = ((u8 *)&value.value_340)[2];
    bytes[0x13] = ((u8 *)&value.value_340)[3];
    bytes[0x1E] = ((u8 *)&value.value_344)[0];
    bytes[0x1F] = ((u8 *)&value.value_344)[1];
    bytes[0x20] = ((u8 *)&value.value_344)[2];
    bytes[0x21] = ((u8 *)&value.value_344)[3];

    bytes[0xAC] = 20;
    bytes[0xAD] = 20;
    *(f32 *)(bytes + 0xB0) = 31.0f;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 3;
}

/* --- 0x801282C4: initialise a selector descriptor (type20 b) --- */

/*
 * ship_selector_descriptor_init_type20_b: initialise a selector descriptor (type20 b).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 3.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_type20_b(void *object)
{
    ShipSelectorDescriptorInitType20ATemp value;
    u8 *bytes = (u8 *)object;

    value.value_338 = ship_selector_type20_b_kinds;
    value.value_33A = ship_selector_type20_b_kinds_rest;
    value.value_33C = ship_selector_type20_b_row0;
    value.value_340 = ship_selector_type20_b_row1;
    value.value_344 = ship_selector_type20_b_row2;

    bytes[0x00] = ((u8 *)&value.value_338)[0];
    bytes[0x0E] = ((u8 *)&value.value_338)[1];
    bytes[0x1C] = value.value_33A;
    bytes[0x02] = ((u8 *)&value.value_33C)[0];
    bytes[0x03] = ((u8 *)&value.value_33C)[1];
    bytes[0x04] = ((u8 *)&value.value_33C)[2];
    bytes[0x05] = ((u8 *)&value.value_33C)[3];
    bytes[0x10] = ((u8 *)&value.value_340)[0];
    bytes[0x11] = ((u8 *)&value.value_340)[1];
    bytes[0x12] = ((u8 *)&value.value_340)[2];
    bytes[0x13] = ((u8 *)&value.value_340)[3];
    bytes[0x1E] = ((u8 *)&value.value_344)[0];
    bytes[0x1F] = ((u8 *)&value.value_344)[1];
    bytes[0x20] = ((u8 *)&value.value_344)[2];
    bytes[0x21] = ((u8 *)&value.value_344)[3];

    bytes[0xAC] = 20;
    bytes[0xAD] = 21;
    *(f32 *)(bytes + 0xB0) = 31.0f;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 3;
}

/* --- 0x801283A4: initialise a selector descriptor (mode2 a) --- */

/*
 * ship_selector_descriptor_init_mode2_a: initialise a selector descriptor (mode2 a).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 2.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_mode2_a(void *object)
{
    f32 value_35C = 31.0f;
    u8 value[16];
    u8 *bytes = (u8 *)object;

    *(u16 *)(value + 8) = ship_selector_mode2_a_kinds;
    value[0] = ship_selector_mode2_a_row0;
    *(u16 *)(value + 4) = ship_selector_mode2_a_row1;

    bytes[0x00] = value[8];
    bytes[0x0E] = value[9];
    bytes[0x02] = value[0];
    bytes[0x10] = value[4];
    bytes[0x11] = value[5];

    *(f32 *)(bytes + 0xB0) = value_35C;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 2;
}

/* --- 0x80128414: initialise a selector descriptor (mode3 a) --- */

/*
 * ship_selector_descriptor_init_mode3_a: initialise a selector descriptor (mode3 a).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 3.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_mode3_a(void *object)
{
    ShipSelectorDescriptorInitMode3ATemp value;
    u8 *bytes = (u8 *)object;

    value.value_314 = ship_selector_mode3_a_kinds;
    value.value_316 = ship_selector_mode3_a_kinds_rest;
    value.value_D468 = ship_selector_mode3_a_row0;
    value.value_318 = ship_selector_mode3_a_row1;
    value.value_31A = ship_selector_mode3_a_row1_rest;
    value.value_31C = ship_selector_mode3_a_row2;
    value.value_31E = ship_selector_mode3_a_row2_rest;

    bytes[0x00] = ((u8 *)&value.value_314)[0];
    bytes[0x0E] = ((u8 *)&value.value_314)[1];
    bytes[0x1C] = value.value_316;
    bytes[0x02] = value.value_D468;
    bytes[0x10] = ((u8 *)&value.value_318)[0];
    bytes[0x11] = ((u8 *)&value.value_318)[1];
    bytes[0x12] = value.value_31A;
    bytes[0x1E] = ((u8 *)&value.value_31C)[0];
    bytes[0x1F] = ((u8 *)&value.value_31C)[1];
    bytes[0x20] = value.value_31E;

    *(f32 *)(bytes + 0xB0) = 31.0f;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 3;
}

/* --- 0x801284C0: initialise a selector descriptor (type3) --- */

/*
 * ship_selector_descriptor_init_type3: initialise a selector descriptor (type3).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 3.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_type3(void *object)
{
    u8 value[32];
    f32 value_360 = 40.0f;
    f32 value_35C = 31.0f;
    u8 *bytes = (u8 *)object;

    *(u16 *)(value + 4) = ship_selector_type3_kinds;
    value[6] = ship_selector_type3_kinds_rest;
    *(u32 *)(value + 16) = ship_selector_type3_row0;
    *(u16 *)(value + 20) = ship_selector_type3_row0_rest;
    *(u32 *)(value + 8) = ship_selector_type3_row1;
    *(u16 *)(value + 12) = ship_selector_type3_row1_rest;
    *(u32 *)(value + 0) = ship_selector_type3_row2;

    bytes[0x00] = value[4];
    bytes[0x0E] = value[5];
    bytes[0x1C] = value[6];
    bytes[0x02] = value[16];
    bytes[0x03] = value[17];
    bytes[0x04] = value[18];
    bytes[0x05] = value[19];
    bytes[0x06] = value[20];
    bytes[0x07] = value[21];
    bytes[0x10] = value[8];
    bytes[0x11] = value[9];
    bytes[0x12] = value[10];
    bytes[0x13] = value[11];
    bytes[0x14] = value[12];
    bytes[0x15] = value[13];
    bytes[0x1E] = value[0];
    bytes[0x1F] = value[1];
    bytes[0x20] = value[2];
    bytes[0x21] = value[3];
    bytes[0xAC] = 20;
    bytes[0xAD] = 21;
    *(f32 *)(bytes + 0xB0) = value_35C;
    *(f32 *)(bytes + 0xB4) = value_360;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 3;
}

/* --- 0x801285D8: initialise a selector descriptor (mode b) --- */

/*
 * ship_selector_descriptor_init_mode_b: initialise a selector descriptor (mode b).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode, as the decompiled source.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_mode_b(void *object)
{
    ShipSelectorDescriptorInitModeBTemp value;
    u8 *bytes = (u8 *)object;

    value.value_2F0 = ship_selector_mode1_b_kinds;
    value.value_2F4 = ship_selector_mode1_b_row0;
    value.value_2F6 = ship_selector_mode1_b_row0_rest;
    value.value_2F8 = ship_selector_mode1_b_row1;

    bytes[0x00] = ((u8 *)&value.value_2F0)[0];
    bytes[0x0E] = ((u8 *)&value.value_2F0)[1];
    bytes[0x02] = ((u8 *)&value.value_2F4)[0];
    bytes[0x03] = ((u8 *)&value.value_2F4)[1];
    bytes[0x04] = value.value_2F6;
    bytes[0x10] = ((u8 *)&value.value_2F8)[0];
    bytes[0x11] = ((u8 *)&value.value_2F8)[1];

    bytes[0xAC] = 20;
    bytes[0xAD] = 21;
    *(f32 *)(bytes + 0xB0) = 31.0f;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 2;
}

/* --- 0x80128670: initialise a selector descriptor (mode2 b) --- */

/*
 * ship_selector_descriptor_init_mode2_b: initialise a selector descriptor (mode2 b).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 2.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_mode2_b(void *object)
{
    ShipSelectorDescriptorInitMode2BTemp value;
    u8 *bytes = (u8 *)object;

    value.value_2E4 = ship_selector_mode2_b_kinds;
    value.value_2E8 = ship_selector_mode2_b_row0;
    value.value_2EC = ship_selector_mode2_b_row1;

    bytes[0x00] = ((u8 *)&value.value_2E4)[0];
    bytes[0x0E] = ((u8 *)&value.value_2E4)[1];
    bytes[0x02] = ((u8 *)&value.value_2E8)[0];
    bytes[0x03] = ((u8 *)&value.value_2E8)[1];
    bytes[0x10] = ((u8 *)&value.value_2EC)[0];
    bytes[0x11] = ((u8 *)&value.value_2EC)[1];

    bytes[0xAC] = 20;
    *(f32 *)(bytes + 0xB0) = 31.0f;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 2;
}

/* --- 0x801286F4: initialise the five-row configuration --- */

/* Snapshot packed table words, then expand their big-endian byte representation.
 * Natural alignment supplies unused tail bytes; only the named payload is read. */

/*
 * ship_selector_config_init_five_rows: initialise the five-row configuration.
 *
 * Game: case 0x24 of ship_selector_resource_record_init: builds five rows in the +0x6C payload.
 * In: the object.
 * Out: the row count.
 * Side effects: writes the payload.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
u8 ship_selector_config_init_five_rows(void *object)
{
    Row10 row0;
    Row5 kinds;
    Row6 row1;
    Row6 row2;
    Row8 row3;
    Row8 row4;
    s8 i;
    u8 *bytes = (u8 *)object;
    OutputRow *rows = (OutputRow *)object;

    kinds.packed.word = ship_selector_five_row_kinds;
    kinds.packed.last = ship_selector_five_row_last_kind;
    row0.packed.words[0] = ship_selector_row_template.packed.words[0];
    row0.packed.words[1] = ship_selector_row_template.packed.words[1];
    row0.packed.last = ship_selector_row_template.packed.last;
    row1.packed.word = ship_selector_five_row1;
    row1.packed.last = ship_selector_five_row1_rest;
    row2.packed.word = ship_selector_five_row2;
    row2.packed.last = ship_selector_five_row2_rest;
    row3.words[0] = ship_selector_five_row3;
    row3.words[1] = ship_selector_five_row3_rest;
    row4.words[0] = ship_selector_five_row4;
    row4.words[1] = ship_selector_five_row4_rest;
    for (i = 0; i < 5; i++) {
        rows[i].kind = kinds.bytes[i];
    }
    for (i = 0; i < 10; i++) {
        rows[0].values[i] = row0.bytes[i];
    }
    for (i = 0; i < 6; i++) {
        rows[1].values[i] = row1.bytes[i];
    }
    for (i = 0; i < 6; i++) {
        rows[2].values[i] = row2.bytes[i];
    }
    for (i = 0; i < 8; i++) {
        rows[3].values[i] = row3.bytes[i];
    }
    for (i = 0; i < 8; i++) {
        rows[4].values[i] = row4.bytes[i];
    }
    bytes[0xAC] = 20;
    bytes[0xAD] = 21;
    *(f32 *)(bytes + 0xB0) = 31.0f;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 5;
}

/* --- 0x80128938: initialise a two-row command layout --- */

/* Row configuration filled by the ship_selector_resource_record_init initializer family. Twelve 14-byte
 * rows fit below 0xAC (the byte fields ship_selector_config_init_five_rows writes); the field meanings are
 * not yet recovered, so offsets name them. */

/* Two-row configuration initializer. The value tables are local brace-initialised
 * byte arrays (CW copies their .sdata2 images at 0x8034A2B0/B4/B8). Retail copies
 * seven bytes from each three-byte array: row0[3..6] read uninitialised stack
 * bytes and row1[3..6] read one uninitialised byte plus row0[0..2]. This
 * out-of-bounds read is recovered retail behaviour, not safe C. */
/*
 * ship_selector_config_init_two_rows: initialise a two-row command layout.
 *
 * Game: sets the rows' kinds 0 and 1 and their value bytes {1, 0x33, 0} and {0, 0x32, 1}.
 * In: the object.
 * Out: as the decompiled source.
 * Side effects: writes the payload.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int ship_selector_config_init_two_rows(ShipSelectorConfigInitTwoRowsObject *object)
{
    u8 kinds[2] = { 0x00, 0x01 };
    u8 row0[3] = { 0x01, 0x33, 0x00 };
    u8 row1[3] = { 0x00, 0x32, 0x01 };
    s8 i;

    for (i = 0; i < 2; i++) {
        object->rows[i].kind = kinds[i];
    }
    for (i = 0; i < 7; i++) {
        object->rows[0].values[i] = row0[i];
    }
    for (i = 0; i < 7; i++) {
        object->rows[1].values[i] = row1[i];
    }
    object->value_B0 = 31.0f;
    object->value_B4 = 40.0f;
    object->value_BC = 41.0f;
    object->value_C0 = 1.0f;
    object->value_C4 = 1.0f;
    /* Retail overwrites the shared C0/C4 defaults immediately. */
    object->value_C0 = 1.5f;
    object->value_C4 = -0.5f;
    return 2;
}

/* --- 0x80128A1C: initialise a selector descriptor (mode4 a) --- */

/*
 * ship_selector_descriptor_init_mode4_a: initialise a selector descriptor (mode4 a).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 4.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_mode4_a(void *object)
{
    ShipSelectorDescriptorInitMode4ATemp value;
    f32 value_364 = 41.0f;
    f32 value_360 = 40.0f;
    f32 value_35C = 31.0f;
    u8 *bytes = (u8 *)object;

    value.value_298 = ship_selector_mode4_a_kinds;
    value.value_29C = ship_selector_mode4_a_row0;
    value.value_29E = ship_selector_mode4_a_row0_rest;
    value.value_2A0 = ship_selector_mode4_a_row1;
    value.value_2A2 = ship_selector_mode4_a_row1_rest;
    value.value_2A4 = ship_selector_mode4_a_row2;
    value.value_2A8 = ship_selector_mode4_a_row2_rest;
    value.value_2AC = ship_selector_mode4_a_row3;
    value.value_2AE = ship_selector_mode4_a_row3_rest;

    bytes[0x00] = ((u8 *)&value.value_298)[0];
    bytes[0x0E] = ((u8 *)&value.value_298)[1];
    bytes[0x1C] = ((u8 *)&value.value_298)[2];
    bytes[0x2A] = ((u8 *)&value.value_298)[3];
    bytes[0x02] = ((u8 *)&value.value_29C)[0];
    bytes[0x03] = ((u8 *)&value.value_29C)[1];
    bytes[0x04] = value.value_29E;
    bytes[0x10] = ((u8 *)&value.value_2A0)[0];
    bytes[0x11] = ((u8 *)&value.value_2A0)[1];
    bytes[0x12] = value.value_2A2;
    bytes[0x1E] = ((u8 *)&value.value_2A4)[0];
    bytes[0x1F] = ((u8 *)&value.value_2A4)[1];
    bytes[0x20] = ((u8 *)&value.value_2A4)[2];
    bytes[0x21] = ((u8 *)&value.value_2A4)[3];
    bytes[0x22] = ((u8 *)&value.value_2A8)[0];
    bytes[0x23] = ((u8 *)&value.value_2A8)[1];
    bytes[0x2C] = ((u8 *)&value.value_2AC)[0];
    bytes[0x2D] = ((u8 *)&value.value_2AC)[1];
    bytes[0x2E] = value.value_2AE;

    *(f32 *)(bytes + 0xB0) = value_35C;
    *(f32 *)(bytes + 0xB4) = value_360;
    *(f32 *)(bytes + 0xBC) = value_364;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 4;
}

/* --- 0x80128B34: initialise a selector descriptor (type2) --- */

/*
 * ship_selector_descriptor_init_type2: initialise a selector descriptor (type2).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 2.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_type2(void *object)
{
    ShipSelectorDescriptorInitType2Temp value;
    f32 value_35C = 31.0f;
    u8 *bytes = (u8 *)object;

    value.value_284 = ship_selector_type2_kinds;
    value.value_288 = ship_selector_type2_row0;
    value.value_28C = ship_selector_type2_row0_rest;
    value.value_28E = ship_selector_type2_row0_rest2;
    value.value_290 = ship_selector_type2_row1;
    value.value_294 = ship_selector_type2_row1_rest;
    value.value_296 = ship_selector_type2_row1_rest2;

    bytes[0x00] = ((u8 *)&value.value_284)[0];
    bytes[0x0E] = ((u8 *)&value.value_284)[1];
    bytes[0x02] = ((u8 *)&value.value_288)[0];
    bytes[0x03] = ((u8 *)&value.value_288)[1];
    bytes[0x04] = ((u8 *)&value.value_288)[2];
    bytes[0x05] = ((u8 *)&value.value_288)[3];
    bytes[0x06] = ((u8 *)&value.value_28C)[0];
    bytes[0x07] = ((u8 *)&value.value_28C)[1];
    bytes[0x08] = value.value_28E;
    bytes[0x10] = ((u8 *)&value.value_290)[0];
    bytes[0x11] = ((u8 *)&value.value_290)[1];
    bytes[0x12] = ((u8 *)&value.value_290)[2];
    bytes[0x13] = ((u8 *)&value.value_290)[3];
    bytes[0x14] = ((u8 *)&value.value_294)[0];
    bytes[0x15] = ((u8 *)&value.value_294)[1];
    bytes[0x16] = value.value_296;

    *(f32 *)(bytes + 0xB0) = value_35C;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.5f;
    *(f32 *)(bytes + 0xC4) = -0.5f;
    return 2;
}

/* --- 0x80128C1C: initialise a selector descriptor (mode4 b) --- */

/*
 * ship_selector_descriptor_init_mode4_b: initialise a selector descriptor (mode4 b).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 4.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_mode4_b(void *object)
{
    ShipSelectorDescriptorInitMode4BTemp value;
    u8 *bytes = (u8 *)object;

    value.value_260 = ship_selector_mode4_b_kinds;
    value.value_264 = ship_selector_mode4_b_row0;
    value.value_268 = ship_selector_mode4_b_row0_rest;
    value.value_26C = ship_selector_mode4_b_row1;
    value.value_270 = ship_selector_mode4_b_row1_rest;
    value.value_272 = ship_selector_mode4_b_row1_rest2;
    value.value_274 = ship_selector_mode4_b_row2;
    value.value_278 = ship_selector_mode4_b_row2_rest;
    value.value_27C = ship_selector_mode4_b_row3;
    value.value_280 = ship_selector_mode4_b_row3_rest;

    bytes[0x00] = ((u8 *)&value.value_260)[0];
    bytes[0x0E] = ((u8 *)&value.value_260)[1];
    bytes[0x1C] = ((u8 *)&value.value_260)[2];
    bytes[0x2A] = ((u8 *)&value.value_260)[3];
    bytes[0x02] = ((u8 *)&value.value_264)[0];
    bytes[0x03] = ((u8 *)&value.value_264)[1];
    bytes[0x04] = ((u8 *)&value.value_264)[2];
    bytes[0x05] = ((u8 *)&value.value_264)[3];
    bytes[0x06] = ((u8 *)&value.value_268)[0];
    bytes[0x07] = ((u8 *)&value.value_268)[1];
    bytes[0x10] = ((u8 *)&value.value_26C)[0];
    bytes[0x11] = ((u8 *)&value.value_26C)[1];
    bytes[0x12] = ((u8 *)&value.value_26C)[2];
    bytes[0x13] = ((u8 *)&value.value_26C)[3];
    bytes[0x14] = ((u8 *)&value.value_270)[0];
    bytes[0x15] = ((u8 *)&value.value_270)[1];
    bytes[0x16] = value.value_272;
    bytes[0x1E] = ((u8 *)&value.value_274)[0];
    bytes[0x1F] = ((u8 *)&value.value_274)[1];
    bytes[0x20] = ((u8 *)&value.value_274)[2];
    bytes[0x21] = ((u8 *)&value.value_274)[3];
    bytes[0x22] = ((u8 *)&value.value_278)[0];
    bytes[0x23] = ((u8 *)&value.value_278)[1];
    bytes[0x2C] = ((u8 *)&value.value_27C)[0];
    bytes[0x2D] = ((u8 *)&value.value_27C)[1];
    bytes[0x2E] = ((u8 *)&value.value_27C)[2];
    bytes[0x2F] = ((u8 *)&value.value_27C)[3];
    bytes[0x30] = ((u8 *)&value.value_280)[0];
    bytes[0x31] = ((u8 *)&value.value_280)[1];
    bytes[0xAC] = 20;
    *(f32 *)(bytes + 0xB0) = 31.0f;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 4;
}

/* --- 0x80128DA4: initialise a selector descriptor (mode3 b) --- */

/*
 * ship_selector_descriptor_init_mode3_b: initialise a selector descriptor (mode3 b).
 *
 * Game: A constructor called by ship_selector_resource_record_init: fills the descriptor from packed constants and the
 *   shared float defaults at +0xB0 to +0xC4.
 * In: the descriptor.
 * Out: the mode 3.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_selector_descriptor_init_mode3_b(void *object)
{
    ShipSelectorDescriptorInitMode3BTemp value;
    u8 *bytes = (u8 *)object;

    value.value_250 = ship_selector_mode3_b_kinds;
    value.value_252 = ship_selector_mode3_b_kinds_rest;
    value.value_254 = ship_selector_mode3_b_row0;
    value.value_258 = ship_selector_mode3_b_row1;
    value.value_25C = ship_selector_mode3_b_row2;

    bytes[0x00] = ((u8 *)&value.value_250)[0];
    bytes[0x0E] = ((u8 *)&value.value_250)[1];
    bytes[0x1C] = value.value_252;
    bytes[0x02] = ((u8 *)&value.value_254)[0];
    bytes[0x03] = ((u8 *)&value.value_254)[1];
    bytes[0x04] = ((u8 *)&value.value_254)[2];
    bytes[0x05] = ((u8 *)&value.value_254)[3];
    bytes[0x10] = ((u8 *)&value.value_258)[0];
    bytes[0x11] = ((u8 *)&value.value_258)[1];
    bytes[0x12] = ((u8 *)&value.value_258)[2];
    bytes[0x13] = ((u8 *)&value.value_258)[3];
    bytes[0x1E] = ((u8 *)&value.value_25C)[0];
    bytes[0x1F] = ((u8 *)&value.value_25C)[1];
    bytes[0x20] = ((u8 *)&value.value_25C)[2];
    bytes[0x21] = ((u8 *)&value.value_25C)[3];

    bytes[0xAC] = 20;
    *(f32 *)(bytes + 0xB0) = 31.0f;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 3;
}

/* --- 0x80128E7C: selector initialiser (last of 14), type-two record --- */

int ship_selector_init_last(void *object)
{
    ShipSelectorInitLastTemp value;
    f32 value_35C = 31.0f;
    u8 *bytes = (u8 *)object;

    value.value_240 = ship_selector_last_kinds;
    value.value_244 = ship_selector_last_row0;
    value.value_248 = ship_selector_last_row1;
    value.value_24C = ship_selector_last_row1_rest;

    bytes[0x00] = ((u8 *)&value.value_240)[0];
    bytes[0x0E] = ((u8 *)&value.value_240)[1];
    bytes[0x02] = ((u8 *)&value.value_244)[0];
    bytes[0x03] = ((u8 *)&value.value_244)[1];
    bytes[0x04] = ((u8 *)&value.value_244)[2];
    bytes[0x05] = ((u8 *)&value.value_244)[3];
    bytes[0x10] = ((u8 *)&value.value_248)[0];
    bytes[0x11] = ((u8 *)&value.value_248)[1];
    bytes[0x12] = ((u8 *)&value.value_248)[2];
    bytes[0x13] = ((u8 *)&value.value_248)[3];
    bytes[0x14] = value.value_24C;

    bytes[0xAC] = 20;
    *(f32 *)(bytes + 0xB0) = value_35C;
    *(f32 *)(bytes + 0xB4) = 40.0f;
    *(f32 *)(bytes + 0xBC) = 41.0f;
    *(f32 *)(bytes + 0xC0) = 1.0f;
    *(f32 *)(bytes + 0xC4) = 1.0f;
    return 2;
}

/* --- 0x80128F2C: finalise the shared object at status 2 and configure a descriptor --- */

/*
 * ship_shared_object_finalise_when_ready: finalise the shared object at status 2 and configure a descriptor.
 *
 * Game: as titled, from two companion globals.
 * In: none.
 * Out: none.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_shared_object_finalise_when_ready(void) {
    if (stepped_loader_state(ship_route_warp_loader) != 2) {
        return 0;
    }

    stepped_loader_release_forward(ship_route_warp_loader);
    sound_track_load_and_wait((SharedDescriptor *)ship_route_warp_file, ship_route_warp_result, ship_route_warp_arg);
    return 1;
}

/* --- 0x80128F80: load the route-warp descriptor and start the shared route object --- */

/*
 * ship_route_warp_load: load the route-warp descriptor and start the shared route object.
 *
 * Game: resolves the current route and letter (fallback route 30), formats the resource name and
 *   initialises the object.
 * In: none.
 * Out: none.
 * Side effects: writes the shared state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_warp_load(void) {
    RouteWarpMenuState state;
    s16 route;
    int index;

    sound_track_release_until(3);
    sound_bank_load_and_wait(ship_warp_sound_bank);
    warp_head_parse_buffer(&state);

    route = 30;
    for (index = 0; ship_route_warp_table[index][0] != -1; index++) {
        if (state.route_id == ship_route_warp_table[index][0] &&
            state.route_letter == ship_route_warp_table[index][1]) {
            route = ship_route_warp_table[index][2];
            break;
        }
    }

    fn_8025CB24(ship_route_warp_file, ship_route_warp_file_format, route);
    ship_route_warp_loader = stepped_loader_open_forward(ship_route_warp_file);
    ship_route_warp_result = 0;
    stepped_loader_set_result(ship_route_warp_loader, &ship_route_warp_result, ship_route_warp_arg);
}

/* --- 0x80129058: register a party ship's record value --- */

/*
 * Departure from the decomp: the
 * task's actor (its 0x270-byte payload, task slot 0 at host +0x28 as task.h has it)
 * keeps its retail layout: its field record slot (+0x1C8) is a guest address, and so
 * is the record's parameter list (+0x10, model_data.h). The two words stored into
 * ship_route_records are retail words, as ship_route_entries_register's override reads them ({value, key} at
 * the retail 8-byte stride): the record's +0x20 word (a guest address, copied as it
 * is) and parameter word 14 (a u32 key); the decomp's `void *` members would make the
 * stride 16.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0/0xFE appends {record +0x20, parameter word 14 (0 when the list is shorter)}
 * to ship_route_records at ship_route_record_count and goes idle in state 1; state 0xFF releases the
 * task (route_task_release).
 */

void ship_party_register_record_value(RouteTask *task) {
    RouteGroupData *data;
    u32 auxiliary;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        data = HOST(((RouteGroup *)HOST(task->route_24->group_1C8))->data_10);
        auxiliary = data->count_00 > 0xE ? data->value_3C : 0;

        ship_route_records[ship_route_record_count].value_04 = auxiliary;
        ship_route_records[ship_route_record_count].value_00 = ((RouteGroup *)HOST(task->route_24->group_1C8))->value_20;
        ship_route_record_count++;
        task->state_19 = 1;
        break;
    case 1:
        break;
    case 0xFF:
        route_task_release(task);
        break;
    }
}

/* --- 0x8012910C: scripted ship-battle camera --- */

/*
 * Departure from the decomp: the scene
 * actor and the anchor (0x270-byte actor payloads) keep their retail layout, so the
 * actor's animation (+0xE8) and field record (+0x1C8) slots hold guest addresses
 * (guest.h), read through HOST(). The animation is a chunk of the field file, which
 * keeps its retail layout (model_data.h): its frame count is the u32 at +0x04 after
 * a 4-byte track word, where the decomp's `void *` moved it to +0x08. The camera
 * block and the scene payload keep the views the decomp declares; their layout is
 * not decided yet. Task slot 0 is at host +0x28, as the host header (task.h) has it.
 * The camera block and the scene payload are one 0x70-byte block (the task's slot 0,
 * made by ship_battle_scene_reset), which keeps its retail layout: the anchor at +0x00 and the
 * scene actor at +0x04 are guest addresses (stored by ship_scene_bind_camera_path_ships and ship_link_to_route),
 * and the mode word stays at +0x08, where ship_battle_scene_reset, ship_scene_controller_clear_flag and ship_scene_controller_set_flag_and_request
 * write it. The decomp's 8-byte pointers put the actor at host +0x08, over the mode
 * word, so setting the mode to 1 made the actor 1 and the first ship battle crashed
 * reading it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * See the comment above the function.
 */

/*
 * ship_scripted_camera: the scripted scene camera task (the ship battle's camera).
 *
 * Game: films a ship battle: at the command menu it holds a wide view with Little Jack
 *   small in front of the island, sampled from a 500-frame Ninja camera motion (NCAM) in
 *   the battle's model file.
 * In: self, the camera task; slot 0 is its 0x70-byte record from ship_battle_scene_reset (anchor at
 *   +0x00 and scene actor at +0x04 as guest addresses, mode word at +0x08).
 * Out: nothing.
 * Side effects: state 0 resets the camera block from camera_default_request (kind 1, mode 2, far
 *   99999, near 100, fov 60); state 1 waits for the scene actor's animation and scene
 *   mode 1; state 2 samples the motion (motion_sample_camera) at the global clock wrapped into its
 *   frame count, places eye and target through the optional anchor's rotation and offset
 *   plus the actor controller base, and submits camera request kind 1 (camera_submit_request);
 *   state 0xFF sets task flag 0x40.
 * Confirmed: replays of the Blackbeard battle: it faulted reading actor 1 until the record
 *   kept retail layout (PR #91); the camera sat inside a hull until the NCAM chunk was
 *   converted, then matched Dolphin from the same card, frames 8,500 to 9,600, mean pixel
 *   difference 1.9 to 2.2 (PR #93; the development notes,
 *   docs/game/ship-battles.md).
 */
void ship_scripted_camera(ShipScriptedCameraTask *self)
{
    ShipScriptedCameraScene *scene;
    ShipScriptedCameraAnim *anim;
    ShipScriptedCameraObject *actor;
    f32 phase;
    f32 matrix[4][4];
    Vec3f sampled_eye;
    Vec3f sampled_target;
    Vec3f target;
    Vec3f delta;
    s32 track8_value;
    s32 track7_value;

    switch (self->state_19) {
    case 0:
    case 0xFE:
        words_copy_block(&self->camera_24->kind_30, camera_default_request, 0x40);
        self->camera_24->kind_30 = 1;
        self->camera_24->mode_32 = 2;
        self->camera_24->far_34 = 99999.0f;
        self->camera_24->near_3C = 100.0f;
        self->camera_24->flags_40 = 0;
        self->camera_24->shake_4C = 0.0f;
        self->camera_24->shake_50 = 0.0f;
        self->camera_24->shake_54 = 0.0f;
        self->camera_24->value_58 = 0;
        self->camera_24->fov_5C = 60.0f;
        self->state_19 = 1;
        break;
    case 1:
        scene = ship_scene_camera->scene_24;
        if (scene->actor_04 != 0 && ((ShipScriptedCameraObject *)HOST(scene->actor_04))->data_24->anim_E8 != 0 && scene->mode_08 == 1) {
            self->state_19 = 2;
        }
        break;
    case 2:
        actor = (ShipScriptedCameraObject *)HOST(ship_scene_camera->scene_24->actor_04);
        if (actor == 0 || ship_scene_camera->scene_24->mode_08 == 0) {
            self->state_19 = 1;
            break;
        }
        anim = (ShipScriptedCameraAnim *)HOST(actor->data_24->anim_E8);
        phase = (s32)ship_battle_clock % (s32)anim->frame_count_04;
        if (phase >= anim->frame_count_04) {
            phase -= anim->frame_count_04;
        } else if (phase < 0.0f) {
            phase += anim->frame_count_04;
        }
        motion_sample_camera(anim, phase, &sampled_eye, &sampled_target, &track7_value, &track8_value);
        if (self->camera_24->anchor_00 != 0) {
            render_matrix_set_identity(matrix);
            render_matrix_rotate_yxz(matrix, ((ShipScriptedCameraObject *)HOST(self->camera_24->anchor_00))->data_24->rotation_44[0],
                        ((ShipScriptedCameraObject *)HOST(self->camera_24->anchor_00))->data_24->rotation_44[1],
                        ((ShipScriptedCameraObject *)HOST(self->camera_24->anchor_00))->data_24->rotation_44[2]);
            render_matrix_transform_point(matrix, &sampled_eye, &self->camera_24->eye_0C);
            render_matrix_transform_point(matrix, &sampled_target, &target);
            self->camera_24->eye_0C.x += ((ShipScriptedCameraObject *)HOST(self->camera_24->anchor_00))->data_24->offset_38.x;
            self->camera_24->eye_0C.y += ((ShipScriptedCameraObject *)HOST(self->camera_24->anchor_00))->data_24->offset_38.y;
            self->camera_24->eye_0C.z += ((ShipScriptedCameraObject *)HOST(self->camera_24->anchor_00))->data_24->offset_38.z;
            {
                ShipScriptedCameraData *data = ((ShipScriptedCameraObject *)HOST(self->camera_24->anchor_00))->data_24;

                target.x += data->offset_38.x;
                target.y += data->offset_38.y;
                target.z += data->offset_38.z;
            }
        } else {
            self->camera_24->eye_0C.x = sampled_eye.x;
            self->camera_24->eye_0C.y = sampled_eye.y;
            self->camera_24->eye_0C.z = sampled_eye.z;
            target.x = sampled_target.x;
            target.y = sampled_target.y;
            target.z = sampled_target.z;
        }
        self->camera_24->eye_0C.x += ((ShipScriptedCameraController *)HOST(((ShipScriptedCameraObject *)HOST(ship_scene_camera->scene_24->actor_04))->data_24->controller_1C8))->base_44.x;
        self->camera_24->eye_0C.y += ((ShipScriptedCameraController *)HOST(((ShipScriptedCameraObject *)HOST(ship_scene_camera->scene_24->actor_04))->data_24->controller_1C8))->base_44.y;
        self->camera_24->eye_0C.z += ((ShipScriptedCameraController *)HOST(((ShipScriptedCameraObject *)HOST(ship_scene_camera->scene_24->actor_04))->data_24->controller_1C8))->base_44.z;
        {
            ShipScriptedCameraController *controller = (ShipScriptedCameraController *)HOST(((ShipScriptedCameraObject *)HOST(ship_scene_camera->scene_24->actor_04))->data_24->controller_1C8);

            target.x += controller->base_44.x;
            target.y += controller->base_44.y;
            target.z += controller->base_44.z;
        }
        delta.x = target.x - self->camera_24->eye_0C.x;
        delta.y = target.y - self->camera_24->eye_0C.y;
        delta.z = target.z - self->camera_24->eye_0C.z;
        angle_pitch_and_yaw_of_vector(self->camera_24->rotation_18, &delta);
        ship_camera_forward_pose_history(&self->camera_24->eye_0C, &self->camera_24->fov_5C, &target);
        camera_submit_request(&self->camera_24->eye_0C, self->camera_24->rotation_18, &self->camera_24->kind_30);
        break;
    case 0xFF:
        self->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x80129560: advance or tear down an object by its lifecycle state --- */

/*
 * ship_object_lifecycle_step: advance or tear down an object by its lifecycle state.
 *
 * Game: dispatches the one-byte state to the four lifecycle helpers.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_object_lifecycle_step(ShipObjectLifecycleStepState *state)
{
    switch (state->state_19) {
    case 0:
    case 254:
        actor_script_state_create(state);
        state->state_19 = 1;
        break;
    case 1:
        script_actor_step(state->handle_24);
        break;
    case 255:
        actor_script_state_free(state->handle_24);
        route_task_release(state);
        break;
    }
}
