/*
 * angles: vectors to angles and back, and the matrix stack.
 *
 * Angles are 16-bit turns (0x10000 is a full circle), three to a rotation.
 * angle_pitch_and_yaw_of_vector gives the pitch and yaw that point along a vector (angle_yaw_of_xz and
 * angle_pitch_of_vector one each); direction_roll_of_vector, rotation_along_direction_with_roll and rotation_against_direction_with_roll add the roll
 * that keeps a second vector upright. rotation_length_vector, rotation_scaled_fixed_vector, rotation_turn_fixed_pair,
 * rotation_turn_fixed_pair_reversed and rotation_turn_fixed_vector turn a rotation back into vectors. An angle that
 * cannot be worked out (a zero vector) sets a word of angle_undefined_flags.
 * matrix_stack_push and matrix_stack_pop push and pop 0x40-byte matrices on the stack
 * matrix_stack_entries.
 */

#include "render_state.h"
#include "vec3f.h"

typedef float f32;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef f32 Matrix4x4[4][4];

typedef struct RotationTurnFixedVectorMatrix4x4 {
    float values[4][4];
} RotationTurnFixedVectorMatrix4x4;

extern char matrix_stack_push_message[];
extern const float rotation_fixed_vector[3];
extern const Vec3f rotation_turn_axis;
extern const Vec3f rotation_turn_up_axis;
extern Vec3f rotation_scaled_up_vector;
extern u8 angle_undefined_flags[];
extern u8 matrix_stack_entries[];
extern int matrix_stack_depth;

extern void debug_print_compiled_out(const char *format, ...);
extern double fn_802629B0(double x, double z);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_direction(void *matrix, const void *source, void *destination);
extern void render_matrix_rotate_x(void *matrix, s32 angle);
extern void render_matrix_rotate_y(void *matrix, s32 angle);
extern void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_set_identity(void *matrix);
extern void *memcpy(void *destination, const void *source, u32 size);

void viewport_unproject_point(Vec3f *out, f32 x, f32 y, f32 z);
void matrix_transform_point(Vec3f *destination, const Vec3f *source, const void *transform);
void rotation_length_vector(Vec3f *destination, const s32 rotation[3], f32 scale);
void rotation_scaled_fixed_vector(Vec3f *destination, const s32 rotation[2], s32 z, f32 scale);
s32 rotation_roll_of_vector(const Vec3f *source, const s32 rotation[3]);
s32 direction_roll_of_vector(const Vec3f *source, const Vec3f *direction);
void rotation_along_direction_with_roll(s32 rotation[3], const Vec3f *direction, const Vec3f *source);
void rotation_against_direction_with_roll(s32 rotation[3], const Vec3f *direction, const Vec3f *source);
void rotation_turn_fixed_pair(Vec3f *destination_a, Vec3f *destination_b, const s32 rotation[3]);
void rotation_turn_fixed_pair_reversed(Vec3f *destination_a, Vec3f *destination_b, const s32 rotation[3]);
void rotation_turn_fixed_vector(void* destination, const s32* rotation);
int angle_yaw_of_xz(float x, float z);
int angle_pitch_of_vector(const Vec3f *vector);
void angle_pitch_and_yaw_of_vector(s32 rotation[3], const Vec3f *vector);
void matrix_stack_pop(void *destination);
void matrix_stack_push(const void *source);
void matrix_stack_empty(void);

/* --- 0x801DCDC0: a screen position and depth back through the viewport --- */

/* Maps a screen position and depth back through the viewport centre and scale. */
void viewport_unproject_point(Vec3f *out, f32 x, f32 y, f32 z) {
    f32 sign;
    f32 factor_y;
    f32 center_x;
    f32 scale;
    f32 depth;
    f32 dy;
    f32 dx;

    sign = -1.0f;
    depth = sign * z;
    dy = y - projection_state.center_y;
    center_x = projection_state.center_x;
    scale = projection_state.distance;
    dx = x - center_x;
    factor_y = projection_state.aspect_y;
    out->x = (depth * dx) / (scale * projection_state.aspect_x);
    out->y = (sign * (depth * dy)) / (scale * factor_y);
    out->z = z;
}

/* --- 0x801DCE18: transform a point by a matrix --- */

void matrix_transform_point(Vec3f *destination, const Vec3f *source,
                 const void *transform) {
    Matrix4x4 matrix;

    render_matrix_set_identity(matrix);
    ((void (*)(void *, const void *))render_matrix_rotate_y)(matrix, transform);
    if (destination != source) {
        render_matrix_transform_direction(matrix, source, destination);
    } else {
        Vec3f copy;

        copy.x = source->x;
        copy.y = source->y;
        copy.z = source->z;
        render_matrix_transform_direction(matrix, &copy, destination);
    }
}

/* --- 0x801DCEB0: the vector of a length along a rotation --- */

void rotation_length_vector(Vec3f *destination, const s32 rotation[3], f32 scale) {
    Vec3f direction;
    Matrix4x4 matrix;

    direction.y = 0.0f;
    direction.x = 0.0f;
    direction.z = -scale;
    render_matrix_set_identity(matrix);
    render_matrix_rotate_yxz(matrix, rotation[0], rotation[1], rotation[2]);
    render_matrix_transform_direction(matrix, &direction, destination);
}

/* --- 0x801DCF24: a fixed vector, scaled, turned by a rotation --- */

void rotation_scaled_fixed_vector(Vec3f *destination, const s32 rotation[2], s32 z, f32 scale) {
    Matrix4x4 matrix;

    rotation_scaled_up_vector.y = scale;
    render_matrix_set_identity(matrix);
    render_matrix_rotate_yxz(matrix, rotation[0], rotation[1], z);
    render_matrix_transform_direction(matrix, &rotation_scaled_up_vector, destination);
}

/* --- 0x801DCFA0: the roll of a vector seen along a rotation --- */

s32 rotation_roll_of_vector(const Vec3f *source, const s32 rotation[3]) {
    Matrix4x4 matrix;
    Vec3f transformed;
    f32 angle;
    f32 scaled;
    s32 result;

    render_matrix_set_identity(matrix);
    render_matrix_rotate_x(matrix, -rotation[0]);
    render_matrix_rotate_y(matrix, -rotation[1]);
    render_matrix_transform_direction(matrix, source, &transformed);

    if (0.0f == transformed.x &&
        0.0f == transformed.y) {
        goto zero_angle;
    }

    angle = (f32)fn_802629B0(transformed.x, transformed.y);
    scaled = 10430.381f * angle;
    *(unsigned int *)(angle_undefined_flags + 8) = 0;
    result = (s32)scaled;
    result = -result;
    result &= 0xFFFF;
    goto return_angle;

zero_angle:
    *(unsigned int *)(angle_undefined_flags + 8) = 1;
    result = 0;

return_angle:
    return result;
}

/* --- 0x801DD078: the roll of a vector seen along a direction --- */

s32 direction_roll_of_vector(const Vec3f *source, const Vec3f *direction) {
    Vec3f transformed;
    s32 rotation[3];
    Matrix4x4 matrix;
    f32 angle;
    f32 scaled;
    s32 result;

    angle_pitch_and_yaw_of_vector(rotation, direction);
    render_matrix_set_identity(matrix);
    render_matrix_rotate_x(matrix, -rotation[0]);
    render_matrix_rotate_y(matrix, -rotation[1]);
    render_matrix_transform_direction(matrix, source, &transformed);

    if (0.0f == transformed.x &&
        0.0f == transformed.y) {
        goto zero_angle;
    }

    angle = (f32)fn_802629B0(transformed.x, transformed.y);
    scaled = 10430.381f * angle;
    *(unsigned int *)(angle_undefined_flags + 8) = 0;
    result = (s32)scaled;
    result = -result;
    result &= 0xFFFF;
    goto return_angle;

zero_angle:
    *(unsigned int *)(angle_undefined_flags + 8) = 1;
    result = 0;

return_angle:
    return result;
}

/* --- 0x801DD14C: the rotation along a direction, with the roll of a second vector --- */

void rotation_along_direction_with_roll(s32 rotation[3], const Vec3f *direction,
                 const Vec3f *source) {
    Matrix4x4 matrix;
    Vec3f transformed;
    f32 angle;
    f32 scaled;
    s32 result;

    angle_pitch_and_yaw_of_vector(rotation, direction);
    render_matrix_set_identity(matrix);
    render_matrix_rotate_x(matrix, -rotation[0]);
    render_matrix_rotate_y(matrix, -rotation[1]);
    render_matrix_transform_direction(matrix, source, &transformed);

    if (0.0f == transformed.x &&
        0.0f == transformed.y) {
        goto zero_angle;
    }

    angle = (f32)fn_802629B0(transformed.x, transformed.y);
    scaled = 10430.381f * angle;
    *(unsigned int *)(angle_undefined_flags + 8) = 0;
    result = -(s32)scaled;
    result &= 0xFFFF;
    goto store_angle;

zero_angle:
    *(unsigned int *)(angle_undefined_flags + 8) = 1;
    result = 0;

store_angle:
    rotation[2] = result;
}

/* --- 0x801DD22C: the rotation against a direction, with the roll of a second vector --- */

void rotation_against_direction_with_roll(s32 rotation[3], const Vec3f *direction,
                 const Vec3f *source) {
    Vec3f reversed;
    Matrix4x4 matrix;
    Vec3f transformed;
    f32 angle;
    f32 scaled;
    s32 result;

    reversed.x = -direction->x;
    reversed.y = -direction->y;
    reversed.z = -direction->z;
    angle_pitch_and_yaw_of_vector(rotation, &reversed);
    render_matrix_set_identity(matrix);
    render_matrix_rotate_x(matrix, -rotation[0]);
    render_matrix_rotate_y(matrix, -rotation[1]);
    render_matrix_transform_direction(matrix, source, &transformed);

    if (0.0f == transformed.x &&
        0.0f == transformed.y) {
        goto zero_angle;
    }

    angle = (f32)fn_802629B0(transformed.x, transformed.y);
    scaled = 10430.381f * angle;
    *(unsigned int *)(angle_undefined_flags + 8) = 0;
    result = -(s32)scaled;
    result &= 0xFFFF;
    goto store_angle;

zero_angle:
    *(unsigned int *)(angle_undefined_flags + 8) = 1;
    result = 0;

store_angle:
    rotation[2] = result;
}

/* --- 0x801DD334: the two fixed vectors turned by a rotation --- */

void rotation_turn_fixed_pair(Vec3f *destination_a, Vec3f *destination_b,
                 const s32 rotation[3]) {
    Matrix4x4 matrix;

    render_matrix_set_identity(matrix);
    render_matrix_rotate_yxz(matrix, rotation[0], rotation[1], rotation[2]);
    render_matrix_transform_direction(matrix, &rotation_turn_axis, destination_a);
    render_matrix_transform_direction(matrix, &rotation_turn_up_axis, destination_b);
}

/* --- 0x801DD3B8: the two fixed vectors turned by a rotation, the first reversed --- */

void rotation_turn_fixed_pair_reversed(Vec3f *destination_a, Vec3f *destination_b,
                 const s32 rotation[3]) {
    Matrix4x4 matrix;

    render_matrix_set_identity(matrix);
    render_matrix_rotate_yxz(matrix, rotation[0], rotation[1], rotation[2]);
    render_matrix_transform_direction(matrix, &rotation_turn_axis, destination_a);
    render_matrix_transform_direction(matrix, &rotation_turn_up_axis, destination_b);
    destination_a->x = -destination_a->x;
    destination_a->y = -destination_a->y;
    destination_a->z = -destination_a->z;
}

/* --- 0x801DD460: the fixed vector rotation_fixed_vector turned by a rotation --- */

void rotation_turn_fixed_vector(void* destination, const s32* rotation)
{
    RotationTurnFixedVectorMatrix4x4 matrix;

    render_matrix_set_identity(&matrix);
    render_matrix_rotate_yxz(&matrix, rotation[0], rotation[1], rotation[2]);
    render_matrix_transform_direction(&matrix, rotation_fixed_vector, destination);
}

/* --- 0x801DD4C4: the yaw of (x, z) --- */

int angle_yaw_of_xz(float x, float z)
{
    float angle;
    float scaled;

    if (0.0f == x && 0.0f == z) {
        goto zero_angle;
    }

    angle = (float)fn_802629B0(x, z);
    scaled = 10430.381f * angle;
    *(unsigned int *)(angle_undefined_flags + 4) = 0;
    return (u16)((int)scaled + 0x8000);

zero_angle:
    *(unsigned int *)(angle_undefined_flags + 4) = 1;
    return 0;
}

/* --- 0x801DD544: the pitch of a vector --- */

int angle_pitch_of_vector(const Vec3f *vector) {
    f32 horizontal;
    f32 angle;
    f32 scaled;

    horizontal =
        math_signed_sqrt(vector->x * vector->x + vector->z * vector->z);
    if (0.0f == vector->y && 0.0f == horizontal) {
        goto zero_angle;
    }

    angle = (f32)fn_802629B0(vector->y, horizontal);
    scaled = 10430.381f * angle;
    *(unsigned int *)(angle_undefined_flags + 0) = 0;
    return (u16)(int)scaled;

zero_angle:
    *(unsigned int *)(angle_undefined_flags + 0) = 1;
    return 0;
}

/* --- 0x801DD5E8: the pitch and yaw along a vector --- */

void angle_pitch_and_yaw_of_vector(s32 rotation[3], const Vec3f *vector) {
    f32 horizontal;
    f32 angle;
    f32 scaled;
    s32 result;

    horizontal =
        math_signed_sqrt(vector->x * vector->x + vector->z * vector->z);
    if (0.0f == vector->y && 0.0f == horizontal) {
        goto zero_vertical;
    }

    angle = (f32)fn_802629B0(vector->y, horizontal);
    scaled = 10430.381f * angle;
    result = (s32)scaled;
    result &= 0xFFFF;
    rotation[0] = result;
    *(unsigned int *)(angle_undefined_flags + 0) = 0;
    goto horizontal_angle;

zero_vertical:
    rotation[0] = 0;
    *(unsigned int *)(angle_undefined_flags + 0) = 1;

horizontal_angle:
    if (0.0f == vector->x && 0.0f == vector->z) {
        goto zero_horizontal;
    }

    angle = (f32)fn_802629B0(vector->x, vector->z);
    scaled = 10430.381f * angle;
    result = (s32)scaled + 0x8000;
    result &= 0xFFFF;
    rotation[1] = result;
    *(unsigned int *)(angle_undefined_flags + 4) = 0;
    goto clear_third;

zero_horizontal:
    rotation[1] = 0;
    *(unsigned int *)(angle_undefined_flags + 4) = 1;

clear_third:
    rotation[2] = 0;
}

/* --- 0x801DD71C: pop a matrix --- */

void matrix_stack_pop(void *destination) {
    if (matrix_stack_depth > 0) {
        matrix_stack_depth--;

        if (destination != 0) {
            memcpy(
                destination,
                matrix_stack_entries + matrix_stack_depth * 0x40,
                0x40
            );
        }
    }
}

/* --- 0x801DD76C: push a matrix --- */

void matrix_stack_push(const void *source)
{
    memcpy(((u8 (*)[0x40])&matrix_stack_entries)[matrix_stack_depth], source, 0x40);
    matrix_stack_depth++;
    if (matrix_stack_depth > 0x80) {
        debug_print_compiled_out(matrix_stack_push_message);
    }
}

/* --- 0x801DD7CC: empty the matrix stack --- */

/*
 * Empties the 0x40-byte record stack matrix_stack_entries (depth word).
 * Called by the system state reset game_reset_every_system.
 */
void matrix_stack_empty(void) {
    matrix_stack_depth = 0;
}
