/*
 * ShipMultiSeState: what ship_multi_se_state points at.
 * The multi-SE state: its group, number and handle
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto ship_multi_se_state itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SHIP_MULTI_SE_STATE_H
#define SKIES_SHIP_MULTI_SE_STATE_H

typedef struct ShipMultiSeState {
    int group;
    int number;
    int loading;
    unsigned char pad_0C[0x4];
    void *sound;
    char field_10_18[128];
} ShipMultiSeState;

_Static_assert(__builtin_offsetof(ShipMultiSeState, group) == 0x0, "ship_multi_se_state +0x0");
_Static_assert(__builtin_offsetof(ShipMultiSeState, number) == 0x4, "ship_multi_se_state +0x4");
_Static_assert(__builtin_offsetof(ShipMultiSeState, loading) == 0x8, "ship_multi_se_state +0x8");
_Static_assert(__builtin_offsetof(ShipMultiSeState, sound) == 0x10, "ship_multi_se_state +0x10");
_Static_assert(__builtin_offsetof(ShipMultiSeState, field_10_18) == 0x18, "ship_multi_se_state +0x18");

#endif
