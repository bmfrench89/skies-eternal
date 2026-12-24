/*
 * FieldCameraState: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FIELD_CAMERA_STATE_H
#define SKIES_FIELD_CAMERA_STATE_H

typedef struct FieldCameraState {
    union { unsigned char mode; signed char mode_s8; };
    union { unsigned char flag_01; signed char flag_01_s8; };
    union { short flags_02; unsigned short flags_02_u16; };
    float scalar0_04;
    float scalar1_08;
    float scalar2_0C;
    float speed;
    float height;
    float scale;
    float scalar0_1C;
    float scalar1_20;
    float scalar2_24;
    float scalar0_28;
    float scalar1_2C;
    float scalar2_30;
    int value0_34;
    int value1_38;
    int value2_3C;
    int rotation[3];
    float scalar;
    float scalar_50;
    float scalar_54;
    short value_58;
    short angle;
    float scalar_5C;
    short value_60;
    short value1_62;
    float scalar_64;
    short value0_68;
    short value1_6A;
    float scalar_6C;
} FieldCameraState;

_Static_assert(__builtin_offsetof(FieldCameraState, mode) == 0x0, "FieldCameraState +0x0");
_Static_assert(__builtin_offsetof(FieldCameraState, flag_01) == 0x1, "FieldCameraState +0x1");
_Static_assert(__builtin_offsetof(FieldCameraState, flags_02) == 0x2, "FieldCameraState +0x2");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar0_04) == 0x4, "FieldCameraState +0x4");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar1_08) == 0x8, "FieldCameraState +0x8");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar2_0C) == 0xC, "FieldCameraState +0xC");
_Static_assert(__builtin_offsetof(FieldCameraState, speed) == 0x10, "FieldCameraState +0x10");
_Static_assert(__builtin_offsetof(FieldCameraState, height) == 0x14, "FieldCameraState +0x14");
_Static_assert(__builtin_offsetof(FieldCameraState, scale) == 0x18, "FieldCameraState +0x18");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar0_1C) == 0x1C, "FieldCameraState +0x1C");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar1_20) == 0x20, "FieldCameraState +0x20");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar2_24) == 0x24, "FieldCameraState +0x24");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar0_28) == 0x28, "FieldCameraState +0x28");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar1_2C) == 0x2C, "FieldCameraState +0x2C");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar2_30) == 0x30, "FieldCameraState +0x30");
_Static_assert(__builtin_offsetof(FieldCameraState, value0_34) == 0x34, "FieldCameraState +0x34");
_Static_assert(__builtin_offsetof(FieldCameraState, value1_38) == 0x38, "FieldCameraState +0x38");
_Static_assert(__builtin_offsetof(FieldCameraState, value2_3C) == 0x3C, "FieldCameraState +0x3C");
_Static_assert(__builtin_offsetof(FieldCameraState, rotation) == 0x40, "FieldCameraState +0x40");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar) == 0x4C, "FieldCameraState +0x4C");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar_50) == 0x50, "FieldCameraState +0x50");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar_54) == 0x54, "FieldCameraState +0x54");
_Static_assert(__builtin_offsetof(FieldCameraState, value_58) == 0x58, "FieldCameraState +0x58");
_Static_assert(__builtin_offsetof(FieldCameraState, angle) == 0x5A, "FieldCameraState +0x5A");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar_5C) == 0x5C, "FieldCameraState +0x5C");
_Static_assert(__builtin_offsetof(FieldCameraState, value_60) == 0x60, "FieldCameraState +0x60");
_Static_assert(__builtin_offsetof(FieldCameraState, value1_62) == 0x62, "FieldCameraState +0x62");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar_64) == 0x64, "FieldCameraState +0x64");
_Static_assert(__builtin_offsetof(FieldCameraState, value0_68) == 0x68, "FieldCameraState +0x68");
_Static_assert(__builtin_offsetof(FieldCameraState, value1_6A) == 0x6A, "FieldCameraState +0x6A");
_Static_assert(__builtin_offsetof(FieldCameraState, scalar_6C) == 0x6C, "FieldCameraState +0x6C");

#endif
