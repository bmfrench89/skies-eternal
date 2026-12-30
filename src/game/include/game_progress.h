/*
 * game_progress: the party, inventory and progress, 0x16A0 bytes of retail .bss that the
 * save image keeps whole (save_build_image_from_game; src/formats/save_data.c lists the
 * widths of its halfwords and words). The game writes it, so its layout is the host's.
 *
 * Members are at the offsets and types the units' views give them; a member named by its
 * offset alone is not worked out, and bytes no view reads are left as pads.
 */
#ifndef SKIES_GAME_PROGRESS_H
#define SKIES_GAME_PROGRESS_H

#include "character_record.h"

/* One inventory cell: an item id and how many are held (inventory_query_items,
 * inventory_query_equipment; the save image's {s16 id; s8 count; u8} cells). */
typedef struct InventoryCell {
    short id;
    signed char count;
    unsigned char pad_03;
} InventoryCell;

typedef struct GameProgress {
    CharacterRecord characters[8];   /* six characters; the views give eight slots */
    unsigned char pad_2E0[0x48];
    signed char party[4];            /* the party's order: a character per slot, or -1 */
    unsigned char value_32C;
    unsigned char value_32D;
    unsigned char cupil_weapon;
    signed char abirik_chams;
    signed char chams;
    unsigned char pad_331[0x11];
    short value_342;
    short value_344;
    short value_346;
    short title_rating;
    unsigned char pad_34A[2];
    int gold;                            /* the party's gold (docs/cheats.md; shops and battles add to it) */
    int enemies_defeated;
    InventoryCell cells_354[80];
    InventoryCell cells_494[80];
    InventoryCell cells_5D4[80];
    InventoryCell cells_714[80];
    InventoryCell cells_854[80];
    InventoryCell cells_994[30];
    InventoryCell cells_A0C[40];
    InventoryCell cells_AAC[40];
    unsigned char pad_B4C[3];
    signed char value_B4F;
    signed char value_B50;
    unsigned char pad_B51[0x1568 - 0xB51];
    signed char ship_1568;
    unsigned char pad_1569[0x13];
    int ship_hp;                         /* the ship's HP; its maximum is ship_stats_maximum_hp's */
    short ship_parts[5];                 /* the ship's fitted parts (the shop and party_data views) */
    short ship_items_158A[3];
    unsigned char pad_1590[0x16A0 - 0x1590];
} GameProgress;

_Static_assert(sizeof(GameProgress) == 0x16A0, "game_progress is 0x16A0 bytes");
_Static_assert(__builtin_offsetof(GameProgress, party) == 0x328, "retail +0x328");
_Static_assert(__builtin_offsetof(GameProgress, gold) == 0x34C, "retail +0x34C");
_Static_assert(__builtin_offsetof(GameProgress, cells_354) == 0x354, "retail +0x354");
_Static_assert(__builtin_offsetof(GameProgress, cells_AAC) == 0xAAC, "retail +0xAAC");
_Static_assert(__builtin_offsetof(GameProgress, ship_1568) == 0x1568, "retail +0x1568");
_Static_assert(__builtin_offsetof(GameProgress, ship_hp) == 0x157C, "retail +0x157C");
_Static_assert(__builtin_offsetof(GameProgress, ship_parts) == 0x1580, "retail +0x1580");

extern GameProgress game_progress;

#endif
