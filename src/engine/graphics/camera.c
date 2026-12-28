/*
 * camera: the camera, from a request to the view the renderer draws with.
 *
 * Whoever wants the camera submits a request (camera_submit_request; camera_capture_target submits one
 * that holds the camera where it is): a CameraRequest says how the camera sits
 * about a target (distance, pitch, yaw, roll, an offset, a field of view), and the
 * request with the lowest id becomes current (camera_current_request, its input camera_active_request).
 * Each frame camera_dispatch_and_update runs the camera's mode: follow an eye and rotation given
 * to it, or place itself about the target by one of the placement functions
 * (camera_orbit_toward_reference towards the reference position, camera_orbit_with_rig_yaw with the rig's own yaw,
 * camera_place_ship_relative relative to the ship), ease the field of view (camera_ease_field_of_view), and write
 * the view record camera_view and the projection camera_projection. camera_start_transition starts
 * a transition from the current request and camera_reset_module resets the module.
 *
 * The functions before those are the camera's helpers: saving and restoring the
 * view, angles between points, and the billboard rotations camera_rotate_matrix_with_angles to
 * camera_face_matrix_all, which turn a matrix to face the camera on chosen axes (the rotation
 * modes of route objects, actor_draw.c).
 *
 * The matrix argument of the billboard rotations is an int in retail's callers and
 * a matrix pointer in the renderer; it is 0, the top of the matrix stack, wherever
 * it has been seen, and those three calls keep their cast.
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"
#include "facing_hooks.h"

typedef unsigned int u32;

typedef signed int s32;
typedef float f32;
typedef signed short s16;
typedef unsigned short u16;
typedef double f64;
typedef unsigned char u8;

typedef struct Rotation {
    u8 pad_00[0x0C];
    s32 x_0C;
    s32 y_10;
    s32 z_14;
} Rotation;

typedef struct TurnLimit {
    u8 pad_00[0x08];
    f32 limit_08;
} TurnLimit;

typedef struct RadiusLimit {
    f32 field_00;
    f32 radius;
} RadiusLimit;

typedef f32 Matrix4x4[4][4];

typedef struct Angles {
    s32 x;
    s32 y;
    s32 z;
} Angles;

typedef struct PlacementWork {
    Vec3f point;
    Angles angles;
    Vec3f reserved;
} PlacementWork;

/* The projection (camera_projection), handed to the renderer by view_set_projection_centre. */
typedef struct Projection {
    u8 pad_00[0x08];
    f32 center_x;
    f32 center_y;
    u8 pad_10[0x08];
    f32 scale_18;
    u8 pad_1C[0x0C];
    f32 width_28;
    f32 height;
} Projection;

/* A camera request: who asks (lower ids win) and how the camera sits about its target.
 * camera_active_request is the one in force, camera_default_request the default. */
typedef struct CameraRequest {
    s16 id_00;
    s16 type_02;
    f32 field_04;
    f32 field_08;
    f32 zoom_0C;
    s32 pitch_10;
    s32 yaw_14;
    s32 roll_18;
    Vec3f offset_1C;
    u32 roll_28;
    f32 fov_2C;
    s32 field_30;
    s32 field_34;
    f32 field_38;
    GuestPtr transition_3C;     /* a request to ease the field of view towards */
} CameraRequest;

typedef struct ShipSpan {
    Vec3f delta;
    Vec3f shift;
} ShipSpan;

/* The camera (live_camera). */
typedef struct CameraState {
    s32 mode_00;
    s32 id_04;
    GuestPtr eye_08;         /* Vec3 * */
    GuestPtr rotation_0C;    /* Angles * */
    Vec3f position_10;
    Angles angles_1C;
    u8 pad_28[0xC];
    u32 roll_34; /* z/roll angle offset added by camera_face_matrix_z/camera_face_matrix_all (medium) */
    f32 fov_38;
    f32 y_scale_3C;          /* a sideways offset along the view's up and right axes, */
    s32 y_angle_40;          /* each a size and the angle whose sine scales it (camera_offset_eye) */
    f32 x_scale_44;
    s32 x_angle_48;
    s32 steps_4C;            /* field-of-view ease: steps left (-1 off), then where it is and its target */
    f32 current_50;
    f32 target_54;
} CameraState;

/* The view (camera_view): where the eye is, how it is turned, and the field of view. */
typedef struct ViewRecord {
    Vec3f position;
    u8 matrix_0C[0xC];
    u16 flags_18;
    s16 angle_1A;
    u8 pad_1C[0x04];
} ViewRecord;

typedef struct CameraRequestData {
    s16 id;
    s16 type;
    u8 pad_04[0x24];
    s32 field_28;
    f32 value_2C;
    u8 pad_30[0x10];
} CameraRequestData;

typedef struct SavedView {
    u8 pad_00[0x20];
} SavedView;

typedef struct CurrentRequest {
    s32 id_00;
    s32 type_04;
    GuestPtr position_08;
    GuestPtr context_0C;
    f32 value_10;
} CurrentRequest;

typedef struct AngleWords {
    s32 field_00;
    s32 field_04;
    s32 field_08;
} AngleWords;

_Static_assert(__builtin_offsetof(CameraRequest, zoom_0C) == 0x0C, "the zoom is retail +0x0C");
_Static_assert(__builtin_offsetof(CameraRequest, fov_2C) == 0x2C, "the field of view is retail +0x2C");
_Static_assert(__builtin_offsetof(CameraRequest, transition_3C) == 0x3C, "the transition is retail +0x3C");
_Static_assert(sizeof(CameraRequest) == 0x40, "camera_active_request keeps its retail 0x40 bytes");
_Static_assert(__builtin_offsetof(CameraState, eye_08) == 0x08, "the eye is retail +0x08");
_Static_assert(__builtin_offsetof(CameraState, rotation_0C) == 0x0C, "the rotation is retail +0x0C");
_Static_assert(__builtin_offsetof(CameraState, position_10) == 0x10, "the position is retail +0x10");
_Static_assert(__builtin_offsetof(CameraState, angles_1C) == 0x1C, "the angles are retail +0x1C");
_Static_assert(__builtin_offsetof(CameraState, roll_34) == 0x34, "the roll is retail +0x34");
_Static_assert(__builtin_offsetof(CameraState, fov_38) == 0x38, "the field of view is retail +0x38");
_Static_assert(__builtin_offsetof(CameraState, steps_4C) == 0x4C, "the ease steps are retail +0x4C");
_Static_assert(sizeof(CameraState) == 0x58, "live_camera keeps its retail 0x58 bytes");
_Static_assert(__builtin_offsetof(CurrentRequest, position_08) == 0x08, "the request's position is retail +0x08");
_Static_assert(__builtin_offsetof(CurrentRequest, context_0C) == 0x0C, "the request's context is retail +0x0C");
_Static_assert(sizeof(CurrentRequest) == 0x14, "camera_current_request keeps its retail 0x14 bytes");

extern CameraRequestData camera_capture_template;
extern Projection camera_projection;
extern CameraRequest camera_active_request;
extern CameraRequest camera_default_request;
extern CurrentRequest camera_current_request;
extern CameraState live_camera;
extern Angles camera_request_zero_rotation;
extern Vec3f camera_request_zero_position;
extern ViewRecord camera_view;
extern unsigned char camera_saved_view[];
extern Vec3f camera_request_position;
extern s32 camera_captured_angles[3];
extern Vec3f camera_captured_position;
extern CameraRequest lbl_80316854;
extern AngleWords lbl_80316894;
extern Vec3f lbl_803168A0;
extern FieldActor *player_actor;
extern f32 camera_field_of_view;
extern s32 camera_update_result;
extern u32 render_matrix_depth;
extern void *matrix_stack_base;
extern void *matrix_stack_top;

extern s32 rotation_roll_of_vector(const Vec3f *source, const s32 rotation[3]);
extern s32 direction_roll_of_vector(const Vec3f *source, const Vec3f *direction);
extern void rotation_turn_fixed_vector(void *matrix, Angles *rotation);
extern void angle_pitch_and_yaw_of_vector(s32 *transform, const Vec3f *delta);
extern void words_copy_block(void* destination, const void* source, unsigned int length);
extern double fn_802629B0(double y, double x);
extern void render_camera_look_through(void *object);
extern void render_camera_set_defaults(void *output);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 math_fractional_part(f32 value);
extern f32 math_signed_sqrt(double value);
extern f32 render_math_angle_function(s32 angle);
extern void render_matrix_transform_point(Matrix4x4 matrix, const Vec3f *source, Vec3f *destination);
extern void render_matrix_transform_direction(Matrix4x4 matrix, const Vec3f *source, Vec3f *destination);
extern void render_matrix_rotate_zyx(Matrix4x4 matrix, s32 x, s32 y, s32 z);
extern void render_matrix_rotate_yxz(void *first, int second, int third, int fourth);
extern f32 vector_length(const Vec3f *vector);
extern void render_matrix_translate(Matrix4x4 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(Matrix4x4 matrix);
extern f32 vector_normalise(Vec3f *vector);
extern void motion_sample_vectors_and_angles(Vec3f *eye, Angles *rotation, f32 fov);
extern void view_set_projection_centre(Projection *camera);
extern void* memcpy(void* destination, const void* source, unsigned int size);

void camera_reset_view_from_eye(void *object);
void camera_restore_view(void);
void camera_save_view(void);
s32 camera_negated_turn_angle(const s32 rotation[3], const Vec3f *source);
s32 camera_negated_angle_between(const Vec3f *direction, const Vec3f *source);
s32 camera_rotation_from_basis(s32 *transform, const Vec3f *position, const Vec3f *basis, const Vec3f *output);
void camera_rotate_matrix_with_angles(void *first, int second, int third, int fourth);
void camera_face_matrix_z(void *first, int second, int third, int fourth);
void camera_face_matrix_y(void *first, int second, int third, int fourth);
void camera_face_matrix_x(void *first, int second, int third, int fourth);
void camera_face_matrix_all(void *first, int second, int third, int fourth);
void camera_set_default_projection(void);
int camera_yaw_between_points(Vec3f *first, Vec3f *second);
int camera_pitch_between_points(Vec3f *first, Vec3f *second);
s32 camera_turn_rotation_limited(Rotation *out, Rotation *current, Rotation *target, TurnLimit *camera);
s32 camera_keep_within_radius(Vec3f *out, Vec3f *point, Vec3f *position, RadiusLimit *state);
void camera_keep_outside_radius(Vec3f *out, Vec3f *position, f32 radius);
u32 camera_orbit_toward_reference(Vec3f *position, Vec3f *target, Angles *rotation, CameraRequest *camera);
u32 camera_orbit_with_rig_yaw(Vec3f *position, Vec3f *target, Angles *rotation, CameraRequest *camera);
s32 camera_place_ship_relative(Vec3f *position, Vec3f *target, Angles *rotation, CameraRequest *camera);
void camera_offset_eye(Vec3f *output, const CameraState *state, const Angles *rotation);
void camera_ease_field_of_view(s32 count, f32 value);
u32 camera_dispatch_and_update(void);
void camera_start_transition(void);
s32 camera_submit_request(Vec3f* position, void* context, const CameraRequest* input);
void camera_capture_target(void);
void camera_reset_module(void);

/* --- 0x8022B960: reset the matrix stack and set the view from an eye --- */

/*
 * Departure from the decomp: the matrix stack's base matrix_stack_base and top matrix_stack_top are host
 * pointers (render_matrix_stack_setup sets both; about 40 units read the top as a matrix pointer),
 * so the base is copied to the top whole, where the decomp's u32 copy kept only the
 * low half of the pointer and the top's high half.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Copies the stack base to the top, stores 1 to render_matrix_depth, loads the top matrix
 * (render_matrix_set_identity(0)) and updates the view from the object (render_camera_look_through).
 */

void camera_reset_view_from_eye(void *object) {
    matrix_stack_top = matrix_stack_base;
    render_matrix_depth = 1;
    render_matrix_set_identity(0);
    render_camera_look_through(object);
}

/* --- 0x8022B9A8: restore the view record from its saved copy --- */

/* Restore the 0x20-byte view record camera_view from its saved copy. */
void camera_restore_view(void) {
    words_copy_block(((unsigned char *)&camera_view), camera_saved_view, 0x20);
}

/* --- 0x8022B9DC: save the view record --- */

/* Save the 0x20-byte view record camera_view into camera_saved_view. */
void camera_save_view(void) {
    words_copy_block(camera_saved_view, ((unsigned char *)&camera_view), 0x20);
}

/* --- 0x8022BA10: the angle a rotation turns a vector by, negated --- */

s32 camera_negated_turn_angle(const s32 rotation[3], const Vec3f *source) {
    s32 result = rotation_roll_of_vector(source, rotation);

    if (0 <= result) {
        return (-result) & 0xFFFF;
    }
    return 0;
}

/* --- 0x8022BA58: the angle between two vectors, negated --- */

s32 camera_negated_angle_between(const Vec3f *direction, const Vec3f *source) {
    s32 result = direction_roll_of_vector(source, direction);

    if (0 <= result) {
        return (-result) & 0xFFFF;
    }
    return 0;
}

/* --- 0x8022BAA0: the rotation and angle from a basis to a position --- */

s32 camera_rotation_from_basis(s32 *transform, const Vec3f *position,
                const Vec3f *basis, const Vec3f *output) {
    Vec3f delta;
    s32 result;

    delta.x = position->x - basis->x;
    delta.y = position->y - basis->y;
    delta.z = position->z - basis->z;
    angle_pitch_and_yaw_of_vector(transform, &delta);

    if (transform[0] < 0) {
        transform[0] = 0;
    }
    if (transform[1] < 0) {
        transform[1] = 0;
    }

    result = direction_roll_of_vector(output, &delta);
    return (0 <= result) ? ((-result) & 0xFFFF) : 0;
}

/* --- 0x8022BB5C: rotate a matrix by angles plus the camera x and y angles --- */

/* skies: the matrix is the pointer it is, through this and the rotations it calls; the decomp's s32 loses
 * the address's upper half on a 64-bit host (porting rules, "ABI and data assumptions to preserve now";
 * decision 0008). A ship battle's shot effects pass a real one (ship_owner_apply_transform_and_action). */
void camera_rotate_matrix_with_angles(void *first, int second, int third, int fourth) {
    second = live_camera.angles_1C.x + second;
    third = live_camera.angles_1C.y + third;
    render_matrix_rotate_yxz(first, second, third, fourth);
    if (skies_facing_on) { /* photo mode */
        skies_facing_turned(SKIES_FACING_CAMERA, first != 0 ? first : matrix_stack_top);
    }
}

/* --- 0x8022BB94: rotate a matrix about z facing the camera --- */

/* Z-axis billboard: add the camera z angle (+0x34) to the z rotation, then
 * rotate the matrix with render_matrix_rotate_zyx(matrix, x, y, z). */
void camera_face_matrix_z(void *first, int second, int third, int fourth) {
    fourth = (int)live_camera.roll_34 + fourth;
    render_matrix_rotate_zyx(first, second, third, fourth);
}

/* --- 0x8022BBC4: rotate a matrix about y facing the camera --- */

/* Y-axis billboard: add the camera y angle (+0x20) to the y rotation, then
 * rotate the matrix with render_matrix_rotate_zyx(matrix, x, y, z). */
void camera_face_matrix_y(void *first, int second, int third, int fourth) {
    third = live_camera.angles_1C.y + third;
    render_matrix_rotate_zyx(first, second, third, fourth);
    if (skies_facing_on) { /* photo mode */
        skies_facing_turned(SKIES_FACING_UPRIGHT, first != 0 ? first : matrix_stack_top);
    }
}

/* --- 0x8022BBF4: rotate a matrix about x facing the camera --- */

/* X-axis billboard: add the camera x angle (+0x1C) to the x rotation, then
 * rotate the matrix with render_matrix_rotate_zyx(matrix, x, y, z). */
void camera_face_matrix_x(void *first, int second, int third, int fourth) {
    second = live_camera.angles_1C.x + second;
    render_matrix_rotate_zyx(first, second, third, fourth);
}

/* --- 0x8022BC24: rotate a matrix facing the camera on every axis --- */

void camera_face_matrix_all(void *first, int second, int third, int fourth) {
    second = live_camera.angles_1C.x + second;
    third = live_camera.angles_1C.y + third;
    fourth = (int)live_camera.roll_34 + fourth;
    render_matrix_rotate_yxz(first, second, third, fourth);
    if (skies_facing_on) { /* photo mode */
        skies_facing_turned(SKIES_FACING_CAMERA, first != 0 ? first : matrix_stack_top);
    }
}

/* --- 0x8022BC64: set the default projection and field of view --- */

void camera_set_default_projection(void) {
    f32 angle;
    f32 scaled;
    s32 quantized;

    camera_projection.scale_18 = 500.0f;
    camera_projection.width_28 = 640.0f;
    camera_projection.height = 480.0f;
    camera_projection.center_x = 320.0f;
    camera_projection.center_y = 240.0f;

    angle = (f32)fn_802629B0(320.0, 500.0);
    scaled = 10430.381f * angle;
    quantized = (u16)((s32)scaled * 2);
    camera_field_of_view = 0.005493164f * quantized;

    view_set_projection_centre(&camera_projection);
    camera_view.angle_1A = (s16)(182.04445f * camera_field_of_view);
}

/* --- 0x8022BD30: the yaw from one point to another --- */

int camera_yaw_between_points(Vec3f *first, Vec3f *second) {
    return (int)(10430.381f *
                 (float)fn_802629B0(first->z - second->z,
                                    first->x - second->x));
}

/* --- 0x8022BD80: the pitch from one point to another --- */

int camera_pitch_between_points(Vec3f *first, Vec3f *second) {
    return (int)(10430.381f *
                 (float)fn_802629B0(first->y - second->y,
                                    first->z - second->z));
}

/* --- 0x8022BDD0: turn a rotation towards another, each axis by at most a limit --- */

#define WRAP_DEGREES(degrees) \
    if ((degrees) >= 360.0f || (degrees) <= -360.0f) { \
        (degrees) = (f32)((s32)(degrees) % 360) + math_fractional_part(degrees); \
    }

s32 camera_turn_rotation_limited(Rotation *out, Rotation *current, Rotation *target, TurnLimit *camera)
{
    f32 wbx;
    f32 wax;
    f32 way;
    f32 wby;
    f32 waz;
    f32 wbz;
    f32 bx;
    f32 by;
    f32 bz;
    f32 ax;
    f32 ay;
    f32 az;
    f32 limit;
    s32 result;

    ax = 0.005493164f * (f32)(s32)(u16)current->x_0C;
    ay = 0.005493164f * (f32)(s32)(u16)current->y_10;
    az = 0.005493164f * (f32)(s32)(u16)current->z_14;
    bx = 0.005493164f * (f32)(s32)(u16)target->x_0C;
    by = 0.005493164f * (f32)(s32)(u16)target->y_10;
    bz = 0.005493164f * (f32)(s32)(u16)target->z_14;
    result = 1;

    /* The wrapped copies double as the per-axis deltas below (x in wbx, y in wax,
     * z in wbz), which is how retail keeps them in the same registers. */
    wbx = bx;
    wax = ax;
    WRAP_DEGREES(wax);
    WRAP_DEGREES(wbx);
    wby = by;
    way = ay;
    wbx = wax - wbx;
    WRAP_DEGREES(way);
    WRAP_DEGREES(wby);
    wbz = bz;
    waz = az;
    wax = way - wby;
    WRAP_DEGREES(waz);
    WRAP_DEGREES(wbz);
    wbz = waz - wbz;

    limit = camera->limit_08;
    if ((f32)__fabs(wbx) > limit) {
        if (wbx > 0.0f) {
            ax = bx + limit;
        } else {
            ax = bx - limit;
        }
        result = 0;
    }
    limit = camera->limit_08;
    if ((f32)__fabs(wax) > limit) {
        if (wax > 0.0f) {
            ay = by + limit;
        } else {
            ay = by - limit;
        }
        result = 0;
    }
    limit = camera->limit_08;
    if ((f32)__fabs(wbz) > limit) {
        if (wbz > 0.0f) {
            az = bz + limit;
        } else {
            az = bz - limit;
        }
        result = 0;
    }

    out->x_0C = (s32)(182.04445f * ax);
    out->y_10 = (s32)(182.04445f * ay);
    out->z_14 = (s32)(182.04445f * az);
    return result;
}

/* --- 0x8022C364: keep a point within a radius of a position --- */

s32 camera_keep_within_radius(Vec3f *out, Vec3f *point, Vec3f *position,
                RadiusLimit *state) {
    Vec3f delta;
    s32 result = 0;

    delta.x = point->x - position->x;
    delta.y = point->y - position->y;
    delta.z = point->z - position->z;

    if (vector_length(&delta) > state->radius) {
        vector_normalise(&delta);
        out->x = delta.x * state->radius;
        out->y = delta.y * state->radius;
        out->z = delta.z * state->radius;
        out->x = position->x + out->x;
        out->y = position->y + out->y;
        out->z = position->z + out->z;
    } else {
        out->x = point->x;
        out->y = point->y;
        out->z = point->z;
        result = 1;
    }

    return result;
}

/* --- 0x8022C46C: keep a point at least a radius from a position, level --- */

void camera_keep_outside_radius(Vec3f *out, Vec3f *position, f32 radius) {
    Vec3f delta;
    f32 y;

    delta.x = out->x - position->x;
    delta.y = out->y - position->y;
    delta.z = out->z - position->z;
    y = delta.y;
    delta.y = 0.0f;

    if (vector_length(&delta) < radius) {
        vector_normalise(&delta);
        out->x = delta.x * radius;
        out->y = delta.y * radius;
        out->z = delta.z * radius;
        out->y = y;
        out->x += position->x;
        out->y += position->y;
        out->z += position->z;
    }
}

/* --- 0x8022C56C: orbit camera placement toward the reference position --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the camera input it is passed is camera_active_request (camera_dispatch_and_update), 0x40 bytes of .bss that
 * keep the retail layout: camera_submit_request and camera_capture_target fill it with a 0x40-byte memcpy
 * from the caller's input block or the retail table camera_capture_template, camera_start_transition copies the
 * template camera_default_request into it as sixteen words, and camera_reset_module zeroes +0x3C of that
 * template as an s32. Its +0x3C word is the pending field-of-view transition: retail reads it as the
 * address of another camera input in the same layout (zoom +0x0C, field of view +0x2C)
 * and clears it after use. The decomp declares it a pointer, which on the host is 8
 * bytes at +0x40, past the end of the block: the test, both reads and the clearing
 * store would miss the slot retail uses. It is a guest address here (guest.h), read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Builds the orbit eye from the rig (zoom, pitch minus the requested x rotation, the yaw
 * toward the reference position live_camera+0x10, roll plus the requested z rotation,
 * translated by the rig offset), runs the two clip/collision passes (camera_keep_within_radius,
 * camera_turn_rotation_limited) and returns their combined flags, then refreshes the projection scale
 * from the pending transition, or when the field of view changed.
 */

/* Matching-only layout: retail keeps the eye point and the rotation angles in one
 * address-taken block of 0x24 bytes (stack +0x2C..+0x50) whose last twelve bytes are
 * never accessed; the reserved member reproduces that size and keeps the angle
 * stores in memory and ordered against the pointer loads, as retail does. */

u32 camera_orbit_toward_reference(Vec3f *position, Vec3f *target, Angles *rotation, CameraRequest *camera)
{
    Matrix4x4 matrix;
    PlacementWork work;
    Vec3f offset;
    Vec3f transformed;
    Vec3f delta;
    u32 result;
    Vec3f *reference;
    f32 dz;
    f32 dy;
    f32 dx;
    f32 near;
    f32 zoom;
    f32 far;
    f32 fov;
    f32 length;
    s32 angle;

    reference = &live_camera.position_10;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = camera->zoom_0C;
    render_matrix_set_identity(matrix);
    work.angles.x = camera->pitch_10 - rotation->x;
    work.angles.y = (s32)(10430.381f * (f32)fn_802629B0(target->z - live_camera.position_10.z, target->x - live_camera.position_10.x));
    work.angles.z = rotation->z + camera->roll_18;
    render_matrix_translate(matrix, camera->offset_1C.x, camera->offset_1C.y, camera->offset_1C.z);
    render_matrix_rotate_zyx(matrix, work.angles.x, work.angles.y, work.angles.z);
    render_matrix_transform_point(matrix, &offset, &transformed);
    work.point.x = target->x + transformed.x;
    work.point.y = target->y + transformed.y;
    work.point.z = target->z + transformed.z;
    result = camera_keep_within_radius(position, &work.point, reference, camera);

    dx = (target->x + camera->offset_1C.x) - position->x;
    dy = (target->y + camera->offset_1C.y) - position->y;
    dz = (target->z + camera->offset_1C.z) - position->z;
    length = math_signed_sqrt(dx * dx + dz * dz);
    work.angles.x = 0x4000 - (s32)(10430.381f * (f32)fn_802629B0(length, dy));
    work.angles.y = -0x4000 - (s32)(10430.381f * (f32)fn_802629B0(dz, dx));
    work.angles.z = 0;
    result &= camera_turn_rotation_limited(position, &work.point, position, camera);

    if (camera->transition_3C != 0) {
        work.point.x = target->x + camera->offset_1C.x;
        work.point.y = target->y + camera->offset_1C.y;
        work.point.z = target->z + camera->offset_1C.z;
        near = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)(182.04445f * (camera->fov_2C * 0.5f)));
        far = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)(182.04445f * (((CameraRequest *)HOST(camera->transition_3C))->fov_2C * 0.5f))) - near;
        zoom = ((CameraRequest *)HOST(camera->transition_3C))->zoom_0C - camera->zoom_0C;
        delta.x = position->x - work.point.x;
        delta.y = position->y - work.point.y;
        delta.z = position->z - work.point.z;
        camera_projection.scale_18 = far * ((vector_length(&delta) - camera->zoom_0C) / zoom) + near;
        angle = (s32)(10430.381f * (f32)fn_802629B0(camera_projection.width_28 * 0.5f, camera_projection.scale_18));
        camera_field_of_view = 0.005493164f * (f32)(s32)(u16)(angle << 1);
        view_set_projection_centre(&camera_projection);
        camera_view.angle_1A = (s16)(s32)(182.04445f * camera_field_of_view);
        camera->transition_3C = 0;
    } else {
        fov = camera->fov_2C;
        if (fov != camera_field_of_view) {
            camera_field_of_view = fov;
            if (fov <= 0.0f) {
                fov = 1.0f;
            } else if (fov >= 90.0f) {
                fov = 89.9f;
            }
            camera_projection.scale_18 = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)(182.04445f * (fov * 0.5f)));
            view_set_projection_centre(&camera_projection);
            camera_view.angle_1A = (s16)(s32)(182.04445f * fov);
        }
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8022C9D4: orbit camera placement with the rig's own yaw --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the camera input it is passed is camera_active_request (camera_dispatch_and_update), 0x40 bytes of .bss that
 * keep the retail layout: camera_submit_request and camera_capture_target fill it with a 0x40-byte memcpy
 * from the caller's input block or the retail table camera_capture_template, camera_start_transition copies the
 * template camera_default_request into it as sixteen words, and camera_reset_module zeroes +0x3C of that
 * template as an s32. Its +0x3C word is the pending field-of-view transition: retail reads it as the
 * address of another camera input in the same layout (zoom +0x0C, field of view +0x2C)
 * and clears it after use. The decomp declares it a pointer, which on the host is 8
 * bytes at +0x40, past the end of the block: the test, both reads and the clearing
 * store would miss the slot retail uses. It is a guest address here (guest.h), read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * The twin of camera_orbit_toward_reference for rigs that carry their own yaw: the orbit matrix uses the
 * requested y rotation plus the rig's yaw (+0x14); the eye point, the two clip/collision
 * passes and the field-of-view refresh or transition are the same.
 */

/* Matching-only layout: retail keeps the eye point and the rotation angles in one
 * address-taken block of 0x24 bytes (stack +0x2C..+0x50) whose last twelve bytes are
 * never accessed; the reserved member reproduces that size and keeps the angle
 * stores in memory and ordered against the pointer loads, as retail does. */

u32 camera_orbit_with_rig_yaw(Vec3f *position, Vec3f *target, Angles *rotation, CameraRequest *camera)
{
    Matrix4x4 matrix;
    PlacementWork work;
    Vec3f offset;
    Vec3f transformed;
    Vec3f delta;
    u32 result;
    Vec3f *reference;
    f32 dz;
    f32 dy;
    f32 dx;
    f32 near;
    f32 zoom;
    f32 far;
    f32 fov;
    f32 length;
    s32 angle;

    reference = &live_camera.position_10;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = camera->zoom_0C;
    render_matrix_set_identity(matrix);
    work.angles.x = camera->pitch_10 - rotation->x;
    work.angles.y = rotation->y + camera->yaw_14;
    work.angles.z = rotation->z + camera->roll_18;
    render_matrix_translate(matrix, camera->offset_1C.x, camera->offset_1C.y, camera->offset_1C.z);
    render_matrix_rotate_zyx(matrix, work.angles.x, work.angles.y, work.angles.z);
    render_matrix_transform_point(matrix, &offset, &transformed);
    work.point.x = target->x + transformed.x;
    work.point.y = target->y + transformed.y;
    work.point.z = target->z + transformed.z;
    result = camera_keep_within_radius(position, &work.point, reference, camera);

    dx = (target->x + camera->offset_1C.x) - position->x;
    dy = (target->y + camera->offset_1C.y) - position->y;
    dz = (target->z + camera->offset_1C.z) - position->z;
    length = math_signed_sqrt(dx * dx + dz * dz);
    work.angles.x = 0x4000 - (s32)(10430.381f * (f32)fn_802629B0(length, dy));
    work.angles.y = -0x4000 - (s32)(10430.381f * (f32)fn_802629B0(dz, dx));
    work.angles.z = 0;
    result &= camera_turn_rotation_limited(position, &work.point, position, camera);

    if (camera->transition_3C != 0) {
        work.point.x = target->x + camera->offset_1C.x;
        work.point.y = target->y + camera->offset_1C.y;
        work.point.z = target->z + camera->offset_1C.z;
        near = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)(182.04445f * (camera->fov_2C * 0.5f)));
        far = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)(182.04445f * (((CameraRequest *)HOST(camera->transition_3C))->fov_2C * 0.5f))) - near;
        zoom = ((CameraRequest *)HOST(camera->transition_3C))->zoom_0C - camera->zoom_0C;
        delta.x = position->x - work.point.x;
        delta.y = position->y - work.point.y;
        delta.z = position->z - work.point.z;
        camera_projection.scale_18 = far * ((vector_length(&delta) - camera->zoom_0C) / zoom) + near;
        angle = (s32)(10430.381f * (f32)fn_802629B0(camera_projection.width_28 * 0.5f, camera_projection.scale_18));
        camera_field_of_view = 0.005493164f * (f32)(s32)(u16)(angle << 1);
        view_set_projection_centre(&camera_projection);
        camera_view.angle_1A = (s16)(s32)(182.04445f * camera_field_of_view);
        camera->transition_3C = 0;
    } else {
        fov = camera->fov_2C;
        if (fov != camera_field_of_view) {
            camera_field_of_view = fov;
            if (fov <= 0.0f) {
                fov = 1.0f;
            } else if (fov >= 90.0f) {
                fov = 89.9f;
            }
            camera_projection.scale_18 = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)(182.04445f * (fov * 0.5f)));
            view_set_projection_centre(&camera_projection);
            camera_view.angle_1A = (s16)(s32)(182.04445f * fov);
        }
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8022CE28: ship-relative camera placement --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the camera input it is passed is camera_active_request (camera_dispatch_and_update), 0x40 bytes of .bss that
 * keep the retail layout: camera_submit_request and camera_capture_target fill it with a 0x40-byte memcpy
 * from the caller's input block or the retail table camera_capture_template, camera_start_transition copies the
 * template camera_default_request into it as sixteen words, and camera_reset_module zeroes +0x3C of that
 * template as an s32. Its +0x3C word is the pending field-of-view transition: retail reads it as the
 * address of another camera input in the same layout (zoom +0x0C, field of view +0x2C)
 * and clears it after use. The decomp declares it a pointer, which on the host is 8
 * bytes at +0x40, past the end of the block: the test, both reads and the clearing
 * store would miss the slot retail uses. It is a guest address here (guest.h), read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Places the eye at the reference position live_camera+0x10 shifted by the ship's
 * position minus its target (player_actor), runs the collision pass camera_turn_rotation_limited, then
 * applies the pending field-of-view transition, or refreshes the projection scale when
 * the field of view changed, and returns 1.
 */

/* Matching-only layout (as in camera_orbit_toward_reference): retail keeps the eye point and the rotation
 * angles in one address-taken block of 0x24 bytes (stack +0x20..+0x44) whose last twelve
 * bytes are never accessed; the reserved member reproduces that size and keeps the angle
 * stores in memory and ordered against the pointer loads, as retail does. */

/* Matching-only layout: the ship offset is stored beside the delta vector whose address is
 * passed to vector_length (stack +0x8..+0x20); retail writes the offset there and never reads
 * it back. */

s32 camera_place_ship_relative(Vec3f *position, Vec3f *target, Angles *rotation, CameraRequest *camera)
{
    PlacementWork work;
    ShipSpan span;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 dz;
    f32 dy;
    f32 dx;
    f32 near;
    f32 zoom;
    f32 far;
    f32 fov;
    f32 length;
    s32 angle;

    sx = player_actor->position.x - player_actor->target.x;
    sy = player_actor->position.y - player_actor->target.y;
    sz = player_actor->position.z - player_actor->target.z;
    span.shift.x = sx;
    position->x = live_camera.position_10.x + sx;
    span.shift.y = sy;
    span.shift.z = sz;
    position->y = live_camera.position_10.y + sy;
    position->z = live_camera.position_10.z + sz;

    dx = (target->x + camera->offset_1C.x) - position->x;
    dy = (target->y + camera->offset_1C.y) - position->y;
    dz = (target->z + camera->offset_1C.z) - position->z;
    length = math_signed_sqrt(dx * dx + dz * dz);
    work.angles.x = 0x4000 - (s32)(10430.381f * (f32)fn_802629B0(length, dy));
    work.angles.y = -0x4000 - (s32)(10430.381f * (f32)fn_802629B0(dz, dx));
    work.angles.z = 0;
    camera_turn_rotation_limited(position, &work.point, position, camera);

    if (camera->transition_3C != 0) {
        work.point.x = target->x + camera->offset_1C.x;
        work.point.y = target->y + camera->offset_1C.y;
        work.point.z = target->z + camera->offset_1C.z;
        near = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)(182.04445f * (camera->fov_2C * 0.5f)));
        far = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)(182.04445f * (((CameraRequest *)HOST(camera->transition_3C))->fov_2C * 0.5f))) - near;
        zoom = ((CameraRequest *)HOST(camera->transition_3C))->zoom_0C - camera->zoom_0C;
        span.delta.x = position->x - work.point.x;
        span.delta.y = position->y - work.point.y;
        span.delta.z = position->z - work.point.z;
        camera_projection.scale_18 = far * ((vector_length(&span.delta) - camera->zoom_0C) / zoom) + near;
        angle = (s32)(10430.381f * (f32)fn_802629B0(camera_projection.width_28 * 0.5f, camera_projection.scale_18));
        camera_field_of_view = 0.005493164f * (f32)(s32)(u16)(angle << 1);
        view_set_projection_centre(&camera_projection);
        camera_view.angle_1A = (s16)(s32)(182.04445f * camera_field_of_view);
        camera->transition_3C = 0;
    } else {
        fov = camera->fov_2C;
        if (fov != camera_field_of_view) {
            camera_field_of_view = fov;
            if (fov <= 0.0f) {
                fov = 1.0f;
            } else if (fov >= 90.0f) {
                fov = 89.9f;
            }
            camera_projection.scale_18 = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)(182.04445f * (fov * 0.5f)));
            view_set_projection_centre(&camera_projection);
            camera_view.angle_1A = (s16)(s32)(182.04445f * fov);
        }
    }
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8022D1F8: offset the eye along the view's up and right axes --- */

#pragma STDC FP_CONTRACT ON /* skies: on */
void camera_offset_eye(Vec3f *output, const CameraState *state,
                const Angles *rotation) {
    Matrix4x4 matrix;
    Vec3f source;
    Vec3f transformed;
    f32 scale;

    if (0.0f != state->y_scale_3C ||
        0.0f != state->x_scale_44) {
        render_matrix_set_identity(matrix);
        render_matrix_rotate_zyx(matrix, rotation->x, rotation->y, rotation->z);

        source.z = 0.0f;
        if (0.0f != state->y_scale_3C) {
            source.x = 0.0f;
            source.y = 1.0f;
            render_matrix_transform_direction(matrix, &source, &transformed);
            scale = state->y_scale_3C * angle_cosine_16bit(state->y_angle_40);
            output->x += transformed.x * scale;
            output->y += transformed.y * scale;
            output->z += transformed.z * scale;
        }

        if (0.0f != state->x_scale_44) {
            source.x = 1.0f;
            source.y = 0.0f;
            render_matrix_transform_direction(matrix, &source, &transformed);
            scale = state->x_scale_44 * angle_cosine_16bit(state->x_angle_48);
            output->x += transformed.x * scale;
            output->y += transformed.y * scale;
            output->z += transformed.z * scale;
        }
    }
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8022D34C: ease the field of view to a value over a count of frames --- */

/* Start a field-of-view ease from the current FOV to value over count
 * frames (consumed by camera_dispatch_and_update); count <= 0 cancels any ease. */
void camera_ease_field_of_view(s32 count, f32 value) {
    if (count > 0) {
        f32 field_50 = camera_field_of_view;
        CameraState *state = &live_camera;

        state->steps_4C = count;
        state->current_50 = field_50;
        state->target_54 = value;
    } else {
        live_camera.steps_4C = -1; /* stop easing */
    }
}

/* --- 0x8022D384: camera mode dispatcher and view update --- */

#define APPLY_FOV(value)                                                                   \
    fov = (value);                                                                         \
    if (fov != camera_field_of_view) {                                                             \
        camera_field_of_view = fov;                                                                \
        if (fov <= 0.0f) {                                                         \
            fov = 1.0f;                                                            \
        } else if (fov >= 90.0f) {                                                  \
            fov = 89.9f;                                                            \
        }                                                                                  \
        camera_projection.scale_18 = camera_projection.width_28 * 0.5f /                     \
                                render_math_angle_function((s32)(182.04445f * (fov * 0.5f)));   \
        view_set_projection_centre(&camera_projection);                                                        \
        camera_view.angle_1A = (s16)(s32)(182.04445f * fov);                            \
    }

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the camera live_camera keeps its retail 0x58-byte layout (config/data_layouts.json),
 * because about 40 units read its position (+0x10), angles (+0x1C), roll (+0x34),
 * field of view (+0x38) and ease (+0x4C..+0x54) at retail offsets, camera_offset_eye among
 * them through the pointer this unit passes. Its eye (+0x08) and rotation (+0x0C)
 * words are guest addresses (guest.h): camera_start_transition copies them from the current
 * request camera_current_request, whose callers store the field camera state field_camera_state, the
 * defaults camera_request_zero_position/camera_request_zero_rotation or the camera module's statics there, all
 * retail data, or a MEM1 camera block (ship_scripted_camera). The decomp declares them
 * pointers, which on the host would move every later field.
 * The matrix stack's base matrix_stack_base and top matrix_stack_top are host pointers
 * (render_matrix_stack_setup), so the base is copied to the top whole, not as a u32.
 * The SDK's atan2 is declared with the double parameters the bridge defines
 * (decision 0013).
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Dispatches on the camera mode: 0 sets the view matrix from the eye, 1 looks from
 * the eye along the rotation, 2 copies the rotation and eye, 3 aims from the stored
 * position at the eye plus the configured offset, 4..8 and 10 place the camera with
 * camera_orbit_with_rig_yaw, camera_orbit_toward_reference or camera_place_ship_relative. From mode 2 on it eases the field of view,
 * applies the shake offset (camera_offset_eye), builds the view matrix and loads it. It
 * returns the placement result, 1 by default.
 */

/* Matching-only layout (as in camera_orbit_toward_reference): the callee writes the eye point and the
 * rotation angles into one address-taken block of 0x24 bytes. */

u32 camera_dispatch_and_update(void) {
    PlacementWork work;
    Angles angles;
    CameraState *camera;
    Vec3f *eye;
    u32 result;
    f32 fov;
    f32 x;
    f32 y;
    f32 z;

    camera = &live_camera;
    result = 1;
    switch (camera->mode_00) {
    case 0:
        matrix_stack_top = matrix_stack_base;
        eye = (Vec3f *)HOST(camera->eye_08);
        render_matrix_depth = 1;
        render_matrix_set_identity(0);
        render_camera_look_through(eye);
        break;
    case 1:
        motion_sample_vectors_and_angles(((Vec3f *)HOST(camera->eye_08)), ((Angles *)HOST(camera->rotation_0C)), camera->fov_38);
        break;
    case 2:
        live_camera.angles_1C.x = ((Angles *)HOST(camera->rotation_0C))->x;
        angles.x = live_camera.angles_1C.x;
        live_camera.angles_1C.y = ((Angles *)HOST(camera->rotation_0C))->y;
        angles.y = live_camera.angles_1C.y;
        live_camera.angles_1C.z = ((Angles *)HOST(camera->rotation_0C))->z;
        angles.z = live_camera.angles_1C.z;
        live_camera.position_10.x = ((Vec3f *)HOST(camera->eye_08))->x;
        x = live_camera.position_10.x;
        live_camera.position_10.y = ((Vec3f *)HOST(camera->eye_08))->y;
        y = live_camera.position_10.y;
        live_camera.position_10.z = ((Vec3f *)HOST(camera->eye_08))->z;
        z = live_camera.position_10.z;
        APPLY_FOV(camera_active_request.fov_2C);
        break;
    case 3:
        x = (((Vec3f *)HOST(camera->eye_08))->x + camera_active_request.offset_1C.x) - camera->position_10.x;
        y = (((Vec3f *)HOST(camera->eye_08))->y + camera_active_request.offset_1C.y) - camera->position_10.y;
        z = (((Vec3f *)HOST(camera->eye_08))->z + camera_active_request.offset_1C.z) - camera->position_10.z;
        work.angles.x = 0x4000 - (s32)(10430.381f * (f32)fn_802629B0(math_signed_sqrt(x * x + z * z), y));
        work.angles.y = -0x4000 - (s32)(10430.381f * (f32)fn_802629B0(z, x));
        work.angles.z = 0;
        x = camera->position_10.x;
        y = camera->position_10.y;
        z = camera->position_10.z;
        live_camera.angles_1C.x = work.angles.x;
        angles.x = live_camera.angles_1C.x;
        live_camera.angles_1C.y = work.angles.y;
        angles.y = live_camera.angles_1C.y;
        live_camera.angles_1C.z = work.angles.z;
        angles.z = live_camera.angles_1C.z;
        result = 1;
        break;
    case 4:
    case 5:
    case 6:
        result = camera_orbit_with_rig_yaw(&work.point, ((Vec3f *)HOST(live_camera.eye_08)), ((Angles *)HOST(live_camera.rotation_0C)), &camera_active_request);
        live_camera.angles_1C.x = work.angles.x;
        angles.x = live_camera.angles_1C.x;
        live_camera.angles_1C.y = work.angles.y;
        angles.y = live_camera.angles_1C.y;
        live_camera.angles_1C.z = work.angles.z;
        angles.z = live_camera.angles_1C.z;
        live_camera.position_10.x = work.point.x;
        x = live_camera.position_10.x;
        live_camera.position_10.y = work.point.y;
        y = live_camera.position_10.y;
        live_camera.position_10.z = work.point.z;
        z = live_camera.position_10.z;
        break;
    case 7:
        result = camera_orbit_with_rig_yaw(&work.point, ((Vec3f *)HOST(camera->eye_08)), ((Angles *)HOST(camera->rotation_0C)), &camera_active_request);
        camera_keep_outside_radius(&work.point, ((Vec3f *)HOST(camera->eye_08)), camera_active_request.zoom_0C);
        live_camera.angles_1C.x = work.angles.x;
        angles.x = live_camera.angles_1C.x;
        live_camera.angles_1C.y = work.angles.y;
        angles.y = live_camera.angles_1C.y;
        live_camera.angles_1C.z = work.angles.z;
        angles.z = live_camera.angles_1C.z;
        live_camera.position_10.x = work.point.x;
        x = live_camera.position_10.x;
        live_camera.position_10.y = work.point.y;
        y = live_camera.position_10.y;
        live_camera.position_10.z = work.point.z;
        z = live_camera.position_10.z;
        break;
    case 8:
        result = camera_orbit_toward_reference(&work.point, ((Vec3f *)HOST(camera->eye_08)), ((Angles *)HOST(camera->rotation_0C)), &camera_active_request);
        live_camera.angles_1C.x = work.angles.x;
        angles.x = live_camera.angles_1C.x;
        live_camera.angles_1C.y = work.angles.y;
        angles.y = live_camera.angles_1C.y;
        live_camera.angles_1C.z = work.angles.z;
        angles.z = live_camera.angles_1C.z;
        live_camera.position_10.x = work.point.x;
        x = live_camera.position_10.x;
        live_camera.position_10.y = work.point.y;
        y = live_camera.position_10.y;
        live_camera.position_10.z = work.point.z;
        z = live_camera.position_10.z;
        break;
    case 10:
        camera_place_ship_relative(&work.point, ((Vec3f *)HOST(camera->eye_08)), ((Angles *)HOST(camera->rotation_0C)), &camera_active_request);
        live_camera.angles_1C.x = work.angles.x;
        angles.x = live_camera.angles_1C.x;
        live_camera.angles_1C.y = work.angles.y;
        angles.y = live_camera.angles_1C.y;
        live_camera.angles_1C.z = work.angles.z;
        angles.z = live_camera.angles_1C.z;
        live_camera.position_10.x = work.point.x;
        x = live_camera.position_10.x;
        live_camera.position_10.y = work.point.y;
        y = live_camera.position_10.y;
        live_camera.position_10.z = work.point.z;
        z = live_camera.position_10.z;
        break;
    }
    if (live_camera.mode_00 >= 2) {
        if (live_camera.steps_4C >= 0) {
            if (live_camera.steps_4C > 0) {
                live_camera.current_50 += (live_camera.target_54 - live_camera.current_50) /
                                            (f32)live_camera.steps_4C;
                live_camera.steps_4C--;
            } else {
                live_camera.current_50 = live_camera.target_54;
            }
            APPLY_FOV(live_camera.current_50);
        }
        camera_view.position.x = x;
        camera_view.position.y = y;
        camera_view.position.z = z;
        camera_offset_eye(&camera_view.position, &live_camera, &angles);
        rotation_turn_fixed_vector(camera_view.matrix_0C, &angles);
        live_camera.roll_34 = camera_active_request.roll_28;
        camera_view.flags_18 = (u16)camera_active_request.roll_28;
        matrix_stack_top = matrix_stack_base;
        render_matrix_depth = 1;
        render_matrix_set_identity(0);
        render_camera_look_through(&camera_view.position);
        live_camera.fov_38 = camera_active_request.fov_2C;
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8022D9C4: start a camera transition from the current request --- */

/*
 * Departure from the decomp: the camera live_camera and the current request camera_current_request keep their
 * retail layouts (config/data_layouts.json); about 40 units read the camera at retail
 * offsets. Their position (+0x08) and context (+0x0C) words are guest addresses
 * (guest.h); the decomp declares them pointers, which on the host would move the
 * camera's field of view (+0x38) and the request's value (+0x10). The words are copied
 * guest to guest, and the defaults stored are retail data (camera_request_zero_position, camera_request_zero_rotation).
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Copies the current request's type, id, position, context and value into the camera,
 * runs the camera update (camera_dispatch_and_update) and keeps its result in camera_update_result, then
 * resets the current request to type 2, id 8 with the default position and context,
 * and copies the 0x40-byte default input camera_default_request over camera_active_request.
 */

void camera_start_transition(void) {
    CameraState *state = &live_camera;
    CurrentRequest *current = &camera_current_request;
    CameraRequest *source = &camera_default_request;
    CameraRequest *destination = &camera_active_request;

    state->mode_00 = current->type_04;
    state->id_04 = current->id_00;
    state->eye_08 = current->position_08;
    state->rotation_0C = current->context_0C;
    state->fov_38 = current->value_10;
    camera_update_result = camera_dispatch_and_update();
    current->type_04 = 2;
    current->id_00 = 8;
    current->position_08 = GUEST(&camera_request_zero_position);
    current->context_0C = GUEST(&camera_request_zero_rotation);
    *destination = *source;
}

/* --- 0x8022DAE8: camera request submit --- */

/*
 * Departure from the decomp: the current
 * request camera_current_request and the camera live_camera keep their retail layouts
 * (config/data_layouts.json); about 40 units read the camera at retail offsets. Their
 * position (+0x08) and context (+0x0C) words are guest addresses (guest.h), so this
 * unit stores the caller's pointers with GUEST() and compares guest to guest. The
 * callers pass fields of the field camera state field_camera_state (field_camera_task,
 * camera_state_update), of field_script_state (field_script_runtime_tick) or of a MEM1 camera block
 * (ship_scripted_camera), all of which have guest addresses.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Returns 1 unless the request is taken. A request whose 16-bit id is below the
 * current one becomes current (id, type, position, context, the default value); for
 * types 2 and up it returns camera_update_result when the camera already uses that position
 * and context (0 otherwise), copies the 0x40-byte input to camera_active_request with its +0x28
 * word negated and saves the position in camera_request_position.
 */

/*
 * camera_submit_request: submits a camera request.
 *
 * Game: the way scripted and field cameras claim the camera: the request with the lowest
 *   id wins; the ship battle's camera submits kind 1 each frame (ship_scripted_camera).
 * In: position and context (guest addresses stored in the request), input (a 0x40-byte
 *   record: id, type, values).
 * Out: 1 unless the request is taken; for types 2 and up, camera_update_result when the camera
 *   already uses that position and context, else 0.
 * Side effects: may make the request current (camera_current_request), copy the input to
 *   camera_active_request with its +0x28 word negated and save the position in camera_request_position.
 * Confirmed: read from code; the ship battle's camera was compared with Dolphin (PR #93;
 *   docs/game/ship-battles.md). Open: camera_state_update passes a 0x28-byte input, and this
 *   copies 0x40 bytes from it (docs/coverage.md).
 */
s32 camera_submit_request(Vec3f* position, void* context,
                 const CameraRequest* input) {
    s32 result;
    s32 id;
    s32 type;

    result = 1;
    id = input->id_00;
    type = input->type_02;
    if (camera_current_request.id_00 > id) {
        camera_current_request.id_00 = id;
        camera_current_request.type_04 = type;
        camera_current_request.position_08 = GUEST(position);
        camera_current_request.context_0C = GUEST(context);
        camera_current_request.value_10 = 0.0f;

        if (type >= 2) {
            if (live_camera.eye_08 == GUEST(position) &&
                live_camera.rotation_0C == GUEST(context)) {
                result = camera_update_result;
            } else {
                result = 0;
            }

            memcpy(&camera_active_request, input, sizeof(camera_active_request));
            camera_active_request.roll_28 = -camera_active_request.roll_28;
            camera_request_position.x = position->x;
            camera_request_position.y = position->y;
            camera_request_position.z = position->z;
        }
    }
    return result;
}

/* --- 0x8022DBC8: capture the camera target into the camera module --- */

/*
 * Departure from the decomp: the current request camera_current_request keeps its retail 0x14-byte layout
 * (config/data_layouts.json), so its position (+0x08) and context (+0x0C) words are
 * guest addresses (guest.h); the decomp declares them pointers, which on the host
 * would move the request's value (+0x10). The statics stored there (camera_captured_position,
 * camera_captured_angles) are retail data. The camera module's statics are the shared retail
 * objects (decision 0008), declared extern; the matching-only accessor is dropped.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Copies the camera's position (+0x10) and context (+0x1C) into the module's statics,
 * and its +0x34 word and the field of view into the pending input camera_capture_template. If the
 * input's id is below the current request's, it becomes current (id, type, the saved
 * position and context, value 0); for types 2 and up it also copies the input to
 * camera_active_request with its +0x28 word negated and saves the position in camera_request_position.
 */

/* The camera module's saved state (retail .bss, shared with camera_reset_module's unit). */

void camera_capture_target(void)
{
    s32 id;
    s32 type;

    camera_captured_position.x = live_camera.position_10.x;
    camera_captured_position.y = live_camera.position_10.y;
    camera_captured_position.z = live_camera.position_10.z;
    camera_captured_angles[0] = live_camera.angles_1C.x;
    camera_captured_angles[1] = live_camera.angles_1C.y;
    camera_captured_angles[2] = live_camera.angles_1C.z;
    camera_capture_template.field_28 = live_camera.roll_34;
    camera_capture_template.value_2C = camera_field_of_view;
    id = camera_capture_template.id;
    type = camera_capture_template.type;
    if (camera_current_request.id_00 > id) {
        camera_current_request.id_00 = id;
        camera_current_request.type_04 = type;
        camera_current_request.position_08 = GUEST(&camera_captured_position);
        camera_current_request.context_0C = GUEST(camera_captured_angles);
        camera_current_request.value_10 = 0.0f;
        if (type >= 2) {
            memcpy(&camera_active_request, &camera_capture_template, sizeof(camera_active_request));
            camera_active_request.roll_28 = -camera_active_request.roll_28;
            camera_request_position.x = camera_captured_position.x;
            camera_request_position.y = camera_captured_position.y;
            camera_request_position.z = camera_captured_position.z;
        }
    }
}

/* --- 0x8022DCC4: camera module reset --- */

/*
 * Departure from the decomp: the current request
 * camera_current_request keeps its retail 0x14-byte layout (config/data_layouts.json), so its
 * position (+0x08) and context (+0x0C) words are guest addresses (guest.h); the
 * decomp declares them pointers, which on the host would move the request's value
 * (+0x10). The defaults stored there (camera_request_zero_position, camera_request_zero_rotation) are retail data.
 * The camera live_camera keeps its retail layout too, and this unit's view of it
 * already matches. The camera module's statics are the shared retail objects
 * (decision 0008), declared extern; the matching-only accessor is dropped.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Clears the output block, resets the projection and forces a 60-degree field of
 * view, zeroes the default position and context and makes them the current request
 * (id 5, type 2), builds the default input camera_default_request and copies it to the active
 * and saved inputs, clears the saved position and context, and resets the camera's
 * +0x34..+0x54 words (ease off, field of view 60).
 */

/* The camera module's saved state (retail .bss, shared with camera_capture_target's unit). */

static inline void camera_reset_module_reset_projection(void)
{
    f32 angle;
    f32 scaled;
    s32 quantized;

    camera_projection.scale_18 = 500.0f;
    camera_projection.width_28 = 640.0f;
    camera_projection.height = 480.0f;
    camera_projection.center_x = 320.0f;
    camera_projection.center_y = 240.0f;

    angle = (f32)fn_802629B0(320.0, 500.0);
    scaled = 10430.381f * angle;
    quantized = (u16)((s32)scaled * 2);
    camera_field_of_view = 0.005493164f * quantized;

    view_set_projection_centre(&camera_projection);
    camera_view.angle_1A = (s16)(182.04445f * camera_field_of_view);
}

void camera_reset_module(void)
{
    render_camera_set_defaults(&camera_view);

    camera_reset_module_reset_projection();

    if (camera_field_of_view != 60.0f) {
        camera_field_of_view = 60.0f;
        camera_projection.scale_18 = (camera_projection.width_28 * 0.5f) / render_math_angle_function((s32)5461.3335f);
        view_set_projection_centre(&camera_projection);
        camera_view.angle_1A = (s16)10922.667f;
    }

    camera_request_zero_position.x = 0.0f;
    camera_request_zero_position.y = 0.0f;
    camera_request_zero_position.z = 0.0f;
    camera_request_zero_rotation.x = 0;
    camera_request_zero_rotation.y = 0;
    camera_request_zero_rotation.z = 0;
    camera_current_request.type_04 = 2;
    camera_current_request.id_00 = 5;
    camera_current_request.position_08 = GUEST(&camera_request_zero_position);
    camera_current_request.context_0C = GUEST(&camera_request_zero_rotation);
    camera_default_request.type_02 = 2;
    camera_default_request.id_00 = 5;
    camera_default_request.field_04 = 999.0f;
    camera_default_request.field_08 = 999.0f;
    camera_default_request.zoom_0C = 45.0f;
    camera_default_request.pitch_10 = 0xE71C;
    camera_default_request.yaw_14 = 0x8000;
    camera_default_request.roll_18 = 0;
    camera_default_request.offset_1C.x = 0.0f;
    camera_default_request.offset_1C.y = 4.0f;
    camera_default_request.offset_1C.z = 0.0f;
    camera_default_request.roll_28 = 0;
    camera_default_request.fov_2C = 60.0f;
    camera_default_request.field_30 = 0x8000;
    camera_default_request.field_34 = 0x8000;
    camera_default_request.field_38 = 0.0f;
    camera_default_request.transition_3C = 0;
    camera_active_request = camera_default_request;
    lbl_803168A0.z = 0.0f;
    lbl_803168A0.y = 0.0f;
    lbl_803168A0.x = 0.0f;
    lbl_80316894.field_08 = 0;
    lbl_80316894.field_00 = 0;
    lbl_80316894.field_04 = 0;
    lbl_80316854 = camera_default_request;
    lbl_80316854.type_02 = 2;
    lbl_80316854.id_00 = 0;
    live_camera.roll_34 = 0;
    live_camera.x_scale_44 = 0.0f;
    live_camera.y_scale_3C = 0.0f;
    live_camera.x_angle_48 = 0;
    live_camera.y_angle_40 = 0;
    live_camera.steps_4C = -1;
    live_camera.target_54 = 60.0f;
    live_camera.current_50 = 60.0f;
}
