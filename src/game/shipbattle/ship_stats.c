#include "crew_record.h"
#include "game_progress.h"
/*
 * ship_stats: the player's ship: id checks, equipment cost and range, and its stats with equipment and crew..
 */

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;

typedef struct { s8 kind; u8 pad; s16 value; } Bonus;

typedef struct { u8 pad_00[0x1A]; Bonus bonuses[1]; u8 pad_1E[6]; } Equipment;

typedef struct { u8 pad_00[0x12]; Bonus bonuses[4]; u8 pad_22[6]; } Accessory;

typedef struct { u8 pad_00[0x12]; Bonus bonus; u8 pad_16[14]; } Ability;

typedef struct { u8 pad_00[0x18]; s16 equipment[5]; s16 accessories[3]; } Loadout;

typedef struct RecordValidity {
    u8 *record;
    s32 valid;
} RecordValidity;

typedef struct ShipStatsMaximumHpRecord {
    u8 pad_00[0x14];
    s32 base_14;
    u8 pad_18[0x30];
    s32 rate_48;
    u8 pad_4C[0x18];
} ShipStatsMaximumHpRecord;

typedef struct ShipStatsWeaponSlotFillOutput {
    s16 first;
    s16 second;
    s8 value_4;
    s8 value_5;
} ShipStatsWeaponSlotFillOutput;

typedef struct Item {
    short first, second;
    s8 a, b;
} Item;

typedef struct Stats {
    int value;
    short a, b, c;
    short channels[6];
    short d, e, f, g;
    unsigned short pad1E;
    int h;
    Item items[5];
} Stats;

extern ShipStatsMaximumHpRecord ship_presets[];
extern Equipment ship_cannon_records[];
extern Accessory ship_accessory_records[];
extern u8 party_derived_stats[];

extern void words_copy_block(void *destination, const void *source, s32 size);
extern s32 flag_425_test(int selector);
extern void inventory_take_item(s32 value);
extern void inventory_add_item(int value);

int ship_stats_table_update_stub(void);
int ship_stats_table_id_valid(int table_id);
int ship_stats_selector_id_valid(int selector_id);
int ship_stats_weapon_id_valid(int weapon_id);
int ship_stats_equipment_slot_valid(int slot);
s32 ship_stats_option_value(s32 index, s32 kind);
s32 ship_stats_active_selectors(s8 *output, void *context);
s32 ship_stats_bonus_total(Loadout *loadout, s8 *abilities, s32 kind);
int ship_stats_weapon_cost(int unused0, int unused1, s8 *equipment);
int ship_stats_weapon_range(int unused0, int unused1, s8 *equipment);
s32 ship_stats_part_hit_value(void *loadout, void *selectors, s8 *equipment);
s32 ship_stats_part_attack_value(void *loadout, void *selectors, s8 *equipment);
s32 ship_stats_value_with_context(s8 *loadout, void *selectors);
s32 ship_stats_reserved_zero(s8 *config, void *selectors, s32 result);
s32 ship_stats_value_bonus_kind6(s8 *loadout, void *selectors);
s32 ship_stats_value_1a_capped_99(s8 *party, void *selectors);
s32 ship_stats_value_18_capped_99(s8 *party, void *selectors);
s32 ship_stats_channel_value(s8 *loadout, void *selectors, s32 kind);
s32 ship_stats_value_bonus_kind4(s8 *loadout, void *selectors);
s32 ship_stats_value_bonus_kind3(s8 *loadout, void *selectors);
s32 ship_stats_value_bonus_kind2(s8 *loadout, void *selectors);
s32 ship_stats_maximum_hp(s8 *loadout, void *selectors);
void ship_stats_weapon_slot_fill(ShipStatsWeaponSlotFillOutput *output, s16 *loadout, s8 *abilities, s32 slot);
void ship_stats_fill_record(Stats *stats, s8 *ship, void *selectors);
void ship_stats_selectors_apply_to(void *configuration, void *state);
void ship_stats_selectors_apply_shared(void);
void ship_stats_selectors_publish_count(void);
void ship_stats_select_ship(s32 index);
void ship_stats_preset_install(s32 index);
void ship_stats_select_ship_with_field(s32 index);
void ship_stats_load_preset(s32 index);
void ship_stats_setup_dispatch(s32 value);
void ship_stats_entry_state_reset(void);

/* --- 0x8021A094: empty table-update stub --- */

/* Empty table-update stub: always 0. The positional-sound code calls it after
 * changing sound_emitter_pans. */
/*
 * ship_stats_table_update_stub: empty table-update stub.
 *
 * Game: returns 0; the positional sound code calls it after a value changes.
 * In: none.
 * Out: 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_stats_table_update_stub(void) {
    return 0;
}

/* --- 0x8021A09C: id valid for a 45-entry table (0..44) --- */

/* Id valid for a 45-entry table (0..44). Called by the unrecovered ship_record_init_from_template. */
int ship_stats_table_id_valid(int table_id) {
    int result = 0;

    if (table_id >= 0 && table_id < 0x2D) {
        result = 1;
    }

    return result;
}

/* --- 0x8021A0BC: selector id valid (0..21) --- */

/* Selector id valid (0..21); guards the event_flag_bits selector flag bits. */
int ship_stats_selector_id_valid(int selector_id) {
    int result = 0;

    if (selector_id >= 0 && selector_id < 0x16) {
        result = 1;
    }

    return result;
}

/* --- 0x8021A0DC: weapon id valid (0x190..0x1B7) --- */

/* Weapon id valid (0x190..0x1B7); ship_weapon_info_fill then indexes ship_cannon_records[id - 0x190]. */
int ship_stats_weapon_id_valid(int weapon_id) {
    int result = 0;

    if (weapon_id >= 0x190 && weapon_id <= 0x1B7) {
        result = 1;
    }

    return result;
}

/* --- 0x8021A0FC: equipment slot index valid (0..4) --- */

/* Equipment slot index valid (0..4). */
int ship_stats_equipment_slot_valid(int slot) {
    int result = 0;

    if (slot >= 0 && slot < 5) {
        result = 1;
    }

    return result;
}

/* --- 0x8021A11C: look up an option record's value for a kind --- */

static inline s32 index_ok(s32 index)
{
    s32 result = 0;

    if (index >= 0 && index < 0x16) {
        result = 1;
    }
    return result;
}

static inline s32 kind_ok(s32 kind)
{
    s32 result = 0;

    if (kind >= 0 && kind < 0x62) {
        result = 1;
    }
    return result;
}

static inline s32 entry_value_for_kind(s32 index, s32 kind)
{
    s32 result = 0;
    s32 value;

    if (&crew_records[index].bonus_stat != 0) {
        if (kind_ok(kind) != 0) {
            value = crew_records[index].bonus_stat;
            if (value == kind) {
                result = crew_records[index].bonus_value;
            }
        }
    }
    return result;
}

/*
 * ship_stats_option_value: look up an option record's value for a kind.
 *
 * Game: returns the +0x14 halfword of crew_records[index] (index 0 to 0x15) when its kind byte
 *   (+0x12) equals the kind.
 * In: index, kind.
 * Out: the value, else as the decompiled source.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_option_value(s32 index, s32 kind)
{
    s32 result;

    result = 0;
    if (index_ok(index) != 0) {
        if (kind_ok(kind) != 0) {
            result = entry_value_for_kind(index, kind);
        }
    }
    return result;
}

/* --- 0x8021A1C4: list the active selectors --- */

/*
 * ship_stats_active_selectors: list the active selectors.
 *
 * Game: tests selectors 0 to 0x15 through flag_425_test and writes the active ones in order, filling
 *   the tail.
 * In: output.
 * Out: the count.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_active_selectors(s8 *output, void *context) {
    s32 result = 0;

    if (output != 0) {
        s8 *cursor = output;
        s32 selector = 0;
        s32 count = 0;

        while ((selector < 0x16) && (count < 0x16)) {
            if (flag_425_test((s8)selector) != 0) {
                *cursor = (s8)selector;
                count += 1;
                cursor += 1;
            }
            selector += 1;
        }

        result = count;
        {
            s32 index = count;

            while (index < 0x16) {
                output[index] = -1;
                index += 1;
            }
        }
    }

    return result;
}

/* --- 0x8021A2B0: total the equipment and ability bonuses of a kind --- */

static inline s32 ship_stats_bonus_total_kind_ok(s32 kind) {
    s32 result = 0;
    if (kind >= 0 && kind < 0x62) result = 1;
    return result;
}
static inline s32 equipment_ok(s32 id) {
    s32 result = 0;
    if (id >= 0x190 && id <= 0x1B7) result = 1;
    return result;
}
static inline s32 accessory_ok(s32 id) {
    s32 result = 0;
    if (id >= 0x1B8 && id <= 0x1DF) result = 1;
    return result;
}
static inline s32 ability_ok(s32 id) {
    s32 result = 0;
    if (id >= 0 && id < 22) result = 1;
    return result;
}
static inline s32 bonus_value(Bonus *bonus, s32 kind) {
    s32 result = 0;
    if (bonus != 0 && ship_stats_bonus_total_kind_ok(kind)) {
        if (bonus->kind == kind) result = bonus->value;
    }
    return result;
}
static inline s32 equipment_value(s32 id, s32 kind) {
    s32 result = 0;
    if (equipment_ok(id) && ship_stats_bonus_total_kind_ok(kind)) {
        Bonus *bonus = ship_cannon_records[id - 0x190].bonuses;
        s32 i;
        for (i = 0; i < 1; i++, bonus++) {
            result += bonus_value(bonus, kind);
        }
    }
    return result;
}
static inline s32 accessory_value(s32 id, s32 kind) {
    s32 result = 0;
    if (accessory_ok(id) && ship_stats_bonus_total_kind_ok(kind)) {
        Bonus *bonus = ship_accessory_records[id - 0x1B8].bonuses;
        s32 i;
        for (i = 0; i < 4; i++) {
            result += bonus_value(&bonus[i], kind);
        }
    }
    return result;
}
static inline s32 ability_value(s32 id, s32 kind) {
    s32 result = 0;
    if (ability_ok(id) && ship_stats_bonus_total_kind_ok(kind))
        result = bonus_value(&((Ability *)&crew_records)[id].bonus, kind);
    return result;
}
static inline s32 equipment_total(s16 *ids, s32 kind) {
    s32 result = 0;
    s32 i;
    if (ids != 0 && ship_stats_bonus_total_kind_ok(kind))
        for (i = 0; i < 5; i++) result += equipment_value(ids[i], kind);
    return result;
}
static inline s32 accessory_total(s16 *ids, s32 kind) {
    s32 result = 0;
    s32 i;
    if (ids != 0 && ship_stats_bonus_total_kind_ok(kind))
        for (i = 0; i < 3; i++) result += accessory_value(ids[i], kind);
    return result;
}
static inline s32 ability_total(s8 *ids, s32 kind) {
    s32 result = 0;
    s32 i;
    if (ids != 0 && ship_stats_bonus_total_kind_ok(kind))
        for (i = 0; i < 22; i++) result += ability_value(ids[i], kind);
    return result;
}
/*
 * ship_stats_bonus_total: total the equipment and ability bonuses of a kind.
 *
 * Game: sums the matching values of five equipment ids (+0x18), three accessory ids (+0x22) and
 *   the 22 ability ids, for kind 0 to 97.
 * In: loadout, selectors, kind.
 * Out: the total.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_stats_bonus_total(Loadout *loadout, s8 *abilities, s32 kind) {
    s32 result = 0;
    if (loadout != 0 && abilities != 0 && ship_stats_bonus_total_kind_ok(kind)) {
        result += equipment_total(loadout->equipment, kind);
        result += accessory_total(loadout->accessories, kind);
        result += ability_total(abilities, kind);
    }
    return result;
}

/* --- 0x8021A5F0: weapon cost --- */

/* Weapon cost: signed byte +0x19 of the equipment record, or 0 for none. The
 * member and party arguments are unused. */
int ship_stats_weapon_cost(int unused0, int unused1, s8 *equipment) {
    int result = 0;

    if (equipment != 0) {
        result = equipment[0x19];
    }

    return result;
}

/* --- 0x8021A608: weapon range --- */

/* Weapon range: signed byte +0x18 of the equipment record, or 0 for none. The
 * member and party arguments are unused. */
int ship_stats_weapon_range(int unused0, int unused1, s8 *equipment) {
    int result = 0;

    if (equipment != 0) {
        result = equipment[0x18];
    }

    return result;
}

/* --- 0x8021A620: ship-part hit value --- */

/*
 * Ship-part hit value: the part record's base (s16 +0x16) plus the
 * ship_stats_bonus_total bonus of kind 0x31 + 0x10 * slot type (part byte +0x12, 0..3).
 */
s32 ship_stats_part_hit_value(void *loadout, void *selectors, s8 *equipment) {
    s32 result = 0;

    if (equipment != 0) {
        result = *(s16 *)(equipment + 0x16);
    }

    if ((equipment != 0) && (loadout != 0) && (selectors != 0)) {
        s32 index = equipment[0x12];
        s32 valid = 0;

        if ((index >= 0) && (index < 4)) {
            valid = 1;
        }
        if (valid != 0) {
            /* Kinds 0x31/0x41/0x51/0x61; the default arm is unreachable. */
            switch (index) {
                case 0:
                    index = 0x31;
                    break;
                case 1:
                    index = 0x41;
                    break;
                case 2:
                    index = 0x51;
                    break;
                case 3:
                    index = 0x61;
                    break;
                default:
                    index = 0x62;
                    break;
            }
            result += ship_stats_bonus_total(loadout, selectors, index);
        }
    }

    return result;
}

/* --- 0x8021A6E8: ship-part attack value --- */

/*
 * Ship-part attack value: the part record's base (s16 +0x14) plus the
 * ship_stats_bonus_total bonus of kind 0x30 + 0x10 * slot type (part byte +0x12, 0..3).
 */
s32 ship_stats_part_attack_value(void *loadout, void *selectors, s8 *equipment) {
    s32 result = 0;

    if (equipment != 0) {
        result = *(s16 *)(equipment + 0x14);
    }

    if ((equipment != 0) && (loadout != 0) && (selectors != 0)) {
        s32 index = equipment[0x12];
        s32 valid = 0;

        if ((index >= 0) && (index < 4)) {
            valid = 1;
        }
        if (valid != 0) {
            /* Kinds 0x30/0x40/0x50/0x60; the default arm is unreachable. */
            switch (index) {
                case 0:
                    index = 0x30;
                    break;
                case 1:
                    index = 0x40;
                    break;
                case 2:
                    index = 0x50;
                    break;
                case 3:
                    index = 0x60;
                    break;
                default:
                    index = 0x62;
                    break;
            }
            result += ship_stats_bonus_total(loadout, selectors, index);
        }
    }

    return result;
}

/* --- 0x8021A7B0: compute a record value with a shared contribution --- */

/*
 * ship_stats_value_with_context: compute a record value with a shared contribution.
 *
 * Game: reads the ship record's value and adds the context helper's part. The ship is one of the
 *   five 0x64-byte records of ship_presets, chosen by the id byte; the second byte is its level.
 * In: ship, selectors.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_value_with_context(s8 *loadout, void *selectors) {
    s32 result = 0;

    if ((loadout != 0) && (selectors != 0)) {
        RecordValidity state;
        s32 index = loadout[0];

        state.record = 0;
        state.valid = (s32)(__UINTPTR_TYPE__)state.record;
        if ((index >= 0) && (index < 5)) {
            state.valid = 1;
        }
        if (state.valid != 0) {
            state.record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (state.record != 0) {
            result = *(s32 *)(state.record + 0x40);
            result += ship_stats_bonus_total(loadout, selectors, 7);
        }
    }

    return result;
}

/* --- 0x8021A83C: reserved ship stat getter that always returns 0 --- */

/*
 * Reserved ship stat getter (card luck): validates the ship record and its
 * id (0..4) but returns 0 on every path (retail). Callers pass two
 * arguments; the third formal only serves as the result local.
 */
/*
 * ship_stats_reserved_zero: reserved ship stat getter that always returns 0.
 *
 * Game: checks the pointers and the ship id but returns 0 on every path.
 * In: ship, selectors.
 * Out: 0.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_stats_reserved_zero(s8 *config, void *selectors, s32 result) {
    result = 0;

    if ((config != 0) && (selectors != 0)) {
        s32 valid = 0;

        config = (s8 *)(__INTPTR_TYPE__)(s32)config[0];
        if (((s32)(__UINTPTR_TYPE__)config >= 0) && ((s32)(__UINTPTR_TYPE__)config < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            result = 0;
        }
    }

    return result;
}

/* --- 0x8021A880: ship stat with the kind-6 bonus, capped at 999 --- */

/*
 * ship_stats_value_bonus_kind6: ship stat with the kind-6 bonus, capped at 999.
 *
 * Game: adds the record's base, ship_stats_bonus_total(ship, selectors, 6) and the level times the record
 *   byte at +0x56, and caps at 999. The ship is one of the five 0x64-byte records of
 *   ship_presets, chosen by the id byte; the second byte is its level.
 * In: ship, selectors.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_value_bonus_kind6(s8 *loadout, void *selectors) {
    s32 result = 0;

    if ((loadout != 0) && (selectors != 0)) {
        u8 *record;
        s32 valid;
        s32 index = loadout[0];

        record = (u8 *)(__INTPTR_TYPE__)result;
        valid = result;
        if ((index >= 0) && (index < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (record != 0) {
            s32 value = *(s16 *)(record + 0x22);
            value += ship_stats_bonus_total(loadout, selectors, 6);
            value += loadout[1] * *(s16 *)(record + 0x56);
            result = 999;
            if (value < 999) {
                result = value;
            }
        }
    }

    return result;
}

/* --- 0x8021A940: ship stat from +0x1A, capped at 99 --- */

/*
 * ship_stats_value_1a_capped_99: ship stat from +0x1A, capped at 99.
 *
 * Game: adds the level times the byte at +0x4E to the base at +0x1A. The ship is one of the five
 *   0x64-byte records of ship_presets, chosen by the id byte; the second byte is its level.
 * In: ship, selectors.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_value_1a_capped_99(s8 *party, void *selectors) {
    s32 result = 0;

    if ((party != 0) && (selectors != 0)) {
        u8 *record;
        s32 valid;
        s32 index = party[0];

        record = (u8 *)(__INTPTR_TYPE__)result;
        valid = result;
        if ((index >= 0) && (index < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (record != 0) {
            s32 value = *(s16 *)(record + 0x1A);
            value += party[1] * *(s16 *)(record + 0x4E);
            result = 99;
            if (value < 99) {
                result = value;
            }
        }
    }

    return result;
}

/* --- 0x8021A9C4: ship stat from +0x18, capped at 99 --- */

/*
 * ship_stats_value_18_capped_99: ship stat from +0x18, capped at 99.
 *
 * Game: adds the level times the byte at +0x4C to the base at +0x18. The ship is one of the five
 *   0x64-byte records of ship_presets, chosen by the id byte; the second byte is its level.
 * In: ship, selectors.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_value_18_capped_99(s8 *party, void *selectors) {
    s32 result = 0;

    if ((party != 0) && (selectors != 0)) {
        u8 *record;
        s32 valid;
        s32 index = party[0];

        record = (u8 *)(__INTPTR_TYPE__)result;
        valid = result;
        if ((index >= 0) && (index < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (record != 0) {
            s32 value = *(s16 *)(record + 0x18);
            value += party[1] * *(s16 *)(record + 0x4C);
            result = 99;
            if (value < 99) {
                result = value;
            }
        }
    }

    return result;
}

/* --- 0x8021AA48: one of a ship's six channel values --- */

/*
 * ship_stats_channel_value: one of a ship's six channel values.
 *
 * Game: loads the record halfword of channel 0 to 5 and combines it with the channel's helper
 *   result. The ship is one of the five 0x64-byte records of ship_presets, chosen by the id byte;
 *   the second byte is its level.
 * In: ship, selectors, channel.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_channel_value(s8 *loadout, void *selectors, s32 kind) {
    s32 result = 0;

    if ((loadout != 0) && (selectors != 0)) {
        RecordValidity state;
        s32 index = loadout[0];

        state.record = 0;
        state.valid = (s32)(__UINTPTR_TYPE__)state.record;

        if ((index >= 0) && (index < 5)) {
            state.valid = 1;
        }
        if (state.valid != 0) {
            state.record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (state.record != 0) {
            state.valid = 0;
            if ((kind >= 0) && (kind < 6)) {
                state.valid = 1;
            }
            if (state.valid != 0) {
                result = ((s16 *)(state.record + 0x24))[kind];
                switch (kind) {
                    case 0:
                        kind = 0x20;
                        break;
                    case 1:
                        kind = 0x21;
                        break;
                    case 2:
                        kind = 0x22;
                        break;
                    case 3:
                        kind = 0x23;
                        break;
                    case 4:
                        kind = 0x24;
                        break;
                    case 5:
                        kind = 0x25;
                        break;
                    default:
                        kind = 0x20;
                        break;
                }
                result += ship_stats_bonus_total(loadout, selectors, kind);
            }
        }
    }

    return result;
}

/* --- 0x8021AB60: ship stat with the kind-4 bonus, capped at 999 --- */

/*
 * ship_stats_value_bonus_kind4: ship stat with the kind-4 bonus, capped at 999.
 *
 * Game: adds the +0x20 halfword, ship_stats_bonus_total(ship, selectors, 4) and the level times the record
 *   byte at +0x54, and caps at 999. The ship is one of the five 0x64-byte records of
 *   ship_presets, chosen by the id byte; the second byte is its level.
 * In: ship, selectors.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_value_bonus_kind4(s8 *loadout, void *selectors) {
    s32 result = 0;

    if ((loadout != 0) && (selectors != 0)) {
        u8 *record = (u8 *)(__INTPTR_TYPE__)result;
        s32 valid = result;
        s32 index = loadout[0];

        if ((index >= 0) && (index < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (record != 0) {
            s32 value = *(s16 *)(record + 0x20);
            value += ship_stats_bonus_total(loadout, selectors, 4);
            value += loadout[1] * *(s16 *)(record + 0x54);
            result = 999;
            if (value < 999) {
                result = value;
            }
        }
    }

    return result;
}

/* --- 0x8021AC20: ship stat with the kind-3 bonus, capped at 999 --- */

/*
 * ship_stats_value_bonus_kind3: ship stat with the kind-3 bonus, capped at 999.
 *
 * Game: adds the base, ship_stats_bonus_total(ship, selectors, 3) and the level times the record byte at
 *   +0x52, and caps at 999. The ship is one of the five 0x64-byte records of ship_presets, chosen
 *   by the id byte; the second byte is its level.
 * In: ship, selectors.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_value_bonus_kind3(s8 *loadout, void *selectors) {
    s32 result = 0;

    if ((loadout != 0) && (selectors != 0)) {
        u8 *record = (u8 *)(__INTPTR_TYPE__)result;
        s32 valid = result;
        s32 index = loadout[0];

        if ((index >= 0) && (index < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (record != 0) {
            s32 value = *(s16 *)(record + 0x1E);
            value += ship_stats_bonus_total(loadout, selectors, 3);
            value += loadout[1] * *(s16 *)(record + 0x52);
            result = 999;
            if (value < 999) {
                result = value;
            }
        }
    }

    return result;
}

/* --- 0x8021ACE0: ship stat with the kind-2 bonus, capped at 999 --- */

/*
 * ship_stats_value_bonus_kind2: ship stat with the kind-2 bonus, capped at 999.
 *
 * Game: adds the base, ship_stats_bonus_total(ship, selectors, 2) and the level times the record byte at
 *   +0x50, and caps at 999. The ship is one of the five 0x64-byte records of ship_presets, chosen
 *   by the id byte; the second byte is its level.
 * In: ship, selectors.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_stats_value_bonus_kind2(s8 *loadout, void *selectors) {
    s32 result = 0;

    if ((loadout != 0) && (selectors != 0)) {
        u8 *record = (u8 *)(__INTPTR_TYPE__)result;
        s32 valid = result;
        s32 index = loadout[0];

        if ((index >= 0) && (index < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (record != 0) {
            s32 value = *(s16 *)(record + 0x1C);
            value += ship_stats_bonus_total(loadout, selectors, 2);
            value += loadout[1] * *(s16 *)(record + 0x50);
            result = 999;
            if (value < 999) {
                result = value;
            }
        }
    }

    return result;
}

/* --- 0x8021ADA0: ship maximum HP --- */

static inline s32 get_capped_value(s8 *loadout, void *selectors)
{
    s32 result;
    s32 value;

    result = 0;

    if ((loadout != 0) && (selectors != 0)) {
        ShipStatsMaximumHpRecord *record;
        s32 valid;
        s32 index;

        index = loadout[0];

        record = 0;
        valid = 0;

        if ((index >= 0) && (index < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            record = &ship_presets[index];
        }
        if (record != 0) {
            value = record->base_14;
            value += ship_stats_bonus_total(loadout, selectors, 0);
            value += loadout[1] * record->rate_48;
            result = (value < 999999) ? value : 999999;
        }
    }

    return result;
}

s32 ship_stats_maximum_hp(s8 *loadout, void *selectors) {
    return get_capped_value(loadout, selectors);
}

/* --- 0x8021AE68: fill an output from a ship weapon slot --- */

/*
 * ship_stats_weapon_slot_fill: fill an output from a ship weapon slot.
 *
 * Game: checks the slot's id (0x190 to 0x1B7), indexes the 0x24-byte records of ship_cannon_records and
 *   copies the attack, hit and two bytes.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_stats_weapon_slot_fill(ShipStatsWeaponSlotFillOutput *output, s16 *loadout, s8 *abilities, s32 slot) {
    s32 value;
    s32 valid;
    s8 *record;

    if (output == 0) {
        return;
    }

    if (loadout != 0) {
        valid = 0;

        if ((slot >= 0) && (slot < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            value = loadout[slot + 0xC];

            valid = 0;
            if ((value >= 0x190) && (value <= 0x1B7)) {
                valid = 1;
            }
            if (valid != 0) {
                goto process;
            }
        }
    }

failure:
    if (output != 0) {
        output->first = 0;
        output->second = 0;
        output->value_4 = 0;
        output->value_5 = 0;
    }
    return;

process:
    record = ((s8 *)&ship_cannon_records) + ((value - 0x190) * 0x24);
    output->first = ship_stats_part_attack_value(loadout, abilities, record);
    output->second = ship_stats_part_hit_value(loadout, abilities, record);
    value = 0;
    if (record != 0) {
        value = record[0x18];
    }
    output->value_4 = value;
    value = 0;
    if (record != 0) {
        value = record[0x19];
    }
    output->value_5 = value;
}

/* --- 0x8021AF94: fill a ship stats record --- */

static inline s32 ship_stats_value_18_capped_99_inline(s8 *ship, void *selectors) {
    s32 result = 0;

    if ((ship != 0) && (selectors != 0)) {
        u8 *record;
        s32 valid;
        s32 index = ship[0];

        record = (u8 *)(__INTPTR_TYPE__)result;
        valid = result;
        if ((index >= 0) && (index < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (record != 0) {
            s32 value = *(s16 *)(record + 0x18);
            value += ship[1] * *(s16 *)(record + 0x4C);
            result = 99;
            if (value < 99) {
                result = value;
            }
        }
    }

    return result;
}

static inline s32 ship_stats_value_1a_capped_99_inline(s8 *ship, void *selectors) {
    s32 result = 0;

    if ((ship != 0) && (selectors != 0)) {
        u8 *record;
        s32 valid;
        s32 index = ship[0];

        record = (u8 *)(__INTPTR_TYPE__)result;
        valid = result;
        if ((index >= 0) && (index < 5)) {
            valid = 1;
        }
        if (valid != 0) {
            record = ((u8 *)&ship_presets) + (index * 0x64);
        }
        if (record != 0) {
            s32 value = *(s16 *)(record + 0x1A);
            value += ship[1] * *(s16 *)(record + 0x4E);
            result = 99;
            if (value < 99) {
                result = value;
            }
        }
    }

    return result;
}

/* Reserved getter: validates the ship id but always yields 0 (retail). */
static inline int reserved_value(s8 *ship, void *selectors) {
    int result = 0;

    if (ship && selectors) {
        int index = ship[0];
        int valid = 0;

        if (index >= 0 && index < 5) {
            valid = 1;
        }
        if (valid) {
            result = 0;
        }
    }
    return result;
}
static inline void collect_items(Item *items, s8 *ship, void *selectors) {
    int i;

    if (items && ship) {
        for (i = 0; i < 5; ++i) {
            ship_stats_weapon_slot_fill(&items[i], (s16 *)ship, selectors, i);
        }
    }
}
/*
 * ship_stats_fill_record: fill a ship stats record.
 *
 * Game: calls the per-field getters for the ship and its selector block.
 * In: stats, ship, selectors.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_stats_fill_record(Stats *stats, s8 *ship, void *selectors) {
    int i;

    stats->value = ship_stats_maximum_hp(ship, selectors);
    stats->a = ship_stats_value_bonus_kind2(ship, selectors);
    stats->b = ship_stats_value_bonus_kind3(ship, selectors);
    stats->c = ship_stats_value_bonus_kind4(ship, selectors);
    for (i = 0; i < 6; ++i) {
        stats->channels[i] = ship_stats_channel_value(ship, selectors, i);
    }
    stats->d = ship_stats_value_18_capped_99_inline(ship, selectors);
    stats->e = ship_stats_value_1a_capped_99_inline(ship, selectors);
    stats->f = ship_stats_value_bonus_kind6(ship, selectors);
    stats->g = reserved_value(ship, selectors);
    stats->h = ship_stats_value_with_context(ship, selectors);
    collect_items(stats->items, ship, selectors);
}

/* --- 0x8021B1CC: rebuild the active-selector list and apply it to given objects --- */

static inline s32 collect_active_selectors(s8 *selectors) {
    s32 selector;
    s32 count;
    s8 *cursor;

    selector = 0;
    cursor = selectors;
    count = selector;
    while ((selector < 0x16) && (count < 0x16)) {
        if (flag_425_test((s8)selector) != 0) {
            *cursor = (s8)selector;
            count += 1;
            cursor += 1;
        }
        selector += 1;
    }
    return count;
}

/*
 * ship_stats_selectors_apply_to: rebuild the active-selector list and apply it to given objects.
 *
 * Game: scans selectors 0 to 0x15 and applies the list to the caller's configuration and state.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the objects.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_stats_selectors_apply_to(void *configuration, void *state) {
    s8 selectors[0x16];

    if (selectors != 0) {
        s32 count = collect_active_selectors(selectors);
        while (count < 0x16) {
            selectors[count] = -1;
            count += 1;
        }
    }

    ship_stats_fill_record(configuration, state, selectors);
}

/* --- 0x8021B2B4: rebuild the active-selector list for the shared state --- */

static inline void ship_stats_selectors_apply_shared_collect_active_selectors(s8 *selectors) {
    if (selectors != 0) {
        s32 selector;
        s32 count;
        s8 *cursor;

        selector = 0;
        cursor = selectors;
        count = selector;
        while ((selector < 0x16) && (count < 0x16)) {
            if (flag_425_test((s8)selector) != 0) {
                *cursor = (s8)selector;
                count += 1;
                cursor += 1;
            }
            selector += 1;
        }

        {
            s32 index = count;
            while (index < 0x16) {
                selectors[index] = -1;
                index += 1;
            }
        }
    }
}

/*
 * ship_stats_selectors_apply_shared: rebuild the active-selector list for the shared state.
 *
 * Game: as ship_stats_selectors_apply_to on the current configuration.
 * In: none.
 * Out: none.
 * Side effects: writes the shared state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_stats_selectors_apply_shared(void) {
    s8 selectors[0x16];

    ship_stats_selectors_apply_shared_collect_active_selectors(selectors);
    ship_stats_fill_record(
        party_derived_stats + 0x2DC,
        ((u8 *)&game_progress) + 0x1568,
        selectors
    );
}

/* --- 0x8021B3B4: rebuild the active-selector list and publish its count --- */

static inline void ship_stats_selectors_publish_count_collect_active_selectors(s8 *selectors) {
    if (selectors != 0) {
        s32 selector;
        s32 count;
        s8 *cursor;

        selector = 0;
        cursor = selectors;
        count = selector;
        while ((selector < 0x16) && (count < 0x16)) {
            if (flag_425_test((s8)selector) != 0) {
                *cursor = (s8)selector;
                count += 1;
                cursor += 1;
            }
            selector += 1;
        }

        {
            s32 index = count;
            while (index < 0x16) {
                selectors[index] = -1;
                index += 1;
            }
        }
    }
}

/*
 * ship_stats_selectors_publish_count: rebuild the active-selector list and publish its count.
 *
 * Game: as ship_stats_selectors_apply_shared, storing the count.
 * In: none.
 * Out: none.
 * Side effects: writes the shared state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_stats_selectors_publish_count(void) {
    s8 selectors[0x16];

    ship_stats_selectors_publish_count_collect_active_selectors(selectors);
    *(s32 *)&((s8 *)&game_progress)[0x157C] =
        ship_stats_maximum_hp(&((s8 *)&game_progress)[0x1568], selectors);
}

/* --- 0x8021B4B4: install one of the five ships into the shared state --- */

static inline u8 *record_for_index(s32 index) {
    u8 *record;
    s32 valid;

    record = 0;
    valid = (s32)(__UINTPTR_TYPE__)record;
    if ((index >= 0) && (index < 5)) {
        valid = 1;
    }
    if (valid != 0) {
        record = ((u8 *)&ship_presets) + (index * 0x64);
    }
    return record;
}

static inline void ship_stats_select_ship_collect_active_selectors(s8 *selectors) {
    if (selectors != 0) {
        s32 selector;
        s32 count;
        s8 *cursor;

        selector = 0;
        cursor = selectors;
        count = selector;
        while ((selector < 0x16) && (count < 0x16)) {
            if (flag_425_test((s8)selector) != 0) {
                *cursor = (s8)selector;
                count += 1;
                cursor += 1;
            }
            selector += 1;
        }

        {
            s32 index = count;
            while (index < 0x16) {
                selectors[index] = -1;
                index += 1;
            }
        }
    }
}

/*
 * ship_stats_select_ship: install one of the five ships into the shared state.
 *
 * Game: copies the record and rebuilds the active-selector configuration.
 * In: the index.
 * Out: as the decompiled source.
 * Side effects: writes the shared state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_stats_select_ship(s32 index) {
    s8 selectors[0x16];
    s32 valid;

    valid = 0;
    if ((index >= 0) && (index < 5)) {
        valid = 1;
    }
    if (valid == 0) {
        return;
    }

    {
        u8 *record = record_for_index(index);
        u8 *state = ((u8 *)&game_progress) + 0x1568;

        state[0] = (u8)index;
        if ((state != 0) && (record != 0)) {
            words_copy_block(state + 2, record, 0x11);
            ((u8 *)&game_progress)[0x157A] = 0;
        }

        ship_stats_selectors_publish_count();
        ship_stats_select_ship_collect_active_selectors(selectors);
        ship_stats_fill_record(party_derived_stats + 0x2DC, state, selectors);
    }
}

/* --- 0x8021B644: load a ship preset into the ship state block --- */

static inline s32 ship_stats_preset_install_collect_active_selectors(s8 *selectors) {
    s32 selector;
    s8 *cursor;
    s32 count;
    selector = 0;
    cursor = selectors;
    count = selector;
    while ((selector < 0x16) && (count < 0x16)) {
        if (flag_425_test((s8)selector) != 0) {
            *cursor = (s8)selector;
            count += 1;
            cursor += 1;
        }
        selector += 1;
    }
    return count;
}

static inline void apply_primary_values(u8 *record, u8 *state) {
    s32 slot;
    s32 valid;
    s16 value;
    for (slot = 0; slot < 5; slot++) {
        value = *(s16 *)(record + 0x30 + slot * 2);
        if (state != 0) {
            valid = 0;
            if ((slot >= 0) && (slot < 5)) {
                valid = 1;
            }
            if (valid != 0) {
                valid = 0;
                if ((value >= 0x190) && (value <= 0x1B7)) {
                    valid = 1;
                }
                if (valid != 0) {
                    *(s16 *)(((u8 *)&game_progress) + 0x1580 + slot * 2) = value;
                    inventory_add_item(value);
                }
            }
        }
    }
}

/*
 * Ship items (0x1B8..0x1DF) from record +0x3A. Retail stores them at
 * +0x1580 + 2*slot, over ship-part slots 0..2, not the item slots at +0x158A.
 */
static inline void apply_secondary_values(u8 *record, u8 *state) {
    s32 slot;
    s32 valid;
    s16 value;
    for (slot = 0; slot < 3; slot++) {
        value = *(s16 *)(record + 0x3A + slot * 2);
        if (state != 0) {
            valid = 0;
            if ((slot >= 0) && (slot < 3)) {
                valid = 1;
            }
            if (valid != 0) {
                valid = 0;
                if ((value >= 0x1B8) && (value <= 0x1DF)) {
                    valid = 1;
                }
                if (valid != 0) {
                    /* The part-slot slip described above is latent: every
                       preset holds -1 at +0x3A, so nothing is stored. */
                    *(s16 *)(((u8 *)&game_progress) + 0x1580 + slot * 2) = value;
                    inventory_add_item(value);
                }
            }
        }
    }
}

/*
 * Loads ship preset `index` (0..4, 0x64-byte records at ship_presets) into
 * the ship state at game_progress+0x1568, re-announces its parts and items,
 * and recomputes the ship stats record at party_derived_stats+0x2DC.
 */
/*
 * ship_stats_preset_install: load a ship preset into the ship state block.
 *
 * Game: for index 0 to 4 stores the index at game_progress +0x1568, copies the 17-byte name from
 *   ship_presets, resets the eight halfwords and the rest as the decompiled source.
 * In: the index.
 * Out: none.
 * Side effects: writes game_progress.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_stats_preset_install(s32 index) {
    s8 selectors[0x16];
    s32 valid;
    valid = 0;
    if ((index >= 0) && (index < 5)) {
        valid = 1;
    }
    if (valid == 0) {
        return;
    }
    {
        u8 *record = record_for_index(index);
        u8 *state = ((u8 *)&game_progress) + 0x1568;
        /* +0x1568 ship id; the record's 0x11-byte name goes to +0x156A. */
        state[0] = (u8)index;
        if ((state != 0) && (record != 0)) {
            words_copy_block(state + 2, record, 0x11);
            ((u8 *)&game_progress)[0x157A] = 0;
        }
        if (state != 0) {
            /* Five ship-part slots. */
            *(s16 *)(((u8 *)&game_progress) + 0x1580) = -1;
            *(s16 *)(((u8 *)&game_progress) + 0x1582) = -1;
            *(s16 *)(((u8 *)&game_progress) + 0x1584) = -1;
            *(s16 *)(((u8 *)&game_progress) + 0x1586) = -1;
            *(s16 *)(((u8 *)&game_progress) + 0x1588) = -1;
        }
        if (state != 0) {
            /* Three ship-item slots. */
            *(s16 *)(((u8 *)&game_progress) + 0x158A) = -1;
            *(s16 *)(((u8 *)&game_progress) + 0x158C) = -1;
            *(s16 *)(((u8 *)&game_progress) + 0x158E) = -1;
        }
        /* 0x1AE is a ship-part id; the reason for this call is unknown. */
        inventory_take_item(0x1AE);
        if ((state != 0) && (record != 0)) {
            apply_primary_values(record, state);
        }
        if ((state != 0) && (record != 0)) {
            apply_secondary_values(record, state);
        }
        ship_stats_selectors_publish_count();
        if (selectors != 0) {
            s32 count = ship_stats_preset_install_collect_active_selectors(selectors);
            while (count < 0x16) {
                selectors[count] = -1;
                count += 1;
            }
        }
        ship_stats_fill_record(party_derived_stats + 0x2DC, state, selectors);
    }
}

/* --- 0x8021B91C: install a ship and apply one validated field --- */

/*
 * ship_stats_select_ship_with_field: install a ship and apply one validated field.
 *
 * Game: as ship_stats_select_ship, also applying one record field.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the shared state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_stats_select_ship_with_field(s32 index) {
    s8 selectors[0x16];
    s32 valid;

    valid = 0;
    if ((index >= 0) && (index < 5)) {
        valid = 1;
    }
    if (valid == 0) {
        return;
    }

    {
        u8 *record = record_for_index(index);
        u8 *state = ((u8 *)&game_progress) + 0x1568;
        s16 value;

        state[0] = (u8)index;
        if ((state != 0) && (record != 0)) {
            words_copy_block(state + 2, record, 0x11);
            ((u8 *)&game_progress)[0x157A] = 0;
        }

        value = *(s16 *)(record + 0x38);
        if (state != 0) {
            valid = 0;
            if ((value >= 0x190) && (value <= 0x1B7)) {
                valid = 1;
            }
            if (valid != 0) {
                *(s16 *)(((u8 *)&game_progress) + 0x1588) = value;
                inventory_add_item(value);
            }
        }

        ship_stats_selectors_publish_count();
        if (selectors != 0) {
            s32 count = collect_active_selectors(selectors);
            while (count < 0x16) {
                selectors[count] = -1;
                count += 1;
            }
        }
        ship_stats_fill_record(party_derived_stats + 0x2DC, state, selectors);
    }
}

/* --- 0x8021BAEC: ship preset load --- */

static inline u8 *ship_stats_load_preset_record_for_index(s32 index) {
    u8 *record = 0;
    s32 valid = 0;

    if ((index >= 0) && (index < 5)) {
        valid = 1;
    }
    if (valid != 0) {
        record = ((u8 *)&ship_presets) + (index * 0x64);
    }
    return record;
}

static inline s32 ship_stats_load_preset_collect_active_selectors(s8 *selectors) {
    s32 selector;
    s8 *cursor;
    s32 count;

    selector = 0;
    cursor = selectors;
    count = selector;
    while ((selector < 0x16) && (count < 0x16)) {
        if (flag_425_test((s8)selector) != 0) {
            *cursor = (s8)selector;
            count += 1;
            cursor += 1;
        }
        selector += 1;
    }
    return count;
}

static inline void apply_value(u8 *state, s32 slot, int value_wide,
                               s32 count, s32 minimum, s32 maximum) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 valid;
    if (state != 0) {
        valid = 0;
        if (slot >= 0 && slot < count) valid = 1;
        if (valid != 0) {
            valid = 0;
            if (value >= minimum && value <= maximum) valid = 1;
            if (valid != 0) {
                *(s16 *)(((u8 *)&game_progress) + 0x1580 + slot * 2) = value;
                inventory_add_item(value);
            }
        }
    }
}

static inline void apply_party_values(u8 *state, u8 *record) {
    s32 i;

    if (state != 0 && record != 0) {
        for (i = 0; i < 5; i++) {
            apply_value(state, i, *(s16 *)(record + 0x30 + i * 2), 5, 0x190, 0x1B7);
        }
    }
}

static inline void apply_reserve_values(u8 *state, u8 *record) {
    s32 i;

    if (state != 0 && record != 0) {
        for (i = 0; i < 3; i++) {
            apply_value(state, i, *(s16 *)(record + 0x3A + i * 2), 3, 0x1B8, 0x1DF);
        }
    }
}

void ship_stats_load_preset(s32 index) {
    s8 selectors[0x16];
    s32 valid;

    valid = 0;
    if ((index >= 0) && (index < 5)) {
        valid = 1;
    }
    if (valid == 0) {
        return;
    }

    {
        u8 *record = ship_stats_load_preset_record_for_index(index);
        u8 *state = ((u8 *)&game_progress) + 0x1568;

        ((u8 *)&game_progress)[0x1569] = 0;
        state[0] = (u8)index;
        if ((state != 0) && (record != 0)) {
            words_copy_block(state + 2, record, 0x11);
            ((u8 *)&game_progress)[0x157A] = 0;
        }

        apply_party_values(state, record);
        apply_reserve_values(state, record);

        ship_stats_selectors_publish_count();
        if (selectors != 0) {
            s32 count = ship_stats_load_preset_collect_active_selectors(selectors);
            while (count < 0x16) {
                selectors[count] = -1;
                count += 1;
            }
        }
        ship_stats_fill_record(party_derived_stats + 0x2DC, state, selectors);
    }
}

/* --- 0x8021BD7C: reset or select a setup path of the shared state --- */

/*
 * ship_stats_setup_dispatch: reset or select a setup path of the shared state.
 *
 * Game: negative values reset the state and rebuild the 22-byte list; others select as the decomp
 *   note.
 * In: the value.
 * Out: none.
 * Side effects: writes the shared state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_stats_setup_dispatch(s32 value) {
    s8 selectors[0x16];

    if (value < 0) {
        ship_stats_entry_state_reset();

        if (selectors != 0) {
            s32 count = collect_active_selectors(selectors);
            while (count < 0x16) {
                selectors[count] = -1;
                count += 1;
            }
        }

        ship_stats_fill_record(
            ((s8 *)&party_derived_stats) + 0x2DC,
            ((s8 *)&game_progress) + 0x1568,
            selectors
        );
    } else {
        switch (value) {
        case 1:
            ship_stats_load_preset(value);
            break;
        case 0:
            ship_stats_select_ship_with_field(value);
            break;
        case 2:
            ship_stats_preset_install(value);
            break;
        case 3:
        case 4:
            ship_stats_select_ship(value);
            break;
        }
    }
}

/* --- 0x8021BED0: reset the shared battle-entry state --- */

/*
 * ship_stats_entry_state_reset: reset the shared battle-entry state.
 *
 * Game: writes -1 to the ship id byte at game_progress +0x1568 and clears the rest.
 * In: none.
 * Out: none.
 * Side effects: writes game_progress.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_stats_entry_state_reset(void)
{
    s32 i;

    ((s8 *)&game_progress)[0x1568] = -1;
    ((s8 *)&game_progress)[0x1569] = 0;
    *(s32 *)&((s8 *)&game_progress)[0x157c] = 0;

    for (i = 0; i < 17; i++) {
        ((s8 *)&game_progress)[0x156a + i] = 0;
    }

    for (i = 0; i < 8; i++) {
        ((s16 *)&((s8 *)&game_progress)[0x1580])[i] = -1;
    }
}
