/*
 * --dreamcast-fog (docs/restorations.md): the scene fog Legends turns off, drawn as the Dreamcast
 * draws it.
 *
 * Scene scripts set the field's fog with fade_mode_on (script_cmd_fade_mode_on): a colour and
 * two planes, the height and the width (negative depths), with the fog's amount at each,
 * `start` and `end`. The Dreamcast builds its PowerVR fog table from them (US 1ST_READ.BIN,
 * 0x8C0CC634): 128 entries, each the amount at its depth, `start` nearer than the height plane,
 * `end` beyond the width plane and the straight line between them, whichever way it runs.
 * Legends draws the same layer with GX's fog (fade_layer_apply_fog), which only rises with
 * depth, so it turns the fog off where `end` is not above `start`: a fog that thins with
 * distance, or one of the same amount at every depth. The opening's night flight over the
 * clouds (me201a) asks for the first, 1 at the camera and 0 at 2000; burning Nasr at night
 * (me013f), Alfonso's escape after the opening (me101c) and the Black Spell pirates' ship
 * (me559a), among others, the second. The scripts are the same on both discs; it is the code
 * that differs.
 *
 * GX has one fog that can stand in: a linear fog, a straight line in depth clamped to 0 and 1.
 * The Dreamcast's line goes on as `start` and `end` past its planes, so a GX line matches it
 * only where those holds fall outside the camera's range or land on 0 or 1:
 * - a fog that falls to nothing is the Dreamcast's own line, its planes the other way round;
 *   nearer than the height plane the Dreamcast holds `start` while GX goes on rising, so it
 *   matches only when the height plane is near the camera's near plane;
 * - a fog of the same amount at every depth is a line so nearly flat that it changes by a
 *   five-hundredth over the camera's whole range (from its near plane to its far one);
 * - a fog that thins to an amount above nothing, or holds an amount below full up to a plane
 *   and then falls, has no GX line, and stays as Legends has it;
 * - a fog gone within a few units of the camera (NEAR_BAND) stays as Legends has it too.
 * skies_dreamcast_fog_ramp works this out for each layer as fade_layer_apply_fog draws it, and
 * takes the GX fog only when it is within a hundredth of the Dreamcast's table at every depth
 * the camera draws (the curves are straight between their corners, so the corners are enough).
 * Which scenes that takes, and which it leaves, is in docs/restorations.md.
 *
 * Confirmed: the fade layer's values traced in runs of the scenes, the Dreamcast's routine read
 * from its code, and the fog's amount per pixel compared with Flycast's (US disc 1) in the
 * opening, me013f, me101c, me204a and me559a (docs/restorations.md, 2026-12-20).
 */

#include <math.h>

#include "../../host/platform.h"

static int enabled;

/* A fog that is gone within this distance covers only what is drawn right against the camera
 * (me204a's sand haze), which the Dreamcast leaves unfogged: Flycast shows such a layer
 * changing no pixel, where GX darkens the haze by up to 0.58. The opening's layers that thin
 * with distance reach 100 and 2000, and stay taken. */
#define NEAR_BAND 10.0f

void skies_dreamcast_fog_enable(int on) { enabled = on; }

static float clamp01(float value) { return value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value; }

/* The Dreamcast's amount at distance z: start to the height plane, end from the width plane,
 * the straight line between. */
static float dreamcast_amount(float start, float end, float height, float width, float z) {
    if (z <= height) {
        return clamp01(start);
    }
    if (z >= width) {
        return clamp01(end);
    }
    return clamp01(start + (end - start) * (z - height) / (width - height));
}

/* GX's linear fog at distance z: 0 at fog_start, 1 at fog_end, clamped. */
static float gx_amount(float fog_start, float fog_end, float z) {
    return clamp01((z - fog_start) / (fog_end - fog_start));
}

/* In: a layer's amounts at its planes and the planes (negative depths, as fade_mode_on sets
 * them), and the camera's near and far distances. Out: 1 with the GX linear fog's planes (0 at
 * fog_start, 1 at fog_end) when --dreamcast-fog is on and that line is within a hundredth of the
 * Dreamcast's table over the camera's range; else 0. */
int skies_dreamcast_fog_ramp(float start, float end, float height, float width, float near_z, float far_z,
                             float *fog_start, float *fog_end) {
    float far_plane;
    float near_plane;
    float slope;
    float middle;
    float corners[6];
    float worst;
    int i;

    if (!enabled || (start <= 0.0f && end <= 0.0f) || !(near_z > 0.0f) || !(far_z > near_z)) {
        return 0;
    }
    /* The Dreamcast's clamps (0x8C0CC634): the width plane at least 1 away, the height plane
     * at least a 256th of it; as distances. */
    far_plane = width > -1.0f ? 1.0f : -width;
    near_plane = -height < far_plane * 0.00390625f ? far_plane * 0.00390625f : -height;
    if (start != end) {
        if (!(far_plane > near_plane)) {
            return 0; /* a step at one plane: no line */
        }
        if (start > end && far_plane < NEAR_BAND) {
            return 0; /* gone within a few units: only the layers against the camera */
        }
        /* The Dreamcast's line: `start` at the height plane, `end` at the width plane. */
        slope = (end - start) / (far_plane - near_plane);
        *fog_start = near_plane - start / slope;
        *fog_end = near_plane + (1.0f - start) / slope;
    } else {
        /* The same amount everywhere: a line rising by a five-hundredth from the camera's near
         * plane to its far one, through the amount at the middle. */
        slope = 0.002f / (far_z - near_z);
        middle = 0.5f * (near_z + far_z);
        *fog_start = middle - start / slope;
        *fog_end = middle + (1.0f - start) / slope;
    }
    /* Both curves are straight between their corners, so the worst difference is at one. */
    corners[0] = near_z;
    corners[1] = far_z;
    corners[2] = near_plane;
    corners[3] = far_plane;
    corners[4] = *fog_start;
    corners[5] = *fog_end;
    worst = 0.0f;
    for (i = 0; i < 6; i++) {
        float z = corners[i];
        float difference;

        if (z < near_z || z > far_z) {
            continue;
        }
        difference = fabsf(dreamcast_amount(start, end, near_plane, far_plane, z) -
                           gx_amount(*fog_start, *fog_end, z));
        if (difference > worst) {
            worst = difference;
        }
    }
    return worst <= 0.01f;
}
