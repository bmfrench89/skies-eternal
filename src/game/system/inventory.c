#include "character_record.h"
#include "game_progress.h"
#include "growth_tables.h"
/*
 * inventory: the party's items and what they do to its numbers.
 *
 * The party record game_progress holds the members and eight item lists by
 * category (item_category gives an item's category). inventory_add_to_list adds one of an
 * item to a list (up to 99) and inventory_take_from_list takes one away; inventory_count_in_list counts
 * it; the short functions after them fix the category. inventory_item_value_by_kind and
 * inventory_equipment_value_by_key look a value up in the item and equipment tables (weapon_records,
 * accessory_records). party_member_derive_numbers works out a member's derived numbers (experience
 * to the next level, maximum HP with equipment, and so on) into party_derived_stats,
 * party_member_reset_from_growth resets a member from the growth table character_records, and
 * party_work_out_vyse_title works out Vyse's title.
 */

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;

typedef struct {
    s8 key_00;
    char pad_01;
    s16 value_02;
} InventoryRecordValueForKeyRecord;

typedef struct {
    s8 key;
    char pad;
    s16 value;
} KeyValueEntry;

typedef struct {
    char pad_00[0x18];
    s16 value_18;
    s16 value_1A;
    KeyValueEntry entries[1];
} Family0Entry;

typedef struct {
    char pad_00[0x18];
    KeyValueEntry entries[4];
} Family40Entry;

typedef struct {
    char pad_00[0x12];
    KeyValueEntry entries[4];
    char pad_22[6];
} Family6Entry;

typedef struct {
    char pad_00[0x14];
    s16 value_14;
    s16 value_16;
    char pad_18[2];
    KeyValueEntry entries[1];
    char pad_1E[6];
} Family5Entry;

typedef struct PartyMemberDeriveNumbersDerived {
    s16 value_00;
    u8 pad_02[0x02];
    s16 max_hp_04;
    s16 mp_06;
    s16 max_mp_08;
    s16 value_0A;
    s16 value_0C;
    s16 value_0E;
    u8 pad_10[0x04];
    s32 flags_14;
    s32 next_exp_18;
    s16 values_1C[6];
    s16 values_28[16];
    s16 stats_48[5];
    u8 pad_52[0x0E];
    s32 next_skill_exp_60[6];
} PartyMemberDeriveNumbersDerived;

typedef struct PartyMemberDeriveNumbersGrowth {
    u8 pad_00[0x24];
    s16 value_24;
    u8 pad_26[0x0E];
    s16 values_34[6];
    s16 values_40[16];
    u8 pad_60[0x38];
} PartyMemberDeriveNumbersGrowth;

typedef struct PartyMemberDeriveNumbersEntry {
    s8 key;
    u8 pad_01;
    s16 value;
} PartyMemberDeriveNumbersEntry;

typedef struct PartyMemberDeriveNumbersItem {
    u8 pad_00[0x18];
    PartyMemberDeriveNumbersEntry entries[4];
} PartyMemberDeriveNumbersItem;

typedef struct {
    s8 key;
    char pad_01;
    s16 value;
} InventoryEquipmentValueByKeyEntry;

typedef struct {
    char pad_00[0x18];
    InventoryEquipmentValueByKeyEntry entries[4];
} InventoryEquipmentValueByKeyRow;

typedef struct PartyMemberFillStatsStats {
    u8 pad_00[0x48];
    s16 base_attack_48;
    u8 pad_4A[0x02];
    s16 base_defense_4C;
    s16 base_quick_4E;
    u8 pad_50[0x02];
    s16 attack_52;
    s16 defense_54;
    s16 magic_defense_56;
    s16 hit_58;
    s16 quick_5A;
} PartyMemberFillStatsStats;

typedef struct PartyWorkOutVyseTitleTitle {
    u8 pad_00[0x19];
    u8 threshold_19;
    u8 pad_1A[8];
} PartyWorkOutVyseTitleTitle;

typedef struct PartyWorkOutVyseTitleConfig {
    u8 pad_000[0x2DA];
    u8 title_2DA;
} PartyWorkOutVyseTitleConfig;

typedef struct PartyWorkOutVyseTitleSave {
    u8 pad_00[0x33];
    s8 rank_33;
    u8 pad_34[0x1A];
    s8 money_4E[4];
    u8 pad_52[0x17];
    s8 level_69;
    u8 pad_6A[2];
    s8 chapter_6C;
    s8 crew_6D;
} PartyWorkOutVyseTitleSave;

typedef struct PartyMemberResetFromGrowthGrowth {
    char name_00[0x0B];
    u8 pad_0B[0x04];
    s8 hp_0F;
    u8 value_10;
    u8 pad_11[0x09];
    s16 mp_1A;
    s16 mp_max_1C;
    u8 pad_1E[0x0A];
    s32 exp_28;
    u8 pad_2C[0x34];
    s16 base_60[5];
    u8 pad_6A[0x16];
    s32 skill_exp_80[6];
} PartyMemberResetFromGrowthGrowth;

extern PartyMemberDeriveNumbersGrowth character_records[];
extern Family0Entry weapon_records[];
extern Family40Entry armor_records[];
extern Family40Entry accessory_records[];
extern PartyWorkOutVyseTitleTitle vyse_titles[];
extern const s8 level_pairs[][2];
extern Family5Entry ship_cannon_records[];
extern Family6Entry ship_accessory_records[];
extern u8 party_derived_stats[];
extern PartyWorkOutVyseTitleSave script_byte_variables;
extern u32 event_flag_bits[];
extern GrowthTables *growth_tables;

extern void party_member_rebuild_growth(s32 index);
extern s32 item_category(s32 value_wide);
extern s32 fn_8025A1A4(f32 value);

s32 inventory_record_value_for_key(InventoryRecordValueForKeyRecord *record, s32 key);
s16 inventory_item_value_by_kind(s32 item_id, s32 kind);
void party_member_derive_numbers(s32 index);
s8 inventory_equipment_value_by_key(int item_id_wide, s32 kind);
void party_member_fill_stats(PartyMemberFillStatsStats *stats, s32 index);
u8 party_work_out_vyse_title(void);
void party_refresh_summary(void);
void party_member_reset_from_growth(s32 member);
void inventory_take_from_list(int item_id_wide, s32 list_kind);
void inventory_take_item(int value_wide);
u8 inventory_count_in_list(int item_id_wide, u32 list_kind);
void inventory_add_to_list(int item_id_wide, s32 mode);
void inventory_add_item(int value_wide);
void inventory_take_category2(int value_wide);
void inventory_add_category2(int value_wide);
void inventory_take_category1(int value_wide);
void inventory_add_category1(int value_wide);
void inventory_take_category0(int value_wide);
void inventory_add_category0(int value_wide);

/* --- 0x801EE324: a record's value when its key matches --- */

/* Returns the record's s16 value when its signed byte key matches, else 0. */
s32 inventory_record_value_for_key(InventoryRecordValueForKeyRecord *record, s32 key) {
    s32 result = 0;

    if (record->key_00 == key) {
        result = record->value_02;
    }

    return result;
}

/* --- 0x801EE344: an item's value by kind, from its category's table --- */

s16 inventory_item_value_by_kind(s32 item_id, s32 kind) {
    s16 result = 0;
    s32 i = 0;

    switch (item_category(item_id)) {
    case 0: {
        s16 id = item_id;
        KeyValueEntry *entry = weapon_records[id].entries;

        if (entry->key == kind) {
            result = entry->value;
        }

        if (kind == 0x10) {
            result = (s16)(result + weapon_records[id].value_18);
        }

        if (kind == 0x13) {
            result += weapon_records[id].value_1A;
        }
        break;
    }
    case 1: {
        s16 id = item_id;
        KeyValueEntry *entry = armor_records[id - 0x50].entries;

        do {
            if (entry->key == kind) {
                result = (s16)(result + entry->value);
            }
            i++;
            entry++;
        } while (i < 4);
        break;
    }
    case 2: {
        s16 id = item_id;
        KeyValueEntry *entry = accessory_records[id - 0xA0].entries;

        do {
            if (entry->key == kind) {
                result = (s16)(result + entry->value);
            }
            i++;
            entry++;
        } while (i < 4);
        break;
    }
    case 5: {
        s16 id = item_id;
        KeyValueEntry *keyValue = ship_cannon_records[id - 0x190].entries;

        do {
            if (keyValue->key == kind) {
                result = (s16)(result + keyValue->value);
            }
            i++;
            keyValue++;
        } while (i < 1);

        if (kind == 0x10) {
            result = (s16)(result + ship_cannon_records[id - 0x190].value_14);
        }

        if (kind == 0x13) {
            result += ship_cannon_records[id - 0x190].value_16;
        }
        break;
    }
    case 6: {
        s16 id = item_id;
        KeyValueEntry *entry = ship_accessory_records[id - 0x1B8].entries;

        do {
            if (entry->key == kind) {
                result = (s16)(result + entry->value);
            }
            i++;
            entry++;
        } while (i < 4);
        break;
    }
    }

    return result;
}

/* --- 0x801EE5A4: work out a member's derived numbers --- */

static inline s16 SumEquipBonus(s32 index, s32 kind)
{
    s16 total = 0;

    if (((CharacterRecord *)&game_progress)[index].weapon != -1) {
        total = inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].weapon, kind);
    }
    if (((CharacterRecord *)&game_progress)[index].armor != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].armor, kind);
    }
    if (((CharacterRecord *)&game_progress)[index].accessory != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].accessory, kind);
    }
    return total;
}

static inline s8 FindItemValue(PartyMemberDeriveNumbersEntry *entries, s32 key)
{
    s8 value = -1;
    s32 i;
    PartyMemberDeriveNumbersEntry *entry;

    entry = entries;
    i = 0;
    do {
        if (entry->key == key) {
            value = entry->value;
            break;
        }
        i++;
        entry++;
    } while (i < 4);
    return value;
}

static inline void ApplyAccessoryBytes(u8 *state, s32 accessory)
{
    PartyMemberDeriveNumbersEntry *entries;
    s8 value;

    entries = ((PartyMemberDeriveNumbersItem *)&accessory_records)[accessory - 0xA0].entries;
    value = FindItemValue(entries, 0x50);
    if (value != -1) {
        ((s8 *)state)[0x2D5] = value;
    }
    value = FindItemValue(entries, 0x52);
    if (value != -1) {
        ((s8 *)state)[0x2D6] = value;
    }
    value = FindItemValue(entries, 0x51);
    if (value != -1) {
        ((s8 *)state)[0x2D7] = value;
    }
    value = FindItemValue(entries, 0x53);
    if (value != -1) {
        ((s8 *)state)[0x2D8] = value;
    }
    value = FindItemValue(entries, 0x54);
    if (value != -1) {
        ((s8 *)state)[0x2D9] = value;
    }
}

static inline s32 HasItemKey44(CharacterRecord *member)
{
    s32 i;

    if (member->armor != -1) {
        for (i = 0; i < 4; i++) {
            if (((PartyMemberDeriveNumbersItem *)&armor_records)[member->armor - 0x50].entries[i].key == 0x44) {
                return 1;
            }
        }
    }
    if (member->accessory != -1) {
        for (i = 0; i < 4; i++) {
            if (((PartyMemberDeriveNumbersItem *)&accessory_records)[member->accessory - 0xA0].entries[i].key == 0x44) {
                return 1;
            }
        }
    }
    return 0;
}

void party_member_derive_numbers(s32 index)
{
    CharacterRecord *member = &((CharacterRecord *)&game_progress)[index];
    u8 *state = party_derived_stats;
    PartyMemberDeriveNumbersDerived *stats = (PartyMemberDeriveNumbersDerived *)(state + index * 0x78);
    PartyMemberDeriveNumbersGrowth *growth = &character_records[index];
    s32 *flags;
    s32 i;
    s16 (*skill)[6];
    s8 value;

    stats->next_exp_18 = growth_tables->exp[index][member->level] - member->exp;
    skill = growth_tables->skill_exp[index];
    for (i = 0; i < 6; i++) {
        stats->next_skill_exp_60[i] = skill[i][member->grades[i]] - member->element_exp[i];
    }

    stats->value_00 = SumEquipBonus(index, 0x48);

    stats->max_hp_04 = member->max_hp;
    stats->max_hp_04 += SumEquipBonus(index, 0x4C);
    if (stats->max_hp_04 > 9999) {
        stats->max_hp_04 = 9999;
    }

    stats->max_mp_08 = member->max_spirit;
    stats->max_mp_08 += SumEquipBonus(index, 0x4B);

    stats->mp_06 = member->spirit;
    stats->mp_06 += SumEquipBonus(index, 0x4A);
    if (stats->mp_06 > stats->max_mp_08) {
        stats->mp_06 = stats->max_mp_08;
    }

    stats->value_0E = growth->value_24;
    stats->value_0E += SumEquipBonus(index, 0x49);

    i = 0;
    do {
        stats->values_1C[i] = growth->values_34[i];
        stats->values_1C[i] += SumEquipBonus(index, i + 0x20);
        i++;
    } while (i < 6);

    i = 0;
    do {
        stats->values_28[i] = growth->values_40[i];
        stats->values_28[i] += SumEquipBonus(index, i + 0x30);
        i++;
    } while (i < 16);

    i = 0;
    do {
        stats->stats_48[i] = member->stats_3A[i];
        stats->stats_48[i] += SumEquipBonus(index, i);
        if (stats->stats_48[i] > 999) {
            stats->stats_48[i] = 999;
        }
        i++;
    } while (i < 5);

    party_member_fill_stats(stats, index);

    ApplyAccessoryBytes(state, ((CharacterRecord *)&game_progress)[index].accessory);

    flags = &stats->flags_14;
    *flags &= 0xFFF8FFB3;
    *flags &= 0xFFFEFFFF;
    if (HasItemKey44(member)) {
        *flags |= 0x10000;
    }

    if (SumEquipBonus(index, 0x40) != 0) {
        *flags |= 0x8;
    }

    if (SumEquipBonus(index, 0x41) != 0) {
        *flags |= 0x4;
    }

    if (SumEquipBonus(index, 0x42) != 0) {
        *flags |= 0x40;
    }

    value = SumEquipBonus(index, 0x4E);
    if (value != 0) {
        *flags |= 0x40000;
        stats->value_0A = value;
    }

    stats->value_0C = 0;
    value = SumEquipBonus(index, 0x4D);
    if (value != 0) {
        *flags |= 0x20000;
        stats->value_0C = value;
    }

    value = SumEquipBonus(index, 0x4F);
    i = 0;
    do {
        stats->values_28[i] += value;
        i++;
    } while (i < 16);
}

/* --- 0x801EF000: an equipment item's value by key --- */

s8 inventory_equipment_value_by_key(int item_id_wide, s32 kind) { s16 item_id = (s16)item_id_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 result = -1;
    InventoryEquipmentValueByKeyEntry *entry = ((InventoryEquipmentValueByKeyRow *)&accessory_records)[item_id - 0xA0].entries;
    s32 i = 0;

    do {
        if (entry->key == kind) {
            result = entry->value;
            break;
        }
        i++;
        entry++;
    } while (i < 4);

    return result;
}

/* --- 0x801EF054: fill a stats record for a member --- */

void party_member_fill_stats(PartyMemberFillStatsStats *stats, s32 index) {
    s16 total;

    total = 0;
    stats->attack_52 = stats->base_attack_48;
    if (((CharacterRecord *)&game_progress)[index].weapon != -1) {
        total = inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].weapon, 0x10);
    }
    if (((CharacterRecord *)&game_progress)[index].armor != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].armor, 0x10);
    }
    if (((CharacterRecord *)&game_progress)[index].accessory != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].accessory, 0x10);
    }
    stats->attack_52 += total;
    if (stats->attack_52 > 999) {
        stats->attack_52 = 999;
    }

    total = 0;
    stats->defense_54 = stats->base_defense_4C;
    if (((CharacterRecord *)&game_progress)[index].weapon != -1) {
        total = inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].weapon, 0x11);
    }
    if (((CharacterRecord *)&game_progress)[index].armor != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].armor, 0x11);
    }
    if (((CharacterRecord *)&game_progress)[index].accessory != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].accessory, 0x11);
    }
    stats->defense_54 += total;
    if (stats->defense_54 > 999) {
        stats->defense_54 = 999;
    }

    total = 0;
    stats->magic_defense_56 = stats->base_defense_4C;
    if (((CharacterRecord *)&game_progress)[index].weapon != -1) {
        total = inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].weapon, 0x12);
    }
    if (((CharacterRecord *)&game_progress)[index].armor != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].armor, 0x12);
    }
    if (((CharacterRecord *)&game_progress)[index].accessory != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].accessory, 0x12);
    }
    stats->magic_defense_56 += total;
    if (stats->magic_defense_56 > 999) {
        stats->magic_defense_56 = 999;
    }

    total = 0;
    if (((CharacterRecord *)&game_progress)[index].weapon != -1) {
        total = inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].weapon, 0x13);
    }
    if (((CharacterRecord *)&game_progress)[index].armor != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].armor, 0x13);
    }
    if (((CharacterRecord *)&game_progress)[index].accessory != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].accessory, 0x13);
    }
    stats->hit_58 = total;
    if (stats->hit_58 > 999) {
        stats->hit_58 = 999;
    }

    total = 0;
    stats->quick_5A = stats->base_quick_4E;
    if (((CharacterRecord *)&game_progress)[index].weapon != -1) {
        total = inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].weapon, 0x14);
    }
    if (((CharacterRecord *)&game_progress)[index].armor != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].armor, 0x14);
    }
    if (((CharacterRecord *)&game_progress)[index].accessory != -1) {
        total += inventory_item_value_by_kind(((CharacterRecord *)&game_progress)[index].accessory, 0x14);
    }
    stats->quick_5A += total;
    if (stats->quick_5A > 999) {
        stats->quick_5A = 999;
    }
}

/* --- 0x801EF300: work out Vyse's title --- */

static inline u8 get_bit_flags(u32 bit)
{
    return (event_flag_bits[bit >> 5] & (1U << (bit & 31))) != 0;
}

static inline s32 count_flags(void)
{
    s32 i;
    s32 total = 0;
    u32 bit;
    u8 flags;

    for (i = 0; i < 0x77; i++) {
        bit = (u32)(i + 0x800);
        flags = get_bit_flags(bit);
        if ((s32)flags == 1) {
            total++;
        }
    }
    return total;
}

u8 party_work_out_vyse_title(void)
{
    s16 level;
    s32 i;
    u32 percent;
    u32 gold;
    u32 missing;
    s32 points;
    s32 found;
    u32 bit;
    s32 count;
    s32 item;
    s16 slot;
    u32 flags;
    PartyWorkOutVyseTitleSave *save;

    (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x17;
    level = game_progress.title_rating;
    if (level < 0xE2) {
        for (i = 0; i < 0x18; i++) {
            if (vyse_titles[i].threshold_19 >= level) {
                (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = i;
                break;
            }
        }
    } else {
        gold = (u8)script_byte_variables.money_4E[0];
        gold |= (u8)script_byte_variables.money_4E[1] << 8;
        gold |= (u8)script_byte_variables.money_4E[2] << 16;
        gold |= (u8)script_byte_variables.money_4E[3] << 24;
        percent = fn_8025A1A4(100.0f * ((f32)count_flags() / 119.0f));
        missing = 0;
        for (slot = 1; slot < 9; slot++) {
            item = slot + 0x1D6;
            if (((s8 (*)(int, s32))inventory_count_in_list)(item, item_category(item)) < 1 && slot != 6) {
                missing++;
            }
        }
        save = &script_byte_variables;
        if (save->rank_33 == 'X' && percent == 100 && save->chapter_6C == 8 &&
            ((s32)(event_flag_bits[0x12] >> 10) & 1) == 1) {
            (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x0F;
        } else if (script_byte_variables.chapter_6C == 8) {
            (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x10;
        } else if (script_byte_variables.rank_33 == 'X' && percent >= 90) {
            (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x11;
        } else if (script_byte_variables.crew_6D >= 12 && ((s32)(event_flag_bits[0x39] >> 7) & 1) == 1 &&
                   ((s32)(event_flag_bits[0x39] >> 8) & 1) == 1 && ((s32)(event_flag_bits[0x39] >> 9) & 1) == 1 &&
                   ((s32)(event_flag_bits[0x39] >> 10) & 1) == 1) {
            (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x12;
        } else if (gold > 1000) {
            (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x13;
        } else if (game_progress.enemies_defeated >= 2500) {
            (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x14;
        } else if (game_progress.gold >= 1000000 && missing == 0) {
            (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x15;
        } else {
            count = 0;
            for (bit = 0x40F; bit < 0x425; bit++) {
                flags = 1U << (bit & 31);
                flags = (event_flag_bits[bit >> 5] & flags) != 0;
                if (flags == 0) {
                    count++;
                }
            }
            if (count == 0) {
                (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x16;
            } else {
                (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x0E;
            }
        }
        points = 0;
        found = 0;
        if (percent >= 90) {
            points++;
        }
        if (save->rank_33 == 'X') {
            points++;
        }
        if (script_byte_variables.chapter_6C == 8) {
            points++;
        }
        if (script_byte_variables.crew_6D >= 12 && ((s32)(event_flag_bits[0x39] >> 7) & 1) == 1 &&
            ((s32)(event_flag_bits[0x39] >> 8) & 1) == 1 && ((s32)(event_flag_bits[0x39] >> 9) & 1) == 1 &&
            ((s32)(event_flag_bits[0x39] >> 10) & 1) == 1) {
            points++;
        }
        if (game_progress.enemies_defeated >= 2500) {
            points++;
        }
        for (bit = 0x40F; bit < 0x425; bit++) {
            flags = 1U << (bit & 31);
            flags = (event_flag_bits[bit >> 5] & flags) != 0;
            if (flags != 0) {
                found++;
            }
        }
        if (found == 22) {
            points++;
        }
        if (points == 6) {
            event_flag_bits[0x22] |= 0x100;
            event_flag_bits[0x59] |= 4;
            event_flag_bits[0x59] |= 0x10;
        }
    }
    if (script_byte_variables.level_69 == 1) {
        (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA = 0x17;
    }
    return (*(PartyWorkOutVyseTitleConfig *)&party_derived_stats).title_2DA;
}

/* --- 0x801EF7E0: refresh the party summary in party_derived_stats --- */

void party_refresh_summary(void)
{
    u8 *state = party_derived_stats;
    s32 i;
    s32 member;
    s32 flag;
    s16 first = 0;
    s16 second = 0;

    ((s8 *)state)[0x2D5] = -1;
    ((s8 *)state)[0x2D6] = -1;
    ((s8 *)state)[0x2D7] = -1;
    ((s8 *)state)[0x2D8] = -1;
    ((s8 *)state)[0x2D9] = -1;
    state[0x2D4] = 0;
    for (i = 0; i < 4; i++) {
        if (((s8 *)&game_progress)[0x328 + i] != -1) {
            state[0x2D4]++;
        }
    }
    for (i = 0; i < 6; i++) {
        party_member_derive_numbers(i);
    }
    flag = 0;
    for (i = 0; i < 4; i++) {
        member = ((s8 *)&game_progress)[0x328 + i];
        if (member == -1) {
            break;
        }
        if ((*(u32 *)(party_derived_stats + member * 0x78 + 0x14) >> 16) & 1) {
            flag = 1;
        }
        first += *(s16 *)(state + member * 0x78 + 0x8);
        second += *(s16 *)(state + member * 0x78 + 0x6);
    }
    if (first >= 100) {
        first = 99;
    }
    if (second >= 100) {
        second = 99;
    }
    *(s16 *)(state + 0x2D0) = first;
    *(s16 *)(state + 0x2D2) = second;
    if (flag == 1) {
        *(s16 *)(state + 0x2D2) = 0;
    }
    party_work_out_vyse_title();
}

/* --- 0x801EF9A8: reset a member from the growth table --- */

void party_member_reset_from_growth(s32 member)
{
    CharacterRecord *record = &((CharacterRecord *)&game_progress)[member];
    const PartyMemberResetFromGrowthGrowth *growth = &((const PartyMemberResetFromGrowthGrowth *)&character_records)[member];
    s32 i;

    for (i = 0; i < 0x0B; i++) {
        record->name[i] = growth->name_00[i];
    }
    record->knock_outs = 0;
    record->mp = growth->hp_0F;
    record->max_mp = growth->hp_0F;
    record->max_mp_exact = growth->hp_0F;
    record->weapon_element = growth->value_10;
    record->moonberries = 0;
    record->hp = growth->mp_1A;
    record->max_hp = growth->mp_max_1C;
    record->spirit = level_pairs[member * 0x63][0];
    record->max_spirit = level_pairs[member * 0x63][1];
    record->value_20 = 1;
    record->enemies_defeated = 0;
    i = 0;
    do {
        record->stats_3A[i] = growth->base_60[i];
        i++;
    } while (i < 5);
    for (i = 0; i < 8; i++) {
        record->learned[i] = 0;
    }
    record->exp = growth->exp_28;
    i = 0;
    do {
        record->element_exp[i] = growth->skill_exp_80[i];
        i++;
    } while (i < 6);
    party_member_rebuild_growth(member);
}

/* --- 0x801EFB74: take one of an item from a category list --- */

void inventory_take_from_list(int item_id_wide, s32 list_kind) { s16 item_id = (s16)item_id_wide; /* skies: narrowed on entry, as on PowerPC */
    InventoryCell *entries;
    InventoryCell *cursor;
    s32 count;
    s32 i;

    switch (list_kind) {
    case 0:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x354);
        break;
    case 1:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x494);
        break;
    case 2:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x5D4);
        break;
    case 3:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x714);
        break;
    case 4:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x854);
        break;
    case 5:
        count = 0x28;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xA0C);
        break;
    case 6:
        count = 0x28;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xAAC);
        break;
    case 7:
        count = 0x1E;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x994);
        break;
    }

    cursor = entries;
    i = 0;
    do {
        if (item_id == cursor->id) {
            entries[i].count--;
            if (entries[i].count > 0) {
                return;
            }
            entries[i].id = -1;
            return;
        }
        i++;
        cursor++;
    } while (i < count);
}

/* --- 0x801EFC88: take one of an item from its own category --- */

void inventory_take_item(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int mode = item_category(value);

    inventory_take_from_list(value, mode);
}

/* --- 0x801EFCC4: how many of an item a category list holds --- */

/*
 * Returns the quantity of item id in the category's inventory list in
 * game_progress, or 0 when absent.
 */
u8 inventory_count_in_list(int item_id_wide, u32 list_kind) { s16 item_id = (s16)item_id_wide; /* skies: narrowed on entry, as on PowerPC */
    InventoryCell *entries;
    InventoryCell *cursor;
    s32 count;
    s32 i;

    switch (list_kind) {
    case 0:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x354);
        break;
    case 1:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x494);
        break;
    case 2:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x5D4);
        break;
    case 3:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x714);
        break;
    case 4:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x854);
        break;
    case 5:
        count = 0x28;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xA0C);
        break;
    case 6:
        count = 0x28;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xAAC);
        break;
    /* Category 7 lies between categories 4 and 5 in memory. */
    case 7:
        count = 0x1E;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x994);
        break;
    }

    cursor = entries;
    i = 0;
    do {
        if (item_id == cursor->id) {
            return entries[i].count;
        }
        i++;
        cursor++;
    } while (i < count);

    return 0;
}

/* --- 0x801EFDC0: add one of an item to a category list --- */

void inventory_add_to_list(int item_id_wide, s32 mode) { s16 item_id = (s16)item_id_wide; /* skies: narrowed on entry, as on PowerPC */
    InventoryCell *cursor;
    InventoryCell *entries;
    s32 i;
    s32 count;

    switch (mode) {
    case 0:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x354);
        break;
    case 1:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x494);
        break;
    case 2:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x5D4);
        break;
    case 3:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x714);
        break;
    case 4:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x854);
        break;
    case 5:
        count = 0x28;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xA0C);
        break;
    case 6:
        count = 0x28;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xAAC);
        break;
    case 7:
        count = 0x1E;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x994);
        break;
    }

    cursor = entries;
    i = 0;
    do {
        if (item_id == cursor->id) {
            if (entries[i].count < 99) {
                entries[i].count++;
            }
            return;
        }
        i++;
        cursor++;
    } while (i < count);

    i = 0;
    cursor = entries;
    do {
        if (cursor->id == -1) {
            entries[i].id = item_id;
            entries[i].count = 1;
            return;
        }
        i++;
        cursor++;
    } while (i < count);
}

/* --- 0x801EFF0C: add one of an item to its own category --- */

void inventory_add_item(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int mode = item_category(value);

    inventory_add_to_list(value, mode);
}

/* --- 0x801EFF48: take one from category 2 --- */

void inventory_take_category2(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    inventory_take_from_list(value, 2);
}

/* --- 0x801EFF6C: add one to category 2 --- */

void inventory_add_category2(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    inventory_add_to_list(value, 2);
}

/* --- 0x801EFF90: take one from category 1 --- */

void inventory_take_category1(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    inventory_take_from_list(value, 1);
}

/* --- 0x801EFFB4: add one to category 1 --- */

void inventory_add_category1(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    inventory_add_to_list(value, 1);
}

/* --- 0x801EFFD8: take one from category 0 --- */

void inventory_take_category0(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    inventory_take_from_list(value, 0);
}

/* --- 0x801EFFFC: add one to category 0 --- */

void inventory_add_category0(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    inventory_add_to_list(value, 0);
}
