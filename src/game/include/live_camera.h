/*
 * LiveCamera: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_LIVE_CAMERA_H
#define SKIES_LIVE_CAMERA_H

#include "vec3f.h"

#include "guest.h"

typedef struct LiveCamera {
    int mode;
    int id_04;
    GuestPtr eye_08;
    GuestPtr rotation;
    Vec3f position;
    unsigned int rotation_x;
    union { unsigned int rotation_y; int rotation_y_s32; };
    unsigned int rotation_z;
    unsigned char pad_28[0xC];
    unsigned int roll;
    float fov;
    float y_scale_3C;
    int y_angle;
    float x_scale;
    int x_angle;
    int steps;
    float current_50;
    float target;
} LiveCamera;

_Static_assert(__builtin_offsetof(LiveCamera, mode) == 0x0, "LiveCamera +0x0");
_Static_assert(__builtin_offsetof(LiveCamera, id_04) == 0x4, "LiveCamera +0x4");
_Static_assert(__builtin_offsetof(LiveCamera, eye_08) == 0x8, "LiveCamera +0x8");
_Static_assert(__builtin_offsetof(LiveCamera, rotation) == 0xC, "LiveCamera +0xC");
_Static_assert(__builtin_offsetof(LiveCamera, position) == 0x10, "LiveCamera +0x10");
_Static_assert(__builtin_offsetof(LiveCamera, rotation_x) == 0x1C, "LiveCamera +0x1C");
_Static_assert(__builtin_offsetof(LiveCamera, rotation_y) == 0x20, "LiveCamera +0x20");
_Static_assert(__builtin_offsetof(LiveCamera, rotation_z) == 0x24, "LiveCamera +0x24");
_Static_assert(__builtin_offsetof(LiveCamera, roll) == 0x34, "LiveCamera +0x34");
_Static_assert(__builtin_offsetof(LiveCamera, fov) == 0x38, "LiveCamera +0x38");
_Static_assert(__builtin_offsetof(LiveCamera, y_scale_3C) == 0x3C, "LiveCamera +0x3C");
_Static_assert(__builtin_offsetof(LiveCamera, y_angle) == 0x40, "LiveCamera +0x40");
_Static_assert(__builtin_offsetof(LiveCamera, x_scale) == 0x44, "LiveCamera +0x44");
_Static_assert(__builtin_offsetof(LiveCamera, x_angle) == 0x48, "LiveCamera +0x48");
_Static_assert(__builtin_offsetof(LiveCamera, steps) == 0x4C, "LiveCamera +0x4C");
_Static_assert(__builtin_offsetof(LiveCamera, current_50) == 0x50, "LiveCamera +0x50");
_Static_assert(__builtin_offsetof(LiveCamera, target) == 0x54, "LiveCamera +0x54");

#endif
