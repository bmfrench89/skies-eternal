/*
 * camera: looking through a Ninja camera.
 *
 * A camera is a position, a vector, a roll and a view angle. render_camera_look_through looks
 * through one: it builds the view matrix from the position towards the target (the
 * position plus the vector, or with mode 2 the vector itself as the target point),
 * rolls it, and sets the perspective from the view angle (view_set_field_of_view in view.c).
 * motion_sample_vectors_and_angles (motion.c) samples a camera from a camera motion and calls it.
 *
 * The functions are in retail address order (0x8028B880 to 0x8028BB90) and still carry
 * their address names.
 */

#include "vec3f.h"
typedef float f32;
typedef signed int s32;
typedef signed short s16;
typedef unsigned int u32;
typedef unsigned short u16;

typedef f32 Matrix34[3][4];

typedef struct Camera {
    Vec3f position;
    Vec3f vector; /* towards the target, or with mode 2 the target itself */
    s16 roll;
    s16 angle;   /* the view angle; 0x2AAA is 60 degrees */
    u32 mode;
} Camera;

extern f32 camera_up_vector[]; /* the up vector */

extern void fn_80238B60(void *first, void *second, void *output);
extern void fn_80238D74(void *out, s32 axis, f32 angle);
extern void render_matrix_copy_current_out(void *destination);
extern void render_matrix_copy(void *destination, void *source);
extern void render_matrix_set_identity(void *value);
extern f32 render_reciprocal_sqrt(double value);
extern void view_set_field_of_view(s32 angle);
extern void material_multiply_matrix_onto(void *src, void *dst);
/* Port: --fps and --fps-lead mark the camera in the tick's GX stream (src/features/graphics/frame_rate.c). */
extern int skies_frame_rate_marking(void);
extern s32 skies_camera_field_of_view(s32 angle); /* src/features/camera/camera_control.c */
extern void skies_frame_rate_view(const float *view);
extern int skies_scene_live;
extern void skies_scene_view_mark(const float *view); /* port: the 2.0 scene path (decision 0054) */

void render_camera_build_view_matrix(Vec3f *eye, Vec3f *target, Vec3f *up);
void render_camera_roll_view(s32 angle);

/* --- 0x8028B880: build the view matrix from an eye, a target and an up vector --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline f32 inverse_length(f32 x, f32 y, f32 z)
{
    f32 scale;

    scale = render_reciprocal_sqrt(x * x + y * y + z * z);
    return scale;
}

void render_camera_build_view_matrix(Vec3f *eye, Vec3f *target, Vec3f *up)
{
    Matrix34 view;
    f32 (*m)[4];
    f32 ex;
    f32 ey;
    f32 ez;
    f32 bx;
    f32 by;
    f32 bz;
    f32 ux;
    f32 uy;
    f32 uz;
    f32 rx;
    f32 ry;
    f32 rz;
    f32 tz;
    f32 ty;
    f32 tx;
    f32 scale;
    f32 dot;

    m = view;
    ex = eye->x;
    ey = eye->y;
    ez = eye->z;
    bx = ex - target->x;
    by = ey - target->y;
    bz = ez - target->z;
    scale = inverse_length(bx, by, bz);
    bx *= scale;
    by *= scale;
    bz *= scale;

    ux = up->x;
    uy = up->y;
    uz = up->z;
    dot = ux * bx + uy * by + uz * bz;
    ux -= dot * bx;
    uy -= dot * by;
    uz -= dot * bz;
    scale = inverse_length(ux, uy, uz);
    ux *= scale;
    uy *= scale;
    uz *= scale;

    rx = uy * bz - uz * by;
    ry = uz * bx - ux * bz;
    rz = ux * by - uy * bx;
    tx = -rx * ex - ry * ey - rz * ez;
    ty = -ux * ex - uy * ey - uz * ez;
    tz = -bx * ex - by * ey - bz * ez;
    m[0][0] = rx;
    m[0][1] = ry;
    m[0][2] = rz;
    m[0][3] = tx;
    m[1][0] = ux;
    m[1][1] = uy;
    m[1][2] = uz;
    m[1][3] = ty;
    m[2][0] = bx;
    m[2][1] = by;
    m[2][2] = bz;
    m[2][3] = tz;
    material_multiply_matrix_onto(0, m);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8028BA48: roll the view about its z axis --- */

void render_camera_roll_view(s32 angle) {
    Matrix34 matrix;
    Matrix34 rotation;

    render_matrix_copy_current_out(matrix);
    fn_80238D74(rotation, 0x5A, 9.587378e-5f * (f32)-angle);
    fn_80238B60(rotation, matrix, matrix);
    render_matrix_copy(0, matrix);
}

/* --- 0x8028BAC8: clear the view matrix slot --- */

void render_camera_clear_view_slot(void) {
    render_matrix_set_identity(0);
}

/* --- 0x8028BAEC: look through a camera --- */

/*
 * render_camera_look_through: looks through a camera: the view matrix from its position towards its
 * target, rolled, as the current matrix, and the perspective from its view angle.
 *
 * Game: every 3D scene's camera: the field and world map camera each frame (camera_dispatch_and_update,
 *   camera_reset_view_from_eye), the cutscene camera motions (motion_sample_vectors_and_angles).
 * In: camera: position, vector (towards the target, or with mode 2 the target itself), roll
 *   and view angle; the up vector camera_up_vector.
 * Out: nothing.
 * Side effects: sets the current matrix of the matrix stack to the view (render_camera_build_view_matrix, then
 *   rolled by render_camera_roll_view) and the projection (view_set_field_of_view). Port: under --fps or --fps-lead,
 *   and in photo mode's tick (src/features/photo), the view is marked in the tick's GX stream
 *   (skies_frame_rate_view), which changes nothing the game does; under the 2.0 scene path
 *   (SKIES_SCENE, decision 0054) the scene notes it as the view of the draws that follow;
 *   and the view angle passes
 *   through skies_camera_field_of_view (--field-of-view, 100 leaves it as it is).
 * Confirmed: read from code; the view marks in the Mac runs of docs/fps.md.
 *
 * The camera record never overlaps the stack position: the __restrict contract lets the
 * compiler read all three components before the first stack store (retail shape).
 */
void render_camera_look_through(Camera *__restrict camera)
{
    Vec3f position;

    if (camera->mode == 2) {
        position.x = camera->vector.x;
        position.y = camera->vector.y;
        position.z = camera->vector.z;
    } else {
        position.x = camera->position.x + camera->vector.x;
        position.y = camera->position.y + camera->vector.y;
        position.z = camera->position.z + camera->vector.z;
    }
    render_camera_build_view_matrix(&camera->position, &position, (Vec3f *)camera_up_vector);
    render_camera_roll_view(camera->roll);
    view_set_field_of_view(skies_camera_field_of_view(camera->angle)); /* port: --field-of-view, docs/camera-control.md */
    if (skies_frame_rate_marking() != 0) {
        Matrix34 view;
        render_matrix_copy_current_out(view);
        skies_frame_rate_view(&view[0][0]);
    }
    if (skies_scene_live != 0) {
        Matrix34 view;
        render_matrix_copy_current_out(view);
        skies_scene_view_mark(&view[0][0]);
    }
}

/* --- 0x8028BB90: give a camera its defaults --- */

void render_camera_set_defaults(Camera *camera) {
    camera->position.x = 0.0f;
    camera->position.y = 0.0f;
    camera->position.z = 0.0f;
    camera->vector.x = 0.0f;
    camera->vector.y = 0.0f;
    camera->vector.z = -1.0f;
    camera->roll = 0;
    camera->angle = 0x2AAA;
    camera->mode = 1;
}
