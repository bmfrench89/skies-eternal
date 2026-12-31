/*
 * camera_kinds: the set-up handlers of the camera kinds.
 */

#include "camera_state.h"
#include "guest.h"
#include "anim_texture.h"
#include "pad_record.h"
#include "vec3f.h"
#include "route_path.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;

typedef struct CameraKind9UpdateCamera {
    u8 pad_00[0x0C];
    Vec3f transform_0C;
    u8 pad_18[0x24 - 0x18];
    Vec3f position_24;
    u8 pad_30[0x4C - 0x30];
    Vec3f target_4C;
    u8 pad_58[0x64 - 0x58];
    Vec3f eye_64;
    u8 pad_70[0x94 - 0x70];
    Vec3f side_94;
    Vec3f forward_A0;
    Vec3f base_AC;
} CameraKind9UpdateCamera;

typedef struct CameraKind9UpdateState {
    u32 words[12];
} CameraKind9UpdateState;

typedef struct CameraKind9SetupResource {
    u8 pad_00[0x14];
    s16 flags_14;
} CameraKind9SetupResource;

typedef struct CameraKind9SetupConfig {
    u8 pad_00[2];
    s16 flags_02;
    u8 pad_04[0x48];
    f32 spread_4C;
    f32 height_50;
} CameraKind9SetupConfig;

typedef struct CameraKind9SetupObject {
    u8 pad_00[2];
    s16 flags_02;
    u8 pad_04[8];
    Vec3f position_0C;
    u8 pad_18[0x0C];
    Vec3f front_24;
    u8 pad_30[0x1C];
    Vec3f corner_4C;
    u8 pad_58[0x0C];
    Vec3f back_64;
    u8 pad_70[0x24];
    Vec3f angles_94;
    Vec3f direction_A0;
    Vec3f base_AC;
    f32 spread_B8;
    f32 height_BC;
    u8 pad_C0[0x48];
    GuestPtr resource_108;
} CameraKind9SetupObject;

typedef struct Object {
    u8 pad_00[0x0C];
    Vec3f position_0C;
    u8 pad_18[0x0C];
    Vec3f position_24;
    Vec3f position_offset_30;
    u8 pad_3C[4];
    s32 transform_40[3];
    Vec3f transform_output_4C;
    Vec3f path_output_58;
    Vec3f path_base_64;
    u8 pad_70[4];
    s32 angle_74;
    u8 pad_78[4];
    Vec3f world_position_7C;
    s32 rotation_88[2];
    u8 pad_90[0x48];
    s32 angle_offset_D8;
    u8 pad_DC[0x34];
    GuestPtr path_110;
    float frame_114;
    float frame_step_118;
    GuestPtr path_11C;
    float frame_120;
    float frame_step_124;
} Object;

typedef struct CameraKind6UpdateObject {
    u32 type_00;
    u32 flags_04;
    u32 owner_08;
    Vec3f position_0C;
    Vec3f rotation_18;
    Vec3f world_position_24;
    Vec3f position_offset_30;
    u32 transform_flags_3C;
    s32 transform_40[3];
    Vec3f transform_output_4C;
    u32 state_58[6];
    s32 angle_x_70;
    u32 state_74[11];
    u32 output_A0[3];
    Vec3f world_offset_AC;
    u32 state_B8[5];
    float rotation_scale_CC;
    u32 state_D0[2];
    s32 angle_offset_D8;
} CameraKind6UpdateObject;

typedef struct CameraKind5UpdateObject {
    u32 type_00;
    u32 flags_04;
    u32 owner_08;
    Vec3f position_0C;
    Vec3f rotation_18;
    Vec3f world_position_24;
    Vec3f position_offset_30;
    u32 transform_flags_3C;
    u32 transform_40[3];
    u32 basis_4C[21];
    u32 output_A0;
} CameraKind5UpdateObject;

typedef struct CameraKind3UpdateObject {
    u32 type_00;
    u32 flags_04;
    u32 owner_08;
    Vec3f position_0C;
    Vec3f rotation_18;
    Vec3f world_position_24;
    Vec3f position_offset_30;
    u32 transform_flags_3C;
    Vec3f transform_input_40;
    Vec3f transform_output_4C;
    Vec3f camera_offset_58;
    u32 state_64[15];
    Vec3f transform_result_A0;
    Vec3f world_offset_AC;
} CameraKind3UpdateObject;

typedef struct CameraKind13SetupStep {
    s32 first;
    s32 second;
} CameraKind13SetupStep;

_Static_assert(__builtin_offsetof(CameraKind9SetupObject, height_BC) == 0xBC, "the camera state keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraKind9SetupObject, resource_108) == 0x108, "the main resource is retail +0x108 (camera_state.h)");
_Static_assert(sizeof(CameraKind9SetupObject) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(Object, angle_offset_D8) == 0xD8, "the camera state keeps its retail offsets");
_Static_assert(__builtin_offsetof(Object, path_110) == 0x110, "the first path is retail +0x110 (camera_state.h)");
_Static_assert(__builtin_offsetof(Object, path_11C) == 0x11C, "the second path is retail +0x11C (camera_state.h)");
_Static_assert(__builtin_offsetof(Object, frame_step_124) == 0x124, "the camera state keeps its retail offsets");
_Static_assert(sizeof(Object) <= 0x330, "the camera state is 0x330 bytes");

extern Vec3f camera_kind9_up;
extern u16 worldmap_camera_view_steps[];
extern s32 worldmap_view_angle_offsets[];
extern s32 angle_undefined_flags[];
extern u8 party_route[];
extern f32 ship_ground_height;
extern s32 worldmap_camera_view;
extern s32 player_script_held;
extern u8 *player_actor;

extern void camera_rotation_from_points(s32 rotation[3], Vec3f *first, Vec3f *second);
extern float camera_points_distance(Vec3f *first, Vec3f *second);
extern void camera_follower_ease_toward(Vec3f *target, Vec3f *base);
extern s32 angle_step_toward_scaled(s32 value, s32 current, s32 minimum, s32 maximum);
extern s32 camera_node_can_stand(Vec3f *position, void *path);
extern void vector_step_toward(Vec3f *current, Vec3f *target, float first, float second);
extern void camera_gaze_point(void *output, void *object);
extern int player_ground_yaw(void);
extern void camera_basis_from_player(Vec3f *side, Vec3f *forward);
extern void camera_tracked_actor_pose(void *transform, void *result);
extern void camera_reference_copy(void *vector, void *rotation);
extern void camera_motion_state_init(void *object, s32 first, s32 second);
extern s32 angle_difference_wrapped(s32 first, s32 second);
extern void *field_record_find_from_file_twin(u16 id, u32 *file);
extern float player_variant_camera_value(void);
extern s32 actor_has_script_target(u8 *state);
extern void matrix_transform_point(Vec3f *destination, const Vec3f *source, s32 transform);
extern void rotation_length_vector(void *output, void *input, float scale);
extern void rotation_scaled_fixed_vector(Vec3f *destination, s32 rotation[3], s32 z, f32 scale);
extern s32 rotation_roll_of_vector(Vec3f *source, s32 rotation[3]);
extern s32 angle_yaw_of_xz(float x, float z);
extern void angle_pitch_and_yaw_of_vector(s32 rotation[3], Vec3f *vector);
extern void motion_drive_targets_from_path(RoutePath *path, Vec3f *current, float frame, Vec3f *next);
extern void texcoord_clear_tree_flags(void *object);
extern s32 ground_probe_segment(Vec3f *from, Vec3f *to, Vec3f *result, CameraKind9UpdateState *state);
extern void ground_probe_state_init(s32 first, s32 second, CameraKind9UpdateState *state);
extern void camera_rotation_from_basis(s32 *transform, Vec3f *position, Vec3f *basis, void *output);
extern void geometry_three_point_normal(Vec3f *a, Vec3f *b, Vec3f *c, Vec3f *normal);
extern float math_signed_sqrt(double value);
extern float render_math_angle_function(s32 value);

void camera_kind11_setup(u8 *object, u8 *config);
void camera_kind10_update(u8 *object);
void camera_kind10_setup(u8 *object, u8 *config);
void camera_kind9_update(CameraKind9UpdateCamera *camera);
void camera_kind9_setup(CameraKind9SetupObject *object, CameraKind9SetupConfig *config);
void camera_kind8_update(u8 *object);
void camera_kind8_setup(u8 *object, u8 *config);
void camera_kind7_update_paths(Object *object);
void camera_kind7_setup(u8 *object, u8 *config);
void camera_kind6_update(CameraKind6UpdateObject *object);
void camera_kind6_setup(u8 *object, u8 *config);
void camera_kind5_update(CameraKind5UpdateObject *object);
void camera_kind5_setup(u8 *object, u8 *config);
void camera_kind4_checked_point(Vec3f *output, u8 *object);
void camera_kind4_update(u8 *object);
void camera_kind4_setup(u8 *object, u8 *config);
void camera_kind3_update(CameraKind3UpdateObject *object);
void camera_kind3_setup(u8 *object, u8 *config);
void camera_kind2_update(u8 *object);
void camera_kind2_setup(u8 *object, u8 *config);
s32 worldmap_camera_view_by_dpad(s32 index, s32 flags);
void worldmap_flying_camera(u8 *object);
void camera_kind13_setup(u8 *object, u8 *config);
void map_object_take_textures(AnimTextureActor *object, AnimTextureRange *record);

/* --- 0x800C381C: setup handler for camera kind 11 --- */

/*
 * Departure from the decomp: the
 * camera state field_camera_state keeps its retail layout (camera_state.h), so the main
 * resource at +0x108 is a guest address (guest.h), read through HOST(); the decomp read
 * it as an 8-byte pointer, which took the input step word +0x10C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one, clears the input step
 * +0x10C and camera flag 0x20. Unless the camera keeps its view (flag 4) it resets the
 * offset (configuration flag 4 clear) and roll, takes the distance (flag 0x800),
 * derives the rotation from the eye (camera_reference_copy) and aims from the raised position
 * at the request's point (flags 0x10/8, measuring the distance) or the eye. It
 * publishes the focus +0xF0, the distances, the eye and the rotation, and starts the
 * update in mode 4 (6 with camera flag 1) through camera_motion_state_init.
 */

void camera_kind11_setup(u8 *object, u8 *config)
{
    Vec3f position;
    s32 rotation[3];
    float scalar;
    u8 *resource;

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    *(s32 *)(object + 0x10C) = 0;
    *(s16 *)(object + 2) &= ~0x20;

    position.x = *(float *)(object + 0x0C);
    position.y = *(float *)(object + 0x10) + *(float *)(object + 0x34);
    position.z = *(float *)(object + 0x14);

    if ((*(s16 *)(object + 2) & 4) == 0) {
        if ((*(s16 *)(config + 2) & 4) == 0) {
            *(float *)(object + 0x38) = 0.0f;
            *(float *)(object + 0x30) = 0.0f;
            *(float *)(object + 0x34) = 14.0f;
        }
        *(s32 *)(object + 0x78) = 0;

        if ((*(s16 *)(config + 2) & 0x800) != 0) {
            scalar = *(float *)(config + 0x5C);
        } else {
            scalar = 50.0f;
        }
        *(float *)(object + 0xD0) = scalar;

        camera_reference_copy(object + 0x4C, object + 0x40);

        position.x = *(float *)(object + 0x0C);
        position.y = *(float *)(object + 0x10) + *(float *)(object + 0x34);
        position.z = *(float *)(object + 0x14);

        if ((*(s16 *)(config + 2) & 0x10) != 0) {
            *(float *)(object + 0x64) = position.x + *(float *)(object + 0x58);
            *(float *)(object + 0x68) =
                *(float *)(object + 0x10) + *(float *)(object + 0x5C);
            *(float *)(object + 0x6C) =
                *(float *)(object + 0x14) + *(float *)(object + 0x60);
            *(s16 *)(config + 2) &= ~0x10;
            *(s16 *)(config + 2) |= 8;
        }

        if ((*(s16 *)(config + 2) & 8) != 0) {
            camera_rotation_from_points(rotation, &position, (Vec3f *)(object + 0x64));
            if ((*(s16 *)(config + 2) & 0x800) == 0) {
                *(float *)(object + 0xD0) =
                    camera_points_distance(&position, (Vec3f *)(object + 0x64));
            }
        } else {
            camera_rotation_from_points(rotation, &position, (Vec3f *)(object + 0x4C));
        }

        if ((*(s16 *)(config + 2) & 0x20) == 0) {
            *(s32 *)(object + 0x70) = rotation[0];
            *(s32 *)(object + 0x74) = rotation[1];
        } else {
            *(s32 *)(object + 0x74) = rotation[1];
        }
    }

    *(float *)(object + 0xF0) = position.x;
    *(float *)(object + 0xF4) = position.y;
    *(float *)(object + 0xF8) = position.z;
    *(float *)(object + 0xCC) = *(float *)(object + 0xD4) =
        *(float *)(object + 0xD0);
    *(float *)(object + 0x4C) = *(float *)(object + 0x64);
    *(float *)(object + 0x50) = *(float *)(object + 0x68);
    *(float *)(object + 0x54) = *(float *)(object + 0x6C);
    *(s32 *)(object + 0x40) = *(s32 *)(object + 0x70);
    *(s32 *)(object + 0x44) = *(s32 *)(object + 0x74);
    *(s32 *)(object + 0x48) = *(s32 *)(object + 0x78);

    camera_motion_state_init(object, (*(s16 *)(object + 2) & 1) != 0 ? 6 : 4, 6);
}

/* --- 0x800C3A50: per-frame update of camera kind 10 --- */

#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * camera_kind10_update: per-frame update of camera kind 10.
 *
 * Game: looks at a point a fraction (lbl_80349060) of the way from the gaze point to the tracked
 *   actor, plus the offset +0x30; the eye sits back along the rotation +0x70 by the distance
 *   between the two scaled by +0xCC, at least +0xD0. Entry 10 of the update table
 *   camera_state_init installs from.
 * In: the camera record.
 * Out: none.
 * Side effects: writes the camera record (look-at point +0x24, eye +0x4C).
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   scenes use this kind is not worked out
 */
void camera_kind10_update(u8 *object) {
    float second[3];
    float first[3];
    float delta_x;
    float delta_y;
    float delta_z;
    float angle;

    camera_gaze_point(first, object);
    camera_tracked_actor_pose(second, 0);

    delta_x = second[0] - first[0];
    delta_y = second[1] - first[1];
    delta_z = second[2] - first[2];

    *(float *)(object + 0x24) =
        *(float *)(object + 0x30) + first[0] +
        0.5f * delta_x;
    *(float *)(object + 0x28) =
        *(float *)(object + 0x34) + first[1] +
        0.5f * delta_y;
    *(float *)(object + 0x2C) =
        *(float *)(object + 0x38) + first[2] +
        0.5f * delta_z;

    angle = math_signed_sqrt(delta_x * delta_x +
                       delta_y * delta_y +
                       delta_z * delta_z);
    angle *= *(float *)(object + 0xCC);
    if (*(float *)(object + 0xD0) > angle) {
        angle = *(float *)(object + 0xD0);
    }

    rotation_length_vector(second,
                object + 0x70,
                -angle);

    *(float *)(object + 0x4C) =
        *(float *)(object + 0x24) + second[0];
    *(float *)(object + 0x50) =
        *(float *)(object + 0x28) + second[1];
    *(float *)(object + 0x54) =
        *(float *)(object + 0x2C) + second[2];
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800C3B58: setup handler for camera kind 10 --- */

/*
 * Departure from the decomp: the
 * camera state field_camera_state keeps its retail layout (camera_state.h), so the main
 * resource at +0x108 is a guest address (guest.h), read through HOST(); the decomp read
 * it as an 8-byte pointer, which took the input step word +0x10C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one. Unless the camera keeps its
 * view (flag 4) it clears the rotation (configuration flag 0x20 clear) and the offset
 * (flag 4 clear), takes the gaze id and distance pair with flag 0x1000, and derives the
 * scale +0xCC from the angle at +0x158 (render_math_angle_function) and the distance. It copies the
 * rotation into +0x40 and starts the update in mode 4 (6 with camera flag 1) through
 * camera_motion_state_init.
 */

void camera_kind10_setup(u8 *object, u8 *config) {
    u8 *resource;
    s32 value;

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    if ((*(s16 *)(object + 2) & 4) == 0) {
        if ((*(s16 *)(config + 2) & 0x20) == 0) {
            *(s32 *)(object + 0x70) =
                *(s32 *)(object + 0x74) =
                    *(s32 *)(object + 0x78) = 0;
        }

        if ((*(s16 *)(config + 2) & 4) == 0) {
            *(float *)(object + 0x30) =
                *(float *)(object + 0x34) =
                    *(float *)(object + 0x38) = 0.0f;
        }

        if (*(s16 *)(config + 2) & 0x1000) {
            *(s32 *)(object + 0xEC) = 0;
            *(s32 *)(object + 0xE8) = *(u16 *)(config + 0x60);
            *(float *)(object + 0xCC) = *(float *)(config + 0x54);
            *(float *)(object + 0xD0) = *(float *)(config + 0x5C);
        }

        value = (s32)(*(float *)(object + 0x158) *
                      0.5f *
                      182.04445f);
        *(float *)(object + 0xCC) =
            0.5f / render_math_angle_function(value) /
            *(float *)(object + 0xCC);
    }

    *(s32 *)(object + 0x40) = *(s32 *)(object + 0x70);
    *(s32 *)(object + 0x44) = *(s32 *)(object + 0x74);
    *(s32 *)(object + 0x48) = *(s32 *)(object + 0x78);

    camera_motion_state_init(object,
                (*(s16 *)(object + 2) & 1) ? 6 : 4,
                6);
}

/* --- 0x800C3C78: per-frame update of camera kind 9 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * camera_kind9_update: per-frame update of camera kind 9.
 *
 * Game: an over-the-shoulder view: places the look-at point ahead of the eased follower position
 *   and the wanted eye ahead and to the side, pulls the eye in where the ground blocks the line,
 *   then swings the current eye toward it around the vertical by a stepped angle, blending the
 *   distance. Entry 9 of the update table camera_state_init installs from.
 * In: the camera record.
 * Out: none.
 * Side effects: writes the camera record (look-at point +0x24, eye +0x4C).
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   scenes use this kind is not worked out
 */
void camera_kind9_update(CameraKind9UpdateCamera *camera)
{
    CameraKind9UpdateState state;
    Vec3f eye_delta;
    Vec3f target_delta;
    Vec3f normal;
    s32 rotation[3];
    Vec3f up = camera_kind9_up;
    f32 eye_distance;
    f32 target_distance;
    f32 angle_span;
    f32 angle_step;
    s32 eye_angle;
    s32 target_angle;
    f32 dx, dy, dz;

    camera_tracked_actor_pose(&camera->transform_0C, 0);
    camera_basis_from_player(&camera->side_94, &camera->forward_A0);
    camera_follower_ease_toward(&camera->transform_0C, &camera->base_AC);
    camera->position_24.x = 14.0f * camera->forward_A0.x + camera->base_AC.x;
    camera->position_24.y = 14.0f * camera->forward_A0.y + camera->base_AC.y;
    camera->position_24.z = 14.0f * camera->forward_A0.z + camera->base_AC.z;
    camera->eye_64.x = (20.0f * camera->forward_A0.x + camera->base_AC.x) - 40.0f * camera->side_94.x;
    camera->eye_64.y = (20.0f * camera->forward_A0.y + camera->base_AC.y) - 40.0f * camera->side_94.y;
    camera->eye_64.z = (20.0f * camera->forward_A0.z + camera->base_AC.z) - 40.0f * camera->side_94.z;
    ground_probe_state_init(0xFFFF, 0xFFFF, &state);
    ground_probe_segment(&camera->eye_64, &camera->position_24, &camera->eye_64, &state);
    dx = eye_delta.x = camera->eye_64.x - camera->position_24.x;
    dy = eye_delta.y = camera->eye_64.y - camera->position_24.y;
    dz = eye_delta.z = camera->eye_64.z - camera->position_24.z;
    eye_distance = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
    dx = target_delta.x = camera->target_4C.x - camera->position_24.x;
    dy = target_delta.y = camera->target_4C.y - camera->position_24.y;
    dz = target_delta.z = camera->target_4C.z - camera->position_24.z;
    target_distance = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
    geometry_three_point_normal(&eye_delta, &up, &target_delta, &normal);
    angle_pitch_and_yaw_of_vector(rotation, &normal);
    eye_angle = rotation_roll_of_vector(&eye_delta, rotation);
    target_angle = rotation_roll_of_vector(&target_delta, rotation);
    if (eye_angle != target_angle) {
        angle_span = (f32)angle_difference_wrapped(eye_angle, target_angle);
        if (0.0f > angle_span) {
            angle_span = -angle_span;
        }
        target_angle = angle_step_toward_scaled(eye_angle, target_angle, 0x400, 0x1000);
        angle_step = (f32)angle_difference_wrapped(eye_angle, target_angle);
        if (0.0f > angle_step) {
            angle_step = -angle_step;
        }
        eye_distance = (angle_step / angle_span) * (target_distance - eye_distance) + eye_distance;
    }
    rotation_scaled_fixed_vector(&eye_delta, rotation, target_angle, eye_distance);
    camera->target_4C.x = camera->position_24.x + eye_delta.x;
    camera->target_4C.y = camera->position_24.y + eye_delta.y;
    camera->target_4C.z = camera->position_24.z + eye_delta.z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800C3F80: camera setup from a configuration record, kind 9 --- */

/*
 * Departure from the decomp: the camera state field_camera_state keeps its retail layout (camera_state.h), so
 * the main resource at +0x108 is a guest address (guest.h), read through HOST(); the
 * decomp's 8-byte read also took the input step word +0x10C.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one, takes the base from the
 * position, the spread and height from the configuration (flags 0x40, 0x80) or their
 * defaults unless the camera keeps its view (flag 4), derives the front, back and
 * corner points from the direction (camera_basis_from_player) and starts the update with mode 7 (6
 * with camera flag 1) through camera_motion_state_init.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void camera_kind9_setup(CameraKind9SetupObject *object, CameraKind9SetupConfig *config) {
    CameraKind9SetupResource *resource;
    s32 mode;
    CameraKind9SetupObject *target;

    resource = (CameraKind9SetupResource *)HOST(object->resource_108);
    if (resource != 0) {
        resource->flags_14 |= 0x8000;
    }

    object->base_AC.x = object->position_0C.x;
    object->base_AC.y = object->position_0C.y;
    object->base_AC.z = object->position_0C.z;

    if ((object->flags_02 & 4) == 0) {
        if (config->flags_02 & 0x40) {
            object->spread_B8 = config->spread_4C;
        } else {
            object->spread_B8 = 8.0f;
        }

        if (config->flags_02 & 0x80) {
            object->height_BC = config->height_50;
        } else {
            object->height_BC = 11.0f;
        }
    }

    camera_basis_from_player(&object->angles_94, &object->direction_A0);
    /* The final update call's object and mode are staged here, ahead of the
     * vector block, as retail does. */
    target = object;
    mode = 7;

    object->front_24.x = 14.0f * object->direction_A0.x + object->base_AC.x;
    object->front_24.y = 14.0f * object->direction_A0.y + object->base_AC.y;
    object->front_24.z = 14.0f * object->direction_A0.z + object->base_AC.z;

    object->back_64.x = (20.0f * object->direction_A0.x + object->base_AC.x) -
                        40.0f * object->angles_94.x;
    object->back_64.y = (20.0f * object->direction_A0.y + object->base_AC.y) -
                        40.0f * object->angles_94.y;
    object->back_64.z = (20.0f * object->direction_A0.z + object->base_AC.z) -
                        40.0f * object->angles_94.z;

    object->corner_4C.x = object->back_64.x;
    object->corner_4C.y = object->back_64.y;
    object->corner_4C.z = object->back_64.z;

    if ((object->flags_02 & 1) != 0) {
        mode = 6;
    }
    camera_motion_state_init(target, mode, 6);
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800C40EC: per-frame update of camera kind 8 --- */

/*
 * camera_kind8_update: per-frame update of camera kind 8.
 *
 * Game: follows the eased actor position plus the offset +0x30 and turns the yaw (+0x44) toward
 *   the player's ground yaw plus +0xD8; the eye sits back along the rotation at distance +0xCC.
 *   Entry 8 of the update table camera_state_init installs from.
 * In: the camera record.
 * Out: none.
 * Side effects: writes the camera record (look-at point +0x24, eye +0x4C).
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   scenes use this kind is not worked out
 */
void camera_kind8_update(u8 *object) {
    int value;

    ((void (*)(void *, int))camera_tracked_actor_pose)(object + 0x0C, 0);
    camera_follower_ease_toward(object + 0x0C, object + 0xAC);

    *(float *)(object + 0x24) =
        *(float *)(object + 0xAC) + *(float *)(object + 0x30);
    *(float *)(object + 0x28) =
        *(float *)(object + 0xB0) + *(float *)(object + 0x34);
    *(float *)(object + 0x2C) =
        *(float *)(object + 0xB4) + *(float *)(object + 0x38);

    value = player_ground_yaw();
    if (value >= 0) {
        *(int *)(object + 0x74) = value + *(int *)(object + 0xD8);
    }

    *(int *)(object + 0x44) =
        angle_step_toward_scaled(*(int *)(object + 0x74),
                    *(int *)(object + 0x44),
                    0x80,
                    0x400);

    rotation_length_vector(object + 0x4C,
                object + 0x40,
                -*(float *)(object + 0xCC));

    *(float *)(object + 0x4C) += *(float *)(object + 0x24);
    *(float *)(object + 0x50) += *(float *)(object + 0x28);
    *(float *)(object + 0x54) += *(float *)(object + 0x2C);
}

/* --- 0x800C41D0: setup handler for camera kind 8 --- */

/*
 * Departure from the decomp: the camera
 * state field_camera_state keeps its retail layout (camera_state.h), so the main resource at
 * +0x108 is a guest address (guest.h), read through HOST(); the decomp read it as an
 * 8-byte pointer, which took the input step word +0x10C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one and snapshots the base
 * +0xAC. Unless the camera keeps its view (flag 4) it takes the spread and height
 * (configuration flags 0x40, 0x80), the offset (flag 4 clear), the yaw offset (flag
 * 0x20 keeps +0x74, else the rotation is cleared) and the distance (flag 0x100). It
 * publishes position plus offset at +0x24, adds the yaw offset to player_ground_yaw's
 * heading, places +0x4C at the distance along the rotation and starts the update in
 * mode 4 (6 with camera flag 1) through camera_motion_state_init.
 */

void camera_kind8_setup(u8 *object, u8 *config) {
    u8 *resource;
    s32 value;

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    *(float *)(object + 0xAC) = *(float *)(object + 0x0C);
    *(float *)(object + 0xB0) = *(float *)(object + 0x10);
    *(float *)(object + 0xB4) = *(float *)(object + 0x14);

    if ((*(s16 *)(object + 2) & 4) == 0) {
        if (*(s16 *)(config + 2) & 0x40) {
            *(float *)(object + 0xB8) = *(float *)(config + 0x4C);
        } else {
            *(float *)(object + 0xB8) = 8.0f;
        }

        if (*(s16 *)(config + 2) & 0x80) {
            *(float *)(object + 0xBC) = *(float *)(config + 0x50);
        } else {
            *(float *)(object + 0xBC) = 11.0f;
        }

        if ((*(s16 *)(config + 2) & 4) == 0) {
            *(float *)(object + 0x30) = 0.0f;
            *(float *)(object + 0x34) = 14.0f;
            *(float *)(object + 0x38) = 0.0f;
        }

        if (*(s16 *)(config + 2) & 0x20) {
            *(s32 *)(object + 0xD8) = *(s32 *)(object + 0x74);
        } else {
            *(s32 *)(object + 0x78) = 0;
            *(s32 *)(object + 0x70) = 0;
            *(s32 *)(object + 0xD8) = 0;
        }

        if (*(s16 *)(config + 2) & 0x100) {
            *(float *)(object + 0xCC) = *(float *)(config + 0x54);
        } else {
            *(float *)(object + 0xCC) = 100.0f;
        }
    }

    *(float *)(object + 0x24) =
        *(float *)(object + 0x0C) + *(float *)(object + 0x30);
    *(float *)(object + 0x28) =
        *(float *)(object + 0x10) + *(float *)(object + 0x34);
    *(float *)(object + 0x2C) =
        *(float *)(object + 0x14) + *(float *)(object + 0x38);

    value = player_ground_yaw();
    if (value >= 0) {
        *(s32 *)(object + 0x74) = value + *(s32 *)(object + 0xD8);
    }

    *(s32 *)(object + 0x40) = *(s32 *)(object + 0x70);
    *(s32 *)(object + 0x44) = *(s32 *)(object + 0x74);
    *(s32 *)(object + 0x48) = *(s32 *)(object + 0x78);

    rotation_length_vector(object + 0x4C,
                object + 0x40,
                -*(float *)(object + 0xCC));

    *(float *)(object + 0x4C) += *(float *)(object + 0x24);
    *(float *)(object + 0x50) += *(float *)(object + 0x28);
    *(float *)(object + 0x54) += *(float *)(object + 0x2C);

    camera_motion_state_init(object,
                (*(s16 *)(object + 2) & 1) ? 6 : 4,
                6);
}

/* --- 0x800C43A0: camera kind 7 update along two paths --- */

#define PATH(slot) ((RoutePath *)HOST(slot))

/*
 * Departure from the decomp: the
 * camera state field_camera_state keeps its retail layout (camera_state.h), so the two path
 * chunks at +0x110 and +0x11C are guest addresses (guest.h), read through HOST(); they
 * are entries of a field record's chunk list, which camera_kind7_setup copies as stored in
 * the file. The decomp's 8-byte pointers moved the frames and the second path. The
 * path chunk keeps the view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For each present path it samples the point at the current frame (motion_drive_targets_from_path),
 * turns it by the channel's angle (+0x74, +0xD8) into the path output or the position
 * offset, and steps the frame, clamping it at the last entry (and stopping there) or
 * dropping the path when the step is zero. It then publishes the world point (+0x7C)
 * and position (+0x24) and aims between them (camera_rotation_from_points), taking each angle unless
 * angle_undefined_flags holds it.
 */

void camera_kind7_update_paths(Object *object) {
    s32 rotation[3];
    Vec3f current;
    float max_frame;

    if (object->path_110 != 0) {
        motion_drive_targets_from_path(PATH(object->path_110), &current, object->frame_114, 0);
        matrix_transform_point(&object->path_output_58, &current,
                    object->angle_74);
        if (0.0f == object->frame_step_118) {
            object->path_110 = 0;
        } else {
            object->frame_114 = object->frame_114 + object->frame_step_118;
            max_frame = (float)(PATH(object->path_110)->count - 1);
            if (object->frame_114 > max_frame) {
                object->frame_114 = max_frame;
                object->frame_step_118 = 0.0f;
            }
        }
    }

    object->world_position_7C.x =
        object->path_base_64.x + object->path_output_58.x;
    object->world_position_7C.y =
        object->path_base_64.y + object->path_output_58.y;
    object->world_position_7C.z =
        object->path_base_64.z + object->path_output_58.z;

    if (object->path_11C != 0) {
        motion_drive_targets_from_path(PATH(object->path_11C), &current, object->frame_120, 0);
        matrix_transform_point(&object->position_offset_30, &current,
                    object->angle_offset_D8);
        if (0.0f == object->frame_step_124) {
            object->path_11C = 0;
        } else {
            object->frame_120 = object->frame_120 + object->frame_step_124;
            max_frame = (float)(PATH(object->path_11C)->count - 1);
            if (object->frame_120 > max_frame) {
                object->frame_120 = max_frame;
                object->frame_step_124 = 0.0f;
            }
        }
    }

    object->position_24.x = object->position_0C.x + object->position_offset_30.x;
    object->position_24.y = object->position_0C.y + object->position_offset_30.y;
    object->position_24.z = object->position_0C.z + object->position_offset_30.z;

    camera_rotation_from_points(rotation, &object->position_24, &object->world_position_7C);
    if (angle_undefined_flags[0] == 0) {
        object->rotation_88[0] = rotation[0];
    }
    if (angle_undefined_flags[1] == 0) {
        object->rotation_88[1] = rotation[1];
    }
}

/* --- 0x800C4584: setup handler for camera kind 7 --- */

/*
 * Departure from the decomp: the
 * camera state field_camera_state keeps its retail layout (camera_state.h), so the main
 * resource at +0x108 is a guest address (guest.h), read through HOST(). The field
 * records field_record_find_from_file_twin returns keep their retail layout (model_data.h), so the chunk
 * list at +0x1C is a guest address, read through HOST(); its entries are guest
 * addresses already and go to the state's path slots +0x110/+0x11C unchanged.
 * field_record_find_from_file_twin's second parameter is its file pointer: the null goes in as a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one, clears the offsets
 * +0x30..+0x38 and +0x58..+0x60, both paths and +0x04. With configuration flag 0x1000
 * it looks up the focus record (+0x60): unless flag 8 it takes the record's position
 * as the path base +0x64, unless flag 0x20 its yaw as +0x74, and the indexed entry
 * (+0x62) of the record's chunk list as the first path (frame 0, step +0x64, mode 5).
 * Flag 0x2000 does the same for the eye record (+0x68): position (unless flag 2) into
 * +0x0C, the angle +0xD8 (from +0x58 with flag 0x200) and the second path (+0x6A,
 * step +0x6C). It then copies the path base and rotation into +0x4C and +0x40.
 */

void camera_kind7_setup(u8 *object, u8 *config)
{
    u8 *resource;
    u8 *path_table;
    s32 value;

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    *(float *)(object + 0x38) = 0.0f;
    *(float *)(object + 0x34) = 0.0f;
    *(float *)(object + 0x30) = 0.0f;
    *(float *)(object + 0x60) = 0.0f;
    *(float *)(object + 0x5C) = 0.0f;
    *(float *)(object + 0x58) = 0.0f;
    *(s32 *)(object + 0x11C) = 0;
    *(s32 *)(object + 0x110) = 0;
    *(s16 *)(object + 4) = 0;

    if ((*(s16 *)(config + 2) & 0x1000) != 0) {
        resource = (u8 *)field_record_find_from_file_twin(*(u16 *)(config + 0x60), 0);
        if (resource != 0) {
            if ((*(s16 *)(config + 2) & 8) == 0) {
                *(float *)(object + 0x64) = *(float *)(resource + 0x44);
                *(float *)(object + 0x68) = *(float *)(resource + 0x48);
                *(float *)(object + 0x6C) = *(float *)(resource + 0x4C);
            }

            if ((*(s16 *)(config + 2) & 0x20) == 0) {
                *(s32 *)(object + 0x78) = 0;
                *(s32 *)(object + 0x70) = 0;
                value = (s32)(182.04445f * *(float *)(resource + 0x54));
                *(s32 *)(object + 0x74) = value;
            }

            path_table = (u8 *)HOST(*(GuestPtr *)(resource + 0x1C));
            if (*(s32 *)path_table > *(s16 *)(config + 0x62)) {
                path_table += *(s16 *)(config + 0x62) * 4;
                value = *(s32 *)(path_table + 4);
            } else {
                value = 0;
            }
            *(s32 *)(object + 0x110) = value;

            if (*(u32 *)(object + 0x110) != 0) {
                *(float *)(object + 0x114) = 0.0f;
                *(float *)(object + 0x118) = *(float *)(config + 0x64);
                *(s16 *)(object + 4) = 5;
            }
        }
    }

    if ((*(s16 *)(config + 2) & 0x2000) != 0) {
        resource = (u8 *)field_record_find_from_file_twin(*(u16 *)(config + 0x68), 0);
        if (resource != 0) {
            if ((*(s16 *)(config + 2) & 2) == 0) {
                *(float *)(object + 0x0C) = *(float *)(resource + 0x44);
                *(float *)(object + 0x10) = *(float *)(resource + 0x48);
                *(float *)(object + 0x14) = *(float *)(resource + 0x4C);
            }

            if ((*(s16 *)(config + 2) & 0x200) != 0) {
                *(s32 *)(object + 0xD8) = *(u16 *)(config + 0x58);
            } else {
                value = (s32)(182.04445f * *(float *)(resource + 0x54));
                *(s32 *)(object + 0xD8) = value;
            }

            path_table = (u8 *)HOST(*(GuestPtr *)(resource + 0x1C));
            if (*(s32 *)path_table > *(s16 *)(config + 0x6A)) {
                path_table += *(s16 *)(config + 0x6A) * 4;
                value = *(s32 *)(path_table + 4);
            } else {
                value = 0;
            }
            *(s32 *)(object + 0x11C) = value;

            if (*(u32 *)(object + 0x11C) != 0) {
                *(float *)(object + 0x120) = 0.0f;
                *(float *)(object + 0x124) = *(float *)(config + 0x6C);
                *(s16 *)(object + 4) = 5;
            }
        }
    }

    *(float *)(object + 0x4C) = *(float *)(object + 0x64);
    *(float *)(object + 0x50) = *(float *)(object + 0x68);
    *(float *)(object + 0x54) = *(float *)(object + 0x6C);
    *(s32 *)(object + 0x40) = *(s32 *)(object + 0x70);
    *(s32 *)(object + 0x44) = *(s32 *)(object + 0x74);
    *(s32 *)(object + 0x48) = *(s32 *)(object + 0x78);
}

/* --- 0x800C47BC: per-frame update of camera kind 6 --- */

/*
 * camera_kind6_update: per-frame update of camera kind 6.
 *
 * Game: eases a follower in the horizontal plane, takes the yaw from the follower to the actor
 *   plus +0xD8 with the fixed pitch +0x70, and places the eye back along it at distance +0xCC;
 *   then rebuilds the rotation from the two points. Entry 6 of the update table camera_state_init
 *   installs from.
 * In: the camera record.
 * Out: none.
 * Side effects: writes the camera record (look-at point +0x24, eye +0x4C).
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   scenes use this kind is not worked out
 */
void camera_kind6_update(CameraKind6UpdateObject *object)
{
    Vec3f position;
    s32 rotation[3];

    camera_tracked_actor_pose(&object->position_0C, 0);

    position.x = object->world_offset_AC.x;
    position.y = object->position_0C.y;
    position.z = object->world_offset_AC.z;
    camera_follower_ease_toward(&position, &object->world_offset_AC);

    camera_rotation_from_points(rotation, &object->world_offset_AC,
                &object->position_0C);
    object->transform_40[1] = rotation[1] + object->angle_offset_D8;
    rotation[0] = object->angle_x_70;

    rotation_length_vector(&position, rotation,
                -object->rotation_scale_CC);

    object->world_position_24.x =
        object->world_offset_AC.x + object->position_offset_30.x;
    object->world_position_24.y =
        object->world_offset_AC.y + object->position_offset_30.y;
    object->world_position_24.z =
        object->world_offset_AC.z + object->position_offset_30.z;

    object->transform_output_4C.x =
        object->world_position_24.x + position.x;
    object->transform_output_4C.y =
        object->world_position_24.y + position.y;
    object->transform_output_4C.z =
        object->world_position_24.z + position.z;

    camera_rotation_from_basis(object->transform_40, &object->world_position_24,
                &object->transform_output_4C, object->output_A0);
}

/* --- 0x800C48C4: setup handler for camera kind 6 --- */

/*
 * Departure from the decomp: the camera
 * state field_camera_state keeps its retail layout (camera_state.h), so the main resource at
 * +0x108 is a guest address (guest.h), read through HOST(); the decomp read it as an
 * 8-byte pointer, which took the input step word +0x10C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one and takes the base +0xAC
 * from the position at the player's height (camera_tracked_actor_pose). Unless the camera keeps its
 * view (flag 4) it sets the height offset, spread, height, distance (configuration
 * flag 0x100, else measured to +0x64), pitch (flag 0x20) and yaw offset (flag 0x200).
 * It aims from the base at the player (camera_rotation_from_points), places +0x64 at the distance
 * along that rotation, copies it and the rotation into +0x4C and +0x40, and starts the
 * update in mode 4 (6 with camera flag 1) through camera_motion_state_init.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void camera_kind6_setup(u8 *object, u8 *config)
{
    s32 rotation[3];
    float position[3];
    u8 *resource;

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    camera_tracked_actor_pose(position, 0);
    *(float *)(object + 0xAC) = *(float *)(object + 0x0C);
    *(float *)(object + 0xB0) = position[1];
    *(float *)(object + 0xB4) = *(float *)(object + 0x14);

    if ((*(s16 *)(object + 2) & 4) == 0) {
        if ((*(s16 *)(config + 2) & 4) == 0) {
            *(float *)(object + 0x34) = 14.0f;
        }

        *(float *)(object + 0xB8) =
            (*(s16 *)(config + 2) & 0x40) ?
                *(float *)(config + 0x4C) : 4.0f;

        *(float *)(object + 0xBC) =
            (*(s16 *)(config + 2) & 0x80) ?
                *(float *)(config + 0x50) : 8.0f;

        if (*(s16 *)(config + 2) & 0x100) {
            *(float *)(object + 0xCC) = *(float *)(config + 0x54);
        } else {
            Vec3f *base = (Vec3f *)(object + 0x0C);
            Vec3f *offset = (Vec3f *)(object + 0x30);
            Vec3f *target = (Vec3f *)(object + 0x64);
            Vec3f delta;

            delta.x = (base->x + offset->x) - target->x;
            delta.y = (base->y + offset->y) - target->y;
            delta.z = (base->z + offset->z) - target->z;
            *(float *)(object + 0xCC) = math_signed_sqrt(
                delta.x * delta.x + delta.y * delta.y +
                delta.z * delta.z);
        }

        *(float *)(object + 0xD4) = *(float *)(object + 0xCC);

        if ((*(s16 *)(config + 2) & 0x20) == 0) {
            *(s32 *)(object + 0x70) = 0;
        }
        *(s32 *)(object + 0xD8) =
            (*(s16 *)(config + 2) & 0x200) ?
                *(u16 *)(config + 0x58) : 0;
    }

    camera_rotation_from_points(rotation, object + 0xAC, position);
    *(s32 *)(object + 0x74) = rotation[1] + *(s32 *)(object + 0xD8);
    rotation[0] = *(s32 *)(object + 0x70);

    rotation_length_vector(position, rotation, -*(float *)(object + 0xCC));

    *(float *)(object + 0x24) =
        *(float *)(object + 0xAC) + *(float *)(object + 0x30);
    *(float *)(object + 0x28) =
        *(float *)(object + 0xB0) + *(float *)(object + 0x34);
    *(float *)(object + 0x2C) =
        *(float *)(object + 0xB4) + *(float *)(object + 0x38);

    *(float *)(object + 0x64) =
        *(float *)(object + 0x24) + position[0];
    *(float *)(object + 0x68) =
        *(float *)(object + 0x28) + position[1];
    *(float *)(object + 0x6C) =
        *(float *)(object + 0x2C) + position[2];

    *(float *)(object + 0x4C) = *(float *)(object + 0x64);
    *(float *)(object + 0x50) = *(float *)(object + 0x68);
    *(float *)(object + 0x54) = *(float *)(object + 0x6C);

    *(s32 *)(object + 0x40) = *(s32 *)(object + 0x70);
    *(s32 *)(object + 0x44) = *(s32 *)(object + 0x74);
    *(s32 *)(object + 0x48) = *(s32 *)(object + 0x78);

    camera_motion_state_init(object, (*(s16 *)(object + 2) & 1) ? 6 : 4, 6);
}

/* --- 0x800C4B18: per-frame update of camera kind 5 --- */

/*
 * camera_kind5_update: per-frame update of camera kind 5.
 *
 * Game: a fixed eye: the look-at point is the tracked actor plus the offset +0x30 and the rotation
 *   is rebuilt toward it. Entry 5 of the update table camera_state_init installs from.
 * In: the camera record.
 * Out: none.
 * Side effects: writes the camera record (look-at point +0x24, eye +0x4C).
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   scenes use this kind is not worked out
 */
void camera_kind5_update(CameraKind5UpdateObject *object)
{
    camera_tracked_actor_pose(&object->position_0C, 0);

    object->world_position_24.x =
        object->position_0C.x + object->position_offset_30.x;
    object->world_position_24.y =
        object->position_0C.y + object->position_offset_30.y;
    object->world_position_24.z =
        object->position_0C.z + object->position_offset_30.z;

    camera_rotation_from_basis(object->transform_40, &object->world_position_24,
                object->basis_4C, &object->output_A0);
}

/* --- 0x800C4B90: setup handler for camera kind 5 --- */

/*
 * Departure from the decomp: the camera
 * state field_camera_state keeps its retail layout (camera_state.h), so the main resource at
 * +0x108 is a guest address (guest.h), read through HOST(); the decomp read it as an
 * 8-byte pointer, which took the input step word +0x10C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one, resets the offset unless
 * the camera (flag 4) or the configuration (flag 4) keeps it, publishes position plus
 * offset at +0x24, copies +0x64 into +0x4C and starts the update in mode 4 (6 with
 * camera flag 1) through camera_motion_state_init.
 */

void camera_kind5_setup(u8 *object, u8 *config) {
    u8 *resource;

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    if ((*(s16 *)(object + 2) & 4) == 0) {
        if ((*(s16 *)(config + 2) & 4) == 0) {
            *(float *)(object + 0x30) = *(float *)(object + 0x38) =
                0.0f;
            *(float *)(object + 0x34) = 14.0f;
        }
    }

    *(float *)(object + 0x24) =
        *(float *)(object + 0x0C) + *(float *)(object + 0x30);
    *(float *)(object + 0x28) =
        *(float *)(object + 0x10) + *(float *)(object + 0x34);
    *(float *)(object + 0x2C) =
        *(float *)(object + 0x14) + *(float *)(object + 0x38);

    *(float *)(object + 0x4C) = *(float *)(object + 0x64);
    *(float *)(object + 0x50) = *(float *)(object + 0x68);
    *(float *)(object + 0x54) = *(float *)(object + 0x6C);

    camera_motion_state_init(object, (*(s16 *)(object + 2) & 1) ? 6 : 4, 6);
}

/* --- 0x800C4C54: collision-checked camera point for kind 4 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the camera state field_camera_state keeps its retail layout (camera_state.h), so
 * the marker collision volume list at +0x128 is a guest address (guest.h), read
 * through HOST() for each camera_node_can_stand test; the decomp read it as an 8-byte pointer,
 * which took the motion word +0x12C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Publishes position plus offset at +0x24 and position plus eye offset at +0x64. The
 * output is +0x64 when the marker can stand there (camera_node_can_stand), else +0x64 pulled
 * back along +0xA0 by +0xD0; failing that it samples both ways along the side
 * direction in steps of +0xCC / lbl_80349094, up to the count +0xE6, and when every
 * sample fails it ends at +0x64 pushed forward along +0xA0 by +0xD0.
 */

void camera_kind4_checked_point(Vec3f *output, u8 *object)
{
    Vec3f direction;
    s32 rotation[3];
    s32 sample;

    *(float *)(object + 0x24) =
        *(float *)(object + 0x0C) + *(float *)(object + 0x30);
    *(float *)(object + 0x28) =
        *(float *)(object + 0x10) + *(float *)(object + 0x34);
    *(float *)(object + 0x2C) =
        *(float *)(object + 0x14) + *(float *)(object + 0x38);

    *(float *)(object + 0x64) =
        *(float *)(object + 0x0C) + *(float *)(object + 0x58);
    *(float *)(object + 0x68) =
        *(float *)(object + 0x10) + *(float *)(object + 0x5C);
    *(float *)(object + 0x6C) =
        *(float *)(object + 0x14) + *(float *)(object + 0x60);

    if (camera_node_can_stand((Vec3f *)(object + 0x64), HOST(SKIES_CAMERA(object)->marker_128))) {
        output->x = *(float *)(object + 0x64);
        output->y = *(float *)(object + 0x68);
        output->z = *(float *)(object + 0x6C);
        return;
    }

    output->x = *(float *)(object + 0x64) -
                *(float *)(object + 0xA0) * *(float *)(object + 0xD0);
    output->y = *(float *)(object + 0x68) -
                *(float *)(object + 0xA4) * *(float *)(object + 0xD0);
    output->z = *(float *)(object + 0x6C) -
                *(float *)(object + 0xA8) * *(float *)(object + 0xD0);

    if (camera_node_can_stand(output, HOST(SKIES_CAMERA(object)->marker_128))) {
        return;
    }

    rotation[1] = angle_yaw_of_xz(*(float *)(object + 0x58),
                              *(float *)(object + 0x60));
    rotation[1] += 0x4000;
    rotation[2] = 0;
    rotation[0] = 0;
    rotation_length_vector(&direction, rotation,
                *(float *)(object + 0xCC) / 5.0f);

    sample = 1;
    while (1) {
        output->x = direction.x * (float)sample + *(float *)(object + 0x64);
        output->y = direction.y * (float)sample + *(float *)(object + 0x68);
        output->z = direction.z * (float)sample + *(float *)(object + 0x6C);
        if (camera_node_can_stand(output, HOST(SKIES_CAMERA(object)->marker_128))) {
            break;
        }

        output->x = *(float *)(object + 0x64) - direction.x * (float)sample;
        output->y = *(float *)(object + 0x68) - direction.y * (float)sample;
        output->z = *(float *)(object + 0x6C) - direction.z * (float)sample;
        if (camera_node_can_stand(output, HOST(SKIES_CAMERA(object)->marker_128))) {
            break;
        }

        sample += 1;
        if (!(*(signed short *)(object + 0xE6) < sample)) {
            continue;
        }
        break;
    }

    if (sample == *(signed short *)(object + 0xE6) + 1) {
        output->x = *(float *)(object + 0x64) +
                    *(float *)(object + 0xA0) * *(float *)(object + 0xD0);
        output->y = *(float *)(object + 0x68) +
                    *(float *)(object + 0xA4) * *(float *)(object + 0xD0);
        output->z = *(float *)(object + 0x6C) +
                    *(float *)(object + 0xA8) * *(float *)(object + 0xD0);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800C4F1C: per-frame update of camera kind 4 --- */

/*
 * camera_kind4_update: per-frame update of camera kind 4.
 *
 * Game: eases the eye toward the collision-checked point (camera_kind4_checked_point), relative to
 *   the tracked actor, and rebuilds the rotation. Entry 4 of the update table camera_state_init
 *   installs from.
 * In: the camera record.
 * Out: none.
 * Side effects: writes the camera record (look-at point +0x24, eye +0x4C).
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   scenes use this kind is not worked out
 */
void camera_kind4_update(u8 *object)
{
    Vec3f output;
    Vec3f current;
    Vec3f target;

    current.x = *(float *)(object + 0x4C) - *(float *)(object + 0x0C);
    current.y = *(float *)(object + 0x50) - *(float *)(object + 0x10);
    current.z = *(float *)(object + 0x54) - *(float *)(object + 0x14);

    camera_tracked_actor_pose((Vec3f *)(object + 0x0C), 0);
    camera_kind4_checked_point(&output, object);

    target.x = output.x - *(float *)(object + 0x0C);
    target.y = output.y - *(float *)(object + 0x10);
    target.z = output.z - *(float *)(object + 0x14);

    vector_step_toward(&current, &target, 1.5f, 3.0f);

    *(float *)(object + 0x4C) = *(float *)(object + 0x0C) + current.x;
    *(float *)(object + 0x50) = *(float *)(object + 0x10) + current.y;
    *(float *)(object + 0x54) = *(float *)(object + 0x14) + current.z;

    camera_rotation_from_basis(object + 0x40, object + 0x24, object + 0x4C,
                object + 0xA0);
}

/* --- 0x800C5014: setup handler for camera kind 4 --- */

/*
 * Departure from the decomp: the camera
 * state field_camera_state keeps its retail layout (camera_state.h), so the main resource at
 * +0x108 is a guest address (guest.h), read through HOST(); the decomp read it as an
 * 8-byte pointer, which took the input step word +0x10C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one. Unless the camera keeps its
 * view (flag 4) it sets the height offset (configuration flag 4 clear), the distance
 * pair +0xCC/+0xD0 (flag 0x800) and the step index +0xE6 (flag 0x1000, else 8). It
 * stores the collision-checked point from camera_kind4_checked_point at +0x4C and starts the update
 * in mode 4 (6 with camera flag 1) through camera_motion_state_init.
 */

void camera_kind4_setup(u8 *object, u8 *config)
{
    u8 *resource;
    float output[3];

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    if ((*(s16 *)(object + 2) & 4) == 0) {
        if ((*(s16 *)(config + 2) & 4) == 0) {
            *(float *)(object + 0x34) = 14.0f;
        }

        if (*(s16 *)(config + 2) & 0x800) {
            *(float *)(object + 0xCC) = *(float *)(config + 0x54);
            *(float *)(object + 0xD0) = *(float *)(config + 0x5C);
        } else {
            *(float *)(object + 0xCC) = 30.0f;
            *(float *)(object + 0xD0) = 10.0f;
        }

        if ((*(s16 *)(config + 2) & 0x1000) == 0) {
            *(s16 *)(object + 0xE6) = 8;
        } else {
            *(s16 *)(object + 0xE6) = *(s16 *)(config + 0x62);
        }
    }

    camera_kind4_checked_point(output, object);

    *(float *)(object + 0x4C) = output[0];
    *(float *)(object + 0x50) = output[1];
    *(float *)(object + 0x54) = output[2];

    camera_motion_state_init(object, (*(s16 *)(object + 2) & 1) ? 6 : 4, 6);
}

/* --- 0x800C5108: per-frame update of camera kind 3 --- */

/*
 * camera_kind3_update: per-frame update of camera kind 3.
 *
 * Game: eye and look-at point are the eased follower position plus two fixed offsets (+0x58 and
 *   +0x30). Entry 3 of the update table camera_state_init installs from.
 * In: the camera record.
 * Out: none.
 * Side effects: writes the camera record (look-at point +0x24, eye +0x4C).
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   scenes use this kind is not worked out
 */
void camera_kind3_update(CameraKind3UpdateObject *object)
{
    camera_tracked_actor_pose(&object->position_0C, 0);
    camera_follower_ease_toward(&object->position_0C, &object->world_offset_AC);

    object->transform_output_4C.x =
        object->world_offset_AC.x + object->camera_offset_58.x;
    object->transform_output_4C.y =
        object->world_offset_AC.y + object->camera_offset_58.y;
    object->transform_output_4C.z =
        object->world_offset_AC.z + object->camera_offset_58.z;

    object->world_position_24.x =
        object->world_offset_AC.x + object->position_offset_30.x;
    object->world_position_24.y =
        object->world_offset_AC.y + object->position_offset_30.y;
    object->world_position_24.z =
        object->world_offset_AC.z + object->position_offset_30.z;

    camera_rotation_from_basis(&object->transform_input_40, &object->world_position_24,
                &object->transform_output_4C, &object->transform_result_A0);
}

/* --- 0x800C51BC: setup handler for camera kind 3 --- */

/*
 * Departure from the decomp: the camera
 * state field_camera_state keeps its retail layout (camera_state.h), so the main resource at
 * +0x108 is a guest address (guest.h), read through HOST(); the decomp read it as an
 * 8-byte pointer, which took the input step word +0x10C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one. Unless the camera keeps its
 * view (flag 4) it takes the spread and height (configuration flags 0x40, 0x80) or
 * their defaults and resets the offset (flag 4 clear). It snapshots the base +0xAC,
 * publishes base plus eye offset at +0x4C and base plus offset at +0x24, and starts
 * the update in mode 4 (6 with camera flag 1) through camera_motion_state_init.
 */

void camera_kind3_setup(u8 *object, u8 *config)
{
    u8 *resource;

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    if ((*(s16 *)(object + 2) & 4) == 0) {
        if (*(s16 *)(config + 2) & 0x40) {
            *(float *)(object + 0xB8) = *(float *)(config + 0x4C);
        } else {
            *(float *)(object + 0xB8) = 8.0f;
        }

        if (*(s16 *)(config + 2) & 0x80) {
            *(float *)(object + 0xBC) = *(float *)(config + 0x50);
        } else {
            *(float *)(object + 0xBC) = 11.0f;
        }

        if ((*(s16 *)(config + 2) & 4) == 0) {
            *(float *)(object + 0x30) = 0.0f;
            *(float *)(object + 0x34) = 14.0f;
            *(float *)(object + 0x38) = 0.0f;
        }
    }

    *(float *)(object + 0xAC) = *(float *)(object + 0x0C);
    *(float *)(object + 0xB0) = *(float *)(object + 0x10);
    *(float *)(object + 0xB4) = *(float *)(object + 0x14);

    *(float *)(object + 0x4C) =
        *(float *)(object + 0x0C) + *(float *)(object + 0x58);
    *(float *)(object + 0x50) =
        *(float *)(object + 0x10) + *(float *)(object + 0x5C);
    *(float *)(object + 0x54) =
        *(float *)(object + 0x14) + *(float *)(object + 0x60);

    *(float *)(object + 0x24) =
        *(float *)(object + 0x0C) + *(float *)(object + 0x30);
    *(float *)(object + 0x28) =
        *(float *)(object + 0x10) + *(float *)(object + 0x34);
    *(float *)(object + 0x2C) =
        *(float *)(object + 0x14) + *(float *)(object + 0x38);

    camera_motion_state_init(object, (*(s16 *)(object + 2) & 1) ? 6 : 4, 6);
}

/* --- 0x800C52F0: per-frame update of camera kind 2 --- */

#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * camera_kind2_update: per-frame update of camera kind 2.
 *
 * Game: looks at the gaze point plus the offset +0x30 from the fixed eye +0x64, pushed back along
 *   the line when the point comes closer than lbl_803490AC. Entry 2 of the update table
 *   camera_state_init installs from.
 * In: the camera record.
 * Out: none.
 * Side effects: writes the camera record (look-at point +0x24, eye +0x4C).
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   scenes use this kind is not worked out
 */
void camera_kind2_update(u8 *object)
{
    float delta_x;
    float delta_y;
    float delta_z;
    float distance_squared;
    float distance;
    float factor;

    camera_gaze_point(object + 0x0C, object);

    *(float *)(object + 0x24) =
        *(float *)(object + 0x0C) + *(float *)(object + 0x30);
    *(float *)(object + 0x28) =
        *(float *)(object + 0x10) + *(float *)(object + 0x34);
    *(float *)(object + 0x2C) =
        *(float *)(object + 0x14) + *(float *)(object + 0x38);

    delta_y = *(float *)(object + 0x68) - *(float *)(object + 0x28);
    delta_x = *(float *)(object + 0x64) - *(float *)(object + 0x24);
    delta_z = *(float *)(object + 0x6C) - *(float *)(object + 0x2C);

    distance_squared = delta_y * delta_y;
    distance_squared = delta_x * delta_x + distance_squared;
    distance_squared = delta_z * delta_z + distance_squared;

    if (256.0f > distance_squared) {
        distance = math_signed_sqrt(distance_squared);
        factor = (16.0f - distance) / distance;

        *(float *)(object + 0x4C) =
            delta_x * factor + *(float *)(object + 0x64);
        *(float *)(object + 0x50) =
            delta_y * factor + *(float *)(object + 0x68);
        *(float *)(object + 0x54) =
            delta_z * factor + *(float *)(object + 0x6C);
    } else {
        *(float *)(object + 0x4C) = *(float *)(object + 0x64);
        *(float *)(object + 0x50) = *(float *)(object + 0x68);
        *(float *)(object + 0x54) = *(float *)(object + 0x6C);
    }
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800C540C: setup handler for camera kind 2 --- */

/*
 * Departure from the decomp: the camera
 * state field_camera_state keeps its retail layout (camera_state.h), so the main resource at
 * +0x108 is a guest address (guest.h), read through HOST(); the decomp read it as an
 * 8-byte pointer, which took the input step word +0x10C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one. Unless the camera keeps its
 * view (flag 4): configuration flag 0x1000 sets the gaze id (+0xE8, dropping the gaze
 * task +0xEC) and the height offset, flag 0x10 clear sets the eye offset from the
 * ground height (player_variant_camera_value), flag 8 clear samples the player's position into
 * +0x64 (camera_tracked_actor_pose). It adds the eye offset into +0x64 and +0x4C and starts the
 * update in mode 4 (6 with camera flag 1) through camera_motion_state_init.
 */

void camera_kind2_setup(u8 *object, u8 *config)
{
    u8 *resource;

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    if ((*(s16 *)(object + 2) & 4) == 0) {
        if (*(s16 *)(config + 2) & 0x1000) {
            *(s32 *)(object + 0xEC) = 0;
            *(s32 *)(object + 0xE8) = *(u16 *)(config + 0x60);
            *(float *)(object + 0x38) = 0.0f;
            *(float *)(object + 0x30) = 0.0f;
            *(float *)(object + 0x34) = *(float *)(config + 0x64);
        }

        if ((*(s16 *)(config + 2) & 0x10) == 0) {
            *(float *)(object + 0x60) = 0.0f;
            *(float *)(object + 0x58) = 0.0f;
            *(float *)(object + 0x5C) = player_variant_camera_value() - 2.0f;
        }

        if ((*(s16 *)(config + 2) & 8) == 0) {
            camera_tracked_actor_pose(object + 0x64, 0);
        }
    }

    *(float *)(object + 0x4C) =
        *(float *)(object + 0x64) += *(float *)(object + 0x58);
    *(float *)(object + 0x50) =
        *(float *)(object + 0x68) += *(float *)(object + 0x5C);
    *(float *)(object + 0x54) =
        *(float *)(object + 0x6C) += *(float *)(object + 0x60);

    camera_motion_state_init(object, (*(s16 *)(object + 2) & 1) ? 6 : 4, 6);
}

/* --- 0x800C5530: world-map camera view index by D-pad --- */

/*
 * Departure from the decomp: the player actor player_actor (a host pointer to a 0x270-byte actor payload) keeps
 * its retail layout, so its collision slot (+0x1B8) holds a guest address (guest.h),
 * read through HOST(). The collision node keeps the decomp's view.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns 4 (blocked) while the player stands low on a 0x8B/0x8C surface or below the
 * route-99 floor. Otherwise, unless input is locked (player_script_held) or the player's
 * script is busy (actor_has_script_target), moves `index` by the direction in `flags` through the
 * worldmap_camera_view_steps table (bits per direction: 3 = blocked, 1/2 = jump by the neighbour's
 * correction byte). Returns the new index.
 */

/*
 * worldmap_camera_view_by_dpad: steps the world-map camera view index by the D-pad.
 *
 * Game: the D-pad picks the camera view while flying the ship on the world map. View 2 is
 *   the chase view; Down from it reaches view 4 (looking up from below Little Jack), Up twice
 *   returns above it.
 * In: index, the current entry of worldmap_camera_view_steps (camera state +0xE6); flags, the pad's
 *   direction bits (Up 0x08, Down 0x04 and the two sideways bits); the ship actor
 *   player_actor (+0x3C height, +0x1B8 collision node's surface flags).
 * Out: the new index; 4 while the ship is low over a 0x8B/0x8C surface or below the floor
 *   of route 99 (0x63).
 * Side effects: none.
 * Confirmed: a Blackbeard replay's Down presses left the port's view below the ship, and
 *   Up twice restored it (PR #93; docs/game/world-map.md, "Camera views";
 *   the development notes, "A replay that runs past the scene it was written for").
 */
s32 worldmap_camera_view_by_dpad(s32 index, s32 flags)
{
    s32 entry;
    u16 guard;
    s32 direction;

    if (player_actor != 0 &&
        *(GuestPtr *)(player_actor + 0x1B8) != 0) {
        if (16.0f >
            *(f32 *)(player_actor + 0x3C) - ship_ground_height) {
            guard = *(u16 *)((u8 *)HOST(*(GuestPtr *)(player_actor + 0x1B8)) + 0x24) &
                    0xFF00;
            if (guard == 0x8B00 || guard == 0x8C00) {
                return 4;
            }
        }

        if (-234.0f > *(f32 *)(player_actor + 0x3C) &&
            *(s32 *)(party_route + 4) == 0x63) {
            return 4;
        }
    }

    if (player_script_held == 0 && actor_has_script_target(player_actor) == 0) {
        entry = worldmap_camera_view_steps[index];
        if ((flags & 0xC) != 0) {
            if ((flags & 4) != 0) {
                entry = (entry >> 12) & 3;
                direction = 3;
            } else {
                entry = (entry >> 10) & 3;
                direction = -3;
            }
        } else if ((flags & 3) != 0) {
            if ((flags & 1) != 0) {
                entry = (entry >> 14) & 3;
                direction = -1;
            } else {
                entry = (entry >> 8) & 3;
                direction = 1;
            }
        } else {
            direction = 0;
        }

        if (direction != 0 && entry != 3) {
            if (entry != 0) {
                u8 correction = (u8)worldmap_camera_view_steps[index + direction];
                if (entry == 1) {
                    index += correction;
                } else {
                    index -= correction;
                }
            } else {
                index += direction;
            }
        }
    }

    return index;
}

/* --- 0x800C56AC: world-map flying camera --- */

/*
 * Departure from the decomp: pad_record_table is the host table of six pad-record pointers
 * (config/retail_data.json), so the pad record whose +0x08 flags pick the route step
 * is element 5, where the decomp read the pointer at raw byte offset 0x14 (retail
 * element 5), the high half of element 2 and the low half of element 3 on the host.
 * The records keep their retail layout.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Advances the signed route index (+0xE6) through worldmap_camera_view_by_dpad, samples the global
 * position and rotation, rotates the prior displacement by the wrapped Y-angle delta
 * or carries it, updates the object position and route-relative transform, smooths
 * the target angles into +0x70/+0x74 and projects the final offset through
 * rotation_length_vector.
 */

/*
 * worldmap_flying_camera: the world-map flying camera (camera kind 13): view and position.
 *
 * Game: the camera that follows the ship on the world map, in the view the D-pad picked.
 * In: object, the camera state (index +0xE6, view +0x08); the pad record pad_record_table[5]
 *   (+0x08 direction flags).
 * Out: nothing.
 * Side effects: updates +0xE6 through worldmap_camera_view_by_dpad, sets the view (+0x08, the entry's low
 *   byte; also worldmap_camera_view), offsets pitch and heading from worldmap_view_angle_offsets, writes the
 *   camera position, transform and smoothed angles (+0x70/+0x74).
 *   With --mouse-camera (port) the player's look is added to the angles.
 * Confirmed: seen in the port (view 4 below the ship after the Blackbeard battle; PR #93;
 *   docs/game/world-map.md, "Camera views").
 */
/* skies: --mouse-camera (src/features/camera/mouse_camera.c), off by default: the angles stay as they are. */
extern void skies_mouse_camera_fly(const void *ship, void *eye, s32 *wanted, float distance, float ground, int moves,
                                   int input_allowed, int dpad, s32 *turn);

void worldmap_flying_camera(u8 *object)
{
    s32 look[2];
    s32 moves;
    Vec3f displacement;
    Vec3f rotated;
    Vec3f position;
    s32 rotation[3];
    s32 angle;

    *(s16 *)(object + 0xE6) =
        (s16)worldmap_camera_view_by_dpad(*(s16 *)(object + 0xE6),
                         (s32)pad_record_table[5]->pressed);

    *(s16 *)(object + 0x08) =
        (s16)(s8)(worldmap_camera_view_steps[*(s16 *)(object + 0xE6)] & 0xFF);
    worldmap_camera_view = *(s16 *)(object + 0x08);

    camera_tracked_actor_pose(&position, rotation);

    displacement.x = position.x - *(float *)(object + 0x0C);
    displacement.y = position.y - *(float *)(object + 0x10);
    displacement.z = position.z - *(float *)(object + 0x14);
    moves = displacement.x != 0.0f || displacement.y != 0.0f || displacement.z != 0.0f; /* skies */

    angle = angle_difference_wrapped(rotation[1], *(s32 *)(object + 0x3C));
    if (angle != 0) {
        rotated.x = *(float *)(object + 0x4C) - *(float *)(object + 0x0C);
        rotated.y = *(float *)(object + 0x50) - *(float *)(object + 0x10);
        rotated.z = *(float *)(object + 0x54) - *(float *)(object + 0x14);
        matrix_transform_point(&rotated, &rotated, angle);

        *(float *)(object + 0x4C) = position.x + rotated.x;
        *(float *)(object + 0x50) = position.y + rotated.y;
        *(float *)(object + 0x54) = position.z + rotated.z;
    } else {
        *(float *)(object + 0x4C) += displacement.x;
        *(float *)(object + 0x50) += displacement.y;
        *(float *)(object + 0x54) += displacement.z;
    }

    *(float *)(object + 0x0C) = position.x;
    *(float *)(object + 0x10) = position.y;
    *(float *)(object + 0x14) = position.z;

    *(s32 *)(object + 0x40) = (-rotation[0]) / 2;
    *(s32 *)(object + 0x44) = rotation[1];
    *(s32 *)(object + 0x48) = rotation[2];
    *(s32 *)(object + 0x3C) = rotation[1];

    *(s32 *)(object + 0x40) +=
        worldmap_view_angle_offsets[*(s16 *)(object + 0x08) * 2];
    *(s32 *)(object + 0x44) +=
        worldmap_view_angle_offsets[*(s16 *)(object + 0x08) * 2 + 1];
    /* skies: --mouse-camera: the player's look round the ship, on top of the view's angles. */
    skies_mouse_camera_fly(object + 0x0C, object + 0x7C, (s32 *)(object + 0x40), *(float *)(object + 0xCC),
                           ship_ground_height, moves, player_script_held == 0 && actor_has_script_target(player_actor) == 0,
                           pad_record_table[5]->pressed & 0xF, look);

    *(float *)(object + 0x24) =
        *(float *)(object + 0x0C) + *(float *)(object + 0x30);
    *(float *)(object + 0x28) =
        *(float *)(object + 0x10) + *(float *)(object + 0x34);
    *(float *)(object + 0x2C) =
        *(float *)(object + 0x14) + *(float *)(object + 0x38);

    camera_rotation_from_points((s32 *)(object + 0x70),
                (Vec3f *)(object + 0x0C),
                (Vec3f *)(object + 0x4C));
    *(s32 *)(object + 0x70) += look[0]; /* skies: there at once: the steps below ease the rest */
    *(s32 *)(object + 0x74) += look[1];
    *(s32 *)(object + 0x70) =
        angle_step_toward_scaled(*(s32 *)(object + 0x40), *(s32 *)(object + 0x70),
                    0x800, 0x1000);
    *(s32 *)(object + 0x74) =
        angle_step_toward_scaled(*(s32 *)(object + 0x44), *(s32 *)(object + 0x74),
                    0x800, 0x1000);

    rotation_length_vector(&displacement, (s32 *)(object + 0x70),
                -*(float *)(object + 0xCC));
    *(float *)(object + 0x4C) = *(float *)(object + 0x0C) + displacement.x;
    *(float *)(object + 0x50) = *(float *)(object + 0x10) + displacement.y;
    *(float *)(object + 0x54) = *(float *)(object + 0x14) + displacement.z;
}

/* --- 0x800C5940: setup handler for camera kind 13 --- */

/*
 * Departure from the decomp: the
 * camera state field_camera_state keeps its retail layout (camera_state.h), so the main
 * resource at +0x108 is a guest address (guest.h), read through HOST(); the decomp read
 * it as an 8-byte pointer, which took the input step word +0x10C with it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one. Unless the camera keeps its
 * view (flag 4) it sets the offset (configuration flag 4 clear), the distance (flag
 * 0x100) and the step index +0xE6 (the worldmap_camera_view_steps entry for the configuration's kind
 * with flag 0x1000, else 4). It publishes position plus offset, takes the step's
 * rotation pair (worldmap_view_angle_offsets) from the player's heading (camera_tracked_actor_pose), places the eye
 * at the distance along it and starts the update with mode 7 (6 with camera flag 1)
 * through camera_motion_state_init.
 */

static inline s32 camera_kind13_setup_find_kind(const u8 *config) {
    u32 value;
    const u16 *entry;
    s8 kind;
    s32 index;

    entry = worldmap_camera_view_steps;
    index = 0;
    kind = (s8)*(const u16 *)(config + 0x60);
    do {
        value = *entry;

        if ((value & 0xFF00) != 0xFF00) {
            if (kind == (s8)(value & 0xFF)) {
                break;
            }
        }
        index++;
        entry++;
    } while (index < 9);
    return index;
}

void camera_kind13_setup(u8 *object, u8 *config) {
    u8 *resource;
    Vec3f offset;
    s32 mode;
    u8 *target;

    resource = (u8 *)HOST(SKIES_CAMERA(object)->resource_108);
    if (resource != 0) {
        *(s16 *)(resource + 0x14) |= 0x8000;
    }

    if ((*(s16 *)(object + 2) & 4) == 0) {
        if ((*(s16 *)(config + 2) & 4) == 0) {
            *(float *)(object + 0x38) = 0.0f;
            *(float *)(object + 0x30) = 0.0f;
            *(float *)(object + 0x34) = 4.0f;
        }

        if (*(s16 *)(config + 2) & 0x100) {
            *(float *)(object + 0xCC) = *(float *)(config + 0x54);
        } else {
            *(float *)(object + 0xCC) = 15.0f;
        }

        if ((*(s16 *)(config + 2) & 0x1000) == 0) {
            *(s16 *)(object + 0xE6) = 4;
        } else {
            *(s16 *)(object + 0xE6) = camera_kind13_setup_find_kind(config);
        }
    }

    *(float *)(object + 0x24) =
        *(float *)(object + 0x0C) + *(float *)(object + 0x30);
    *(float *)(object + 0x28) =
        *(float *)(object + 0x10) + *(float *)(object + 0x34);
    *(float *)(object + 0x2C) =
        *(float *)(object + 0x14) + *(float *)(object + 0x38);

    *(s16 *)(object + 0x8) = (s8)(worldmap_camera_view_steps[*(s16 *)(object + 0xE6)] & 0xFF);
    camera_tracked_actor_pose(object + 0x0C, object + 0x40);

    *(s32 *)(object + 0x3C) = *(s32 *)(object + 0x44);
    *(s32 *)(object + 0x40) = ((const CameraKind13SetupStep *)&worldmap_view_angle_offsets)[*(s16 *)(object + 0x8)].first;
    *(s32 *)(object + 0x44) += ((const CameraKind13SetupStep *)&worldmap_view_angle_offsets)[*(s16 *)(object + 0x8)].second;

    *(s32 *)(object + 0x70) = *(s32 *)(object + 0x40);
    *(s32 *)(object + 0x74) = *(s32 *)(object + 0x44);
    *(s32 *)(object + 0x78) = *(s32 *)(object + 0x48);

    rotation_length_vector(&offset, object + 0x70, -*(float *)(object + 0xCC));
    target = object;
    mode = 7;

    *(float *)(object + 0x4C) = *(float *)(object + 0x0C) + offset.x;
    *(float *)(object + 0x50) = *(float *)(object + 0x10) + offset.y;
    *(float *)(object + 0x54) = *(float *)(object + 0x14) + offset.z;

    *(float *)(object + 0x64) = *(float *)(object + 0x4C);
    *(float *)(object + 0x68) = *(float *)(object + 0x50);
    *(float *)(object + 0x6C) = *(float *)(object + 0x54);

    if ((*(s16 *)(object + 2) & 1) != 0) {
        mode = 6;
    }
    camera_motion_state_init(target, mode, 6);
}

/* --- 0x800C5B58: take a map object's texture range --- */

/*
 * Departure from the decomp: the
 * actor (the task's 0x270-byte payload) keeps its retail layout, so its model (+0xE4)
 * and animation state (+0x1B0) slots hold guest addresses (guest.h), read through
 * HOST(); the decomp read them as 8-byte pointers. The range is map_object_texture_setup's
 * command-5 payload, in host order by words (model_data.c), so its retail halfwords
 * first (+0x00) and second (+0x02) sit at offset ^ 2: anim_texture.h.
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; see the development notes); Decision 0008 and Decision 0009 (actor
 * layout).
 *
 * Unless the actor has an animation state or the range is empty, prepares the model
 * (texcoord_clear_tree_flags) and records the range and its mode (2 for both ends, 0 for the first
 * only, 1 for the second only) at +0x204..+0x208, setting flag 8 at +0x188.
 */

void map_object_take_textures(AnimTextureActor *object, AnimTextureRange *record)
{
    if (object->animation_1B0 != 0) {
        return;
    }

    if (record->first_00 == 0 && record->second_02 == 0) {
        return;
    }

    texcoord_clear_tree_flags(HOST(object->model_0E4));

    if (record->first_00 != 0 && record->second_02 != 0) {
        object->range_mode_204 = 2;
    } else if (record->first_00 != 0) {
        object->range_mode_204 = 0;
    } else {
        object->range_mode_204 = 1;
    }

    object->range_first_206 = record->first_00;
    object->range_second_208 = record->second_02;
    object->flags_188 |= 8;
}
