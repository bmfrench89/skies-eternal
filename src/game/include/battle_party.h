/*
 * The battle's party record, the 0x178 bytes party_spirit points to
 * (battle_setup_members_and_formation allocates it with arena_allocate_tracked(0x178)).
 * It holds the formation, the party's Spirit (docs/game/battles.md), what the battle has
 * won so far, and a copy of the party's items that the battle spends from:
 * battle_phase_victory_results and battle_phase_loss copy it back to game_progress +0x714.
 */

#ifndef SKIES_BATTLE_PARTY_H
#define SKIES_BATTLE_PARTY_H

/* An item the party holds: its id and how many (battle_id_table_add, battle_item_menu_fill_page). */
typedef struct BattleItem {
    short id;
    signed char count;
    unsigned char pad_03;
} BattleItem;

/* An item an enemy dropped (battle_enemy_roll_drop_row, enemy slot 4 + k): how many, then
 * its id (-1 for none, battle_setup_members_and_formation). */
typedef struct BattleDrop {
    short count;
    short id;
} BattleDrop;

typedef struct BattleParty {
    unsigned char formation;     /* +0x00: the formation, or the event's kind */
    signed char group_01;        /* +0x01: the formation's group */
    signed char value_02;        /* +0x02, +0x03: from party_derived_stats +0x2D7/+0x2D8 */
    signed char value_03;
    signed char event_04;        /* +0x04, +0x05: from the event battle's entry 11 */
    signed char event_05;
    short limit;                 /* +0x06: the Spirit limit */
    short current;               /* +0x08: the Spirit the party has */
    short display;               /* +0x0A: the Spirit the gauge shows */
    short enemies_defeated;              /* +0x0C: from game_progress +0x350 */
    BattleDrop drops[8];         /* +0x0E */
    unsigned char pad_2E[2];
    int experience;              /* +0x30 */
    int money;                   /* +0x34 */
    BattleItem items[80];        /* +0x38: game_progress +0x714's items, 0x140 bytes */
} BattleParty;

_Static_assert(sizeof(BattleParty) == 0x178, "the record is 0x178 retail bytes");
_Static_assert(__builtin_offsetof(BattleParty, experience) == 0x30, "retail +0x30");
_Static_assert(__builtin_offsetof(BattleParty, items) == 0x38, "retail +0x38");

#endif
