/*
 * CommandCameraWork: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_COMMAND_CAMERA_WORK_H
#define SKIES_COMMAND_CAMERA_WORK_H

#include "guest.h"

typedef struct CommandCameraWork {
    short counter;
    unsigned char pad_02[0x2];
    GuestPtr target;
    float progress;
    float step;
    unsigned char index;
    unsigned char pad_11[0x3];
    GuestPtr target_14;
    unsigned char pad_18[0x38];
    unsigned int flags_50;
    unsigned char pad_54[0x98];
    unsigned int flags_EC;
    unsigned int flags_F0;
    unsigned char pad_F4[0x70];
    float value_164;
} CommandCameraWork;

_Static_assert(__builtin_offsetof(CommandCameraWork, counter) == 0x0, "CommandCameraWork +0x0");
_Static_assert(__builtin_offsetof(CommandCameraWork, target) == 0x4, "CommandCameraWork +0x4");
_Static_assert(__builtin_offsetof(CommandCameraWork, progress) == 0x8, "CommandCameraWork +0x8");
_Static_assert(__builtin_offsetof(CommandCameraWork, step) == 0xC, "CommandCameraWork +0xC");
_Static_assert(__builtin_offsetof(CommandCameraWork, index) == 0x10, "CommandCameraWork +0x10");
_Static_assert(__builtin_offsetof(CommandCameraWork, target_14) == 0x14, "CommandCameraWork +0x14");
_Static_assert(__builtin_offsetof(CommandCameraWork, flags_50) == 0x50, "CommandCameraWork +0x50");
_Static_assert(__builtin_offsetof(CommandCameraWork, flags_EC) == 0xEC, "CommandCameraWork +0xEC");
_Static_assert(__builtin_offsetof(CommandCameraWork, flags_F0) == 0xF0, "CommandCameraWork +0xF0");
_Static_assert(__builtin_offsetof(CommandCameraWork, value_164) == 0x164, "CommandCameraWork +0x164");

#endif
