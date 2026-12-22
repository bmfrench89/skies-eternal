/*
 * FieldCameraGate: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FIELD_CAMERA_GATE_H
#define SKIES_FIELD_CAMERA_GATE_H

typedef struct FieldCameraGate {
    short kind;
    short flags_02;
    unsigned char pad_04[0x104];
    int field_108;
    unsigned char pad_10C[0x1C];
    int field_128;
    unsigned char tail_12C[0x204];
} FieldCameraGate;

_Static_assert(__builtin_offsetof(FieldCameraGate, kind) == 0x0, "FieldCameraGate +0x0");
_Static_assert(__builtin_offsetof(FieldCameraGate, flags_02) == 0x2, "FieldCameraGate +0x2");
_Static_assert(__builtin_offsetof(FieldCameraGate, field_108) == 0x108, "FieldCameraGate +0x108");
_Static_assert(__builtin_offsetof(FieldCameraGate, field_128) == 0x128, "FieldCameraGate +0x128");

#endif
