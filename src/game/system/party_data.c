/*
 * party_data: the party's data: its records, the growth tables, the equipment, inventory and arts queries, and description lookups..
 */

#include "guest.h"
#include "magic_record.h"
#include "item_record.h"
#include "character_record.h"
#include "game_progress.h"
#include "growth_tables.h"

extern const char *skies_language_string(const char *us);

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;
typedef double f64;

#define GROWTH_TABLES_LOAD_EXP_WORDS (6 * 99)
#define GROWTH_TABLES_LOAD_GRADES_OFFSET 0x948
#define GROWTH_TABLES_LOAD_GRADE_HALVES (6 * 6 * 6)

typedef struct PartyStoreResetState {
    s8 slots[5];
    u8 count;
    u8 config;
    u8 mode;
    u8 flags;
    s8 metadata[17];
    s16 value1A;
    s16 value1C;
    s16 value1E;
    s16 value20;
    s32 value24;
    s32 value28;
    u8 table0[0x140];
    u8 table1[0x140];
    u8 table2[0x140];
    u8 table3[0x140];
    u8 table4[0x140];
    u8 table7[0x78];
    u8 table5[0xA0];
    u8 table6[0xA0];
} PartyStoreResetState;

typedef struct PartyUseFromMenuRow {
    char pad_00[0x12];
    u8 kind_12;
    char pad_13[0x11];
} PartyUseFromMenuRow;

typedef struct Inventory {
    short key;
    signed char count;
    u8 reserved;
} Inventory;

typedef struct Row {
    u8 state;
    u8 unknown1[5];
    short id;
    u8 unknown8[4];
    u32 first, second;
} Row;

typedef struct Result {
    int owner, type;
    u8 mode, unknown9, flag, unknownB[5];
    Row rows[6];
} Result;

typedef struct Store {
    u8 unknown[0x354];
    Inventory group1[80], group2[80], group3[80];
    u8 unknown714[0x2F8];
    Inventory group6[40], group7[40];
} Store;

typedef struct InventoryQueryItemsStore {
    u8 unknown[0x354];
    Inventory group1[80], group2[80], group3[80], group0[80], group5[80], group4[110];
} InventoryQueryItemsStore;

typedef struct SpellRow {
    u8 pad_00[0x11];
    u8 flags_11;
    u8 value_12;
    u8 pad_13[0x11];
} SpellRow;

typedef struct GearRow {
    u8 pad_00[0x11];
    s8 extra_11;
    u8 pad_12[0x0E];
} GearRow;

typedef struct Holding {
    s16 id_00;
    u8 count_02;
    u8 pad_03;
} Holding;

typedef struct ListSlot {
    u8 marked_00;
    u8 count_01;
    s8 extra_02;
    u8 pad_03;
    s16 cost_04;
    s16 id_06;
    s16 kind_08;
    u8 pad_0A[2];
    GuestPtr data_0C; /* the item row or record */
    GuestPtr value_10; /* the description text */
} ListSlot;

typedef struct ItemList {
    u8 pad_00[8];
    s8 page_08;
    u8 page_count_09;
    u8 pad_0A[6];
    ListSlot slots_10[6];
} ItemList;

typedef struct InventoryQueryArtsResult {
    u8 enabled_00;
    s8 kind_01;
    u8 pad_02[2];
    u16 cost_04;
    s16 selector_06;
    s16 level_08;
    s16 value_0A;
    GuestPtr entry_0C; /* const InventoryQueryArtsEntry * */
    GuestPtr metadata_10; /* the description text */
} InventoryQueryArtsResult;

typedef struct InventoryQueryArtsMenu {
    s32 member_00;
    s32 category_04;
    u8 pad_08;
    u8 active_09;
    u8 count_0A;
    u8 pad_0B[5];
    InventoryQueryArtsResult results_10[6];
} InventoryQueryArtsMenu;

typedef struct {
    unsigned char pad[0xA];
    s16 priority;
} EffectTargetPriority;

typedef struct InventoryQuerySpecialArtsResult {
    u8 enabled_00;
    s8 kind_01;
    u8 pad_02[2];
    u16 cost_04;
    s16 selector_06;
    s16 level_08;
    s16 value_0A;
    GuestPtr name_0C; /* const char * */
    GuestPtr metadata_10; /* the description text */
} InventoryQuerySpecialArtsResult;

typedef struct InventoryQuerySpecialArtsMenu {
    s32 member_00;
    s32 category_04;
    u8 pad_08[2];
    u8 active_0A;
    s8 best_gap_0B;
    s32 best_0C;
    InventoryQuerySpecialArtsResult results_10[6];
} InventoryQuerySpecialArtsMenu;

typedef struct CupilChangeFormRow { s8 need; s8 up; s8 pad; s8 down; } CupilChangeFormRow;

typedef struct PartyMemberSetExperienceRecord {
    u8 pad_00[0x0B];
    s8 level_0B;
    u8 pad_0C;
    s8 mp_0D;
    s8 mp_max_0E;
    u8 pad_0F[0x09];
    s16 hp_18;
    s16 hp_max_1A;
    s16 first_1C;
    s16 second_1E;
    u8 pad_20[0x04];
    s32 exp_24;
    f32 mp_growth_28;
    u8 pad_2C[0x0E];
    s16 stats_3A[5];
} PartyMemberSetExperienceRecord;

typedef struct PartyMemberSetExperienceGrowth {
    u8 pad_00[0x1E];
    s16 hp_1E;
    u8 pad_20[0x0C];
    f32 mp_2C;
    u8 pad_30[0x30];
    s16 base_60[5];
    u8 pad_6A[0x02];
    f32 rate_6C[5];
    u8 pad_80[0x18];
} PartyMemberSetExperienceGrowth;

typedef struct PartyMemberSetExperienceState {
    u8 pad_00[0x18];
    s32 next_18;
} PartyMemberSetExperienceState;

typedef struct PartyMemberSetExperienceTable {
    s32 exp_00[0x63];
} PartyMemberSetExperienceTable;

typedef struct PartyMemberSetMagicExperienceGrades {
    s16 thresholds_00[6][6];
} PartyMemberSetMagicExperienceGrades;

typedef struct PartyMemberSetMagicExperienceTable {
    u8 pad_00[0x948];
    PartyMemberSetMagicExperienceGrades grades_948[6];
    s8 pairs_AF8[0x24][2];
} PartyMemberSetMagicExperienceTable;

typedef struct PartyMemberSetMagicExperienceState {
    u8 pad_00[0x60];
    s32 remaining_60[6];
} PartyMemberSetMagicExperienceState;

typedef struct PartyAddMemberEntry {
    u32 first_00;
    u32 values_04[6];
} PartyAddMemberEntry;

typedef struct {
    char pad0[0x12];
    s16 value12;
    s16 value14;
    s16 value16;
    char pad18[0x80];
} PartyAddMemberWithDefaultsEntry;

typedef struct EquipmentCheckUsableWeapon {
    u8 pad_00[0x11];
    s8 member_11;
    u8 pad_12[0x0E];
} EquipmentCheckUsableWeapon;

typedef struct EquipmentCheckUsableGear {
    u8 pad_00[0x11];
    s8 mask_11;
    u8 pad_12[0x16];
} EquipmentCheckUsableGear;

typedef struct EquipmentCheckUsableShipPart {
    u8 pad_00[0x11];
    s8 mask_11;
    u8 slot_12;
    u8 pad_13[0x11];
} EquipmentCheckUsableShipPart;

typedef struct {
    s16 key;
    u8 value;
    u8 pad3;
} InventoryOwnedCountEntry;

typedef struct IndexTable {
    s16 values[8];
} IndexTable;

typedef int (*CompareFunction)(const void *, const void *);

typedef struct Entry { int id; int offset; } Entry;

_Static_assert(GROWTH_TABLES_LOAD_EXP_WORDS * 4 == GROWTH_TABLES_LOAD_GRADES_OFFSET, "the grades follow the experience table");
_Static_assert(GROWTH_TABLES_LOAD_GRADES_OFFSET + GROWTH_TABLES_LOAD_GRADE_HALVES * 2 == 0xAF8, "the byte pairs follow the grades");
_Static_assert(sizeof(ListSlot) == 0x14, "a query row is 0x14 retail bytes");
_Static_assert(sizeof(ItemList) == 0x88, "the query is 0x88 retail bytes");
_Static_assert(sizeof(InventoryQueryArtsResult) == 0x14, "a query row is 0x14 retail bytes");
_Static_assert(sizeof(InventoryQueryArtsMenu) == 0x88, "the query is 0x88 retail bytes");
_Static_assert(sizeof(InventoryQuerySpecialArtsResult) == 0x14, "a query row is 0x14 retail bytes");
_Static_assert(sizeof(InventoryQuerySpecialArtsMenu) == 0x88, "the query is 0x88 retail bytes");

extern char growth_file_name[];
extern const s16 character_records[];
extern GearRow weapon_records[];
extern EquipmentCheckUsableGear armor_records[];
extern EquipmentCheckUsableGear accessory_records[];
extern u16 key_item_records[];
extern char vyse_titles[];
extern s8 level_pairs[][2];
extern CupilChangeFormRow cupil_form_rows[];
extern s8 flag_group_classes[];
extern IndexTable inventory_list_lengths;
extern IndexTable inventory_list_offsets;
extern PartyAddMemberEntry party_catch_up_table[];
extern char script_record_missing_message[];
extern EquipmentCheckUsableShipPart ship_cannon_records[];
extern EquipmentCheckUsableGear ship_accessory_records[];
extern const PartyUseFromMenuRow ship_item_records[];
extern void *magic_descriptions[];
extern void *weapon_descriptions[];
extern void *armor_descriptions[];
extern void *accessory_descriptions[];
extern char *item_descriptions[];
extern char *ship_part_descriptions[];
extern char *ship_item_descriptions[];
extern u8 party_derived_stats[];
extern s8 script_byte_variables[];
extern u32 event_flag_bits[];
extern u8 party_route[];
extern u8 growth_file[];
extern void *encounter_data;
extern void *growth_tables;
extern const char special_art_unlearned_name[8];

extern void *file_load_whole(char *name);
extern void skies_tables_apply_file(const char *name, unsigned char *data, unsigned int length); /* skies: --tables */
extern void debug_print_compiled_out(const char *, ...);
extern void words_swap_blocks(void *a, const void *b, s32 size);
extern void words_copy_block(void *destination, const void *source, s32 size);
extern void arena_free_list0_clone(void *allocation);
extern s32 flag_425_test(int index);
extern s8 party_work_out_vyse_title(void);
extern void party_refresh_summary(void);
extern void party_member_reset_from_growth(s32 index);
extern void inventory_take_item(int value);
extern s8 inventory_count_in_list(int identifier, s32 query);
extern void inventory_add_to_list(s32 item_id_wide, s32 mode);
extern void inventory_take_category2(int value);
extern void inventory_add_category2(int value);
extern void inventory_take_category1(int value);
extern void inventory_add_category1(int value);
extern void inventory_take_category0(int value_wide);
extern void inventory_add_category0(s32 value_wide);
extern s32 script_cmd_16_stub(void);
extern s32 ship_stats_selectors_apply_shared(void);
extern void ship_stats_entry_state_reset(void);
extern void game_qsort(void *base, u32 count, u32 size, s32 (*compare)(const void *, const void *));
extern s32 game_rand(void);
extern void *memset(void *destination, s32 value, unsigned int size);

void party_store_reset(PartyStoreResetState *state);
void growth_tables_load(void);
s32 party_use_from_menu(s32 slot, s32 first, s32 kind, s32 value, s32 all);
s32 ship_item_apply_effect(s32 value, s32 kind);
s32 party_member_record(s32 index, s32 value, int kind_wide);
void party_member_apply_item_restore(s32 unused0, s32 member, s32 magic_index, s32 unused3);
void inventory_query_equipment(Result *result);
void inventory_query_equipment_rows(u8 *out, s16 *ids, s32 count, s32 mode);
void inventory_query_items(Result *result);
void inventory_query_item_rows(ItemList *list, Holding *items, int count, int category);
void inventory_query_arts(InventoryQueryArtsMenu *menu);
s32 inventory_query_compare_priority(EffectTargetPriority *left, EffectTargetPriority *right);
void inventory_query_special_arts(InventoryQuerySpecialArtsMenu *menu);
char *party_title_name_record(int unused0);
void* party_member_magic_exp_to_next(s32 slot, s32 index);
void* party_member_exp_to_next_level(s32 slot);
void cupil_change_form(s32 command);
s32 party_member_set_experience(s32 member, s32 exp);
void party_member_learn_super_moves(s32 selector);
void party_member_set_magic_experience(s32 member, s32 index, s32 value);
void party_member_rebuild_growth(s32 slot);
void save_data_sum_category(void);
void party_swap_with_stored_copy(void);
s32 party_remove_member_with_equipment(s32 member);
s32 party_remove_member(s32 member);
s32 party_insert_member(s32 member);
s32 party_add_member(s32 member);
s32 party_add_member_with_defaults(s32 value);
s32 party_member_has_learned(u8* base, int index_wide);
s32 equipment_check_usable(s32 member, s32 id);
s32 inventory_owned_count(s32 item_id);
s32 item_price_scale(s32 item_id);
s32 item_base_price(s32 item_id);
u32 item_description_text(s32 item_id);
s16 item_category_first_id(int value_wide);
s8 item_category_list_length(int value_wide);
void *item_data_row(int value_wide);
s32 item_category(int value_wide);
s8 moon_stones_owned_mask(void);
s32 party_is_healthy(void);
void party_member_set_accessory(s32 index, int value_wide);
void party_member_set_armor(s32 index, int value_wide);
void party_member_set_weapon(s32 index, int value_wide);
void inventory_sort_category(int index, u32 flags);
s32 inventory_compare_first_key(s16 *first, s16 *second);
s32 inventory_compare_second_key(s16 *left, s16 *right);
s32 flags_count_set_of_22(void);
void moonberry_remove(int count_wide);
s32 moonberry_owned_count(void);
int resource_group_ids_all_status_one(int group_index);

/* --- 0x801F0020: reset a party store to empty --- */

/*
 * party_store_reset: reset a party store to empty.
 *
 * Game: empties one of the two party stores of the game state (the live one at game_progress +0x328
 *   and the second at +0xC48): nobody in the party, every inventory list empty.
 * In: the store. Reads the default byte character_records[0xA1] and 17 bytes from weapon_records +0x400.
 * Out: none.
 * Side effects: fills the eight inventory lists with -1, the five party slots with -1, the count,
 *   mode and flags with 0, the halfword at +0x20 with 100 and the two words at +0x24/+0x28 with
 *   0.
 * Confirmed: read from the code; called twice by growth_tables_load at the start of a game; the
 *   meaning of the 100 and the two words is not worked out
 */
void party_store_reset(PartyStoreResetState *state) {
    s32 i;
    const s8 *source;

    memset(state->table0, -1, sizeof(state->table0));
    memset(state->table1, -1, sizeof(state->table1));
    memset(state->table2, -1, sizeof(state->table2));
    memset(state->table3, -1, sizeof(state->table3));
    memset(state->table4, -1, sizeof(state->table4));
    memset(state->table5, -1, sizeof(state->table5));
    memset(state->table6, -1, sizeof(state->table6));
    memset(state->table7, -1, sizeof(state->table7));

    state->slots[0] = -1;
    state->slots[1] = -1;
    state->slots[2] = -1;
    state->slots[3] = -1;
    state->slots[4] = -1;
    state->count = 0;
    state->config = (u8)character_records[0xA1];
    state->mode = 0;
    state->flags = 0;

    source = ((const s8 *)&weapon_records) + 0x400;
    for (i = 0; i < 17; i++) {
        state->metadata[i] = *source++;
    }

    state->value1A = 0;
    state->value1C = 0;
    state->value1E = 0;
    state->value20 = 100;
    state->value24 = 0;
    state->value28 = 0;
}

/* --- 0x801F01E4: growth tables load --- */

/*
 * Departure from the decomp: the 0xB74-byte growth file is copied raw into growth_file, which
 * growth_tables then points at, so its multi-byte entries arrive in disc byte order.
 * They are converted to host order once, right after the copy. Unconverted, the
 * battle results showed "Next" as 67108859 (0x04000000 - 5) and no level was reached.
 * Port rule: preserve retail ABI and data assumptions;
 * plan section 5.3 ("Byte order of disc data").
 *
 * Layout, from its readers:
 *   +0x000 s32 exp[6][99]             experience to reach each level, per member:
 *                                     party_member_derive_numbers, party_member_set_experience, and the battle
 *                                     results (battle_results_award_experience, level_up_flag_pending_twin) through
 *                                     the battle globals' +0x1C copy of the pointer
 *   +0x948 s16 grades[6][6][6]        skill experience per member, element and
 *                                     grade: party_member_derive_numbers, party_member_set_magic_experience, level_up_flag_pending
 *   +0xAF8 s8 pairs[][2]              bytes (inventory_query_special_arts, party_member_set_magic_experience; the pair at
 *                                     +0xB40 read by party_member_learn_super_moves and party_member_rebuild_growth);
 *                                     left as they are
 *
 * Reads the file named by growth_file_name, copies 0xB74 bytes into growth_file, points
 * growth_tables at it and frees the file. Then sets up the six members
 * (party_member_reset_from_growth), both party records (party_store_reset at game_progress +0x328 and +0xC48),
 * and calls ship_stats_entry_state_reset and party_refresh_summary. Returns ship_stats_selectors_apply_shared().
 */

/* skies: the experience words and the grade halfwords to host order, byte by byte
 * (growth_file is declared as bytes). */
static void growth_tables_load_to_host(u8 *table) {
    u8 *entry;
    u8 byte;
    s32 i;

    for (i = 0; i < GROWTH_TABLES_LOAD_EXP_WORDS; i++) {
        entry = table + i * 4;
        byte = entry[0];
        entry[0] = entry[3];
        entry[3] = byte;
        byte = entry[1];
        entry[1] = entry[2];
        entry[2] = byte;
    }
    for (i = 0; i < GROWTH_TABLES_LOAD_GRADE_HALVES; i++) {
        entry = table + GROWTH_TABLES_LOAD_GRADES_OFFSET + i * 2;
        byte = entry[0];
        entry[0] = entry[1];
        entry[1] = byte;
    }
}

/*
 * growth_tables_load: loads the growth tables and sets up the party.
 *
 * Game: gives the party its level curve and skill grades: the experience each member needs
 *   for each level (the battle results' "Next" and level-ups) and the skill experience per
 *   element and grade; then sets up the six members and both party records.
 * In: none. Reads the growth file named by growth_file_name (0xB74 bytes).
 * Out: none (it ended by returning ship_stats_selectors_apply_shared(), which is void and
 *   whose result no caller read, until tools/port/voidresult.py flagged it, 2026-11-16).
 * Side effects: copies the file into growth_file (and, with --tables, the player's changed
 *   tables over it) and converts its s32 and s16 entries to host order, points growth_tables
 *   at it, frees the file; party_member_reset_from_growth, party_store_reset (at
 *   game_progress +0x328 and +0xC48), ship_stats_entry_state_reset, party_refresh_summary.
 * Confirmed: in a run, the second battle's results showed "Next" as 67108859 for Vyse and
 *   83886075 for Aika and nobody levelled up until the copy was converted (PR #25;
 *   the development notes "A huge number that is a small one times 2^24").
 */
void growth_tables_load(void) {
    void *allocation;
    s32 i;

    allocation = file_load_whole(growth_file_name);
    words_copy_block(growth_file, allocation, 0xB74);
    /* skies: mods (docs/new-moves.md part 2). The copy's last four bytes, past the file, are the
     * learning pairs of the S-moves a mod adds (0x3E, 0x3F): member -1, no one, unless a mod's
     * tables give them (below). */
    ((u8 *)growth_file)[0xB74] = 0xFF;
    ((u8 *)growth_file)[0xB75] = 0;
    ((u8 *)growth_file)[0xB76] = 0xFF;
    ((u8 *)growth_file)[0xB77] = 0;
    /* skies: --tables (decision 0025) writes its changed growth tables over the disc's
     * bytes here, before they are converted; without it this does nothing. */
    skies_tables_apply_file(growth_file_name, (unsigned char *)growth_file, 0xB78);
    growth_tables_load_to_host(growth_file);
    growth_tables = growth_file;
    arena_free_list0_clone(allocation);

    for (i = 0; i < 6; i++) {
        party_member_reset_from_growth(i);
    }

    party_store_reset(((u8 *)&game_progress) + 0x328);
    party_store_reset(((u8 *)&game_progress) + 0xC48);
    ship_stats_entry_state_reset();
    party_refresh_summary();
    ship_stats_selectors_apply_shared();
}

/* --- 0x801F0284: apply a spell, item or ship item used from the field menu --- */

/*
 * party_use_from_menu: apply a spell, item or ship item used from the field menu.
 *
 * Game: what happens when the item-use screen confirms: a spell costs its caster 1 MP and restores
 *   the chosen member or the whole party; an item applies its effect to the chosen member; a ship
 *   item applies to the ship.
 * In: slot (the caster or user), first (the target member), kind (0 spell, 1 item, 5 ship item),
 *   value (the spell or item id), all (1 for one target, else every member of the party list at
 *   +0x328).
 * Out: always 1.
 * Side effects: kind 0: the caster's MP byte (+0x0D) drops by one, then
 *   party_member_apply_item_restore per target. Kind 1: party_member_record with the item row's
 *   effect kind (item_records, from id 0xF0). Kind 5: ship_item_apply_effect with the ship item
 *   row's kind (ship_item_records, from id 0x1E0).
 * Confirmed: read from the code; called by the item-use screen (item_use_screen.c) and a script
 *   command
 */
s32 party_use_from_menu(s32 slot, s32 first, s32 kind, s32 value, s32 all)
{
    s8 *member;
    s32 i;
    s32 index;
    const PartyUseFromMenuRow *row;
    s32 id;

    switch (kind) {
    case 0:
        member = ((s8 *)&game_progress) + slot * 0x5C;
        member[0xD]--;
        if (all == 1) {
            ((void (*)(s32, s32, s32))party_member_apply_item_restore)(slot, first, value);
        } else {
            for (i = 0; i < 4; i++) {
                id = ((s8 *)&game_progress)[0x328 + i];
                if (id != -1) {
                    ((void (*)(s32, s32, s32))party_member_apply_item_restore)(slot, id, value);
                }
            }
        }
        break;
    case 1:
        index = value - 0xF0;
        row = (const PartyUseFromMenuRow *)(item_records + index);
        party_member_record(first, value, row->kind_12);
        break;
    case 5:
        index = value - 0x1E0;
        row = ship_item_records + index;
        ship_item_apply_effect(value, row->kind_12);
        break;
    }
    return 1;
}

/* --- 0x801F039C: apply a ship item used from the menu --- */

/*
 * ship_item_apply_effect: apply a ship item used from the menu.
 *
 * Game: a ship item's effect outside battle: kind 0x64 repairs the ship by ten times the row's
 *   amount, up to its maximum HP; 0x65 repairs it fully; 0x73 raises the ship's level byte by one
 *   and recomputes its stats.
 * In: value (the ship item id, from 0x1E0), kind (the row's effect kind). Reads the ship's HP at
 *   game_progress +0x157C and its maximum at party_derived_stats +0x2DC.
 * Out: always 1.
 * Side effects: writes the ship's HP or level (+0x1569, then ship_stats_selectors_apply_shared); for ids 0x1E0 to 0x1FD
 *   rolls the row's percent chance (+0x14) and on success takes one of the item from the
 *   inventory; party_refresh_summary.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 ship_item_apply_effect(s32 value, s32 kind) {
    s32 chance;
    s32 roll;
    s32 total;
    u8* row;
    u8* battle;
    u8* party;

    row = ((u8 *)&ship_item_records) + ((value - 0x1E0) * 0x24);
    battle = ((u8 *)&game_progress);
    party = party_derived_stats;

    switch ((s16)kind) {
    case 0x64:
            total = *(s32*)(battle + 0x157C) + (((s16)*(s16*)(row + 0x1C)) * 10);
            *(s32*)(battle + 0x157C) = total;
            if (total > *(s32*)(party + 0x2DC)) {
                *(s32*)(battle + 0x157C) = *(s32*)(party + 0x2DC);
            }
            if ((s16)value >= 0x1E0) {
                if ((s16)value <= 0x1FD) {
                    chance = (s8)*(((u8 *)&ship_item_records) + (((s16)value) * 0x24) - 0x436C);
                    if (chance != 0) {
                        roll = game_rand();
                        roll %= 100;
                        if (chance > roll) {
                            inventory_take_item((s16)value);
                        }
                    }
                }
            }
        break;
    case 0x65:
        *(s32*)(battle + 0x157C) = *(s32*)(party + 0x2DC);
        if ((s16)value >= 0x1E0) {
            if ((s16)value <= 0x1FD) {
                chance = (s8)*(((u8 *)&ship_item_records) + (((s16)value) * 0x24) - 0x436C);
                if (chance != 0) {
                    roll = game_rand();
                    roll %= 100;
                    if (chance > roll) {
                        inventory_take_item((s16)value);
                    }
                }
            }
        }
        break;
    case 0x73:
        ((u8 *)&game_progress)[0x1569] = (u8)(((u8 *)&game_progress)[0x1569] + 1);
        ship_stats_selectors_apply_shared();
        if ((s16)value >= 0x1E0) {
            if ((s16)value <= 0x1FD) {
                chance = (s8)*(((u8 *)&ship_item_records) + (((s16)value) * 0x24) - 0x436C);
                if (chance != 0) {
                    roll = game_rand();
                    roll %= 100;
                    if (chance > roll) {
                        inventory_take_item((s16)value);
                    }
                }
            }
        }
        break;
    }

    party_refresh_summary();
    return 1;
}

/* --- 0x801F0588: party member record --- */

/* Party member record: 0x5C bytes, eight records at the start of game_progress. */

/* Item effect row: 0x24 bytes, indexed from item id 0xF0 in item_records. */

/* After an item effect: for item ids 0xF0..0x13F, roll the row's bonus chance
 * (percent) and on success run inventory_take_item for the item.  `chance` is an s8
 * helper local: retail keeps it in r28 in every case, including case 76. */
static inline void roll_bonus(s32 value)
{
    s8 chance;
    s32 roll;

    if ((s16)value >= 0xF0) {
        if ((s16)value < 0x140) {
            chance = (u8)item_records[(s16)value - 0xF0].value_14;
            if (chance != 0) {
                roll = game_rand();
                roll %= 100;
                if (chance > roll) {
                    inventory_take_item((s16)value);
                }
            }
        }
    }
}

static inline void restore_hp(CharacterRecord* member, ItemRecord* row)
{
    switch (row->effect) {
    case 31:
    case 50:
        member->hp += row->power;
        if (member->hp > member->max_hp) {
            member->hp = member->max_hp;
        }
        break;
    case 32:
    case 51:
        member->hp = member->max_hp;
        break;
    }
}

static inline void restore_sp(CharacterRecord* member, ItemRecord* row)
{
    switch (row->effect) {
    case 48:
    case 50:
        member->mp += row->power;
        if (member->mp > member->max_mp) {
            member->mp = member->max_mp;
        }
        break;
    case 49:
    case 51:
        member->mp = member->max_mp;
        break;
    }
}

/* Apply the field effect of battle/field item `value` (kind = its row's
 * restore_kind_12) to party member `index` or, when the row's target mode is
 * not 1, to every occupied party slot. Returns 0 for unsupported kinds. */
s32 party_member_record(s32 index, s32 value, int kind_wide)
{ u8 kind = (u8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 i;
    s32 count;
    s32 member;
    ItemRecord* row;
    CharacterRecord* target;
    s32 mode;

    row = &item_records[value - 0xF0];
    target = (CharacterRecord*)((s8 *)&game_progress) + index;
    mode = row->target;

    switch ((s8)kind) {
    case 31:
    case 32:
        if (mode == 1) {
            restore_hp(target, row);
        } else {
            for (i = 0; i < 4; i++) {
                member = ((s8 *)&game_progress)[0x328 + i];
                if (member != -1) {
                    restore_hp((CharacterRecord*)((s8 *)&game_progress) + member, row);
                }
            }
        }
        roll_bonus(value);
        break;
    case 48:
    case 49:
        if (mode == 1) {
            restore_sp(target, row);
        } else {
            for (i = 0; i < 4; i++) {
                member = ((s8 *)&game_progress)[0x328 + i];
                if (member != -1) {
                    restore_sp((CharacterRecord*)((s8 *)&game_progress) + member, row);
                }
            }
        }
        roll_bonus(value);
        break;
    case 50:
    case 51:
        if (mode == 1) {
            restore_hp(target, row);
            restore_sp(target, row);
        } else {
            for (i = 0; i < 4; i++) {
                member = ((s8 *)&game_progress)[0x328 + i];
                if (member != -1) {
                    restore_hp((CharacterRecord*)((s8 *)&game_progress) + member, row);
                    restore_sp((CharacterRecord*)((s8 *)&game_progress) + member, row);
                }
            }
        }
        roll_bonus(value);
        break;
    case 54:
        target->stats_3A[0] += row->power;
        if (target->stats_3A[0] > 999) {
            target->stats_3A[0] = 999;
        }
        roll_bonus(value);
        break;
    case 55:
        target->stats_3A[1] += row->power;
        if (target->stats_3A[1] > 999) {
            target->stats_3A[1] = 999;
        }
        roll_bonus(value);
        break;
    case 56:
        target->stats_3A[2] += row->power;
        if (target->stats_3A[2] > 999) {
            target->stats_3A[2] = 999;
        }
        roll_bonus(value);
        break;
    case 57:
        target->stats_3A[3] += row->power;
        if (target->stats_3A[3] > 999) {
            target->stats_3A[3] = 999;
        }
        roll_bonus(value);
        break;
    case 58:
        target->stats_3A[4] += row->power;
        if (target->stats_3A[4] > 999) {
            target->stats_3A[4] = 999;
        }
        roll_bonus(value);
        break;
    case 59:
        target->max_hp += row->power;
        if (target->max_hp > 9999) {
            target->max_hp = 9999;
        }
        roll_bonus(value);
        break;
    case 60:
        target->max_mp += row->power;
        target->max_mp_exact += row->power;
        if (target->max_mp > 99) {
            target->max_mp = 99;
            target->max_mp_exact = 99.0f;
        }
        roll_bonus(value);
        break;
    case 53:
        ((s8 *)&game_progress)[0x330]++;
        roll_bonus(value);
        cupil_change_form(0x103);
        ((s8 *)&game_progress)[0xB4C] = 1;
        break;
    case 75:
        ((s8 *)&game_progress)[0x32F]++;
        roll_bonus(value);
        cupil_change_form(0x121);
        ((s8 *)&game_progress)[0xB4C] = 2;
        break;
    case 76:
        count = ((s8 *)&game_progress)[0x330];
        for (i = 0; i < count; i++) {
            inventory_add_to_list(0x103, 3);
        }
        count = ((s8 *)&game_progress)[0x32F];
        for (i = 0; i < count; i++) {
            inventory_add_to_list(0x121, 3);
        }
        ((s8 *)&game_progress)[0x330] = 0;
        ((s8 *)&game_progress)[0x32F] = 0;
        ((s8 *)&game_progress)[0x32E] = 0x20;
        inventory_take_category0(*(s16*)(((s8 *)&game_progress) + 0xC8));
        inventory_add_category0(0x20);
        *(s16*)(((s8 *)&game_progress) + 0xC8) = 0x20;
        ((s8 *)&game_progress)[0xB4C] = 3;
        roll_bonus(value);
        break;
    default:
        return 0;
    }

    party_refresh_summary();
    return 1;
}

/* --- 0x801F11C8: applies item magic_index's restore effect to member member --- */

/*
 * Applies item magic_index's restore effect to member member: code 0x1F adds the
 * item amount up to the maximum, anything else restores to the maximum.
 * Member 6 uses a separate s32 value capped by party_derived_stats + 0x2DC.
 */
void party_member_apply_item_restore(s32 unused0, s32 member, s32 magic_index, s32 unused3) {
    s8 *entry;
    u8 *base;
    u8 *limit_base;
    u8 *slot;
    s32 value;
    s32 limit;

    entry = (s8 *)&magic_records[magic_index];

    if (member == 6) {
        base = ((u8 *)&game_progress);
        limit_base = party_derived_stats;
        if (entry[0x15] == 0x1F) {
            /* Amount x10 for member 6. */
            value = *(s32 *)(base + 0x157C) + (*(s16 *)(entry + 0x2A) * 10);
            limit = *(s32 *)(limit_base + 0x2DC);
            *(s32 *)(base + 0x157C) = value;
            if (value > limit) {
                *(s32 *)(base + 0x157C) = limit;
            }
            return;
        }

        *(s32 *)(base + 0x157C) = *(s32 *)(limit_base + 0x2DC);
        return;
    }

    base = ((u8 *)&game_progress);
    slot = base + (member * 0x5C);
    if (entry[0x15] == 0x1F) {
        value = *(s16 *)(slot + 0x18) + *(s16 *)(entry + 0x1C);
        *(s16 *)(slot + 0x18) = value;
        if (*(s16 *)(slot + 0x18) > *(s16 *)(slot + 0x1A)) {
            *(s16 *)(slot + 0x18) = *(s16 *)(slot + 0x1A);
        }
        return;
    }

    *(s16 *)(slot + 0x18) = *(s16 *)(slot + 0x1A);
}

/* --- 0x801F1280: start an equipment query for the field menu --- */

#define INVENTORY_QUERY_EQUIPMENT_DEFINE_AVAILABILITY(name, field, count)                         \
    static inline int name(int owner) {                               \
        int i;                                                        \
        for (i = 0; i < count; i++)                                    \
            if ((*(Store *)&game_progress).field[i].key != -1 &&                      \
                ((int (*)(int, short))equipment_check_usable)(owner, (*(Store *)&game_progress).field[i].key) == 2)      \
                return 1;                                             \
        return 0;                                                     \
    }

#define INVENTORY_QUERY_EQUIPMENT_BUILD_GROUP(name, field, count)                                \
    if (!name(owner)) {                                               \
        result->type = -1;                                            \
    } else                                                            \
        inventory_query_equipment_rows(result, (*(Store *)&game_progress).field, count, type)

/* The category is the fourth argument to the row builder. */
INVENTORY_QUERY_EQUIPMENT_DEFINE_AVAILABILITY(has_group_1, group1, 80)
INVENTORY_QUERY_EQUIPMENT_DEFINE_AVAILABILITY(has_group_2, group2, 80)
INVENTORY_QUERY_EQUIPMENT_DEFINE_AVAILABILITY(has_group_3, group3, 80)
INVENTORY_QUERY_EQUIPMENT_DEFINE_AVAILABILITY(has_group_6, group6, 40)
INVENTORY_QUERY_EQUIPMENT_DEFINE_AVAILABILITY(has_group_7, group7, 40)
/*
 * inventory_query_equipment: start an equipment query for the field menu.
 *
 * Game: fills the equip screen's list: clears the six rows, then lists the owned pieces of one
 *   category that the owner can equip (weapons, armor, accessories, or the ship's two part
 *   lists).
 * In: the query (owner at +0, category at +4: 1, 2, 3, 6 or 7).
 * Out: none; the category becomes -1 when nothing in the list can be equipped by the owner.
 * Side effects: clears the rows and the flag, then inventory_query_equipment_rows on the 80-entry
 *   lists at game_progress +0x354/+0x494/+0x5D4 or the 40-entry lists at +0xA0C/+0xAAC.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void inventory_query_equipment(Result *result) {
    int i;
    int type, owner;
    result->flag = 0;
    type = result->type;
    owner = result->owner;
    for (i = 0; i < 6; i++) {
        result->rows[i].id = -1;
        result->rows[i].state = 0;
        result->rows[i].first = 0;
        result->rows[i].second = 0;
    }
    switch (type) {
    case 1:
        INVENTORY_QUERY_EQUIPMENT_BUILD_GROUP(has_group_1, group1, 80);
        break;
    case 2:
        INVENTORY_QUERY_EQUIPMENT_BUILD_GROUP(has_group_2, group2, 80);
        break;
    case 3:
        INVENTORY_QUERY_EQUIPMENT_BUILD_GROUP(has_group_3, group3, 80);
        break;
    case 6:
        INVENTORY_QUERY_EQUIPMENT_BUILD_GROUP(has_group_6, group6, 40);
        break;
    case 7:
        INVENTORY_QUERY_EQUIPMENT_BUILD_GROUP(has_group_7, group7, 40);
        break;
    }
}

/* --- 0x801F1590: equipment query row builder --- */

/*
 * Departure from the decomp: the query
 * rows keep their retail 0x14-byte layout (the callers' 0x88-byte buffers hold six), so
 * the row's entry word +0x0C holds the guest address of item_data_row's item record
 * (retail data), which the decomp's u32 prototype cut from the host pointer, and +0x10
 * the guest address of the description text that item_description_text returns.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Walks `count` 4-byte inventory entries, keeps the ids the owner can equip
 * (equipment_check_usable == 2), skips page * 6 of them, fills up to six rows at out + 0x10 (id,
 * state 1, equipped -1 / -2 by mode, the weapon owner byte for mode 1, record, text) and
 * writes the page count to out[9].
 */

/*
 * Equipment query row builder (called by inventory_query_equipment): walks `count` 4-byte inventory
 * entries, keeps ids usable by the owner (equipment_check_usable == 2), skips page * 6 of them and
 * fills up to six 0x14-byte rows at out + 0x10; writes the page count to out[9].
 */
void inventory_query_equipment_rows(u8 *out, s16 *ids, s32 count, s32 mode) {
    u8 *cursor;
    s16 *match10;
    s16 *match12;
    s16 *match14;
    s16 *match1580;
    s16 *match158a;
    s16 id;
    s32 i;
    s32 valid_seen;
    s32 accepted;
    s32 table_index;

    cursor = out;
    accepted = 0;
    valid_seen = 0;
    i = 0;
    table_index = *(s32 *)out; /* query owner (member index) */
    match10 = (s16 *)(((u8 *)&game_progress) + (table_index * 0x5C) + 0x10); /* member slot +0x10 (mode 1) */
    match1580 = (s16 *)(((u8 *)&game_progress) + (table_index * 2) + 0x1580); /* slot array +0x1580 (mode 6) */
    match12 = (s16 *)(((u8 *)&game_progress) + (table_index * 0x5C) + 0x12);
    match14 = (s16 *)(((u8 *)&game_progress) + (table_index * 0x5C) + 0x14);
    match158a = (s16 *)(((u8 *)&game_progress) + (table_index * 2) + 0x158A); /* slot array +0x158A (mode 7) */

    while (i < count) {
        id = *ids;
        if (id != -1) {
            if (((s32 (*)(s32, s16))equipment_check_usable)(table_index, id) == 2) {
                if (((s8)out[8] * 6) <= valid_seen && accepted < 6) { /* out[8] = page */
                    *(s16 *)(cursor + 0x16) = id;
                    cursor[0x10] = 1;
                    ((s8 *)cursor)[0x11] = -2; /* -2 = not equipped, -1 = equipped by the owner */
                    *(GuestPtr *)(cursor + 0x1C) = GUEST(((void * (*)(s16))item_data_row)(id)); /* metadata record */
                    *(GuestPtr *)(cursor + 0x20) = ((u32 (*)(s16))item_description_text)(id); /* the text's guest address */

                    switch (mode) {
                    case 1:
                        if (id == *match10) {
                            ((s8 *)cursor)[0x11] = -1;
                        }
                        cursor[0x12] = ((u8 *)&weapon_records)[(id * 0x20) + 0x11]; /* owner byte */
                        break;
                    case 2:
                        if (id == *match12) {
                            ((s8 *)cursor)[0x11] = -1;
                        }
                        break;
                    case 3:
                        if (id == *match14) {
                            ((s8 *)cursor)[0x11] = -1;
                        }
                        break;
                    case 6:
                        if (*match1580 == id) {
                            ((s8 *)cursor)[0x11] = -1;
                        }
                        break;
                    case 7:
                        if (*match158a == id) {
                            ((s8 *)cursor)[0x11] = -1;
                        }
                        break;
                    }
                    cursor += 0x14;
                    accepted++;
                }
                valid_seen++;
            }
        }
        ids += 2; /* 4-byte entries: s16 id, count byte, pad */
        i++;
    }

    {
        s32 pages = valid_seen / 6;
        if ((valid_seen % 6) != 0) {
            pages++;
        }
        out[9] = pages; /* ceil(valid_seen / 6) */
    }
}

/* --- 0x801F1774: start an item query for the field menu --- */

#define INVENTORY_QUERY_ITEMS_DEFINE_AVAILABILITY(name, field, count)                                        \
    static inline int name(void) {                                                     \
        int i;                                                                         \
        for (i = 0; i < count; i++)                                                    \
            if ((*(InventoryQueryItemsStore *)&game_progress).field[i].key != -1)                                       \
                return 1;                                                              \
        return 0;                                                                      \
    }

#define INVENTORY_QUERY_ITEMS_BUILD_GROUP(name, field, count)                                                \
    if (!name()) {                                                                     \
        result->type = -1;                                                             \
    } else                                                                             \
        inventory_query_item_rows(result, (*(InventoryQueryItemsStore *)&game_progress).field, count, type)

/* Group 4 spans the adjacent 30-, 40-, and 40-entry inventory lists. */
/* The category is the fourth argument, retained in r6 through each scan. */
INVENTORY_QUERY_ITEMS_DEFINE_AVAILABILITY(inventory_query_items_has_group_0, group0, 80)
INVENTORY_QUERY_ITEMS_DEFINE_AVAILABILITY(inventory_query_items_has_group_1, group1, 80)
INVENTORY_QUERY_ITEMS_DEFINE_AVAILABILITY(inventory_query_items_has_group_2, group2, 80)
INVENTORY_QUERY_ITEMS_DEFINE_AVAILABILITY(inventory_query_items_has_group_3, group3, 80)
INVENTORY_QUERY_ITEMS_DEFINE_AVAILABILITY(inventory_query_items_has_group_4, group4, 110)
INVENTORY_QUERY_ITEMS_DEFINE_AVAILABILITY(inventory_query_items_has_group_5, group5, 80)
/*
 * inventory_query_items: start an item query for the field menu.
 *
 * Game: fills the item screen's list: clears the six rows, then lists one inventory category (0 to
 *   5; category 4 runs across three adjacent lists, 110 entries).
 * In: the query (category at +4).
 * Out: none; the category becomes -1 when the list is empty.
 * Side effects: clears the rows and the flag, then inventory_query_item_rows on the category list
 *   in game_progress.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void inventory_query_items(Result *result) {
    int i;
    int type;
    result->flag = 0;
    type = result->type;
    for (i = 0; i < 6; i++) {
        result->rows[i].id = -1;
        result->rows[i].state = 0;
        result->rows[i].first = 0;
        result->rows[i].second = 0;
    }
    switch (type) {
    case 0:
        INVENTORY_QUERY_ITEMS_BUILD_GROUP(inventory_query_items_has_group_0, group0, 80);
        break;
    case 1:
        INVENTORY_QUERY_ITEMS_BUILD_GROUP(inventory_query_items_has_group_1, group1, 80);
        break;
    case 2:
        INVENTORY_QUERY_ITEMS_BUILD_GROUP(inventory_query_items_has_group_2, group2, 80);
        break;
    case 3:
        INVENTORY_QUERY_ITEMS_BUILD_GROUP(inventory_query_items_has_group_3, group3, 80);
        break;
    case 4:
        INVENTORY_QUERY_ITEMS_BUILD_GROUP(inventory_query_items_has_group_4, group4, 110);
        break;
    case 5:
        INVENTORY_QUERY_ITEMS_BUILD_GROUP(inventory_query_items_has_group_5, group5, 80);
        break;
    }
}

/* --- 0x801F1F80: inventory query row builder --- */

/*
 * Departure from the decomp: the query
 * rows keep their retail 0x14-byte layout (the callers' 0x88-byte buffers hold six), so
 * the row's data word +0x0C (an item table row or item_data_row's record, retail data)
 * and its text word +0x10 are guest addresses; the decomp's `void *` moved the text to
 * host +0x18 and the rows to a 0x20 stride. The item texts are entries of
 * item_descriptions, which the host lays out as 8-byte pointers (config/retail_data.json),
 * read by element; item_description_text returns the text's guest address.
 * Port rule: preserve retail ABI and data assumptions
 * and "Recovered 2026-09-27 (batch 11)" (inventory_query_page_count: this builder writes the page
 * count); Decision 0008 and Decision 0012.
 *
 * Walks the holdings (skipping id -1) and fills up to six slots of the current page
 * (page_08 * 6 onwards) with id, count and category data: category 0 (items) takes the
 * item row, its text, cost and kind and marks flag-4 rows; category 4 (magic) takes
 * item_data_row/item_description_text data with cost 240 and marks flag-4 kind-7 spells outside
 * areas 0..4 and 12 while a battle member is current; category 1 adds the weapon's
 * extra byte. It stores the page count, ceil(seen / 6).
 */

/* Item table row: 0x24 bytes (.rodata), indexed from item id 0xF0. */

/* Spell table row: 0x24 bytes, indexed from id 0x1E0. */

/* Equipment table row: 0x20 bytes. */

/* One inventory entry: id and count. */

/* One listed entry: 0x14 bytes. */

static inline void mark_member(ListSlot *slot) {
    int j;
    for (j = 0; j < 4; j++) {
        if (game_progress.party[j] == 2) {
            slot->marked_00 = 1;
            return;
        }
    }
}

void inventory_query_item_rows(ItemList *list, Holding *items, int count, int category) {
    s16 id;
    int i;
    int seen;
    int accepted;

    accepted = 0;
    seen = 0;
    i = 0;
    while (i < count) {
        id = items->id_00;
        if (id != -1) {
            if (list->page_08 * 6 <= seen && accepted < 6) {
                list->slots_10[accepted].id_06 = id;
                list->slots_10[accepted].marked_00 = 0;
                list->slots_10[accepted].count_01 = items->count_02;
                switch (category) {
                case 0: {
                    s16 index = id - 240;
                    /* the slot's generic data pointer is non-const, like item_data_row's result */
                    ItemRecord *entry = &item_records[index];
                    list->slots_10[accepted].data_0C = GUEST(entry);
                    list->slots_10[accepted].value_10 = GUEST(item_descriptions[index]);
                    list->slots_10[accepted].extra_02 = -1;
                    list->slots_10[accepted].cost_04 = item_records[index].target;
                    list->slots_10[accepted].kind_08 = item_records[index].effect;
                    if (item_records[index].usable & 4) {
                        switch (entry->effect) {
                        case 53: case 75: case 76:
                            mark_member(&list->slots_10[accepted]);
                            break;
                        default:
                            list->slots_10[accepted].marked_00 = 1;
                            break;
                        }
                    }
                    break;
                }
                case 4: {
                    int kind = ((int (*)(s16))item_category)(id);
                    list->slots_10[accepted].data_0C = GUEST(((void * (*)(s16))item_data_row)(id));
                    list->slots_10[accepted].value_10 = item_description_text(id);
                    list->slots_10[accepted].cost_04 = 240;
                    if (kind == 7) {
                        s16 index = id - 480;
                        SpellRow *entry = &((SpellRow *)&ship_item_records)[index];
                        u8 flags = entry->flags_11;
                        list->slots_10[accepted].kind_08 = entry->value_12;
                        if ((flags & 4) && game_progress.ship_1568 != -1) {
                            s8 area = script_byte_variables[6];
                            if ((area < 0 || area > 4) && area != 12)
                                list->slots_10[accepted].marked_00 = 1;
                        }
                    }
                    break;
                }
                case 1:
                    list->slots_10[accepted].extra_02 = weapon_records[id].extra_11;
                case 5:
                default:
                    list->slots_10[accepted].data_0C = GUEST(((void * (*)(s16))item_data_row)(id));
                    list->slots_10[accepted].value_10 = item_description_text(id);
                    break;
                }
                accepted++;
            }
            seen++;
        }
        items++;
        i++;
    }
    {
        int pages = seen / 6;
        if (seen % 6) pages++;
        list->page_count_09 = pages;
    }
}

/* --- 0x801F224C: arts query builder --- */

/*
 * Departure from the decomp: the query rows keep
 * their retail 0x14-byte layout, the stride game_qsort sorts them at (the callers'
 * 0x88-byte buffers hold six), so the entry word +0x0C (a row of magic_records, retail
 * data) and the text word +0x10 are guest addresses; the decomp's pointer made the rows
 * 0x18 bytes, overflowing the buffers and sorting misaligned rows. The texts are
 * entries of magic_descriptions, which the host lays out as 8-byte pointers
 * (config/retail_data.json), read by element. The fill stops at six rows.
 * Port rule: preserve retail ABI and data assumptions
 * and "Retail bugs the port must handle" (inventory_query_arts fills results without a six-slot
 * bound); Decision 0008 and Decision 0012.
 *
 * Clears the six rows; when the member owns an art of the query's category, fills one
 * row per owned art of that category (enabled when flag 4 is set and the member's
 * +0x0D is positive; selector, cost, level, entry, value, text) and sorts the rows with
 * inventory_query_compare_priority; otherwise sets the category to -1 and clears +0x09.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 inventory_query_arts_owns(u8 *record, int index_wide)
{
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 mask = 1;

    if (((s8)record[(index / 8) + 0x2C] & (mask << (index % 8))) != 0) {
        return 1;
    }
    return 0;
}

static inline s32 inventory_query_arts_has_category(u8 *record, s32 category)
{
    s32 i;

    for (i = 0; i < 36; i++) {
        if (inventory_query_arts_owns(record, (s8)i) && category == magic_records[i].element) {
            return 1;
        }
    }
    return 0;
}

void inventory_query_arts(InventoryQueryArtsMenu *menu)
{
    s32 kind;
    s32 category;
    s32 found;
    s32 index;
    s32 k;
    s32 count;
    u8 *record;
    InventoryQueryArtsResult *result;

    menu->count_0A = 0;
    category = menu->category_04;
    record = ((u8 *)&game_progress) + menu->member_00 * 0x5C;
    for (k = 0; k < 6; k++) {
        menu->results_10[k].selector_06 = -1;
        menu->results_10[k].value_0A = 10000;
        menu->results_10[k].enabled_00 = 0;
        menu->results_10[k].entry_0C = 0;
        menu->results_10[k].metadata_10 = 0;
    }

    found = inventory_query_arts_has_category(record, category);

    if (!found) {
        menu->category_04 = -1;
        menu->active_09 = 0;
    } else {
        for (index = count = 0; index < 36; index++) {
            if (inventory_query_arts_owns(record, (s8)index)) {
                kind = magic_records[index].element;
                if (kind == category && count < 6) {
                    result = &menu->results_10[count];
                    count++;
                    if ((magic_records[index].usable & 4) && (s8)record[0xD] > 0) {
                        result->enabled_00 = 1;
                    } else {
                        result->enabled_00 = 0;
                    }
                    result->selector_06 = index;
                    result->kind_01 = -2;
                    result->cost_04 = magic_records[index].target;
                    result->level_08 = magic_records[index].effect;
                    result->entry_0C = GUEST(&magic_records[index]);
                    result->value_0A = magic_records[index].value_12;
                    result->metadata_10 = GUEST(magic_descriptions[index]);
                }
            }
        }
        game_qsort(menu->results_10, 6, 0x14, inventory_query_compare_priority);
    }
}

/* --- 0x801F2508: compare two query records by priority --- */

/*
 * inventory_query_compare_priority: compare two query records by priority.
 *
 * Game: the sort order of the magic and S-move lists: lower priority first.
 * In: two records with a signed priority at +0x0A.
 * Out: left priority minus right priority.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 inventory_query_compare_priority(EffectTargetPriority *left, EffectTargetPriority *right) {
    s32 rhs = right->priority;
    s32 lhs = left->priority;

    return lhs - rhs;
}

/* --- 0x801F2518: special-arts query builder --- */

/*
 * Departure from the decomp: the query rows
 * keep their retail 0x14-byte layout, the stride game_qsort sorts them at (the callers'
 * 0x88-byte buffers hold six), so the name word +0x0C (an magic_records row's name or
 * special_art_unlearned_name, retail data) and the text word +0x10 are guest addresses; the decomp's
 * pointer made the rows 0x18 bytes, overflowing the buffers. The texts are entries of
 * magic_descriptions, which the host lays out as 8-byte pointers (config/retail_data.json),
 * read by element.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Clears the six rows, then lists the member's special arts (0x24..0x3B for category 0,
 * 0x3C..0x3D for category 1 when one is learned, else category -1): learned arts with
 * their name and text, unlearned ones (category 0) with the placeholder name. After
 * sorting it finds the unlearned art closest to the member's rank and enables it when
 * enough of item 0x102 is held.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 inventory_query_special_arts_owns(s8 *learned, int index_wide)
{
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 mask = 1;

    if ((learned[index / 8] & (mask << (index % 8))) != 0) {
        return 1;
    }
    return 0;
}

void inventory_query_special_arts(InventoryQuerySpecialArtsMenu *menu)
{
    CharacterRecord *record;
    s32 member;
    s32 first;
    s32 last;
    s32 i;
    s32 k;
    s32 count;
    s32 gap;
    const MagicRecord *entry;
    s8 have;
    s32 not_by_berries;

    menu->active_0A = 1;
    menu->best_0C = -1;
    member = menu->member_00;
    record = (CharacterRecord *)(((u8 *)&game_progress) + member * 0x5C);
    for (k = 0; k < 6; k++) {
        menu->results_10[k].selector_06 = -1;
        menu->results_10[k].enabled_00 = 0;
        menu->results_10[k].value_0A = 10000;
        menu->results_10[k].name_0C = 0;
        menu->results_10[k].metadata_10 = 0;
    }

    if (menu->category_04 == 0) {
        first = 0x24;
        last = 0x3B;
    } else {
        if (menu->category_04 != 1) {
            menu->category_04 = -1;
            return;
        }
        if (!inventory_query_special_arts_owns((s8 *)record->learned, 0x3C) && !inventory_query_special_arts_owns((s8 *)record->learned, 0x3D)) {
            menu->category_04 = -1;
            return;
        }
        first = 0x3C;
        last = 0x3D;
    }

    /* skies: mods (docs/new-moves.md part 2). The S-moves list goes on to the two a mod may
     * add (0x3E, 0x3F, past the combos); an id without a mod's record (kind 0, user 0, which
     * would be Vyse) is left out. Six rows a member. */
    if (last == 0x3B) {
        last = SKIES_MAGIC_COUNT - 1;
    }
    count = 0;
    for (i = first; i <= last && count < 6; i++) {
        entry = &magic_records[i];
        if (i >= 0x3C && first == 0x24 && (i < 0x3E || (entry->kind != 1 && entry->kind != 2))) {
            continue;
        }
        /* skies: an added move that Moonberries do not teach this member (its pair names
         * nobody, as Sky Sanctum's prize, or another member) is listed once learned only. Its
         * pair's 0 Moonberries would otherwise make it the nearest art to buy, always: the
         * Moonberry screen would offer it for 0 or fewer, teach nothing and take the member's
         * Moonberry total down by what had been fed, and the disc's arts could not be bought. */
        not_by_berries = i >= 0x3E && (*(GrowthTables * *)&growth_tables)->pairs[i][0] != member;
        if (not_by_berries && !inventory_query_special_arts_owns((s8 *)record->learned, (s8)i)) {
            continue;
        }
        if (entry->user == member) {
            menu->results_10[count].selector_06 = i;
            menu->results_10[count].kind_01 = -2;
            menu->results_10[count].cost_04 = entry->target;
            menu->results_10[count].level_08 = entry->effect;
            menu->results_10[count].value_0A = (*(GrowthTables * *)&growth_tables)->pairs[i][1];
            if (not_by_berries) {
                /* skies: the rows sort by this count; such a move goes after the disc's arts
                 * (127 at most) and before the empty rows (10000), which end the list. */
                menu->results_10[count].value_0A = 1000;
            }
            if (inventory_query_special_arts_owns((s8 *)record->learned, (s8)i)) {
                menu->results_10[count].enabled_00 = 1;
                menu->results_10[count].name_0C = GUEST(entry->name);
                menu->results_10[count].metadata_10 = GUEST(magic_descriptions[i]);
            } else if (menu->category_04 == 0) {
                menu->results_10[count].enabled_00 = 0;
                menu->results_10[count].name_0C = GUEST(special_art_unlearned_name);
                menu->results_10[count].metadata_10 = GUEST(magic_descriptions[i]);
            }
            count++;
        }
    }
    game_qsort(menu->results_10, 6, 0x14, inventory_query_compare_priority);

    menu->best_gap_0B = 99;
    for (k = 0; k < 6; k++) {
        if (menu->results_10[k].selector_06 != -1) {
            if (!inventory_query_special_arts_owns((s8 *)record->learned, (s8)menu->results_10[k].selector_06) && menu->category_04 == 0) {
                gap = menu->results_10[k].value_0A - record->moonberries;
                if (gap < menu->best_gap_0B) {
                    menu->best_0C = k;
                    menu->best_gap_0B = gap;
                }
            }
        }
    }
    if (menu->best_0C != -1) {
        have = ((s8 (*)(s32))inventory_owned_count)(0x102);
        if (have - menu->best_gap_0B >= 0) {
            menu->results_10[menu->best_0C].enabled_00 = 1;
        }
    }
}

/* --- 0x801F2860: returns the 0x22-byte title-name record for the current title rank (party_work_out_vyse_title) --- */

/*
 * Returns the 0x22-byte title-name record for the current title rank
 * (party_work_out_vyse_title); the argument is ignored.
 */
char *party_title_name_record(int unused0) {
    return (char *)skies_language_string((char *)vyse_titles + (party_work_out_vyse_title() * 0x22)); /* skies: language */
}

/* --- 0x801F2894: a member's magic experience left to the next grade --- */

/*
 * Returns word `index` of the six-word array at +0x60 of 0x78-byte
 * character record `slot` in party_derived_stats (no bounds check).
 */
/*
 * party_member_magic_exp_to_next: a member's magic experience left to the next grade.
 *
 * Game: the status screen's six 'to next' numbers, one per element: the experience a member still
 *   needs for the next grade of that colour of magic.
 * In: slot (the member), index (the element, 0 to 5; not checked). Reads the word array at +0x60
 *   of the member state (0x78 bytes each in party_derived_stats), which
 *   party_member_set_magic_experience writes.
 * Out: the remaining experience (0 at the top grade).
 * Side effects: none.
 * Confirmed: read from the code: party_member_set_magic_experience stores threshold minus
 *   experience there, and status_panel_fill_member_record copies the six into its magic column
 */
void* party_member_magic_exp_to_next(s32 slot, s32 index) {
    s32 slot_offset;
    void** row;

    slot_offset = slot * 0x78;
    row = (void**)(party_derived_stats + slot_offset + 0x60);
    return row[index];
}

/* --- 0x801F28B4: a member's experience left to the next level --- */

/*
 * party_member_exp_to_next_level: a member's experience left to the next level.
 *
 * Game: the status screen's 'Next' number.
 * In: slot (the member). Reads the word at +0x18 of the member state (0x78 bytes each in
 *   party_derived_stats).
 * Out: the remaining experience.
 * Side effects: none.
 * Confirmed: read from the code: status_panel_fill_member_record stores it as the panel's
 *   next-level value
 */
void* party_member_exp_to_next_level(s32 slot) {
    s32 slot_offset;

    slot_offset = slot * 0x78;
    return *(void**)(party_derived_stats + slot_offset + 0x18);
}

/* --- 0x801F28CC: change Cupil's form after it eats a Cham --- */

static inline void select_next(s32 command)
{
    s32 next = -1;
    s32 current;
    CupilChangeFormRow *row;
    s8 candidate;

    game_progress.value_B4F = 0;
    current = game_progress.cupil_weapon;
    if (game_progress.abirik_chams >= 3 && game_progress.chams >= 0x1E) {
        game_progress.value_B4F = 2;
        next = 0x2F;
    } else if (command == 0x103) {
        row = &cupil_form_rows[current - 0x20];
        if (row->need <= game_progress.chams) {
            candidate = row->up;
            if (candidate != -1) {
                next = candidate + 0x20;
                game_progress.value_B4F = 1;
            }
        }
    } else {
        row = &cupil_form_rows[current - 0x20];
        candidate = row->down;
        if (candidate != -1) {
            next = candidate + 0x20;
            game_progress.value_B4F = 1;
        }
    }
    if (next != -1) {
        game_progress.cupil_weapon = next;
        inventory_take_category0(current);
        inventory_add_category0(next);
        game_progress.characters[2].weapon = next;
    }
    game_progress.value_B50 &= ~0x40;
    if (cupil_form_rows[next - 0x20].up != cupil_form_rows[next - 0x20].down) {
        game_progress.value_B50 |= 0x40;
    }
}

/*
 * cupil_change_form: change Cupil's form after it eats a Cham.
 *
 * Game: Cupil, Fina's weapon, changes shape as it is fed. After a Cham (item 0x103) it follows the
 *   current form's 'up' link once it has eaten enough Chams; after an Abirik Cham (0x121) it
 *   follows the 'down' link; with three Abirik Chams and thirty Chams eaten it takes the final
 *   form (weapon 0x2F).
 * In: command (the item id eaten). Reads the current form (weapon id 0x20 to 0x2F at game_progress
 *   +0x32E), the Abirik count (+0x32F), the Cham count (+0x330) and the link rows cupil_form_rows
 *   (need, up, pad, down).
 * Out: none.
 * Side effects: on a change: stores the new form, swaps the weapon in the inventory
 *   (inventory_take_category0, inventory_add_category0) and equips it on member 2 (+0x10 of her
 *   record); sets the mode byte +0xB4F (0 none, 1 changed, 2 final form) and bit 0x40 of +0xB50
 *   when the new form's two links differ.
 * Confirmed: read from the code: party_member_record calls it from the two item effects that count
 *   Chams (53) and Abirik Chams (75)
 */
void cupil_change_form(s32 command)
{
    select_next(command);
}

/* --- 0x801F2A34: sets a party member's experience and applies every level gained --- */

/* Sets a party member's experience and applies every level gained: the five
   stats (capped at 999), MP (s8, capped at 99) and HP (s16, capped at 9999;
   the gain is a quarter of a random share of stat 2 plus the growth table's
   base). Field names follow party_member_record (mp_0D, hp_18). */
s32 party_member_set_experience(s32 member, s32 exp)
{
    s8 (*pair)[2];
    s32 level;
    s32 old;
    s32 k;
    s32 gained;
    PartyMemberSetExperienceState *state;
    PartyMemberSetExperienceRecord *record;
    PartyMemberSetExperienceGrowth *growth;
    s32 *entry;
    f32 target;
    f32 part;
    f32 value;
    f32 chance;
    s16 delta;
    s8 mp;
    s32 gain;

    record = (PartyMemberSetExperienceRecord *)(((u8 *)&game_progress) + member * 0x5C);
    old = record->exp_24;
    entry = (*(PartyMemberSetExperienceTable * *)&growth_tables)[member].exp_00;
    state = (PartyMemberSetExperienceState *)(party_derived_stats + member * 0x78);
    growth = &((PartyMemberSetExperienceGrowth *)&character_records)[member];
    if (exp > 99999999) {
        exp = 99999999;
    }
    record->exp_24 = exp;
    pair = &level_pairs[member * 0x63];
    gained = 0;
    for (level = 0; level < 99; level++, entry++, pair++) {
        if (*entry > exp) {
            break;
        }
        if (*entry > old) {
            gained++;
            for (k = 0; k < 5; k++) {
                target = growth->rate_6C[k];
                target *= (f32)level;
                target += (f32)growth->base_60[k];
                part = target * 0.98f;
                value = target * (0.04f * (3.0517578e-5f * (f32)game_rand()));
                value += part;
                delta = (s16)(value - (f32)record->stats_3A[k]);
                if (delta <= 0 || (f32)delta >= 2.0f * growth->rate_6C[k]) {
                    part = target * 0.98f;
                    value = target * (0.04f * (3.0517578e-5f * (f32)game_rand()));
                    value += part;
                }
                if (value < (f32)record->stats_3A[k]) {
                    value = (f32)record->stats_3A[k];
                }
                if (value > 999.0f) {
                    value = 999.0f;
                }
                record->stats_3A[k] = (s16)(s32)value;
            }
            record->mp_growth_28 += growth->mp_2C;
            mp = (s8)(s32)record->mp_growth_28;
            if (mp > 99) {
                mp = 99;
                record->mp_growth_28 = 99.0f;
            }
            record->mp_0D += (s8)(mp - record->mp_max_0E);
            record->mp_max_0E = mp;
            if (record->mp_0D > record->mp_max_0E) {
                record->mp_0D = record->mp_max_0E;
            }
            chance = 3.0517578e-5f * (f32)game_rand();
            chance = (f32)record->stats_3A[2] * chance;
            gain = (s32)(chance / 4.0f);
            gain += growth->hp_1E;
            record->hp_max_1A += gain;
            if (record->hp_max_1A > 9999) {
                gain -= record->hp_max_1A - 9999;
                record->hp_max_1A = 9999;
            }
            record->hp_18 += gain;
            record->second_1E = (*pair)[1];
            record->first_1C = (*pair)[0];
        }
    }
    record->level_0B = level;
    if (level <= 99) {
        state->next_18 = -1;
    } else {
        state->next_18 = *entry - exp;
    }
    return gained;
}

/* --- 0x801F2E44: teach a member the S-moves their Moonberries have paid for --- */

/*
 * party_member_learn_super_moves: teach a member the S-moves their Moonberries have paid for.
 *
 * Game: S-moves are bought with Moonberries: each has a member and a Moonberry total, and a member
 *   knows every one whose total they have reached.
 * In: selector (the member). Reads the member's Moonberry total (+0x16 of the 0x5C record) and the
 *   24 pairs (member, total) at +0xB40 of the growth tables (growth_tables).
 * Out: none.
 * Side effects: sets bits 0x24 to 0x3B of the member's learned bitset (+0x2C).
 * Confirmed: read from the code; the Moonberry screen calls it after feeding
 *   (moonberry_screen_run, moonberry_screen_input)
 */
/* skies: mods (docs/new-moves.md part 2). The S-moves a mod adds (0x3E, 0x3F) are learned as
 * the disc's are, from their (member, Moonberries) pairs right after the disc's at +0xB40 (the
 * last four bytes of the growth file's copy, member -1 without a mod: growth_tables_load), and
 * only when a mod gave the record (an S-move's kind). */
static void learn_added_super_moves(s32 selector)
{
    const s8 *pairs = (const s8 *)((*(u8 * *)&growth_tables) + 0xB40) + 2 * (0x3E - 0x24);
    CharacterRecord *record = &((CharacterRecord *)&game_progress)[selector];
    s32 id;

    for (id = 0x3E; id < SKIES_MAGIC_COUNT; id++, pairs += 2) {
        if (pairs[0] == selector && pairs[1] <= record->moonberries &&
            (magic_records[id].kind == 1 || magic_records[id].kind == 2)) {
            record->learned[id / 8] |= 1 << (id % 8);
        }
    }
}

void party_member_learn_super_moves(s32 selector)
{
    s8 index;
    u8 *record;
    s8 *state;

    state = (s8 *)((*(u8 * *)&growth_tables) + 0xB40);
    record = ((u8 *)&game_progress) + (selector * 0x5C);
    index = 0x24;
    do {
        s8 state_selector = state[0];
        s8 threshold = state[1];
        state += 2;

        if (state_selector == selector && threshold <= *(s16 *)(record + 0x16)) {
            record[(index / 8) + 0x2C] |= 1 << (index % 8);
        }
        index++;
    } while (index < 0x3C);
    learn_added_super_moves(selector);
}

/* --- 0x801F2ED4: set a member's magic experience in one element --- */

/*
 * party_member_set_magic_experience: set a member's magic experience in one element.
 *
 * Game: magic is learned by colour: battles give experience in the element of the weapon's Moon
 *   Stone, each element has grades, and reaching a grade teaches its spell.
 * In: member, index (the element, 0 to 5), value (the new experience, capped at 9999). Reads the
 *   seven grade thresholds for the member and element at +0x948 of the growth tables and the 36
 *   (element, grade) pairs at +0xAF8.
 * Out: none.
 * Side effects: stores the experience (+0x44) and the grade (+0x34, 6 at the top); sets the
 *   learned bit of each spell whose threshold was crossed since the old value; stores the
 *   experience left to the next grade in the member state (+0x60).
 * Confirmed: read from the code; battle_phase_victory_results calls it with the experience a
 *   battle gave
 */
void party_member_set_magic_experience(s32 member, s32 index, s32 value)
{
    s16 *thresholds;
    PartyMemberSetMagicExperienceGrades *grades;
    s32 k;
    s32 old;
    s32 n;
    s8 *pairs;
    s8 bit;
    s8 first;
    s8 second;
    PartyMemberSetMagicExperienceState *state;
    CharacterRecord *record;
    PartyMemberSetMagicExperienceTable *table;

    record = (CharacterRecord *)(((u8 *)&game_progress) + member * 0x5C);
    state = (PartyMemberSetMagicExperienceState *)(party_derived_stats + member * 0x78);
    table = (*(PartyMemberSetMagicExperienceTable * *)&growth_tables);
    old = record->element_exp[index];
    if (value > 9999) {
        value = 9999;
    }
    record->element_exp[index] = value;
    record->grades[index] = 6;
    grades = &table->grades_948[member];
    thresholds = grades->thresholds_00[index];
    for (k = 0; k < 7; k++) {
        if (thresholds[k] > value) {
            record->grades[index] = k;
            state->remaining_60[index] = thresholds[k] - value;
            break;
        }
        if (thresholds[k] > old) {
            pairs = table->pairs_AF8[0];
            n = 0;
            do {
                first = pairs[0];
                second = pairs[1];
                pairs += 2;
                if (first == index && second == k + 1) {
                    bit = n;
                    record->learned[bit / 8] |= 1 << (bit % 8);
                    break;
                }
                n++;
            } while (n < 0x24);
        }
    }
    if (record->grades[index] == 6) {
        state->remaining_60[index] = 0;
    }
}

/* --- 0x801F3024: rebuild a member's level, magic grades and S-moves from their totals --- */

/* Same-TU copy of party_member_learn_super_moves, which retail auto-inlines here. */
static inline void relearn(s32 selector)
{
    s8 index;
    CharacterRecord *record;
    s8 *state;

    state = (s8 *)((*(u8 * *)&growth_tables) + 0xB40);
    record = &((CharacterRecord *)&game_progress)[selector];
    index = 0x24;
    do {
        s8 state_selector = state[0];
        s8 threshold = state[1];
        state += 2;

        if (state_selector == selector && threshold <= record->moonberries) {
            record->learned[index / 8] |= 1 << (index % 8);
        }
        index++;
    } while (index < 0x3C);
    learn_added_super_moves(selector);
}

static inline s32 get_exp(CharacterRecord *member)
{
    return member->exp;
}

static inline s32 get_value(CharacterRecord *member, s32 index)
{
    return member->element_exp[index];
}

/*
 * party_member_rebuild_growth: rebuild a member's level, magic grades and S-moves from their totals.
 *
 * Game: recomputes everything a member has earned from the totals alone: re-applies the experience
 *   from zero (levels), each element's magic experience from zero (grades and spells), then the
 *   S-moves.
 * In: slot (the member; reads the experience at +0x24, the six magic totals at +0x44 and the
 *   Moonberry total at +0x16).
 * Out: none.
 * Side effects: party_member_set_experience and party_member_set_magic_experience with 0 and then
 *   the saved value; the S-move pass of party_member_learn_super_moves inline.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void party_member_rebuild_growth(s32 slot)
{
    s32 exp;
    s32 value;
    s32 i;
    CharacterRecord *member;

    member = &((CharacterRecord *)&game_progress)[slot];
    exp = get_exp(member);
    member->exp = 0;
    party_member_set_experience(slot, 0);
    party_member_set_experience(slot, exp);
    for (i = 0; i < 6; i++) {
        value = get_value(member, i);
        ((CharacterRecord *)&game_progress)[slot].element_exp[i] = 0;
        party_member_set_magic_experience(slot, i, 0);
        party_member_set_magic_experience(slot, i, value);
    }
    relearn(slot);
}

/* --- 0x801F3148: adds every counted entry of one save-data category --- */

static inline void save_data_sum_category_set(u32 bit)
{
    event_flag_bits[bit >> 5] |= 1 << (bit & 0x1F);
}

/* Adds every counted entry of one save-data category. */
static inline void save_data_sum_category_add(s8 *save, s32 offset, s32 entries, void (*add)(s16))
{
    s32 i;
    s8 *table;
    s32 count;
    s16 id;
    s32 n;
    s8 *entry;

    for (i = 0, table = save; i < entries; i++, table += 4) {
        entry = table + offset;
        id = *(s16 *)entry;
        if (id != -1) {
            count = entry[2];
            for (n = 0; n < count; n++) {
                add(id);
            }
        }
    }
}

static inline void save_data_sum_category_add_first(s8 *save, s32 offset, s32 entries, void (*add)(s16))
{
    s32 n;
    s16 id;
    s32 count;
    s32 i;
    s8 *table;
    s8 *entry;

    for (i = 0, table = save; i < entries; i++, table += 4) {
        entry = table + offset;
        id = *(s16 *)entry;
        if (id != -1) {
            count = entry[2];
            for (n = 0; n < count; n++) {
                add(id);
            }
        }
    }
}

static inline void save_data_sum_category_add_mode(s8 *save, s32 offset, s32 entries, s32 mode)
{
    s32 i;
    s8 *table;
    s32 count;
    s16 id;
    s32 n;
    s8 *entry;

    for (i = 0, table = save; i < entries; i++, table += 4) {
        entry = table + offset;
        id = *(s16 *)entry;
        if (id != -1) {
            count = entry[2];
            for (n = 0; n < count; n++) {
                inventory_add_to_list(id, mode);
            }
        }
    }
}

void save_data_sum_category(void)
{
    s32 n;
    s16 id;
    s32 count;
    s8 *table;
    s8 *party = ((s8 *)&game_progress) + 0x328;
    s8 *save = ((s8 *)&game_progress) + 0xC48;
    s32 i;
    s8 *entry;
    s32 slot;
    s32 pass;
    s8 member;
    s8 *first;
    s8 next;
    s8 *second;
    s8 held;

    *(s32 *)(party + 0x24) += *(s32 *)(save + 0x24);
    party[5] += save[5];
    *(s16 *)(party + 0x1C) += *(s16 *)(save + 0x1C);
    *(s16 *)(party + 0x1E) += *(s16 *)(save + 0x1E);
    *(s32 *)(party + 0x28) += *(s32 *)(save + 0x28);

    for (table = save, i = 0; i < 0x50; i++, table += 4) {
        entry = table + 0x2C;
        id = *(s16 *)entry;
        if (id != -1) {
            count = entry[2];
            for (n = 0; n < count; n++) {
                inventory_add_category0(id);
            }
        }
    }
    save_data_sum_category_add_first(save, 0x16C, 0x50, inventory_add_category1);
    save_data_sum_category_add(save, 0x2AC, 0x50, inventory_add_category2);
    save_data_sum_category_add_mode(save, 0x3EC, 0x50, 3);
    save_data_sum_category_add_mode(save, 0x52C, 0x50, 4);
    save_data_sum_category_add_mode(save, 0x6E4, 0x28, 5);
    save_data_sum_category_add_mode(save, 0x784, 0x28, 6);
    save_data_sum_category_add_mode(save, 0x66C, 0x1E, 7);

    for (i = 0; i < 4; i++) {
        member = save[i];
        if (member != -1) {
            for (slot = 0; slot < 4; slot++) {
                if (party[slot] == -1) {
                    if (member == 2) {
                        ((s8 *)&game_progress)[0xB50] |= 4;
                    }
                    save_data_sum_category_set(member + 0x408);
                    party_derived_stats[0x2D4]++;
                    party[slot] = member;
                    break;
                }
            }
        }
    }

    for (pass = 0; pass < 4; pass++) {
        for (slot = 0; slot < 3; slot++) {
            first = party + slot;
            second = first + 1;
            held = *first;
            next = *second;
            if (next != -1 && held > next) {
                *first = next;
                *second = held;
            }
        }
    }

    party_store_reset(save);
    party_refresh_summary();
}

/* --- 0x801F35A0: swap the party with its stored copy --- */

/* words_swap_blocks swaps `size` bytes (as words) between the two buffers; both are
   written, despite the `const` on the second. */

static inline void party_swap_with_stored_copy_set(u32 bit)
{
    event_flag_bits[bit >> 5] |= 1 << (bit & 0x1F);
}

static inline void party_swap_with_stored_copy_clear(u32 bit)
{
    event_flag_bits[bit >> 5] &= ~(1 << (bit & 0x1F));
}

/*
 * party_swap_with_stored_copy: swap the party with its stored copy.
 *
 * Game: the script command that restores a party set aside earlier (the story splits the party and
 *   brings it back): carries a few bytes and a halfword of the live party block over to the
 *   stored one, then swaps the two 0x82C-byte blocks (live at game_progress +0x328, stored at
 *   +0xC48) and fixes the "in the party" flags to match.
 * In: none.
 * Out: none.
 * Side effects: clears flag 0x408 + member for the members leaving and sets it for those arriving
 *   (member 2 also bit 4 of byte +0xB50), recounts the party size (party_derived_stats +0x2D4) and runs
 *   party_refresh_summary.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void party_swap_with_stored_copy(void)
{
    s8 *save = ((s8 *)&game_progress) + 0xC48;
    s8 *party = ((s8 *)&game_progress) + 0x328;
    s32 i;
    s32 member;

    save[6] = party[6];
    save[7] = party[7];
    save[8] = party[8];
    *(s16 *)(save + 0x20) = *(s16 *)(party + 0x20);
    for (i = 0; i < 0x11; i++) {
        save[9 + i] = party[9 + i];
    }
    *(s16 *)(save + 0x20) = *(s16 *)(party + 0x20);
    for (i = 0; i < 4; i++) {
        member = party[i];
        if (member != -1) {
            party_swap_with_stored_copy_clear(member + 0x408);
            if (member == 2) {
                ((s8 *)&game_progress)[0xB50] &= ~4;
            }
        }
    }
    words_swap_blocks(party, save, 0x82C);
    party_derived_stats[0x2D4] = 0;
    for (i = 0; i < 4; i++) {
        member = party[i];
        if (member != -1) {
            party_derived_stats[0x2D4]++;
            party_swap_with_stored_copy_set(member + 0x408);
            if (member == 2) {
                ((s8 *)&game_progress)[0xB50] |= 4;
            }
        }
    }
    party_refresh_summary();
}

/* --- 0x801F3844: remove a member from the party with their equipment --- */

static inline void party_remove_member_with_equipment_set(u32 bit)
{
    event_flag_bits[bit >> 5] |= 1 << (bit & 0x1F);
}

static inline void party_remove_member_with_equipment_clear(u32 bit)
{
    event_flag_bits[bit >> 5] &= ~(1 << (bit & 0x1F));
}

/*
 * party_remove_member_with_equipment: remove a member from the party with their equipment.
 *
 * Game: a member leaves and takes what they wear: their weapon, armor and accessory leave the
 *   inventory with them.
 * In: member.
 * Out: 1 if they were in the party, else 0.
 * Side effects: clears flag 0x408 + member and sets flag 0x402 + member; closes the gap in the
 *   party list (+0x328), lowers the party count (party_derived_stats +0x2D4); takes the three equipped
 *   ids out of the inventory lists; party_refresh_summary; for member 2 clears bit 4 of +0xB50.
 * Confirmed: read from the code; a script command calls it (script_cmd_party_remove_e3)
 */
s32 party_remove_member_with_equipment(s32 member)
{
    u8 *stats;
    s32 i;

    party_remove_member_with_equipment_clear(member + 0x408);
    party_remove_member_with_equipment_set(member + 0x402);
    stats = ((u8 *)&game_progress) + member * 0x5C;
    for (i = 0; i < 4; i++) {
        if ((s8)((u8 *)&game_progress)[0x328 + i] == member) {
            for (; i < 3; i++) {
                ((u8 *)&game_progress)[0x328 + i] = ((u8 *)&game_progress)[0x329 + i];
            }
            ((s8 *)((u8 *)&game_progress))[0x328 + i] = -1;
            party_derived_stats[0x2D4]--;
            inventory_take_category0(*(s16 *)(stats + 0x10));
            inventory_take_category1(*(s16 *)(stats + 0x12));
            inventory_take_category2(*(s16 *)(stats + 0x14));
            party_refresh_summary();
            if (member == 2) {
                ((u8 *)&game_progress)[0xB50] &= ~4;
            }
            return 1;
        }
    }
    return 0;
}

/* --- 0x801F39EC: remove a member from the party, leaving their armor and accessory --- */

static inline void party_remove_member_set(u32 bit)
{
    event_flag_bits[bit >> 5] |= 1 << (bit & 0x1F);
}

static inline void party_remove_member_clear(u32 bit)
{
    event_flag_bits[bit >> 5] &= ~(1 << (bit & 0x1F));
}

/*
 * party_remove_member: remove a member from the party, leaving their armor and accessory.
 *
 * Game: a member leaves with only their weapon: the armor and accessory they wore stay in the
 *   inventory for the others.
 * In: member.
 * Out: 1 if they were in the party, else 0.
 * Side effects: as party_remove_member_with_equipment, but only the weapon leaves the inventory;
 *   the member's armor and accessory slots are set to -1.
 * Confirmed: read from the code; a script command calls it (script_cmd_party_remove)
 */
s32 party_remove_member(s32 member)
{
    u8 *stats;
    s32 i;

    party_remove_member_clear(member + 0x408);
    party_remove_member_set(member + 0x402);
    stats = ((u8 *)&game_progress) + member * 0x5C;
    for (i = 0; i < 4; i++) {
        if ((s8)((u8 *)&game_progress)[0x328 + i] == member) {
            for (; i < 3; i++) {
                ((u8 *)&game_progress)[0x328 + i] = ((u8 *)&game_progress)[0x329 + i];
            }
            ((s8 *)((u8 *)&game_progress))[0x328 + i] = -1;
            party_derived_stats[0x2D4]--;
            inventory_take_category0(*(s16 *)(stats + 0x10));
            *(s16 *)(stats + 0x12) = -1;
            *(s16 *)(stats + 0x14) = -1;
            party_refresh_summary();
            if (member == 2) {
                ((u8 *)&game_progress)[0xB50] &= ~4;
            }
            return 1;
        }
    }
    return 0;
}

/* --- 0x801F3B90: put a member in the first free party slot --- */

/*
 * party_insert_member: put a member in the first free party slot.
 *
 * Game: adds a member to the party of up to four and keeps the party in member order.
 * In: member.
 * Out: 1 if added; 0 if already there or the party is full.
 * Side effects: writes the slot at game_progress +0x328, raises the party count (party_derived_stats
 *   +0x2D4), sorts the slots (empty ones stay last), party_refresh_summary.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 party_insert_member(s32 member)
{
    s8 *party = (s8 *)(((u8 *)&game_progress) + 0x328);
    s32 i;
    s32 pass;
    s32 k;
    s8 *slot;
    s8 second;
    s8 *next;
    s8 first;

    for (i = 0; i < 4; i++) {
        if ((s8)((u8 *)&game_progress)[0x328 + i] == member) {
            return 0;
        }
        if ((s8)((u8 *)&game_progress)[0x328 + i] == -1) {
            party[i] = member;
            party_derived_stats[0x2D4]++;
            for (pass = 0; pass < 4; pass++) {
                for (k = 0; k < 3; k++) {
                    slot = party + k;
                    next = slot + 1;
                    first = *slot;
                    second = *next;
                    if (second != -1 && first > second) {
                        *slot = second;
                        *next = first;
                    }
                }
            }
            party_refresh_summary();
            return 1;
        }
    }
    return 0;
}

/* --- 0x801F3CB0: add a member to the party with the equipment they have --- */

static inline void party_add_member_set(u32 bit)
{
    event_flag_bits[bit >> 5] |= 1 << (bit & 0x1F);
}

static inline void party_add_member_apply(void)
{
    s32 k;
    s32 j;
    u8 *record;

    for (k = 3; k <= 5; k++) {
        record = ((u8 *)&game_progress) + k * 0x5C;
        party_member_set_experience(k, *(u32 *)(record + 0x24) + party_catch_up_table[k - 3].first_00);
        for (j = 0; j < 6; j++) {
            party_member_set_magic_experience(k, j, *(u32 *)(record + 0x44 + j * 4) + party_catch_up_table[k - 3].values_04[j]);
        }
    }
    for (k = 3; k <= 5; k++) {
        record = ((u8 *)&game_progress) + k * 0x5C;
        *(s16 *)(record + 0x18) = *(s16 *)(record + 0x1A);
        record[0x0D] = record[0x0E];
    }
}

/*
 * party_add_member: add a member to the party with the equipment they have.
 *
 * Game: a member joins or rejoins wearing what their record says. When Gilder (member 5) joins at
 *   story value 0x11, Drachma, Enrique and Gilder each get a catch-up amount of experience and
 *   magic experience and are fully healed.
 * In: member. Reads the catch-up table party_catch_up_table and the story word at party_route +4.
 * Out: 1 if added, else 0.
 * Side effects: sets flags 0x408 + member and 0x402 + member; adds the member's weapon, armor and
 *   accessory to the inventory lists; party_insert_member; for member 2 sets bit 4 of +0xB50; on
 *   failure takes the weapon back out.
 * Confirmed: read from the code; the catch-up is read from code and not yet seen in a run
 */
s32 party_add_member(s32 member)
{
    u8 *stats;

    party_add_member_set(member + 0x408);
    party_add_member_set(member + 0x402);
    stats = ((u8 *)&game_progress) + member * 0x5C;
    inventory_add_category0(*(s16 *)(stats + 0x10));
    if (*(s16 *)(stats + 0x12) != -1) {
        inventory_add_category1(*(s16 *)(stats + 0x12));
    }
    if (*(s16 *)(stats + 0x14) != -1) {
        inventory_add_category2(*(s16 *)(stats + 0x14));
    }
    if (party_insert_member(member) != 0) {
        if (member == 2) {
            ((u8 *)&game_progress)[0xB50] |= 4;
        }
        if (member == 5 && *(s32 *)(party_route + 4) == 0x11) {
            party_add_member_apply();
        }
        party_refresh_summary();
        return 1;
    }
    inventory_take_category0(*(s16 *)(stats + 0x10));
    return 0;
}

/* --- 0x801F3E6C: add a member to the party with their starting equipment --- */

extern int skies_new_game_plus_carried(int member); /* New Game+ (docs/new-game-plus.md) */

/*
 * party_add_member_with_defaults: add a member to the party with their starting equipment.
 *
 * Game: a member joins for the first time: their starting weapon, armor and accessory (the member
 *   defaults character_records, 0x98 bytes each) go into the inventory and onto the member.
 * In: value (the member).
 * Out: 1 if added; 0 if not, with the three pieces taken back out.
 * Side effects: sets flags 0x408 + member and 0x402 + member; writes the three equipment slots
 *   (+0x10, +0x12, +0x14); party_insert_member; for member 2 sets bit 4 of +0xB50. In a New
 *   Game+, a character who carries over keeps their record and gear (party_add_member).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 party_add_member_with_defaults(s32 value) {
    u32 *bitset;
    u32 bit;
    u32 mask;
    CharacterRecord *record;
    PartyAddMemberWithDefaultsEntry *entry;

    if (skies_new_game_plus_carried(value)) { /* skies: New Game+, they join as they were */
        return party_add_member(value);
    }

    bitset = event_flag_bits;

    bit = (u32)(value + 0x408);
    mask = 1U << (bit & 0x1F);
    bitset[bit >> 5] |= mask;

    bit = (u32)(value + 0x402);
    mask = 1U << (bit & 0x1F);
    bitset[bit >> 5] |= mask;

    record = (CharacterRecord *)(((u8 *)&game_progress) + value * 0x5C);
    entry = (PartyAddMemberWithDefaultsEntry *)(((u8 *)&character_records) + value * 0x98);

    inventory_add_category0(entry->value12);
    record->weapon = entry->value12;
    inventory_add_category1(entry->value14);
    record->armor = entry->value14;
    inventory_add_category2(entry->value16);
    record->accessory = entry->value16;

    if (party_insert_member(value) != 0) {
        if (value == 2) {
            ((u8 *)&game_progress)[0xB50] |= 4;
        }
        return 1;
    }

    inventory_take_category0(entry->value12);
    inventory_take_category1(entry->value14);
    inventory_take_category2(entry->value16);
    return 0;
}

/* --- 0x801F3F88: whether a member has learned a spell or S-move --- */

/*
 * Returns 1 when bit `index` of the learned-skill bitset at member record
 * +0x2C is set (member = 0x5C-byte record of game_progress).
 */
/*
 * party_member_has_learned: whether a member has learned a spell or S-move.
 *
 * Game: the test behind every magic and S-move list: bits 0 to 0x23 of a member's learned bitset
 *   are the 36 spells, 0x24 to 0x3B the S-moves.
 * In: base (the member's 0x5C record), index (the bit).
 * Out: 1 if learned, else 0.
 * Side effects: none.
 * Confirmed: read from the code; the battle's skill and S-move menus and a script command
 *   (script_cmd_flag_from_skill) call it
 */
s32 party_member_has_learned(u8* base, int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 mask = 1;

    if (((s8)base[(index / 8) + 0x2C] & (mask << (index % 8))) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x801F3FD0: whether a member or the ship can equip an item --- */

#define CLASS_ALLOWED(mask, shift) ((((1 << (shift)) & (mask)) != 0 ? 1 : 0) != 0)

/* Retail tests the ship-part class bit as a 0/1 value (cntlzw/srwi truth value). */

/*
 * equipment_check_usable: whether a member or the ship can equip an item.
 *
 * Game: the shop's and the equip screen's test: weapons belong to one member; armor and
 *   accessories carry a mask of who can wear them; ship cannons and ship accessories carry a mask
 *   of ships.
 * In: member (or, for ship parts, the slot being filled), id.
 * Out: 0 cannot be used; 1 can, but every owned copy is already worn by someone else (or a cannon
 *   of slot kind 3 for slot 4); 2 can.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 equipment_check_usable(s32 member, s32 id)
{
    s32 shift = 5 - member;
    s32 category = item_category(id);
    s32 count = inventory_owned_count(id);
    s32 ship = game_progress.ship_1568;
    s32 i;

    switch (category) {
    case 0:
        if (((EquipmentCheckUsableWeapon *)&weapon_records)[(s16)id].member_11 == member) {
            return 2;
        }
        break;
    case 1:
        if ((1 << shift) & armor_records[(s16)(id - 0x50)].mask_11) {
            for (i = 0; i < 4; i++) {
                s32 other = game_progress.party[i];

                if ((s16)id == game_progress.characters[other].armor && member != other) {
                    if ((s8)--count <= 0) {
                        return 1;
                    }
                }
            }
            return 2;
        }
        break;
    case 2:
        if ((1 << shift) & accessory_records[(s16)(id - 0xA0)].mask_11) {
            for (i = 0; i < 4; i++) {
                s32 other = game_progress.party[i];

                if ((s16)id == game_progress.characters[other].accessory && member != other) {
                    if ((s8)--count <= 0) {
                        return 1;
                    }
                }
            }
            return 2;
        }
        break;
    case 5:
        if (ship == -1) {
            return 0;
        }
        if (CLASS_ALLOWED(ship_cannon_records[(s16)(id - 0x190)].mask_11, 5 - ship)) {
            if (member == 4) {
                if ((s32)ship_cannon_records[(s16)(id - 0x190)].slot_12 == 3) {
                    return 1;
                }
            } else if ((s32)ship_cannon_records[(s16)(id - 0x190)].slot_12 != 3) {
                for (i = 0; i < 5; i++) {
                    if (game_progress.ship_parts[i] == (s16)id && member != i) {
                        if ((s8)--count <= 0) {
                            return 1;
                        }
                    }
                }
                return 2;
            }
        }
        break;
    case 6:
        if (ship == -1) {
            return 0;
        }
        ship = 5 - ship;
        if ((1 << ship) & ship_accessory_records[(s16)(id - 0x1B8)].mask_11) {
            for (i = 0; i < 3; i++) {
                if (game_progress.ship_items_158A[i] == (s16)id && member != i) {
                    if ((s8)--count <= 0) {
                        return 1;
                    }
                }
            }
            return 2;
        }
        break;
    }
    return 0;
}

/* --- 0x801F452C: how many of an item the party owns --- */

/*
 * Returns the owned count of `item_id`: scans the inventory list of its id
 * bucket (item_category) in game_progress for the key; 0 when absent.
 */
/*
 * inventory_owned_count: how many of an item the party owns.
 *
 * Game: the number shown beside an item in the shop and the menus.
 * In: item_id (the item id). Scans the id's category list in game_progress.
 * Out: the count, or 0 when the item is not in the list.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 inventory_owned_count(s32 item_id) {
    InventoryOwnedCountEntry *entries;
    InventoryOwnedCountEntry *cursor;
    s32 count;
    s32 i;

    count = item_category_list_length(item_id); /* list length of the bucket (80, 40 or 30) */
    switch (((u32 (*)(s32))item_category)(item_id)) {
    case 0:
        entries = (InventoryOwnedCountEntry *)(((u8 *)&game_progress) + 0x354);
        break;
    case 1:
        entries = (InventoryOwnedCountEntry *)(((u8 *)&game_progress) + 0x494);
        break;
    case 2:
        entries = (InventoryOwnedCountEntry *)(((u8 *)&game_progress) + 0x5D4);
        break;
    case 3:
        entries = (InventoryOwnedCountEntry *)(((u8 *)&game_progress) + 0x714);
        break;
    case 4:
        entries = (InventoryOwnedCountEntry *)(((u8 *)&game_progress) + 0x854);
        break;
    case 5:
        entries = (InventoryOwnedCountEntry *)(((u8 *)&game_progress) + 0xA0C);
        break;
    case 6:
        entries = (InventoryOwnedCountEntry *)(((u8 *)&game_progress) + 0xAAC);
        break;
    case 7:
        entries = (InventoryOwnedCountEntry *)(((u8 *)&game_progress) + 0x994);
        break;
    }

    cursor = entries;
    i = 0;
    do {
        if ((s16)item_id == cursor->key) {
            return entries[i].value;
        }
        i++;
        cursor++;
    } while (i < count);

    return 0;
}

/* --- 0x801F464C: an item's price scale --- */

/*
 * Returns the id's 8-bit price scale from its bucket's metadata row
 * (price = scale * item_base_price(id) / 100). Each constant folds in the
 * bucket's first id and the field offset.
 */
/*
 * item_price_scale: an item's price scale.
 *
 * Game: the percent applied to an item's base price (item_base_price) when it is sold or bought
 *   back.
 * In: item_id (the item id). Reads one byte of the id's data row.
 * Out: the scale, 0 to 255.
 * Side effects: none.
 * Confirmed: read from the code; the shop's sell and buy-back lists call it
 */
s32 item_price_scale(s32 item_id) {
    switch (((u32 (*)(s32))item_category)(item_id)) {
    case 0:
        return ((u8 *)&weapon_records)[((s16)item_id * 0x20) + 0x12];
    case 1:
        return ((u8 *)&armor_records)[((s16)item_id * 0x28) - 0xC6E]; /* row id - 0x50, byte +0x12 */
    case 2:
        return ((u8 *)&accessory_records)[((s16)item_id * 0x28) - 0x18EE];
    case 3:
        return item_records[(s16)item_id - 0xF0].sell_percent;
    case 4:
        return ((u8 *)&key_item_records)[((s16)item_id * 0x16) - 0x1B6F];
    case 5:
        return ((u8 *)&ship_cannon_records)[((s16)item_id * 0x24) - 0x3820];
    case 6:
        return ((u8 *)&ship_accessory_records)[((s16)item_id * 0x28) - 0x449C];
    case 7:
        return ((u8 *)&ship_item_records)[((s16)item_id * 0x24) - 0x4368];
    }

    return 0;
}

/* --- 0x801F477C: returns the id's 16-bit base price from its bucket's metadata row (u16-indexed --- */

/*
 * Returns the id's 16-bit base price from its bucket's metadata row
 * (u16-indexed; constants fold in the bucket's first id and the field).
 */
s32 item_base_price(s32 item_id) {
    switch (((unsigned int (*)(s32))item_category)(item_id)) {
    case 0:
        return ((u16 *)&weapon_records)[((s16)item_id * 0x10) + 0xB];
    case 1:
        return ((u16 *)&armor_records)[((s16)item_id * 0x14) - 0x635]; /* row id - 0x50, halfword at +0x16 */
    case 2:
        return ((u16 *)&accessory_records)[((s16)item_id * 0x14) - 0xC75];
    case 3:
        return item_records[(s16)item_id - 0xF0].price;
    case 4:
        return key_item_records[((s16)item_id * 0xB) - 0xDB6];
    case 5:
        return ((u16 *)&ship_cannon_records)[((s16)item_id * 0x12) - 0x1C11];
    case 6:
        return ((u16 *)&ship_accessory_records)[((s16)item_id * 0x14) - 0x224F];
    case 7:
        return ((u16 *)&ship_item_records)[((s16)item_id * 0x12) - 0x21B5];
    }

    return 0;
}

/* --- 0x801F48AC: look up an id's description text --- */

/*
 * Departure from the decomp: the
 * decomp reads one run of u32 words from magic_descriptions + 0x3E words onwards, which on
 * the GameCube are the adjacent description tables weapon_descriptions (ids 0x00..0x4F),
 * armor_descriptions (0x50..), accessory_descriptions (0xA0..), item_descriptions (0xF0.., 160 words, the
 * categories 3 and 4), ship_part_descriptions (0x190.., the categories 5 and 6) and ship_item_descriptions
 * (0x1E0..). On the host these are separate arrays of 8-byte pointers
 * (config/retail_data.json), so the run past magic_descriptions's 62 words read unrelated
 * memory and each word was half a pointer. The override reads the entry from its table
 * and returns the text's guest address, the 32-bit word the menu query rows hold at
 * +0x10 (inventory_query_equipment_rows, inventory_query_item_rows) and that callers hand to field_menu_set_help_text through HOST().
 * item_category is declared with its definition's s16 parameter.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Returns 0 for id -1; otherwise selects the table by the id's category (item_category)
 * and returns its entry for the id, or 0 for a category outside 0..7.
 */

u32 item_description_text(s32 item_id)
{
    if ((s16)item_id == -1) {
        return 0;
    }

    switch (((s32 (*)(s16))item_category)((s16)item_id)) {
    case 0:
        return GUEST(weapon_descriptions[(s16)item_id]);
    case 1:
        return GUEST(armor_descriptions[(s16)item_id - 0x50]);
    case 2:
        return GUEST(accessory_descriptions[(s16)item_id - 0xA0]);
    case 3:
    case 4:
        return GUEST(item_descriptions[(s16)item_id - 0xF0]);
    case 5:
    case 6:
        return GUEST(ship_part_descriptions[(s16)item_id - 0x190]);
    case 7:
        return GUEST(ship_item_descriptions[(s16)item_id - 0x1E0]);
    }

    return 0;
}

/* --- 0x801F49DC: the first id of an item's category --- */

/*
 * item_category_first_id: the first id of an item's category.
 *
 * Game: item ids are eight ranges: weapons from 0, armor 0x50, accessories 0xA0, items 0xF0, key
 *   items 0x140, ship cannons 0x190, ship accessories 0x1B8, ship items 0x1E0.
 * In: value (an item id).
 * Out: the first id of its range.
 * Side effects: none.
 * Confirmed: read from the code; nothing calls it directly
 */
s16 item_category_first_id(int value_wide)
{ s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 result;

    switch (item_category(value)) {
    case 0:
        result = 0;
        break;
    case 1:
        result = 0x50;
        break;
    case 2:
        result = 0xA0;
        break;
    case 3:
        result = 0xF0;
        break;
    case 4:
        result = 0x140;
        break;
    case 5:
        result = 0x190;
        break;
    case 6:
        result = 0x1B8;
        break;
    case 7:
        result = 0x1E0;
        break;
    default:
        result = 0;
        break;
    }

    return result;
}

/* --- 0x801F4A60: the length of an item category's inventory list --- */

/*
 * item_category_list_length: the length of an item category's inventory list.
 *
 * Game: how many different things of a kind the party can hold: 80 for the five character
 *   categories, 40 for the two ship part lists, 30 ship items.
 * In: value (an item id).
 * Out: the list length.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s8 item_category_list_length(int value_wide)
{ s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 result;

    switch (item_category(value)) {
    case 0:
        result = 0x50;
        break;
    case 1:
        result = 0x50;
        break;
    case 2:
        result = 0x50;
        break;
    case 3:
        result = 0x50;
        break;
    case 4:
        result = 0x50;
        break;
    case 5:
        result = 0x28;
        break;
    case 6:
        result = 0x28;
        break;
    case 7:
        result = 0x1E;
        break;
    default:
        result = 0;
        break;
    }

    return result;
}

/* --- 0x801F4AE4: an item's data row --- */

/*
 * item_data_row: an item's data row.
 *
 * Game: finds the record that describes an item (name, effect, price fields) in its category's
 *   table.
 * In: value (an item id, or -1).
 * Out: the row in weapon_records, armor_records, accessory_records, item_records, key_item_records,
 *   ship_cannon_records, ship_accessory_records or ship_item_records; null for -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *item_data_row(int value_wide)
{ s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    void *result;

    if (value == -1) {
        return 0;
    }

    switch (item_category(value)) {
    case 0:
        result = ((u8 *)&weapon_records) + value * 0x20;
        break;
    case 1:
        result = ((u8 *)&armor_records) + (value - 0x50) * 0x28;
        break;
    case 2:
        result = ((u8 *)&accessory_records) + (value - 0xA0) * 0x28;
        break;
    case 3:
        result = (u8 *)&item_records[value - 0xF0];
        break;
    case 4:
        result = ((u8 *)&key_item_records) + (value - 0x140) * 0x16;
        break;
    case 5:
        result = ((u8 *)&ship_cannon_records) + (value - 0x190) * 0x24;
        break;
    case 6:
        result = ((u8 *)&ship_accessory_records) + (value - 0x1B8) * 0x28;
        break;
    case 7:
        result = ((u8 *)&ship_item_records) + (value - 0x1E0) * 0x24;
        break;
    default:
        result = 0;
        break;
    }

    /* skies: language. Every caller draws or prints the row's name, which may have moved. */
    return (void *)skies_language_string(result);
}

/* --- 0x801F4C24: an item id's category --- */

/*
 * item_category: an item id's category.
 *
 * Game: which kind of thing an id is: 0 weapon, 1 armor, 2 accessory, 3 item, 4 key item, 5 ship
 *   cannon, 6 ship accessory, 7 ship item.
 * In: value (an item id).
 * Out: the category, 0 to 7.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 item_category(int value_wide)
{ s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 category;

    if (value < 0x50) {
        category = 0;
    } else if (value < 0xA0) {
        category = 1;
    } else if (value < 0xF0) {
        category = 2;
    } else if (value < 0x140) {
        category = 3;
    } else if (value < 0x190) {
        category = 4;
    } else if (value < 0x1B8) {
        category = 5;
    } else if (value < 0x1E0) {
        category = 6;
    } else {
        category = 7;
    }

    return category;
}

/* --- 0x801F4CA0: which of the six Moon Stones the party owns --- */

/*
 * moon_stones_owned_mask: which of the six Moon Stones the party owns.
 *
 * Game: the weapon colours a character may switch to: one bit per Moon Stone key item (ids 0x146
 *   to 0x14B).
 * In: none. Reads the key item list through inventory_count_in_list.
 * Out: a six-bit mask.
 * Side effects: none.
 * Confirmed: read from the code: the battle command menu cycles the weapon colour through this
 *   mask when the colour button is pressed, and the colour ring's task stores it as its available
 *   choices
 */
s8 moon_stones_owned_mask(void)
{
    s32 i;
    s8 mask;

    mask = 0;
    for (i = 0; i < 6; i++) {
        if (inventory_count_in_list((s16)(0x146 + i), 4) != 0) {
            mask |= 1 << i;
        }
    }

    return mask;
}

/* --- 0x801F4D14: whether the party is in good health --- */

/*
 * party_is_healthy: whether the party is in good health.
 *
 * Game: the test the battle music and the encounter sounds use to choose a mood: every member has
 *   at least a quarter of their HP and the party as a whole at least 63 percent.
 * In: none. Reads the five party slots at game_progress +0x328 and each member's HP (+0x18) and
 *   maximum (+0x1A).
 * Out: 1 if healthy, else 0.
 * Side effects: none.
 * Confirmed: read from the code; battle_music_mood_task and encounter_sound_loader call it (the
 *   mood switch is the dev-blog post "The music reads the room")
 */
s32 party_is_healthy(void)
{
    s32 maximum = 0;
    s32 current = 0;
    s32 i;
    s8 slot;
    s8 *member;
    s16 hp;
    s16 limit;

    for (i = 0; i < 5; i++) {
        slot = ((s8 *)&game_progress)[0x328 + i];
        if (slot == -1) {
            continue;
        }
        member = ((s8 *)&game_progress) + slot * 0x5C;
        limit = *(s16 *)(member + 0x1A);
        hp = *(s16 *)(member + 0x18);
        if ((f32)hp / (f32)limit < 0.25f) {
            return 0;
        }
        maximum += limit;
        current += hp;
    }
    return !((f32)current / (f32)maximum < 0.63);
}

/* --- 0x801F4E04: set a member's accessory --- */

/*
 * Stores equipment id `value` in slot +0x14 (accessory, per status_panel_fill_member_record) of
 * member record `index`, then recomputes the party summary (party_refresh_summary).
 */
/*
 * party_member_set_accessory: set a member's accessory.
 *
 * Game: equips an accessory.
 * In: index (the member), value (the accessory id).
 * Out: none.
 * Side effects: writes +0x14 of the member's record; party_refresh_summary.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma peephole off
void party_member_set_accessory(s32 index, int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ((CharacterRecord *)&game_progress)[index].accessory = value;
    party_refresh_summary();
}
#pragma peephole reset

/* --- 0x801F4E38: set a member's armor --- */

/*
 * Stores equipment id `value` in slot +0x12 (armor, per status_panel_fill_member_record) of
 * member record `index`, then recomputes the party summary (party_refresh_summary).
 */
/*
 * party_member_set_armor: set a member's armor.
 *
 * Game: equips a piece of armor.
 * In: index (the member), value (the armor id).
 * Out: none.
 * Side effects: writes +0x12 of the member's record; party_refresh_summary.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma peephole off
void party_member_set_armor(s32 index, int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ((CharacterRecord *)&game_progress)[index].armor = value;
    party_refresh_summary();
}
#pragma peephole reset

/* --- 0x801F4E6C: set a member's weapon --- */

/*
 * Stores equipment id `value` in slot +0x10 (weapon, per status_panel_fill_member_record) of
 * member record `index`, then recomputes the party summary (party_refresh_summary).
 */
/*
 * party_member_set_weapon: set a member's weapon.
 *
 * Game: equips a weapon.
 * In: index (the member), value (the weapon id).
 * Out: none.
 * Side effects: writes +0x10 of the member's record; party_refresh_summary.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma peephole off
void party_member_set_weapon(s32 index, int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ((CharacterRecord *)&game_progress)[index].weapon = value;
    party_refresh_summary();
}
#pragma peephole reset

/* --- 0x801F4EA0: sort an inventory category --- */

static inline void inventory_sort_category_body(int index, u32 flags)
{
    IndexTable offsets;
    IndexTable counts;
    CompareFunction compare;
    int offset;
    int count;
    unsigned char *base;
    counts = inventory_list_lengths;
    offsets = inventory_list_offsets;
    compare = (CompareFunction)inventory_compare_first_key;
    if (flags & 1) {
        compare = (CompareFunction)inventory_compare_second_key;
    }
    offset = offsets.values[index];
    count = counts.values[index];
    base = ((unsigned char *)&game_progress) + 0x354;
    base += offset * 4;
    ((void (*)(void *, unsigned int, unsigned int, CompareFunction))game_qsort)(base, count, 4, compare);
}

/*
 * inventory_sort_category: sort an inventory category.
 *
 * Game: the field menu's sort: orders one category's list by one of two sort keys of the item
 *   rows, empty entries last.
 * In: index (the category, 0 to 7; not checked), flags (bit 0 chooses the second key). Reads the
 *   list lengths inventory_list_lengths and offsets inventory_list_offsets.
 * Out: none.
 * Side effects: sorts the list in game_progress in place with game_qsort.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void inventory_sort_category(int index, u32 flags)
{
    inventory_sort_category_body(index, flags);
}

/* --- 0x801F4F54: compare two inventory entries by the first sort key --- */

/*
 * inventory_compare_first_key: compare two inventory entries by the first sort key.
 *
 * Game: the default order of the field menu's sort.
 * In: two inventory entries (the id first). Reads one byte of each id's data row (weapons +0x14).
 * Out: the difference of the keys; an empty entry (-1) sorts last.
 * Side effects: none.
 * Confirmed: read from the code; what the key means in the item data is not worked out
 */
s32 inventory_compare_first_key(s16 *first, s16 *second)
{
    u8 value1;
    u8 value2;
    s16 id1;
    s16 id2;

    id1 = *first;
    id2 = *second;
    if (id1 == -1 && id2 == -1) {
        return 0;
    }
    if (id1 == -1) {
        return 1;
    }
    if (id2 == -1) {
        return -1;
    }

    switch (item_category(id1)) {
    case 0:
        value1 = ((u8 *)&weapon_records)[id1 * 0x20 + 0x14];
        value2 = ((u8 *)&weapon_records)[id2 * 0x20 + 0x14];
        break;
    case 1:
        value1 = ((u8 *)&armor_records)[id1 * 0x28 - 0xC6C];
        value2 = ((u8 *)&armor_records)[id2 * 0x28 - 0xC6C];
        break;
    case 2:
        value1 = ((u8 *)&accessory_records)[id1 * 0x28 - 0x18EC];
        value2 = ((u8 *)&accessory_records)[id2 * 0x28 - 0x18EC];
        break;
    case 3:
        value1 = item_records[id1 - 0xF0].sort_by_name;
        value2 = item_records[id2 - 0xF0].sort_by_name;
        break;
    case 4:
        value1 = ((u8 *)&key_item_records)[id1 * 0x16 - 0x1B6D];
        value2 = ((u8 *)&key_item_records)[id2 * 0x16 - 0x1B6D];
        break;
    case 5:
        value1 = ((u8 *)&ship_cannon_records)[id1 * 0x24 - 0x381E];
        value2 = ((u8 *)&ship_cannon_records)[id2 * 0x24 - 0x381E];
        break;
    case 6:
        value1 = ((u8 *)&ship_accessory_records)[id1 * 0x28 - 0x449A];
        value2 = ((u8 *)&ship_accessory_records)[id2 * 0x28 - 0x449A];
        break;
    case 7:
        value1 = ((u8 *)&ship_item_records)[id1 * 0x24 - 0x4366];
        value2 = ((u8 *)&ship_item_records)[id2 * 0x24 - 0x4366];
        break;
    }

    return value1 - value2;
}

/* --- 0x801F5100: compare two inventory entries by the second sort key --- */

/*
 * inventory_compare_second_key: compare two inventory entries by the second sort key.
 *
 * Game: the other order of the field menu's sort (flag bit 0).
 * In: two inventory entries (the id first). Reads the byte before the first key in each id's data
 *   row (weapons +0x13).
 * Out: the difference of the keys; an empty entry (-1) sorts last.
 * Side effects: none.
 * Confirmed: read from the code; what the key means in the item data is not worked out
 */
s32 inventory_compare_second_key(s16 *left, s16 *right) {
    u8 result0;
    u8 result1;
    s16 value0;
    s16 value1;

    value0 = *left;
    value1 = *right;
    if ((value0 == -1) && (value1 == -1)) {
        return 0;
    }
    if (value0 == -1) {
        return 1;
    }
    if (value1 == -1) {
        return -1;
    }

    switch (item_category(value0)) {
    case 0:
        result0 = ((u8 *)&weapon_records)[value0 * 0x20 + 0x13];
        result1 = ((u8 *)&weapon_records)[value1 * 0x20 + 0x13];
        break;
    case 1:
        result0 = ((u8 *)&armor_records)[value0 * 0x28 - 0xC6D];
        result1 = ((u8 *)&armor_records)[value1 * 0x28 - 0xC6D];
        break;
    case 2:
        result0 = ((u8 *)&accessory_records)[value0 * 0x28 - 0x18ED];
        result1 = ((u8 *)&accessory_records)[value1 * 0x28 - 0x18ED];
        break;
    case 3:
        result0 = item_records[value0 - 0xF0].sort_by_kind;
        result1 = item_records[value1 - 0xF0].sort_by_kind;
        break;
    case 4:
        result0 = ((u8 *)&key_item_records)[value0 * 0x16 - 0x1B6E];
        result1 = ((u8 *)&key_item_records)[value1 * 0x16 - 0x1B6E];
        break;
    case 5:
        result0 = ((u8 *)&ship_cannon_records)[value0 * 0x24 - 0x381F];
        result1 = ((u8 *)&ship_cannon_records)[value1 * 0x24 - 0x381F];
        break;
    case 6:
        result0 = ((u8 *)&ship_accessory_records)[value0 * 0x28 - 0x449B];
        result1 = ((u8 *)&ship_accessory_records)[value1 * 0x28 - 0x449B];
        break;
    case 7:
        result0 = ((u8 *)&ship_item_records)[value0 * 0x24 - 0x4367];
        result1 = ((u8 *)&ship_item_records)[value1 * 0x24 - 0x4367];
        break;
    }

    return result0 - result1;
}

/* --- 0x801F52AC: counts the set flags among 22 selectors (flag_425_test: bit 0x425 + i of event_flag_bits) --- */

/*
 * Counts the set flags among 22 selectors (flag_425_test: bit 0x425 + i of
 * event_flag_bits): +1 for class 0 and +0x100 for class 1 (flag_group_classes).
 */
s32 flags_count_set_of_22(void) {
    s8 i;
    s32 result = 0;

    for (i = 0; i < 0x16; i++) {
        if (flag_425_test(i) != 0) {
            if (flag_group_classes[i] == 0) {
                result += 1;
            } else {
                result += 0x100;
            }
        }
    }

    return result;
}

/* --- 0x801F5334: removes `count` copies of item 0x102 (Moonberry exchange, moonberry_screen_input) --- */

/* Removes `count` copies of item 0x102 (Moonberry exchange, moonberry_screen_input). */
void moonberry_remove(int count_wide) { s8 count = (s8)count_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 i;

    for (i = 0; i < count; i++) {
        inventory_take_item(0x102);
    }
}

/* --- 0x801F5380: returns the owned count of item 0x102 (used by the Moonberry screens) --- */

/* Returns the owned count of item 0x102 (used by the Moonberry screens). */
s32 moonberry_owned_count(void) {
    return inventory_owned_count(0x102);
}

/* --- 0x801F53A4: test that every id of a group record has status 1 --- */

static inline u8 *find_record(Entry *table, int id)
{
    int i;
    u8 *base = encounter_data;
    for (i = 0; i < 84; i++, table++) {
        if (table->id == id) return base + table->offset;
    }
    debug_print_compiled_out(script_record_missing_message);
    return 0;
}
/*
 * resource_group_ids_all_status_one: whether every enemy of a formation has byte +0x15 equal to 1.
 *
 * Game: on the world map the encounter picker only takes a formation at config level 5 and above
 *   when this holds. What the byte says about an enemy is not worked out, so the function has no
 *   name yet.
 * In: group_index (the formation: ten bytes at +0x2A0 of the enemy file encounter_data, eight enemy
 *   ids from +2, -1 ends the list).
 * Out: 1 if every enemy record of the formation has byte +0x15 equal to 1, else 0.
 * Side effects: none.
 * Confirmed: read from the code; needs a run or the enemy data to say what the byte is
 */
/*
 * resource_group_ids_all_status_one: test that every id of a group record has status 1.
 *
 * Game: reads the ten-byte group record at resource base + 0x2A0 + index * 10; each of up to eight
 *   ids (-1 ends) is looked up among the 84 cached id and offset pairs and its byte +0x15 must be
 *   1. What the groups are is not yet known.
 * In: the index.
 * Out: 1 when all are, else 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int resource_group_ids_all_status_one(int group_index)
{
    Entry *table = encounter_data;
    s8 *group = (s8 *)table + 0x2A0 + group_index * 10;
    int i;
    for (i = 0; i < 8; i++) {
        int id = group[i + 2];
        if (id == -1) break;
        if ((int)find_record(table, id)[0x15] != 1) return 0;
    }
    return 1;
}
