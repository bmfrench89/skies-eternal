/*
 * matrix: the matrix stack and the vector helpers around it.
 *
 * Drawing goes through one current 3x4 matrix, the top of a stack of 0x30-byte entries
 * (render_matrix_stack_setup sets the stack up). Most functions here take a matrix, or null for the
 * current one; changing the current one sets loaded_position_matrix to 5, which tells the
 * renderer to load it again before the next draw. The arithmetic is the SDK's
 * (fn_80238B2C is PSMTXCopy, fn_80238FB4 PSMTXTrans; the others are its neighbours).
 *
 * The functions are in retail address order (0x80291B3C to 0x80292C28) and still carry
 * their address names.
 */

#include "render_state.h"
#include "vec3f.h"

typedef signed int s32;
typedef float f32;
typedef unsigned int u32;
typedef unsigned char u8;

typedef struct Matrix34 {
    f32 value[3][4];
} Matrix34;

/* The stack: its current entry, its base, its capacity and its depth (from 1). */
extern void *matrix_stack_top;
extern void *matrix_stack_base;
extern s32 render_matrix_capacity;
extern s32 render_matrix_depth;
extern s32 loaded_position_matrix;              /* 5: the current matrix changed */
extern unsigned char identity_matrix[];  /* the matrix a new stack starts with */

extern void fn_80238B00(void *matrix);
extern void fn_80238B2C(void *source, void *destination);
extern void fn_80238B60(void *first, void *second, void *output);
extern void *fn_80238C7C(Matrix34 *destination, Matrix34 *source);
extern void fn_80238D74(void *out, s32 axis, f32 angle);
extern void fn_80238F44(void *matrix, Vec3f *axis, f32 angle);
extern void fn_80238FB4(void *out, f32 x, f32 y, f32 z);
extern void fn_80238FE8(void *out, f32 x, f32 y, f32 z);
extern void fn_80239010(void *dst, void *src);
extern void fn_802390B4(const void *matrix, const void *input, void *output);
extern void fn_80239108(const void *matrix, const void *input, void *output, unsigned int count);
extern void fn_80239194(const void *matrix, const void *input, void *output);
extern void fn_802391E8(const void *matrix, const void *input, void *output, u32 count);
extern void fn_802393A4(void *first, void *second, void *third);
extern void fn_802393C8(f32 *src, f32 *dst);
extern f32 fn_8023940C(const Vec3f *vector);
extern f32 fn_80239424(const void *vector);
extern f32 fn_80239468(const Vec3f *first, const Vec3f *second);
extern void fn_80239488(const void *first, const void *second, void *output);
extern void fn_802394C4(const f32 *first, const f32 *second, f32 *output, f32 blend);
extern double fn_80262918(double value);
extern void render_copy_current_matrix_out(void *destination);
extern void angle_sine_and_cosine(s32 angle, f32 *out0, f32 *out1);

/* --- 0x80291B3C: a function of an angle (fn_80262918) --- */

f32 render_math_angle_function(s32 angle) {
    const f32 scaled_angle = 9.587378e-5f * (f32)angle;
    return (f32)fn_80262918(scaled_angle);
}

/* --- 0x80291B84: transform a point by a matrix or the current one --- */

void render_matrix_transform_point(const void *matrix, const void *input, void *output)
{
    matrix = matrix != 0 ? matrix : matrix_stack_top;
    fn_802390B4(matrix, input, output);
}

/* --- 0x80291BB4: transform points --- */

void render_matrix_transform_points(const void *matrix, const void *input, void *output, unsigned int count)
{
    matrix = matrix != 0 ? matrix : matrix_stack_top;
    fn_80239108(matrix, input, output, count);
}

/* --- 0x80291BE4: transform a direction --- */

void render_matrix_transform_direction(void *matrix, void *source, void *destination) {
    fn_80239194(matrix != 0 ? matrix : matrix_stack_top, source, destination);
}

/* --- 0x80291C14: transform directions --- */

void render_matrix_transform_directions(const void *matrix, const void *input, void *output, u32 count)
{
    fn_802391E8(matrix != 0 ? matrix : matrix_stack_top, input, output, count);
}

/* --- 0x80291C44: copy out the current matrix --- */

/* Copies the current matrix-stack entry into `destination`. */
void render_matrix_copy_current_out(void *destination) {
    render_copy_current_matrix_out(destination);
}

/* --- 0x80291C64: a matrix's translation --- */

void render_matrix_get_translation(Matrix34* source, float* output) {
    source = source != 0 ? source : matrix_stack_top;
    output[0] = source->value[0][3];
    output[1] = source->value[1][3];
    output[2] = source->value[2][3];
}

/* --- 0x80291C90: matrix stack setup --- */

/*
 * Override for src/matching/fn_80291C90.c (matrix stack setup): the stack base is
 * a host pointer. Retail takes it as a u32 and stores u32s in matrix_stack_top (top)
 * and matrix_stack_base (base), which 40-odd units then read as pointers.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Aligns `base` to 32 bytes, makes it both the base and the top of the matrix
 * stack, records the capacity, and copies the identity matrix (identity_matrix) into
 * the first slot. camera_reset_view_from_eye and camera_dispatch_and_update reset the stack by copying the base
 * to the top; their overrides copy the whole pointer.
 */

void render_matrix_stack_setup(void *base, u32 capacity)
{
    void *aligned = (void *)(((__UINTPTR_TYPE__)base + 0x1F) & ~(__UINTPTR_TYPE__)0x1F);

    matrix_stack_top = aligned;
    matrix_stack_base = aligned;
    render_matrix_capacity = capacity;
    render_matrix_depth = 1;
    fn_80238B2C(identity_matrix, aligned);
}

/* --- 0x80291CD8: dot product --- */

f32 vector_dot_product(const Vec3f* first, const Vec3f* second) {
    return fn_80239468(first, second);
}

/* --- 0x80291CF8: blend two vectors --- */

void vector_blend(const f32* first, const f32* second, f32* output, f32 blend) {
    fn_802394C4(first, second, output, blend);
}

/* --- 0x80291D18: invert a matrix in place --- */

s32 render_matrix_invert(Matrix34 *matrix) {
    Matrix34 *selected;

    if (matrix != 0) {
        selected = matrix;
    } else {
        selected = matrix_stack_top;
        loaded_position_matrix = 5;
    }

    if (fn_80238C7C(selected, selected) == 0) {
        f32 zero = 3.4e38f;
        selected->value[0][0] = zero;
        selected->value[1][0] = zero;
        selected->value[2][0] = zero;
        selected->value[0][1] = zero;
        selected->value[1][1] = zero;
        selected->value[2][1] = zero;
        selected->value[0][2] = zero;
        selected->value[1][2] = zero;
        selected->value[2][2] = zero;
        selected->value[0][3] = zero;
        selected->value[1][3] = zero;
        selected->value[2][3] = zero;
        return 0;
    }

    return 1;
}

/* --- 0x80291DAC: multiply a matrix by another --- */

void render_matrix_multiply(void *destination, void *source) {
    if (destination == 0) {
        destination = matrix_stack_top;
        loaded_position_matrix = 5;
    }

    fn_80238B60(destination, source, destination);
}

/* --- 0x80291DE4: cross product --- */

void vector_cross_product(const void *first, const void *second, void *output)
{
    fn_80239488(first, second, output);
    fn_80239424(output);
}

/* --- 0x80291E18: pop several matrices --- */

s32 render_matrix_pop_several(s32 levels) {
    s32 count = render_matrix_depth - levels;

    if ((u32)count < 1U) {
        return 0;
    }

    render_matrix_depth = count;
    matrix_stack_top = (void *)((char *)matrix_stack_top - (levels * 0x30));
    loaded_position_matrix = 5;
    return 1;
}

/* --- 0x80291E54: project a point to the screen --- */

typedef struct Vec2f {
    f32 x;
    f32 y;
} Vec2f;

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void render_matrix_project_to_screen(Matrix34 *matrix, const Vec3f *input, Vec2f *output)
{
    f32 denominator;
    f32 reciprocal;
    f32 x;
    f32 y;
    Matrix34 *selected;

    if (matrix != 0) {
        selected = matrix;
    } else {
        selected = matrix_stack_top;
        loaded_position_matrix = 5;
    }

    x = selected->value[0][0] * input->x +
        selected->value[0][1] * input->y +
        selected->value[0][2] * input->z +
        selected->value[0][3];

    y = selected->value[1][0] * input->x +
        selected->value[1][1] * input->y +
        selected->value[1][2] * input->z +
        selected->value[1][3];

    denominator = selected->value[2][0] * input->x +
                 selected->value[2][1] * input->y +
                 selected->value[2][2] * input->z +
                 selected->value[2][3];

    reciprocal = -1.0f / denominator;
    output->x = projection_state.scale_x * x * reciprocal + projection_state.center_x;
    output->y = projection_state.scale_y * y * reciprocal + projection_state.center_y;
}

#pragma STDC FP_CONTRACT OFF

/* --- 0x80291F10: push a copy of a matrix --- */

s32 render_matrix_push_copy(void *source)
{
    if (render_matrix_depth >= render_matrix_capacity) {
        return 0;
    }

    source = source != 0 ? source : matrix_stack_top;

    fn_80238B2C(source, (char *)matrix_stack_top + 0x30);
    loaded_position_matrix = 5;
    matrix_stack_top = (char *)matrix_stack_top + 0x30;
    render_matrix_depth++;
    return 1;
}

/* --- 0x80291F84: rotate about an axis --- */

void render_matrix_rotate_about_axis(void *matrix, Vec3f *axis, s32 angle)
{
    Matrix34 rotation;
    void *target;

    if (matrix != 0) {
        target = matrix;
    } else {
        loaded_position_matrix = 5;
        target = matrix_stack_top;
    }

    fn_80238F44(&rotation, axis, 9.587378e-5f * angle);
    fn_80238B60(target, &rotation, target);
}

/* --- 0x80292000: X-axis rotation helper --- */

void render_matrix_rotate_x(void *matrix, s32 angle)
{
    u8 scratch[0x30];
    void *dst;

    if (matrix != 0) {
        dst = matrix;
    } else {
        loaded_position_matrix = 5;
        dst = matrix_stack_top;
    }

    fn_80238D74(scratch, 0x58, (f32)angle * 9.587378e-5f);
    fn_80238B60(dst, scratch, dst);
}

/* --- 0x80292080: rotate by Z, Y, X angles --- */

void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z)
{
    u8 scratch[0x30];
    void *dst;

    if (matrix != 0) {
        dst = matrix;
    } else {
        loaded_position_matrix = 5;
        dst = matrix_stack_top;
    }

    if (z != 0) {
        fn_80238D74(scratch, 0x5A, (f32)z * 9.587378e-5f);
        fn_80238B60(dst, scratch, dst);
    }
    if (y != 0) {
        fn_80238D74(scratch, 0x59, (f32)y * 9.587378e-5f);
        fn_80238B60(dst, scratch, dst);
    }
    if (x != 0) {
        fn_80238D74(scratch, 0x58, (f32)x * 9.587378e-5f);
        fn_80238B60(dst, scratch, dst);
    }
}

/* --- 0x802921B0: Y-axis rotation --- */

void render_matrix_rotate_y(void *matrix, s32 angle)
{
    u8 scratch[0x30];
    void *dst;

    if (matrix != 0) {
        dst = matrix;
    } else {
        loaded_position_matrix = 5;
        dst = matrix_stack_top;
    }

    fn_80238D74(scratch, 0x59, (f32)angle * 9.587378e-5f);
    fn_80238B60(dst, scratch, dst);
}

/* --- 0x80292230: Z-axis rotation --- */

void render_matrix_rotate_z(void *matrix, s32 angle)
{
    u8 scratch[0x30];
    void *dst;

    if (matrix != 0) {
        dst = matrix;
    } else {
        loaded_position_matrix = 5;
        dst = matrix_stack_top;
    }

    fn_80238D74(scratch, 0x5A, (f32)angle * 9.587378e-5f);
    fn_80238B60(dst, scratch, dst);
}

/* --- 0x802922B0: rotate by Y, X, Z angles --- */

void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z)
{
    u8 scratch[0x30];
    void *dst;

    if (matrix != 0) {
        dst = matrix;
    } else {
        loaded_position_matrix = 5;
        dst = matrix_stack_top;
    }

    if (y != 0) {
        fn_80238D74(scratch, 0x59, (f32)y * 9.587378e-5f);
        fn_80238B60(dst, scratch, dst);
    }
    if (x != 0) {
        fn_80238D74(scratch, 0x58, (f32)x * 9.587378e-5f);
        fn_80238B60(dst, scratch, dst);
    }
    if (z != 0) {
        fn_80238D74(scratch, 0x5A, (f32)z * 9.587378e-5f);
        fn_80238B60(dst, scratch, dst);
    }
}

/* --- 0x802923E0: scale --- */

void render_matrix_scale(void *matrix, f32 x, f32 y, f32 z)
{
    u8 scratch[0x30];
    void *dst;

    if (matrix != 0) {
        dst = matrix;
    } else {
        loaded_position_matrix = 5;
        dst = matrix_stack_top;
    }
    fn_80238FE8(scratch, x, y, z);
    fn_80238B60(dst, scratch, dst);
}

/* --- 0x80292438: vector length --- */

f32 vector_length(const Vec3f* vector) {
    return fn_80239424(vector);
}

/* --- 0x80292458: squared vector length --- */

f32 vector_squared_length(const Vec3f* vector) {
    return fn_8023940C(vector);
}

/* --- 0x80292478: copy a matrix --- */

/* Copies the matrix `source` into `destination`, or into the current
   matrix-stack entry when `destination` is null. */
void render_matrix_copy(void *destination, void *source) {
    void *selected;

    if (destination != 0) {
        selected = destination;
    } else {
        loaded_position_matrix = 5;
        selected = matrix_stack_top;
    }

    fn_80238B2C(source, selected);
}

/* --- 0x802924BC: add a vector in place (fn_802393A4) --- */

void vector_add_in_place(void* first, void* second) {
    fn_802393A4(first, second, first);
}

/* --- 0x802924E0: translate --- */

void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z)
{
    u8 scratch[0x30];
    void *dst;

    if (matrix != 0) {
        dst = matrix;
    } else {
        loaded_position_matrix = 5;
        dst = matrix_stack_top;
    }
    fn_80238FB4(scratch, x, y, z);
    fn_80238B60(dst, scratch, dst);
}

/* --- 0x80292538: translate by a vector --- */

/* Post-multiplies `matrix` (or the current matrix-stack entry when null) by
   a translation matrix built from `translation` (fn_80238FB4 is PSMTXTrans). */
void render_matrix_translate_by_vector(void *matrix, f32 *translation)
{
    u8 scratch[0x30];
    void *dst;

    if (matrix != 0) {
        dst = matrix;
    } else {
        loaded_position_matrix = 5;
        dst = matrix_stack_top;
    }
    fn_80238FB4(scratch, translation[0], translation[1], translation[2]);
    fn_80238B60(dst, scratch, dst);
}

/* --- 0x8029259C: set to identity --- */

void render_matrix_set_identity(void *value) {
    void *selected;

    if (value != 0) {
        selected = value;
    } else {
        selected = matrix_stack_top;
        loaded_position_matrix = 5;
    }

    fn_80238B00(selected);
}

/* --- 0x802925D4: clear the rotation to identity --- */

void render_matrix_clear_rotation(f32 (*matrix)[4]) {
    f32 (*selected)[4];
    f32 off_diagonal;
    f32 diagonal;

    if (matrix != 0) {
        selected = matrix;
    } else {
        selected = matrix_stack_top;
        loaded_position_matrix = 5;
    }

    diagonal = 1.0f;
    off_diagonal = 0.0f;
    selected[2][2] = diagonal;
    selected[1][2] = off_diagonal;
    selected[0][2] = off_diagonal;
    selected[2][1] = off_diagonal;
    selected[1][1] = diagonal;
    selected[0][1] = off_diagonal;
    selected[2][0] = off_diagonal;
    selected[1][0] = off_diagonal;
    selected[0][0] = diagonal;
}

/* --- 0x8029261C: clear the translation --- */

void render_matrix_clear_translation(f32 *matrix) {
    f32 *selected;
    f32 value;

    if (matrix != 0) {
        selected = matrix;
    } else {
        selected = (f32 *)matrix_stack_top;
        loaded_position_matrix = 5;
    }

    value = 0.0f;
    selected[11] = value;
    selected[7] = value;
    selected[3] = value;
}

/* --- 0x80292648: normalise, returning the length --- */

f32 vector_normalise(f32 *vec) {
    f32 length = fn_80239424(vec);

    if (0.0f != length) {
        fn_802393C8(vec, vec);
    }

    return length;
}

/* --- 0x802926A4: quaternion from Euler angles --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void quaternion_from_euler(s32 *angles, f32 *out) {
    f32 sp1C;
    f32 sp18;
    f32 sp14;
    f32 sp10;
    f32 sp0C;
    f32 sp08;

    angle_sine_and_cosine(angles[0] >> 1, &sp10, &sp1C);
    angle_sine_and_cosine(angles[1] >> 1, &sp0C, &sp18);
    angle_sine_and_cosine(angles[2] >> 1, &sp08, &sp14);

    out[3] = (sp14 * (sp1C * sp18)) + (sp08 * (sp10 * sp0C));
    out[0] = (sp08 * (-sp1C * sp0C)) + (sp14 * (sp10 * sp18));
    out[1] = (sp10 * (sp18 * sp08)) + (sp1C * (sp0C * sp14));
    out[2] = (sp0C * (-sp14 * sp10)) + (sp18 * (sp08 * sp1C));
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802927CC: quaternion from Euler angles, other order --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void quaternion_from_euler_other_order(s32 *angles, f32 *out) {
    f32 sp1C;
    f32 sp18;
    f32 sp14;
    f32 sp10;
    f32 sp0C;
    f32 sp08;

    angle_sine_and_cosine(angles[0] >> 1, &sp10, &sp1C);
    angle_sine_and_cosine(angles[1] >> 1, &sp0C, &sp18);
    angle_sine_and_cosine(angles[2] >> 1, &sp08, &sp14);

    out[3] = (sp14 * (sp1C * sp18)) + (sp08 * (sp10 * sp0C));
    out[0] = (sp08 * (sp1C * sp0C)) + (sp14 * (sp10 * sp18));
    out[1] = (sp10 * (-sp18 * sp08)) + (sp1C * (sp0C * sp14));
    out[2] = (sp0C * (-sp14 * sp10)) + (sp18 * (sp08 * sp1C));
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802928F4: transform a direction by the current matrix --- */

void render_matrix_current_transform_direction(void *source, void *destination) {
    fn_80239194(matrix_stack_top, source, destination);
}

/* --- 0x80292924: pop --- */

s32 render_matrix_pop(void) {
    s32 count = render_matrix_depth - 1;

    if (count < 1) {
        return 0;
    }

    render_matrix_depth = count;
    matrix_stack_top = (void *)((char *)matrix_stack_top - 0x30);
    loaded_position_matrix = 5;
    return 1;
}

/* --- 0x8029295C: push --- */

s32 render_matrix_push(void) {
    if (render_matrix_depth >= render_matrix_capacity) {
        return 0;
    }

    /* Push: duplicate the current matrix into the next stack entry. */
    fn_80238B2C(matrix_stack_top, (void *)((char *)matrix_stack_top + 0x30));
    loaded_position_matrix = 5;
    matrix_stack_top = (void *)((char *)matrix_stack_top + 0x30);
    render_matrix_depth++;
    return 1;
}

/* --- 0x802929C0: rotate the current matrix by a quaternion --- */

void render_matrix_current_rotate_quaternion(void *src) {
    u8 scratch[0x30];
    void *dst;

    fn_80239010(scratch, src);
    dst = matrix_stack_top;
    fn_80238B60(dst, scratch, dst);
    loaded_position_matrix = 5;
}

/* --- 0x80292A00: rotate the current matrix by a vector and an angle --- */

typedef struct Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vec4;

void render_matrix_current_rotate_axis_angle(f32 *src, f32 angle) {
    Vec4 params;
    u8 scratch[0x30];
    Vec4 *params_ptr;
    void *scratch_ptr;
    void *dst;

    params_ptr = &params;
    scratch_ptr = scratch;

    params_ptr->x = src[0];
    params_ptr->y = src[1];
    params_ptr->z = src[2];
    params_ptr->w = angle;

    fn_80239010(scratch_ptr, params_ptr);
    dst = matrix_stack_top;
    fn_80238B60(dst, scratch, dst);
    loaded_position_matrix = 5;
}

/* --- 0x80292A60: Euler rotation into the current matrix --- */

void render_matrix_current_rotate_euler(s32 *angles, s32 repeat_z) {
    u8 scratch[0x30];
    f32 x;
    f32 y;
    f32 z;
    void *dst;

    loaded_position_matrix = 5;
    x = (f32)angles[0];
    y = (f32)angles[1];
    z = (f32)angles[2];

    if (repeat_z == 0 && z != 0.0f) {
        fn_80238D74(scratch, 0x5A, z * 9.587378e-5f);
        dst = matrix_stack_top;
        fn_80238B60(dst, scratch, dst);
    }

    if (y != 0.0f) {
        fn_80238D74(scratch, 0x59, y * 9.587378e-5f);
        dst = matrix_stack_top;
        fn_80238B60(dst, scratch, dst);
    }

    if (x != 0.0f) {
        fn_80238D74(scratch, 0x58, x * 9.587378e-5f);
        dst = matrix_stack_top;
        fn_80238B60(dst, scratch, dst);
    }

    if (repeat_z != 0 && z != 0.0f) {
        fn_80238D74(scratch, 0x5A, z * 9.587378e-5f);
        dst = matrix_stack_top;
        fn_80238B60(dst, scratch, dst);
    }
}

/* --- 0x80292BDC: scale the current matrix by a vector --- */

void render_matrix_current_scale(f32 *src) {
    u8 scratch[0x30];
    void *dst;

    fn_80238FE8(scratch, src[0], src[1], src[2]);
    dst = matrix_stack_top;
    fn_80238B60(dst, scratch, dst);
    loaded_position_matrix = 5;
}

/* --- 0x80292C28: translate the current matrix by a vector --- */

void render_matrix_current_translate(f32 *src) {
    u8 scratch[0x30];
    void *dst;

    fn_80238FB4(scratch, src[0], src[1], src[2]);
    dst = matrix_stack_top;
    fn_80238B60(dst, scratch, dst);
    loaded_position_matrix = 5;
}
