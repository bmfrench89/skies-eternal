/*
 * mtx_trig: the SDK's matrix and quaternion calls that take a sine, with the game's own.
 *
 * aurora's C_MTXRotRad, C_MTXRotAxisRad and C_QUATSlerp take their sines and cosines from
 * the host's sinf, cosf and acosf, whose last bits differ from one host to another. Retail
 * takes them from MSL's fdlibm (fn_80262A10 and its neighbours, src/sdk/msl_math.c). The
 * walk turns the stick by a rotation matrix (player_stick_move_pitched), so a velocity one
 * bit apart on the Vita parted its replays from the Mac's. config/bridge.json hands these
 * three calls here.
 */
#pragma STDC FP_CONTRACT OFF

#include <dolphin/mtx.h>

extern float fn_80262A10(float value); /* sinf */
extern float fn_80262A34(float value); /* cosf */
extern float fn_80262A58(float value); /* acosf */

/* --- 0x80238D74: PSMTXRotRad --- */

/*
 * PSMTXRotRad: a rotation about the x, y or z axis.
 * Game: the field's and the renderer's turns (render_matrix_rotate_zyx and the rest).
 * In: matrix, axis ('x', 'y' or 'z', either case), angle in radians.
 * Out: none.
 * Side effects: writes the matrix.
 * Confirmed: the decomp's fn_80238D74.c (sine and cosine from fn_80262A10 and fn_80262A34, then
 *   PSMTXRotTrig, which aurora's C_MTXRotTrig is); session 6's walk the same on the Mac and in the
 *   Vita emulator.
 */
void fn_80238D74(f32 (*matrix)[4], int axis, f32 angle) {
    const f32 sine = fn_80262A10(angle);
    const f32 cosine = fn_80262A34(angle);

    C_MTXRotTrig(matrix, (char)axis, sine, cosine);
}

/* --- 0x80238F44: PSMTXRotAxisRad --- */

/*
 * PSMTXRotAxisRad: a rotation about an axis.
 * Game: its one caller in the game.
 * In: matrix, axis (normalized here), angle in radians.
 * Out: none.
 * Side effects: writes the matrix.
 * Confirmed: the decomp's fn_80238F44.c (sine and cosine from fn_80262A10 and fn_80262A34, then
 *   PSMTXRotAxisTrig); the matrix is aurora's C_MTXRotAxisRad's from there.
 */
void fn_80238F44(f32 (*matrix)[4], const Vec *axis, f32 angle) {
    const f32 s = fn_80262A10(angle);
    const f32 c = fn_80262A34(angle);
    const f32 t = 1 - c;
    Vec n;
    f32 x, y, z;

    C_VECNormalize(axis, &n);
    x = n.x;
    y = n.y;
    z = n.z;
    {
#pragma STDC FP_CONTRACT ON /* as aurora's own file is built: clang's default */
        matrix[0][0] = (c + (t * (x * x)));
        matrix[0][1] = (y * (t * x)) - (s * z);
        matrix[0][2] = (z * (t * x)) + (s * y);
        matrix[0][3] = 0;
        matrix[1][0] = ((y * (t * x)) + (s * z));
        matrix[1][1] = (c + (t * (y * y)));
        matrix[1][2] = ((z * (t * y)) - (s * x));
        matrix[1][3] = 0;
        matrix[2][0] = ((z * (t * x)) - (s * y));
        matrix[2][1] = ((z * (t * y)) + (s * x));
        matrix[2][2] = (c + (t * (z * z)));
        matrix[2][3] = 0;
    }
}

/* --- 0x802394C4: C_QUATSlerp --- */

/*
 * C_QUATSlerp: the spherical blend of two quaternions.
 * Game: its one caller in the game.
 * In: start, end, result, amount (0 gives start, 1 end).
 * Out: none.
 * Side effects: writes the result.
 * Confirmed: the decomp's fn_802394C4.c (unfused, as retail built it).
 */
void fn_802394C4(const Quaternion *start, const Quaternion *end, Quaternion *result, f32 amount) {
    f32 start_ratio;
    f32 end_ratio;
    f32 direction = 1.0f;
    f32 cosine = start->x * end->x + start->y * end->y + start->z * end->z + start->w * end->w;

    if (cosine < 0.0f) {
        cosine = -cosine;
        direction = -direction;
    }
    if (cosine <= 0.9999899864196777f) {
        const f32 angle = fn_80262A58(cosine);
        const f32 sine = fn_80262A10(angle);

        start_ratio = fn_80262A10((1.0f - amount) * angle) / sine;
        end_ratio = fn_80262A10(amount * angle) / sine;
        direction *= end_ratio;
    } else {
        start_ratio = 1.0f - amount;
        direction *= amount;
    }
    result->x = start_ratio * start->x + direction * end->x;
    result->y = start_ratio * start->y + direction * end->y;
    result->z = start_ratio * start->z + direction * end->z;
    result->w = start_ratio * start->w + direction * end->w;
}
