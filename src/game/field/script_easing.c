/*
 * script_easing: easing curves the script's moves and turns use..
 */

/* fdlibm_compat.h's inline functions take the state they are included under: fused,
 * as in bezier_handles_smooth's file, their one user here (decision 0013). */
#pragma STDC FP_CONTRACT ON
#include "fdlibm_compat.h"
#include "vec3f.h"
#pragma STDC FP_CONTRACT OFF

typedef signed int s32;
typedef float f32;

typedef float Matrix4x4[4][4];

extern Vec3f point_back_offset_vector;

extern double fn_802622D8(double value);
extern double fn_80262840(double value);
extern double fn_802629B0(double y, double x);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(Matrix4x4 matrix, const void *input, void *output);
extern void render_matrix_rotate_zyx(Matrix4x4 matrix, s32 x, s32 y, s32 z);
extern void render_matrix_set_identity(Matrix4x4 matrix);

f32 easing_ratio(f32 value, f32 duration, s32 mode);
void bezier_handles_smooth(Vec3f *prev, Vec3f *point, Vec3f *next);
void bezier_cubic_evaluate(f32 time, f32 duration, const Vec3f *a, const Vec3f *b, const Vec3f *c, const Vec3f *d, Vec3f *out);
void bezier_handles_from_points(s32 count, Vec3f **points, Vec3f **outputs);
void points_to_rotation(Vec3f *from, Vec3f *to, s32 rotation[3]);
void direction_to_rotation(Vec3f *vector, s32 rotation[3]);
void vector_rotate_by_angles(const void *input, void *output, s32 x, s32 y, s32 z);
void point_back_along_rotation(const Vec3f *input, const s32 *rotation, Vec3f *output, f32 z);

/* --- 0x80212A78: eased progress of a time within a duration --- */

/*
 * easing_ratio: eased progress of a time within a duration.
 *
 * Game: clamps to 0 and 1; mode 0 linear, 1 and 2 squared sine and cosine curves that ease in or
 *   out around the midpoint, 3 a squared cosine ease in and out; other modes answer 0.
 * In: time, duration, mode.
 * Out: 0 to 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
f32 easing_ratio(f32 value, f32 duration, s32 mode)
{
    f32 ratio;
    f32 result;

    if (value < 0.0f) {
        return 0.0f;
    }
    if (value > duration) {
        return 1.0f;
    }

    switch (mode) {
    case 0:
        return value / duration;

    case 1:
        if (value <= 0.5f * duration) {
            ratio = value / duration;
            result = (f32)(1.0 -
                           fn_802622D8(1.570796f * ratio));
            return result * result;
        } else {
            ratio = value / duration;
            result = (f32)(1.0 -
                           fn_80262840(
                               1.570796f * (1.0f - ratio)));
            return result * result;
        }

    case 2:
        if (value <= 0.5f * duration) {
            ratio = value / duration;
            result = (f32)fn_80262840(1.570796f * ratio);
            return result * result;
        } else {
            ratio = value / duration;
            result = (f32)fn_802622D8(
                1.570796f * (1.0f - ratio));
            return result * result;
        }

    case 3:
        if (value <= 0.5f * duration) {
            double angle;

            ratio = value / duration;
            angle = fn_802622D8(3.141592f * ratio);
            result = (f32)(0.5 - 0.5 * angle);
            return result * result;
        } else {
            double angle;

            ratio = value / duration;
            angle = fn_80262840(3.141592f *
                                (ratio - 0.5f));
            result = (f32)(0.5 + 0.5 * angle);
            return result * result;
        }

    default:
        return 0.0f;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80212C04: smooth the two handles around a path point --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

#pragma STDC FP_CONTRACT ON /* skies: on */

static inline f32 vec_length(const Vec3f *v)
{
    return fdlibm_sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}

static inline void vec_normalize(const Vec3f *v, Vec3f *out)
{
    f32 length = vec_length(v);

    if (length != 0.0f) {
        out->x = v->x / length;
        out->y = v->y / length;
        out->z = v->z / length;
    } else {
        out->x = out->y = out->z = 0.0f;
    }
}

static inline void vec_scale_to(const Vec3f *dir, const Vec3f *ref, Vec3f *out)
{
    f32 length = vec_length(dir);

    if (length != 0.0f) {
        f32 scale = vec_length(ref) / length;

        out->x = dir->x * scale;
        out->y = dir->y * scale;
        out->z = dir->z * scale;
    } else {
        out->x = out->y = out->z = 0.0f;
    }
}

/*
 * bezier_handles_smooth: smooth the two handles around a path point.
 *
 * Game: sets the handles before and after a point along the average of the incoming and outgoing
 *   directions, each as long as its own segment.
 * In: previous handle, point, next handle.
 * Out: none.
 * Side effects: writes both handles.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void bezier_handles_smooth(Vec3f *prev, Vec3f *point, Vec3f *next)
{
    Vec3f in_dir;
    Vec3f out_dir;
    Vec3f *in_view = &in_dir;
    Vec3f *out_view = &out_dir;
    Vec3f in_unit;
    Vec3f out_unit;
    Vec3f mid;

    {
        f32 px = point->x;
        f32 py = point->y;
        f32 pz = point->z;
        f32 qx = prev->x;
        f32 qy = prev->y;
        f32 qz = prev->z;

        in_dir.z = pz - qz;
        in_dir.y = py - qy;
        in_dir.x = px - qx;
    }
    {
        f32 nx = next->x;
        f32 ny = next->y;
        f32 nz = next->z;
        f32 px = point->x;
        f32 py = point->y;
        f32 pz = point->z;

        out_dir.z = nz - pz;
        out_dir.y = ny - py;
        out_dir.x = nx - px;
    }
    vec_normalize(in_view, &in_unit);
    vec_normalize(out_view, &out_unit);
    mid.x = 0.5f * (in_unit.x + out_unit.x);
    mid.y = 0.5f * (in_unit.y + out_unit.y);
    mid.z = 0.5f * (in_unit.z + out_unit.z);
    vec_scale_to(&mid, in_view, in_view);
    vec_scale_to(&mid, out_view, out_view);
    {
        f32 px = point->x;
        f32 py = point->y;
        f32 pz = point->z;
        f32 ix = in_view->x;
        f32 iy = in_view->y;
        f32 iz = in_view->z;

        prev->z = pz - iz;
        prev->y = py - iy;
        prev->x = px - ix;
    }
    {
        f32 px = point->x;
        f32 py = point->y;
        f32 pz = point->z;
        f32 ox = out_view->x;
        f32 oy = out_view->y;
        f32 oz = out_view->z;

        next->z = pz + oz;
        next->y = py + oy;
        next->x = px + ox;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */
#pragma STDC FP_CONTRACT OFF

/* --- 0x80213178: point on a cubic Bezier segment --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * bezier_cubic_evaluate: point on a cubic Bezier segment.
 *
 * Game: evaluates the four control points at time / duration (the weights are computed
 *   unnormalised and divided by duration cubed); the ends answer the first and last point.
 * In: time, duration, four points, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void bezier_cubic_evaluate(f32 time, f32 duration, const Vec3f *a, const Vec3f *b,
                 const Vec3f *c, const Vec3f *d, Vec3f *out)
{
    f32 delta;
    f32 delta2;
    f32 delta3;
    f32 time_delta;
    f32 time2;
    f32 time2_delta;
    f32 time3;
    f32 weight_b;
    f32 weight_c;
    f32 x;
    f32 y;
    f32 z;
    f32 magnitude;

    delta = duration - time;
    time_delta = time * delta;
    delta2 = delta * delta;
    delta3 = delta * delta2;

    if (time <= 0.0f) {
        out->x = a->x;
        out->y = a->y;
        out->z = a->z;
        return;
    }
    if (time >= duration) {
        out->x = d->x;
        out->y = d->y;
        out->z = d->z;
        return;
    }

    x = a->x * delta3;
    y = a->y * delta3;
    time2 = time * time;
    z = a->z * delta3;
    weight_b = 3.0f * (delta * time_delta);
    time2_delta = time_delta * time;

    x = b->x * weight_b + x;
    y = b->y * weight_b + y;
    z = b->z * weight_b + z;

    weight_c = 3.0f * time2_delta;
    x = c->x * weight_c + x;
    y = c->y * weight_c + y;
    z = c->z * weight_c + z;

    time3 = time * time2;
    x = d->x * time3 + x;
    y = d->y * time3 + y;
    z = d->z * time3 + z;

    if (0.0f == duration) {
        out->x = x;
        out->y = y;
        out->z = z;
        return;
    }

    if (x < 0.0f) {
        magnitude = -x;
    } else {
        magnitude = x;
    }
    if (magnitude > 0.01f) {
        x = x / duration / duration / duration;
    } else {
        x = d->x;
    }
    out->x = x;

    if (y < 0.0f) {
        magnitude = -y;
    } else {
        magnitude = y;
    }
    if (magnitude > 0.01f) {
        y = y / duration / duration / duration;
    } else {
        y = d->y;
    }
    out->y = y;

    if (z < 0.0f) {
        magnitude = -z;
    } else {
        magnitude = z;
    }
    if (magnitude > 0.01f) {
        z = z / duration / duration / duration;
    } else {
        z = d->z;
    }
    out->z = z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8021331C: build the Bezier handles of a path --- */

/*
 * bezier_handles_from_points: build the Bezier handles of a path.
 *
 * Game: for each pair of neighbouring points sets two handles a third of the way from either end,
 *   then smooths the handles around every interior point (bezier_handles_smooth).
 * In: count, points, handles.
 * Out: none.
 * Side effects: writes the handles.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void bezier_handles_from_points(s32 count, Vec3f **points, Vec3f **outputs)
{
    Vec3f **point;
    Vec3f **output;
    s32 i;

    point = points;
    output = outputs;
    for (i = 0; i < count - 1; i++) {
        output[0]->x = 0.33333334f *
                       (2.0f * point[0]->x + point[1]->x);
        output[0]->y = 0.33333334f *
                       (2.0f * point[0]->y + point[1]->y);
        output[0]->z = 0.33333334f *
                       (2.0f * point[0]->z + point[1]->z);

        output[1]->x = 0.33333334f *
                       (2.0f * point[1]->x + point[0]->x);
        output[1]->y = 0.33333334f *
                       (2.0f * point[1]->y + point[0]->y);
        output[1]->z = 0.33333334f *
                       (2.0f * point[1]->z + point[0]->z);

        point++;
        output += 2;
    }

    for (i = 1; i < count - 1; i++) {
        bezier_handles_smooth(outputs[2 * i - 1], points[i], outputs[2 * i]);
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80213478: pitch and yaw from one point toward another --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * points_to_rotation: pitch and yaw from one point toward another.
 *
 * Game: atan2 of the height against the horizontal distance and of x against z, in angle units;
 *   roll 0.
 * In: from, to, output rotation.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void points_to_rotation(Vec3f *from, Vec3f *to, s32 rotation[3]) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 horizontal;
    f32 total;
    f32 angle;
    f32 scaled;
    s32 result;

    if (from != 0 && to != 0 && rotation != 0) {
        dx = to->x - from->x;
        dz = to->z - from->z;
        dy = to->y - from->y;
        horizontal = (f32)(dx * dx) + (f32)(dz * dz);
        total = horizontal + dy * dy;
        if (0.0f == total) {
            rotation[1] = 0;
            rotation[0] = 0;
            goto clear_third;
        }

        horizontal = math_signed_sqrt(horizontal);
        angle = (f32)fn_802629B0(-dy, horizontal);
        scaled = 10430.381f * angle;
        result = (s32)scaled;
        rotation[0] = result;

        if (0.0f == dx && 0.0f == dz) {
            rotation[1] = 0;
            goto clear_third;
        }

        angle = (f32)fn_802629B0(dx, dz);
        scaled = 10430.381f * angle;
        result = (s32)scaled;
        rotation[1] = result;

clear_third:
        rotation[2] = 0;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802135B4: pitch and yaw of a direction --- */

/*
 * direction_to_rotation: pitch and yaw of a direction.
 *
 * Game: atan2 of the height against the horizontal length and of x against z, in angle units; roll
 *   0.
 * In: direction, output rotation.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void direction_to_rotation(Vec3f *vector, s32 rotation[3]) {
    f32 horizontal;
    f32 total;
    f32 angle;
    f32 scaled;
    s32 result;

    horizontal = vector->x * vector->x + vector->z * vector->z;
    total = horizontal + vector->y * vector->y;
    if (0.0f == total) {
        rotation[1] = 0;
        rotation[0] = 0;
        goto clear_third;
    }

    horizontal = math_signed_sqrt(horizontal);
    angle = (f32)fn_802629B0(-vector->y, horizontal);
    scaled = 10430.381f * angle;
    result = (s32)scaled;
    rotation[0] = result;

    if (0.0f == vector->x && 0.0f == vector->z) {
        rotation[1] = 0;
        goto clear_third;
    }

    angle = (f32)fn_802629B0(vector->x, vector->z);
    scaled = 10430.381f * angle;
    result = (s32)scaled;
    rotation[1] = result;

clear_third:
    rotation[2] = 0;
}

/* --- 0x802136A8: rotate a vector by three angles --- */

/*
 * vector_rotate_by_angles: rotate a vector by three angles.
 *
 * Game: builds a z, y, x rotation matrix and transforms the vector; does nothing when either
 *   pointer is 0.
 * In: input, output, x, y, z angles.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void vector_rotate_by_angles(const void *input, void *output, s32 x, s32 y, s32 z)
{
    Matrix4x4 matrix;

    if (input != 0 && output != 0) {
        render_matrix_set_identity(matrix);
        render_matrix_rotate_zyx(matrix, x, y, z);
        render_matrix_transform_point(matrix, input, output);
    }
}

/* --- 0x80213718: point a distance behind another along a rotation --- */

static inline void ApplyRotation(const void *input, void *output,
                                 s32 x, s32 y, s32 z)
{
    Matrix4x4 matrix;

    if (input != 0 && output != 0) {
        render_matrix_set_identity(matrix);
        render_matrix_rotate_zyx(matrix, x, y, z);
        render_matrix_transform_point(matrix, input, output);
    }
}

/*
 * point_back_along_rotation: point a distance behind another along a rotation.
 *
 * Game: rotates (0, 0, distance) by the rotation and subtracts it from the point: where a camera
 *   sits behind its target.
 * In: point, rotation, output, distance.
 * Out: none.
 * Side effects: writes the output and point_back_offset_vector.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void point_back_along_rotation(const Vec3f *input, const s32 *rotation, Vec3f *output,
                 f32 z)
{
    Vec3f rotated;

    if (rotation != 0) {
        point_back_offset_vector.z = z;
        ApplyRotation(&point_back_offset_vector, &rotated, rotation[0], rotation[1],
                      rotation[2]);
        output->x = input->x - rotated.x;
        output->y = input->y - rotated.y;
        output->z = input->z - rotated.z;
    }
}
