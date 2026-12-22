/*
 * FieldPersistentState: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FIELD_PERSISTENT_STATE_H
#define SKIES_FIELD_PERSISTENT_STATE_H

typedef struct FieldPersistentState {
    unsigned char pad_00[0x38];
    float player_x;
    float player_y;
    float player_z;
    unsigned int player_angle_x;
    unsigned int player_angle_y;
    unsigned int player_angle_z;
    unsigned char pad_50[0x4];
    float ship_x;
    float ship_y;
    float ship_z;
    unsigned int ship_angle_x;
    unsigned int ship_angle_y;
    unsigned int ship_angle_z;
} FieldPersistentState;

_Static_assert(__builtin_offsetof(FieldPersistentState, player_x) == 0x38, "FieldPersistentState +0x38");
_Static_assert(__builtin_offsetof(FieldPersistentState, player_y) == 0x3C, "FieldPersistentState +0x3C");
_Static_assert(__builtin_offsetof(FieldPersistentState, player_z) == 0x40, "FieldPersistentState +0x40");
_Static_assert(__builtin_offsetof(FieldPersistentState, player_angle_x) == 0x44, "FieldPersistentState +0x44");
_Static_assert(__builtin_offsetof(FieldPersistentState, player_angle_y) == 0x48, "FieldPersistentState +0x48");
_Static_assert(__builtin_offsetof(FieldPersistentState, player_angle_z) == 0x4C, "FieldPersistentState +0x4C");
_Static_assert(__builtin_offsetof(FieldPersistentState, ship_x) == 0x54, "FieldPersistentState +0x54");
_Static_assert(__builtin_offsetof(FieldPersistentState, ship_y) == 0x58, "FieldPersistentState +0x58");
_Static_assert(__builtin_offsetof(FieldPersistentState, ship_z) == 0x5C, "FieldPersistentState +0x5C");
_Static_assert(__builtin_offsetof(FieldPersistentState, ship_angle_x) == 0x60, "FieldPersistentState +0x60");
_Static_assert(__builtin_offsetof(FieldPersistentState, ship_angle_y) == 0x64, "FieldPersistentState +0x64");
_Static_assert(__builtin_offsetof(FieldPersistentState, ship_angle_z) == 0x68, "FieldPersistentState +0x68");

#endif
