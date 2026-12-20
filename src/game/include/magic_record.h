/*
 * The magic table magic_records: 62 records of 0x30 bytes in retail .data, the 36 spells
 * (records 0 to 35) and then the 26 S-moves (36 to 61). The menus, learning, the battle
 * commands and the ship battle all read it; config/game_tables.json describes the same
 * record for the table exporter (its "magic" layout, with the evidence for each field, which
 * is where these names come from; a member still named by its offset is not worked out).
 *
 * The record holds only bytes and halfwords, so its host layout is retail's: the loader
 * swaps the halfwords at +0x12, +0x1C, +0x26 and +0x2A (config/retail_data.json). The
 * halfword at +0x1A is 0 in every record and nothing reads it, so it stays bytes here and
 * is not swapped, as before.
 */
#ifndef SKIES_MAGIC_RECORD_H
#define SKIES_MAGIC_RECORD_H

typedef struct MagicRecord {
    char name[0x11];             /* NUL-terminated (+0x10 is 0 in every record); the menus show it */
    signed char element;         /* its colour, none for S-moves (inventory_query_spells lists by it) */
    short value_12;              /* a number per spell, consecutive within a colour; copied into menu rows, not worked out */
    unsigned char usable;        /* bit 4: listed in the field menu (inventory_query_spells) */
    signed char effect;          /* the effect code items share (party_use_from_menu switches on it) */
    unsigned char target;        /* who it targets, the code items share (copied into the menu row) */
    signed char user;            /* who may use it: anyone for spells, one member for an S-move */
    signed char kind;            /* 0 a spell, 1 an attacking S-move, 2 another S-move */
    signed char sp;              /* the Spirit it costs in battle */
    unsigned char pad_1A[2];
    short power;                 /* the healing or damage figure */
    signed char value_1E;
    signed char status;          /* the status it inflicts or cures */
    signed char status_chance;   /* the score the status roll must reach */
    unsigned char pad_21[3];
    signed char ship_usable;     /* 1 or 0 when it can be cast in a ship battle, -1 when not */
    unsigned char pad_25;
    short ship_effect;           /* its ship battle effect code (0x6B damage, 0x64 repair) */
    signed char ship_sp;         /* its Spirit cost in a ship battle */
    signed char ship_rounds_29;  /* small for the spells that last (Increm 2, Incremus 4); not traced */
    short ship_power;            /* its ship battle power (ship_card_apply_selector_amount) */
    signed char ship_value_2C;
    unsigned char pad_2D[3];
} MagicRecord;

_Static_assert(sizeof(MagicRecord) == 0x30, "a magic record is 0x30 bytes");

/* 62 records on the disc; the bound is left out (decision 0034). skies: mods. The host has
 * SKIES_MAGIC_COUNT: records 62 and 63 are the table's tail (config/data_layouts.json), for
 * S-moves a mod adds; zeros (kind 0, no name) unless a mod's tables give them
 * (docs/new-moves.md part 2). */
#define SKIES_MAGIC_COUNT 64
extern MagicRecord magic_records[];

#endif
