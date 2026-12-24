/*
 * CameraProjection: the record at camera_projection.
 * The camera's projection (field of view, near and far, scale)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto camera_projection itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_CAMERA_PROJECTION_H
#define SKIES_CAMERA_PROJECTION_H

typedef struct CameraProjection {
    unsigned char pad_00[0x8];
    float center_x;
    float center_y;
    unsigned char pad_10[0x8];
    float scale;
    unsigned char pad_1C[0xC];
    float width;
    float height;
} CameraProjection;

_Static_assert(__builtin_offsetof(CameraProjection, center_x) == 0x8, "camera_projection +0x8");
_Static_assert(__builtin_offsetof(CameraProjection, center_y) == 0xC, "camera_projection +0xC");
_Static_assert(__builtin_offsetof(CameraProjection, scale) == 0x18, "camera_projection +0x18");
_Static_assert(__builtin_offsetof(CameraProjection, width) == 0x28, "camera_projection +0x28");
_Static_assert(__builtin_offsetof(CameraProjection, height) == 0x2C, "camera_projection +0x2C");

#endif
