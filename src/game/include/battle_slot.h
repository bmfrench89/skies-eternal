/*
 * A battle slot's motion record: battle_slots[12], 0x10 bytes each, retail layout
 * (battle_access.c, "the slots' motion records"). The piece and slot tasks keep a
 * slot's motion state here; battle_slot_settled reads it as idle.
 */

#ifndef SKIES_BATTLE_SLOT_H
#define SKIES_BATTLE_SLOT_H

typedef struct BattleSlotMotion {
    int state;                          /* +0x000 the slot's motion state; 0 idle (battle_slot_settled) */
    signed char target;               /* +0x004 */
    unsigned char pad_05;
    short value_06;                     /* +0x006 */
    signed char kind_08;                /* +0x008 */
    unsigned char ready;                /* +0x009 set once the slot is ready to act (battle_slot_readiness_filter) */
    signed char flag_0A;                /* +0x00A */
    unsigned char byte_0B;              /* +0x00B */
    unsigned char byte_0C;              /* +0x00C */
    signed char value_0D;               /* +0x00D */
    unsigned char pad_0E[2];
} BattleSlotMotion;

_Static_assert(sizeof(BattleSlotMotion) == 0x10, "a slot's motion record keeps retail's 0x10 bytes");

#endif
