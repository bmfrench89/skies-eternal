/*
 * The shop screen's blocks, as the overrides that include this read and write them.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008;
 * Decision 0012.
 *
 * shop_screen_create_task creates the shop screen task shop_screen_task (a SkiesTask, task.h) and gives
 * it four blocks: slot 0 the screen state (0x2C0 bytes), slot 1 0x5B8, slot 2 0x224 and
 * slot 3 the item lists (0x6CC bytes). The state and the lists keep their retail layout
 * (Decision 0012): every reader takes their fields at retail offsets (overrides
 * fn_801A6BDC.c, fn_801B7624.c, fn_801B914C.c; shop_draw_member_level_hp_mp, shop_equipped_count, shop_row_equip_item,
 * inventory_spare_count, shop_preview_ship_part, shop_has_items, shop_item_count_by_category), so a word retail keeps a pointer
 * in holds a guest address (guest.h).
 *
 * The state, the fields these units use:
 *   +0x09           the selected item's free count (shop_store_item_free_count)
 *   +0x35           the number of party slots in use (shop_stat_comparison_page)
 *   +0x38 + 0x24 i  party slot i (shop_copy_party_member): its member's record in game_progress
 *                   (0x5C stride, the name first) as a guest address, then the member
 *                   index and copies of its stats
 *   +0xC8 .. +0x117 the ship (shop_copy_ship): its name in game_progress as a guest
 *                   address, then its stats and five parts
 *   +0x11C, +0x120  the price and the balance (u32; shop_buy_and_equip_menu, shop_item_transaction_menu)
 *
 * The item lists: five groups of a u32 count and 0x50 words, each the guest address of
 * an item record in game_progress ({s16 id, s8 count}); shop_list_sellable_items and shop_list_buy_back_items
 * fill them, group 4 with up to 110 words, running into the block's 0x78-byte tail.
 *
 * Plain C types only: the units that include this declare their own typedefs.
 */

#ifndef SKIES_OVERRIDE_SHOP_STATE_H
#define SKIES_OVERRIDE_SHOP_STATE_H

#include "guest.h"
#include "task.h"

typedef struct ShopPartySlot {
    GuestPtr source_00;           /* the member's record in game_progress; its name first */
    signed char member_04;        /* the member index; -1 for an empty slot */
    signed char level_05;         /* record +0x0B */
    signed char mp_06;            /* record +0x0D, the current MP */
    signed char mp_max_07;        /* record +0x0E */
    unsigned char unknown_08;     /* record +0x0F */
    unsigned char pad_09;
    signed short equipment_0A[3]; /* record +0x10: by item category, 0 weapon, 1 armor,
                                     2 accessory (shop_equipped_count) */
    signed short hp_10;           /* record +0x18, the current HP */
    signed short hp_max_12;       /* record +0x1A */
    signed short stats_14[7];     /* halfwords +0x52, +0x54, +0x4A, +0x56, +0x58, +0x5A, +0x50 of
                                     the member's 0x78-byte record in party_derived_stats */
    unsigned char pad_22[2];
} ShopPartySlot;

typedef struct ShopShipPart {
    signed short id_00;           /* the part's item id */
    signed short value_02;
    signed short value_04;
    signed short value_06;
    signed char value_08;         /* read signed (shop_preview_ship_part's stats) */
    signed char value_09;
} ShopShipPart;

typedef struct ShopState {
    unsigned char unknown_000[3];
    unsigned char mode_03;        /* the transaction menu's state (shop_item_transaction_menu) */
    signed short quantity_04;     /* how many to buy or sell (shop_sell_count_step) */
    unsigned short item_06;       /* the item at the cursor (shop_transaction_cursor_item) */
    unsigned char unknown_08;
    unsigned char free_09;
    unsigned char member_0A;      /* the row of the "equip it now?" screens; 4 is "Equipped" */
    unsigned char pad_00B[0x2A];
    unsigned char count_35;       /* party slots in use (shop_stat_comparison_page) */
    unsigned char pad_036[2];
    ShopPartySlot party_38[4];
    GuestPtr ship_name_C8;        /* the ship's name in game_progress */
    unsigned char value_CC;
    unsigned char pad_CD;
    signed short value_CE;
    signed short value_D0;
    unsigned char pad_D2[2];
    unsigned int value_D4;
    ShopShipPart parts_D8[5];
    signed short accessories_10A[3]; /* the ship's equipment ids */
    unsigned char pad_110[2];
    signed short value_112;
    signed short value_114;
    signed short value_116;
    unsigned char pad_118[4];
    unsigned int price_11C;
    unsigned int balance_120;
    unsigned int unknown_124;
    unsigned int unknown_128;     /* shop_screen_create_task's third argument */
    unsigned char pad_12C[0x1F8 - 0x12C];
    GuestPtr tasks_1F8[19];       /* child tasks (guest addresses); shop_screen_create_task clears them */
    unsigned char pad_244[0x2C0 - 0x244];
} ShopState;

_Static_assert(sizeof(ShopPartySlot) == 0x24, "a party slot is 0x24 retail bytes");
_Static_assert(sizeof(ShopShipPart) == 0x0A, "a ship part is 0x0A retail bytes");
_Static_assert(__builtin_offsetof(ShopState, free_09) == 0x09, "the free count is +0x09");
_Static_assert(__builtin_offsetof(ShopState, member_0A) == 0x0A, "the row is +0x0A");
_Static_assert(__builtin_offsetof(ShopState, count_35) == 0x35, "the slot count is +0x35");
_Static_assert(__builtin_offsetof(ShopState, party_38) == 0x38, "the party slots start at +0x38");
_Static_assert(__builtin_offsetof(ShopState, party_38[1].member_04) == 0x60, "party slots keep their retail 0x24 stride");
_Static_assert(__builtin_offsetof(ShopState, ship_name_C8) == 0xC8, "the ship's name word is +0xC8");
_Static_assert(__builtin_offsetof(ShopState, value_D4) == 0xD4, "the state keeps retail layout");
_Static_assert(__builtin_offsetof(ShopState, parts_D8) == 0xD8, "the ship parts start at +0xD8");
_Static_assert(__builtin_offsetof(ShopState, accessories_10A) == 0x10A, "the ship's equipment starts at +0x10A");
_Static_assert(__builtin_offsetof(ShopState, value_116) == 0x116, "the state keeps retail layout");
_Static_assert(__builtin_offsetof(ShopState, price_11C) == 0x11C, "the price is +0x11C");
_Static_assert(__builtin_offsetof(ShopState, balance_120) == 0x120, "the balance is +0x120");
_Static_assert(__builtin_offsetof(ShopState, tasks_1F8) == 0x1F8, "the child task words start at +0x1F8");
_Static_assert(__builtin_offsetof(ShopState, item_06) == 0x06, "the item is +0x06");
_Static_assert(__builtin_offsetof(ShopPartySlot, stats_14) == 0x14, "a slot's copied stats start at +0x14");
_Static_assert(sizeof(ShopState) == 0x2C0, "the state is 0x2C0 bytes (shop_screen_create_task)");

typedef struct ShopItemList {
    unsigned int count_00;
    GuestPtr items_04[0x50];      /* item records in game_progress */
} ShopItemList;

typedef struct ShopItemLists {
    ShopItemList lists[5];
} ShopItemLists;

_Static_assert(sizeof(ShopItemList) == 0x144, "an item list is 0x144 retail bytes");
_Static_assert(sizeof(ShopItemLists) <= 0x6CC, "the lists fit their 0x6CC block (shop_screen_create_task)");

/* The shop screen task's state (slot 0) and item lists (slot 3), from the task. */
#define SHOP_STATE(task) ((ShopState *)((SkiesTask *)(void *)(task))->slots[0])
#define SHOP_ITEM_LISTS(task) ((ShopItemLists *)((SkiesTask *)(void *)(task))->slots[3])

#endif
