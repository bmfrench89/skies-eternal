/*
 * item_use_screen: the item-use screen: choosing a target and applying an item or art.
 */

#include "menu_payload.h"
#include "guest.h"
#include "task.h"
#include "menu_page.h"
#include "magic_record.h"
#include "item_record.h"
#include "character_record.h"
#include "game_progress.h"
#include "inventory_query_entry.h"

typedef signed char s8;

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;

typedef struct ItemUseScreenRunSlot {
    s8 flag_00;
    u8 pad_01[3];
    s16 kind_04;
    s16 item_06;
    u8 pad_08[8];
    GuestPtr handle_10;
} ItemUseScreenRunSlot;

typedef struct ItemUseScreenRunQuery {
    u8 pad_00[0x10];
    ItemUseScreenRunSlot slots_10[6];
} ItemUseScreenRunQuery;

typedef struct ItemUseScreenRunRow {
    u8 pad_00[4];
    s32 value_04;
    u8 pad_08[0xC];
    s32 flag_14;
    u8 pad_18[0x2C];
    s32 value_44;
    u8 pad_48[0x30];
} ItemUseScreenRunRow;

typedef struct ItemUseScreenRunGlobal {
    u8 pad_00[0xC];
    s8 count_0C;
    u8 pad_0D[3];
    GuestPtr entries_10[0x4];
    GuestPtr task_20;
    u8 pad_24[0x240];
    GuestPtr left_264;
    GuestPtr right_268;
    u8 pad_26C[0x88];
    u32 flags_2F4[6];
    s32 state_30C;
} ItemUseScreenRunGlobal;

typedef struct ItemUseScreenInputQuery {
    u8 pad_00[4];
    s32 status_04;
    u8 pad_08;
    s8 limit_09;
    u8 pad_0A[6];
    u8 flags_10[0x78];
} ItemUseScreenInputQuery;

typedef struct ItemUseScreenInputFlag {
    s8 value_00;
    u8 pad_01[0x13];
} ItemUseScreenInputFlag;

typedef struct ItemUseScreenInputKind {
    s16 value_00;
    u8 pad_02[0x12];
} ItemUseScreenInputKind;

typedef struct ItemUseScreenInputEntry {
    u8 pad_00[4];
    s32 index_04;
    u8 pad_08[0x0C];
    s32 row_14;
    u8 pad_18[0x2C];
    s32 column_44;
} ItemUseScreenInputEntry;

typedef struct ItemUseScreenInputConfig {
    u8 pad_000[0x7C];
    s32 slot_7C;
    u8 pad_080[0xEC];
    s32 mode_16C;
    u8 pad_170[0x1DC];
    s32 page_34C;
    u8 pad_350[0x0C];
    s32 flag_35C;
    u8 pad_360[0x2C];
    s32 value_38C;
} ItemUseScreenInputConfig;

typedef struct ItemUseScreenResetSelectionState {
    u32 flags_00;
    u8 pad_04[0x10];
    u32 selected_14;
    u8 pad_18[4];
    u32 mask_1C;
    u8 pad_20[0x24];
    u32 query_value_44;
    u8 pad_48[4];
    int query_result_4C;
    u8 pad_50[0x1C];
    u32 mode_6C;
} ItemUseScreenResetSelectionState;

typedef struct ItemUseScreenResetSelectionRecord {
    u8 pad_00[0x74];
    float field_74;
} ItemUseScreenResetSelectionRecord;

typedef struct ItemUseScreenResetSelectionConfig {
    u8 pad_000[0x7C];
    u32 index_07C;
    u8 pad_080[0x2C8];
    ItemUseScreenResetSelectionState state_348;
} ItemUseScreenResetSelectionConfig;

typedef struct ItemUseScreenPlaceTargetsQuery {
    u8 bytes[0x88];
} ItemUseScreenPlaceTargetsQuery;

typedef struct ItemUseScreenPlaceTargetsItem {
    s16 value;
    u8 pad[0x12];
} ItemUseScreenPlaceTargetsItem;

typedef struct ItemUseScreenSlideTargetsInRow {
    u8 pad_00[4];
    s16 kind;
    s16 value;
    u8 pad_08[12];
} ItemUseScreenSlideTargetsInRow;

typedef struct ItemUseScreenSlideTargetsInQuery {
    u8 header[16];
    ItemUseScreenSlideTargetsInRow rows[6];
} ItemUseScreenSlideTargetsInQuery;

typedef struct QueryResource {
    u32 value;
    u8 pad[0x10];
} QueryResource;

typedef struct MenuRow {
    s8 enabled_00;
    u8 pad_01[3];
    s16 target_04; /* 0 none, 1 one member, 2 whole party, 0xF0 ship */
    s16 item_06;
    s16 effect_08;
    u8 pad_0A[0xA];
} MenuRow;

typedef struct MenuQuery {
    s32 field_00;
    s32 selected_04;
    u8 field_08;
    u8 pad_09[7];
    MenuRow rows[6];
} MenuQuery;

typedef struct MenuConfig {
    u8 pad_000[0x7C];
    s32 member_07C;
    u8 pad_080[0xEC];
    s32 mode_16C;
    u8 pad_170[0x1EC];
    s32 special_35C;
} MenuConfig;

typedef struct ShipItemInfo {
    u8 pad_00[0x12];
    u8 effect_12;
    u8 pad_13[0x11];
} ShipItemInfo;

_Static_assert(sizeof(ItemUseScreenRunSlot) == 0x14, "a query row is retail 0x14 bytes");
_Static_assert(__builtin_offsetof(ItemUseScreenRunGlobal, left_264) == 0x264, "node 0x95 is retail +0x264");
_Static_assert(__builtin_offsetof(ItemUseScreenRunGlobal, flags_2F4) == 0x2F4, "the state words are retail +0x2F4");
_Static_assert(__builtin_offsetof(ItemUseScreenRunGlobal, state_30C) == 0x30C, "the state word is retail +0x30C");
_Static_assert(sizeof(ItemUseScreenRunGlobal) <= sizeof(MenuScreen), "the view stays within menu_screen_table");
_Static_assert(sizeof(QueryResource) == 0x14, "query rows are 0x14 bytes (inventory_query_run)");

extern ShipItemInfo ship_item_records[];
extern void *item_category4_help_texts[];
extern u8 menu_page_records[];
extern unsigned char party_derived_stats[];
extern SkiesTask *field_menu_root;
extern s32 field_menu_screen;
extern void *menu_pad_index;

extern void field_menu_resolve_resource_slot(s32 slot);
extern int field_menu_ship_max_hp(void);
extern s32 field_menu_ship_target_available(void);
extern void field_menu_set_help_text(void *value);
extern ItemUseScreenInputEntry *field_menu_build_current_query(ItemUseScreenInputQuery *query);
extern void field_menu_release_node_boxes(void);
extern s32 field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(s32 count);
extern void menu_record_set_five_flags(u32 *flags, s8 first_wide, s8 second_wide, s8 third_wide, s8 fourth_wide, s8 fifth_wide);
extern s32 inventory_query_row_count(s32 selector, s8 row, s32 mode, s8 column);
extern void inventory_query_run(InventoryQueryEntry *entry, s8 selector, int value, int flags, int mode);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern s32 menu_mask_next_enabled(u32 mask, s32 step, s32 value, s32 minimum, s32 maximum);
extern s32 menu_input_fires(void *manager, s32 slot);
extern void panel_record_set_animation_state(PanelRecord *record, s32 state, s32 delay);
extern void panel_record_start_two_axis(PanelRecord *record, s32 duration, s32 sound, f32 target_x, f32 target_y);
extern void panel_record_reset_to_lower(PanelRecord *record);
extern s32 party_use_from_menu(s32 slot, s32 first, s32 kind, s32 value, s32 all);
extern s32 item_category(s16 value);

s32 item_use_screen_run(void);
s32 item_use_screen_input(void);
void item_use_screen_reset_selection(void);
void item_use_screen_place_targets(void);
void item_use_screen_slide_targets_out(void);
void item_use_screen_slide_targets_in(void);
void item_use_screen_setup_target_selection(void);
void item_use_screen_apply_to_target(void);
int item_use_target_hp_below_max(int index_wide);
int item_use_stat_below_cap(int selector, int index);
int item_use_stat_value(int selector, int index);

/* --- 0x80181318: run the item-use screen's state machine --- */

#define SCREEN (*(ItemUseScreenRunGlobal *)(void *)&menu_screen_table)

#define HOLDER(address) ((SkiesTask *)HOST(address))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words
 * its struct view names (party members +0x10.., node 4 at +0x20, nodes 0x95/0x96 at
 * +0x264/+0x268) are guest addresses, GuestPtr in a local retail view read through
 * HOST(), where the decomp's 8-byte pointers moved the state words +0x2F4/+0x30C off
 * their retail offsets. The node and root views already put slot 0 at host +0x28. The
 * query keeps its retail 0x14-byte rows, so a row's text word +0x10 is a guest address,
 * passed to field_menu_set_help_text through HOST() where the decomp read an 8-byte pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * For mode 1 (menu_page_records row 3) publishes the help text of the selected row. State word
 * +0x30C: 0 sets the target selection up (item_use_screen_setup_target_selection), shows the party's nodes, node 4
 * when field_menu_ship_target_available holds and nodes 0x95/0x96 for a special item (category kinds 0x35,
 * 0x4B, 0x4C), places and labels them (item_use_screen_place_targets, item_use_screen_slide_targets_in) and goes to 2; 2 waits
 * for the slide (field_menu_any_node_box_busy, or skips it on input 2 or 1 with field_menu_release_node_boxes) and goes to
 * 3; 3 runs the input (item_use_screen_input), going to 24 on -1 and 12 on 1; 12 slides out
 * (item_use_screen_slide_targets_out) to 18, which waits; 24 slides out, slides a special item's party rows
 * back and goes to 19, which returns to the mode's screen (7, 5, 10 or 8; field_menu_screen,
 * state word +0x2F4 + 4 * screen set, field_menu_select_screen_record) once the slide ends.
 */

/* menu_screen_table through this unit's view, and the node whose guest address a word holds. */

static inline s32 item_use_screen_run_select(void) {
    ItemUseScreenRunQuery scan;
    ItemUseScreenRunRow *config;
    s32 result;
    s32 flag;
    s8 kind;
    s32 category;

    config = ((ItemUseScreenRunRow *)&menu_page_records);
    if (config[3].value_04 == 1) {
        result = 0;
    } else if (config[7].flag_14 == 0) {
        ((void (*)(ItemUseScreenRunQuery *, s32, s32, s32, s32))inventory_query_run)(&scan, (s8)((s8 *)&game_progress)[config[7].value_04 + 0x328], config[7].flag_14,
                    config[7].value_44, 0);
        category = scan.slots_10[config[7].value_04].item_06 - 0xF0;
        kind = item_records[category].effect;
        if (kind < 0x4B) {
            if (kind == 0x35) {
                goto special;
            }
            goto ordinary;
        }
        if (kind < 0x4D) {
            goto special;
        }
        goto ordinary;
    special:
        flag = 1;
        goto map;
    ordinary:
        flag = 0;
    map:
        if (flag != 0) {
            result = 3;
        } else {
            result = 1;
        }
    } else {
        result = 2;
    }
    return result;
}

static inline void item_use_screen_run_show(void) {
    s32 i;

    for (i = 0; i < SCREEN.count_0C; i++) {
        *(u32 *)((u8 *)TASK_SLOT0(HOLDER(SCREEN.entries_10[i]))) = 1;
    }
}

static inline void item_use_screen_run_slide(void) {
    s32 i;
    u8 *ui_record;

    for (i = 0; i < SCREEN.count_0C; i++) {
        ui_record = ((u8 *)TASK_SLOT0(HOLDER(SCREEN.entries_10[i]))) + 8;
        panel_record_start_two_axis(ui_record, 6, 4, -348.0f, (f32)(61 + i * 64));
        ((void (*)(void *, u16, u16))panel_record_set_animation_state)(ui_record, 10, i);
    }
}

s32 item_use_screen_run(void) {
    ItemUseScreenRunQuery query;
    ItemUseScreenRunRow *config;
    s32 count;
    ItemUseScreenRunRow *row;
    MenuPageRecord *record;
    s32 mode;
    s32 result;

    config = ((ItemUseScreenRunRow *)&menu_page_records);
    mode = config[3].value_04;
    switch (mode) {
    case 0:
        count = 7;
        break;
    case 1:
        count = 5;
        break;
    case 2:
        count = 10;
        break;
    case 3:
        count = 8;
        break;
    default:
        count = 7;
        break;
    }
    row = &((ItemUseScreenRunRow *)&menu_page_records)[count];
    record = MENU_PAGE();
    if (mode == 1) {
        ((void (*)(ItemUseScreenRunQuery *, s32, s32, s32, s32))inventory_query_run)(&query, (s8)((s8 *)&game_progress)[config[1].value_04 + 0x328], record->lists[1].selected,
                    record->lists[4].selected, 1);
        if (record->lists[0].selected == 4) {
            field_menu_set_help_text(item_category4_help_texts[query.slots_10[row->value_04].item_06]);
        } else {
            field_menu_set_help_text(HOST(query.slots_10[row->value_04].handle_10));
        }
    }
    switch (SCREEN.state_30C) {
    case 0:
        item_use_screen_setup_target_selection();
        item_use_screen_run_show();
        if (field_menu_ship_target_available() != 0) {
            *(u32 *)((u8 *)TASK_SLOT0(HOLDER(SCREEN.task_20))) = 1;
        }
        result = item_use_screen_run_select();
        switch (result) {
        case 3:
            *(u32 *)((u8 *)TASK_SLOT0(HOLDER(SCREEN.left_264))) = 1;
            *(u32 *)((u8 *)TASK_SLOT0(HOLDER(SCREEN.right_268))) = 1;
            break;
        }
        item_use_screen_place_targets();
        item_use_screen_slide_targets_in();
        SCREEN.state_30C = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            SCREEN.state_30C = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 || menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            SCREEN.state_30C = 3;
        }
        break;
    case 3:
        switch (item_use_screen_input()) {
        case -1:
            SCREEN.state_30C = 0x18;
            break;
        case 1:
            SCREEN.state_30C = 0xC;
            break;
        }
        break;
    case 0xC:
        item_use_screen_slide_targets_out();
        SCREEN.state_30C = 0x12;
        break;
    case 0x12:
        field_menu_any_node_box_busy();
        break;
    case 0x18:
        item_use_screen_slide_targets_out();
        result = item_use_screen_run_select();
        switch (result) {
        case 3:
            item_use_screen_run_slide();
            break;
        }
        SCREEN.state_30C = 0x13;
        break;
    case 0x13:
        if (field_menu_any_node_box_busy() == 0) {
            switch (config[3].value_04) {
            case 0:
                count = 7;
                break;
            case 1:
                count = 5;
                break;
            case 2:
                count = 10;
                break;
            case 3:
                count = 8;
                break;
            }
            field_menu_screen = count;
            SCREEN.flags_2F4[count] = 1;
            field_menu_select_screen_record(count);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 || menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            switch (config[3].value_04) {
            case 0:
                count = 7;
                break;
            case 1:
                count = 5;
                break;
            case 2:
                count = 10;
                break;
            case 3:
                count = 8;
                break;
            }
            field_menu_screen = count;
            SCREEN.flags_2F4[count] = 1;
            field_menu_select_screen_record(count);
        }
        break;
    }
    return 0;
}

/* --- 0x801818EC: run the item-use screen's input --- */

#define ACTOR(address) ((SkiesTask *)HOST(address))

#define QUERY_FLAGS(query) ((ItemUseScreenInputFlag *)((u8 *)(query) + 0x10))

#define QUERY_KINDS(query) ((ItemUseScreenInputKind *)((u8 *)(query) + 0x14))

#define QUERY_ITEMS(query) ((ItemUseScreenInputKind *)((u8 *)(query) + 0x16))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view walks from word 4 (node 0) are guest addresses, a GuestPtr walk read
 * through HOST() where the decomp walked 8-byte pointers. The node and root views already
 * put slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Drives the item cursor of the action menu: an entry whose flag
 * is clear plays sound 3 and returns -1; kind 1 moves the target cursor +0x04 within mask
 * +0x0C (inputs 5/4, previous at +0x08) and highlights the new party row (0x15) and
 * restores the old one (0x14) with sound 4, or selects (input 2) or cancels (input 1,
 * sound 5, -1); kinds 2, 0 and 0xF0 select or cancel (-1). Selecting classifies the menu,
 * runs item_use_screen_apply_to_target and, when the selected item changed, re-queries it (item_use_screen_reset_selection,
 * inventory_query_run) keeping the row and column, then lowers the six rows at nodes 0x34..0x39
 * to -4000 (float +0x74), raises the selected row by 300 and returns -1.
 */

/* The node whose guest address a screen table word holds. */

s32 item_use_screen_input(void)
{
    ItemUseScreenInputQuery query;
    ItemUseScreenInputQuery scan;
    ItemUseScreenInputConfig *config;
    MenuPageRecord *state;
    ItemUseScreenInputEntry *entry;
    GuestPtr *actors;
    s16 item;
    s32 result;
    s32 flag;
    s8 kind;
    s8 selector;
    s8 row;
    s8 column;
    s32 i;
    s32 category;
    s32 slot;

    config = &(*(ItemUseScreenInputConfig *)&menu_page_records);
    state = MENU_PAGE();
    entry = field_menu_build_current_query(&query);
    if (QUERY_FLAGS(&query)[entry->index_04].value_00 == 0) {
        field_menu_resolve_resource_slot(3);
        return -1;
    }
    entry = field_menu_build_current_query(&query);
    switch (QUERY_KINDS(&query)[entry->index_04].value_00) {
    case 1:
        if (menu_input_fires(menu_pad_index, 5) != 0) {
            state->lists[0].previous = state->lists[0].selected;
            state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, 1, state->lists[0].selected, 0, 7);
            break;
        }
        if (menu_input_fires(menu_pad_index, 4) != 0) {
            state->lists[0].previous = state->lists[0].selected;
            state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, -1, state->lists[0].selected, 0, 7);
            break;
        }
        if (menu_input_fires(menu_pad_index, 2) != 0) {
            goto select;
        }
        if (menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_resolve_resource_slot(5);
            return -1;
        }
        goto done;
    case 2:
        if (menu_input_fires(menu_pad_index, 2) != 0) {
            goto select;
        }
        if (menu_input_fires(menu_pad_index, 1) != 0) {
            return -1;
        }
        goto done;
    case 0:
    case 0xF0:
        if (menu_input_fires(menu_pad_index, 2) != 0) {
            goto select;
        }
        if (menu_input_fires(menu_pad_index, 1) != 0) {
            return -1;
        }
        goto done;
    default:
        goto done;
    }
    actors = &MENU_WORD(4);
    panel_record_set_animation_state(((u8 *)TASK_SLOT0(ACTOR(actors[state->lists[0].selected]))) + 8, 0x15, 0);
    field_menu_resolve_resource_slot(4);
    panel_record_set_animation_state(((u8 *)TASK_SLOT0(ACTOR(actors[state->lists[0].previous]))) + 8, 0x14, 0);
    field_menu_resolve_resource_slot(4);
    goto done;

select:
    entry = field_menu_build_current_query(&query);
    item = QUERY_ITEMS(&query)[entry->index_04].value_00;
    if ((*(ItemUseScreenInputConfig *)&menu_page_records).mode_16C == 1) {
        result = 0;
    } else if ((*(ItemUseScreenInputConfig *)&menu_page_records).flag_35C == 0) {
        ((void (*)(ItemUseScreenInputQuery *, s32, s32, s32, s32))inventory_query_run)(&scan, (s8)((s8 *)&game_progress)[(*(ItemUseScreenInputConfig *)&menu_page_records).page_34C + 0x328], (*(ItemUseScreenInputConfig *)&menu_page_records).flag_35C,
                    (*(ItemUseScreenInputConfig *)&menu_page_records).value_38C, 0);
        category = QUERY_ITEMS(&scan)[(*(ItemUseScreenInputConfig *)&menu_page_records).page_34C].value_00 - 0xF0;
        kind = item_records[category].effect;
        if (kind < 0x4B) {
            if (kind == 0x35) {
                goto special;
            }
            goto ordinary;
        }
        if (kind < 0x4D) {
            goto special;
        }
        goto ordinary;
    special:
        flag = 1;
        goto map;
    ordinary:
        flag = 0;
    map:
        if (flag != 0) {
            result = 3;
        } else {
            result = 1;
        }
    } else {
        result = 2;
    }
    switch (result) {
    case 2:
        item_use_screen_apply_to_target();
        break;
    case 1:
        item_use_screen_apply_to_target();
        break;
    case 0:
        item_use_screen_apply_to_target();
        break;
    case 3:
        item_use_screen_apply_to_target();
        break;
    }
    entry = field_menu_build_current_query(&query);
    if (item == QUERY_ITEMS(&query)[entry->index_04].value_00) {
        goto done;
    }
    row = entry->row_14;
    column = entry->column_44;
    item_use_screen_reset_selection();
    entry = field_menu_build_current_query(&query);
    selector = ((s8 *)&game_progress)[config->slot_7C + 0x328];
    ((void (*)(ItemUseScreenInputQuery *, s32, s32, s32, s32))inventory_query_run)(&query, selector, row, column, 0);
    if (query.status_04 != -1) {
        entry->row_14 = row;
        if (query.limit_09 > column) {
            entry->column_44 = column;
            if (inventory_query_row_count(selector, entry->row_14, 0, entry->column_44) <= entry->index_04) {
                entry->index_04 = entry->index_04 - 1;
            }
        }
    }
    actors = &MENU_WORD(4);
    for (i = 0; i < 6; i++) {
        *(f32 *)(((u8 *)TASK_SLOT0(ACTOR(actors[0x34 + i]))) + 0x74) = -4000.0f;
    }
    slot = entry->row_14 + 0x34;
    *(f32 *)(((u8 *)TASK_SLOT0(ACTOR(actors[slot]))) + 0x74) += 150.0f;
    *(f32 *)(((u8 *)TASK_SLOT0(ACTOR(actors[slot]))) + 0x74) += 150.0f;
    return -1;

done:
    return 0;
}

/* --- 0x80181D94: reset the item-use screen's row selection --- */

#define NODE(address) ((SkiesTask *)HOST(address))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so its node
 * words are guest addresses (GuestPtr, read through HOST()) where the decomp's table view
 * declared 8-byte pointers. The node view already puts the payload at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Clears the selection state (menu_page_records +0x348: row +0x14, mask +0x1C, column +0x44),
 * lowers the six rows at nodes 0x34..0x39 to -4000 (float +0x74), selects the first row
 * the selected member's query (inventory_query_run mode 0) has, raises it by 300, stores the
 * query's byte +0x0A at +0x4C and the mask of present rows at +0x1C, clears the mode
 * +0x6C, sets the flags (menu_record_set_five_flags) and clears the help text.
 */

/* The node whose guest address a screen table word holds. */

void item_use_screen_reset_selection(void)
{
    GuestPtr *entries;
    int i;
    int selector;
    ItemUseScreenResetSelectionState *state;
    InventoryQueryEntry query;
    int j;
    int index;
    u32 mask;

    state = &(*(ItemUseScreenResetSelectionConfig *)&menu_page_records).state_348;
    state->selected_14 = 0;
    state->mask_1C = 0;
    state->query_value_44 = 0;

    selector = ((s8 *)&game_progress)[(*(ItemUseScreenResetSelectionConfig *)&menu_page_records).index_07C + 0x328];

    inventory_query_run(&query, selector, 0, 0, 0);

    entries = menu_screen_table.nodes_10;
    ((ItemUseScreenResetSelectionRecord *)((u8 *)TASK_SLOT0(NODE(entries[0x34]))))->field_74 = -4000.0f;
    ((ItemUseScreenResetSelectionRecord *)((u8 *)TASK_SLOT0(NODE(entries[0x35]))))->field_74 = -4000.0f;
    ((ItemUseScreenResetSelectionRecord *)((u8 *)TASK_SLOT0(NODE(entries[0x36]))))->field_74 = -4000.0f;
    ((ItemUseScreenResetSelectionRecord *)((u8 *)TASK_SLOT0(NODE(entries[0x37]))))->field_74 = -4000.0f;
    ((ItemUseScreenResetSelectionRecord *)((u8 *)TASK_SLOT0(NODE(entries[0x38]))))->field_74 = -4000.0f;
    ((ItemUseScreenResetSelectionRecord *)((u8 *)TASK_SLOT0(NODE(entries[0x39]))))->field_74 = -4000.0f;

    for (i = 0; i < 6; i++) {
        inventory_query_run(&query, selector, i, 0, 0);
        if (query.result != -1) {
            state->selected_14 = i;
            state->query_value_44 = 0;
            break;
        }
    }

    mask = 0;
    index = state->selected_14 + 0x34;
    ((ItemUseScreenResetSelectionRecord *)((u8 *)TASK_SLOT0(NODE(entries[index]))))->field_74 += 150.0f;
    ((ItemUseScreenResetSelectionRecord *)((u8 *)TASK_SLOT0(NODE(entries[index]))))->field_74 += 150.0f;
    state->query_result_4C = query.result_0A;

    for (j = 0; j < 6; j++) {
        inventory_query_run(&query, selector, j, 0, 0);
        if (query.result != -1) {
            mask |= 1u << j;
        }
    }

    state->mask_1C = mask;
    state->mode_6C = 0;
    menu_record_set_five_flags(&state->flags_00, 0, 1, 0, 0, 0);
    field_menu_set_help_text(0);
}

/* --- 0x80181F58: place the item-use screen's targets --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words
 * its byte view reads (+0x10 + 4 * member, +0x20, +0x264, +0x268) are guest addresses,
 * read through MENU_AT(); a node's payload is its task's slot 0, at host +0x28
 * (SkiesTask, task.h), where the decomp read raw +0x24. The party count +0x0C is a scalar
 * at its retail offset.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Classifies the selection like item_use_screen_setup_target_selection (menu_page_records +0x16C mode 1: 0; sub-mode
 * +0x35C set: 2; an item of category kind 0x35, 0x4B or 0x4C: 3; else 1) and, by class,
 * resets, moves and anchors (panel_record_reset_to_lower, panel_record_set_target, panel_record_set_position) the party rows (y =
 * 0x3D + 0x40 i; classes 0 and 1), node 4 when field_menu_ship_target_available holds (classes 0 and 2), or
 * nodes 0x95/0x96 (class 3).
 */

void item_use_screen_place_targets(void)
{
    ItemUseScreenPlaceTargetsQuery entry;
    int mode;
    s8 value;
    int category_index;
    int i;
    PanelRecord *record;
    float position;

    if (*(int *)(menu_page_records + 0x16C) == 1) {
        mode = 0;
        goto dispatch;
    } else {
        if (*(int *)(menu_page_records + 0x35C) != 0) {
            goto mode_2;
        } else {
            s16 item_value;

            inventory_query_run(
                &entry,
                (s8)((u8 *)&game_progress)[*(int *)(menu_page_records + 0x34C) + 0x328],
                *(int *)(menu_page_records + 0x35C),
                *(int *)(menu_page_records + 0x38C), 0);
            item_value =
                ((ItemUseScreenPlaceTargetsItem *)((u8 *)&entry + 0x16))
                    [*(int *)(menu_page_records + 0x34C)]
                        .value;
            category_index = item_value - 0xF0;
            value = item_records[category_index].effect;
            if (value < 75) {
                if (value == 53) {
                    goto special_value;
                }
                goto ordinary_value;
            }
            if (value < 77) {
                goto special_value;
            }
            goto ordinary_value;

special_value:
            mode = 1;
            goto map_mode;
ordinary_value:
            mode = 0;
map_mode:
            if (mode == 0) {
                goto map_to_one;
            }
            mode = 3;
            goto dispatch;
map_to_one:
            mode = 1;
            goto dispatch;
        }
    }

mode_2:
    mode = 2;

dispatch:
    switch (mode) {
    case 0:
    {
        for (i = 0; i < menu_screen_table.count_0C; i++) {
            record = &MENU_PAYLOAD(MENU_AT(0x10 + i * 4))->panel;
            position = (float)(i * 0x40 + 0x3D);
            panel_record_reset_to_lower(record);
            panel_record_set_target(record, -348.0f, position);
            panel_record_set_position(record, -348.0f, position);
        }
        if (field_menu_ship_target_available() != 0) {
            record = &MENU_PAYLOAD(MENU_AT(0x20))->panel;
            panel_record_reset_to_lower(record);
            panel_record_set_target(record, -348.0f, 317.0f);
            panel_record_set_position(record, -348.0f, 317.0f);
        }
        break;
    }
    case 1:
    {
        for (i = 0; i < menu_screen_table.count_0C; i++) {
            record = &MENU_PAYLOAD(MENU_AT(0x10 + i * 4))->panel;
            position = (float)(i * 0x40 + 0x3D);
            panel_record_reset_to_lower(record);
            panel_record_set_target(record, -348.0f, position);
            panel_record_set_position(record, -348.0f, position);
        }
        break;
    }
    case 2:
        if (field_menu_ship_target_available() != 0) {
            record = &MENU_PAYLOAD(MENU_AT(0x20))->panel;
            panel_record_reset_to_lower(record);
            panel_record_set_target(record, -348.0f, 317.0f);
            panel_record_set_position(record, -348.0f, 317.0f);
        }
        break;
    case 3:
        record = &MENU_PAYLOAD(MENU_AT(0x264))->panel;
        panel_record_reset_to_lower(record);
        panel_record_set_target(record, -348.0f, 61.0f);
        panel_record_set_position(record, -348.0f, 61.0f);
        record = &MENU_PAYLOAD(MENU_AT(0x268))->panel;
        panel_record_reset_to_lower(record);
        panel_record_set_target(record, 668.0f, 61.0f);
        panel_record_set_position(record, 668.0f, 61.0f);
        break;
    }
}

/* --- 0x801822A0: slide the item-use screen's targets out --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words
 * its byte view reads (+0x10 + 4 * member, +0x20, +0x264, +0x268) are guest addresses,
 * read through MENU_AT(); a node's payload is its task's slot 0, at host +0x28
 * (SkiesTask, task.h), where the decomp read raw +0x24. The party count +0x0C is a scalar
 * at its retail offset.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Classifies the selection like item_use_screen_place_targets and, by class, slides out (panel_record_start_two_axis, then
 * panel_record_set_animation_state with 0xF) the party rows (classes 0 and 1), node 4 when field_menu_ship_target_available holds
 * (classes 0 and 2), or nodes 0x95/0x96 (class 3), then plays sound 5.
 */

void item_use_screen_slide_targets_out(void)
{
    ItemUseScreenPlaceTargetsQuery entry;
    int mode;
    s8 value;
    int category_index;
    int i;
    PanelRecord *record;
    float position;

    if (*(int *)(menu_page_records + 0x16C) == 1) {
        mode = 0;
        goto dispatch;
    } else {
        if (*(int *)(menu_page_records + 0x35C) != 0) {
            goto mode_2;
        } else {
            s16 item_value;

            inventory_query_run(
                &entry,
                (s8)((u8 *)&game_progress)[*(int *)(menu_page_records + 0x34C) + 0x328],
                *(int *)(menu_page_records + 0x35C),
                *(int *)(menu_page_records + 0x38C), 0);
            item_value =
                ((ItemUseScreenPlaceTargetsItem *)((u8 *)&entry + 0x16))
                    [*(int *)(menu_page_records + 0x34C)]
                        .value;
            category_index = item_value - 0xF0;
            value = item_records[category_index].effect;
            if (value < 75) {
                if (value == 53) {
                    goto special_value;
                }
                goto ordinary_value;
            }
            if (value < 77) {
                goto special_value;
            }
            goto ordinary_value;

special_value:
            mode = 1;
            goto map_mode;
ordinary_value:
            mode = 0;
map_mode:
            if (mode == 0) {
                goto map_to_one;
            }
            mode = 3;
            goto dispatch;
map_to_one:
            mode = 1;
            goto dispatch;
        }
    }

mode_2:
    mode = 2;

dispatch:
    switch (mode) {
    case 0:
    {
        for (i = 0; i < menu_screen_table.count_0C; i++) {
            record = &MENU_PAYLOAD(MENU_AT(0x10 + i * 4))->panel;
            position = (float)(i * 0x40 + 0x3D);
            panel_record_start_two_axis(record, 6, -1, -348.0f, position);
            panel_record_set_animation_state(record, 0x0F, 0);
        }
        if (field_menu_ship_target_available() != 0) {
            record = &MENU_PAYLOAD(MENU_AT(0x20))->panel;
            panel_record_start_two_axis(record, 6, -1, -348.0f, 317.0f);
            panel_record_set_animation_state(record, 0x0F, 0);
        }
        break;
    }
    case 1:
    {
        for (i = 0; i < menu_screen_table.count_0C; i++) {
            record = &MENU_PAYLOAD(MENU_AT(0x10 + i * 4))->panel;
            position = (float)(i * 0x40 + 0x3D);
            panel_record_start_two_axis(record, 6, -1, -348.0f, position);
            panel_record_set_animation_state(record, 0x0F, 0);
        }
        break;
    }
    case 2:
        if (field_menu_ship_target_available() != 0) {
            record = &MENU_PAYLOAD(MENU_AT(0x20))->panel;
            panel_record_start_two_axis(record, 6, -1, -348.0f, 317.0f);
            panel_record_set_animation_state(record, 0x0F, 0);
        }
        break;
    case 3:
        record = &MENU_PAYLOAD(MENU_AT(0x264))->panel;
        panel_record_start_two_axis(record, 6, -1, -348.0f, 61.0f);
        panel_record_set_animation_state(record, 0x0F, 0);
        record = &MENU_PAYLOAD(MENU_AT(0x268))->panel;
        panel_record_start_two_axis(record, 6, 5, 668.0f, 61.0f);
        panel_record_set_animation_state(record, 0x0F, 0);
        break;
    }

    field_menu_resolve_resource_slot(5);
}

/* --- 0x801825D8: slide the item-use screen's targets in --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words
 * its byte view reads (+0x10 + 4 * member, +0x20, +0x264, +0x268) are guest addresses,
 * read through MENU_AT(); a node's payload is its task's slot 0, at host +0x28
 * (SkiesTask, task.h), where the decomp read raw +0x24. The menu root field_menu_root is a
 * SkiesTask too: its slot 0 holds the holder of the selection state, read there. The
 * party count +0x0C is a scalar at its retail offset.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * The selection-aware counterpart of item_use_screen_slide_targets_out: classifies the selection the same way
 * and, by class, slides in (panel_record_start_two_axis mode 4) the party rows (classes 0 and 1) and node
 * 4 when field_menu_ship_target_available holds (classes 0 and 2), labelling each by the queried entry's kind
 * (field_menu_build_current_query: kind 1 highlights the row at the state's target +0x04, kind 2 every row),
 * or nodes 0x95/0x96 (class 3).
 */

void item_use_screen_slide_targets_in(void)
{
    ItemUseScreenSlideTargetsInQuery selected;
    ItemUseScreenSlideTargetsInQuery entry;
    MenuPageRecord *selection;
    u8 *query_record;
    int mode;
    s8 value;
    int category_index;
    int i;
    PanelRecord *record;
    float position;

    selection = MENU_PAGE();

    if (*(int *)(menu_page_records + 0x16C) == 1) {
        mode = 0;
        goto dispatch;
    } else {
        if (*(int *)(menu_page_records + 0x35C) != 0) {
            goto mode_2;
        } else {
            s16 item_value;

            inventory_query_run(
                &entry,
                (s8)((u8 *)&game_progress)[*(int *)(menu_page_records + 0x34C) + 0x328],
                *(int *)(menu_page_records + 0x35C),
                *(int *)(menu_page_records + 0x38C), 0);
            item_value =
                ((ItemUseScreenPlaceTargetsItem *)((u8 *)&entry + 0x16))
                    [*(int *)(menu_page_records + 0x34C)]
                        .value;
            category_index = item_value - 0xF0;
            value = item_records[category_index].effect;
            if (value < 75) {
                if (value == 53) {
                    goto special_value;
                }
                goto ordinary_value;
            }
            if (value < 77) {
                goto special_value;
            }
            goto ordinary_value;

special_value:
            mode = 1;
            goto map_mode;
ordinary_value:
            mode = 0;
map_mode:
            if (mode == 0) {
                goto map_to_one;
            }
            mode = 3;
            goto dispatch;
map_to_one:
            mode = 1;
            goto dispatch;
        }
    }

mode_2:
    mode = 2;

dispatch:
    switch (mode) {
    case 0:
    {
        for (i = 0; i < menu_screen_table.count_0C; i++) {
            record = &MENU_PAYLOAD(MENU_AT(0x10 + i * 4))->panel;
            position = (float)(i * 0x40 + 0x3D);
            panel_record_start_two_axis(record, 6, 4, -8.0f, position);
            query_record = field_menu_build_current_query(&selected);
            switch (selected.rows[*(int *)(query_record + 4)].kind) {
            case 1:
                if (selection->lists[0].selected == i) {
                    ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 10, i);
                } else {
                    ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 15, i + 1);
                }
                break;
            case 2:
                ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 10, i);
                break;
            }
        }
        if (field_menu_ship_target_available() != 0) {
            record = &MENU_PAYLOAD(MENU_AT(0x20))->panel;
            panel_record_start_two_axis(record, 6, 4, -8.0f, 317.0f);
            query_record = field_menu_build_current_query(&selected);
            switch (selected.rows[*(int *)(query_record + 4)].kind) {
            case 1:
                if (selection->lists[0].selected == 4) {
                    ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 10, 4);
                } else {
                    ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 15, 5);
                }
                break;
            case 2:
                break;
            }
        }
        break;
    }
    case 1:
    {
        for (i = 0; i < menu_screen_table.count_0C; i++) {
            record = &MENU_PAYLOAD(MENU_AT(0x10 + i * 4))->panel;
            position = (float)(i * 0x40 + 0x3D);
            panel_record_start_two_axis(record, 6, 4, -8.0f, position);
            query_record = field_menu_build_current_query(&selected);
            switch (selected.rows[*(int *)(query_record + 4)].kind) {
            case 1:
                if (selection->lists[0].selected == i) {
                    ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 10, i);
                } else {
                    ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 15, i + 1);
                }
                break;
            case 2:
                ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 10, i);
                break;
            }
        }
        break;
    }
    case 2:
        if (field_menu_ship_target_available() != 0) {
            record = &MENU_PAYLOAD(MENU_AT(0x20))->panel;
            panel_record_start_two_axis(record, 6, 4, -8.0f, 317.0f);
            ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 10, 4);
        }
        break;
    case 3:
        record = &MENU_PAYLOAD(MENU_AT(0x264))->panel;
        panel_record_start_two_axis(record, 6, 4, -8.0f, 61.0f);
        ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 10, 0);
        record = &MENU_PAYLOAD(MENU_AT(0x268))->panel;
        panel_record_start_two_axis(record, 6, 4, 328.0f, 61.0f);
        ((void (*)(void *, int, u16))panel_record_set_animation_state)(record, 10, 0);
        break;
    }
}

/* --- 0x80182A3C: set up the item-use target selection --- */

/*
 * Departure from the decomp: the
 * menu root field_menu_root is a host task (task.h) whose slot 0, the holder of the
 * selection state, is at host +0x28, not raw +0x24. The query buffer is inventory_query_run's
 * (0x14-byte rows from +0x10, as the item view here and inventory_query_equipment_rows have them), so a
 * row's +0x10 word is the guest address of its help text, passed on to field_menu_set_help_text
 * through HOST() (the decomp's `void *` made those rows 0x18 bytes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Classifies the selection (menu_page_records +0x16C mode, +0x35C sub-mode, and for an item the
 * category kind of the queried row: 53, 75 and 76 are special), then sets the state's
 * target mask (+0x0C: one bit per party member from the table's s8 count +0x0C, 0x10 for
 * the ship when field_menu_ship_target_available holds) and target (+0x04), publishes the help text of the
 * selected row for case 0, and applies the flags through menu_record_set_five_flags.
 */

void item_use_screen_setup_target_selection(void)
{
    ItemUseScreenPlaceTargetsQuery query2;
    ItemUseScreenPlaceTargetsQuery query;
    u8 *config_entry;
    u8 *config;
    int result;
    int i;
    u32 mask;
    MenuPageRecord *state;
    s16 value;
    s8 kind;
    int category_index;

    config = menu_page_records;
    config_entry = field_menu_build_current_query(&query2);
    state = MENU_PAGE();

    if (*(int *)(menu_page_records + 0x16C) == 1) {
        result = 0;
        goto dispatch;
    } else {
        if (*(int *)(menu_page_records + 0x35C) != 0) {
            goto result_2;
        } else {
            s16 item_value;

            inventory_query_run(
                &query, (s8)((u8 *)&game_progress)[*(int *)(menu_page_records + 0x34C) + 0x328],
                *(int *)(menu_page_records + 0x35C), *(int *)(menu_page_records + 0x38C), 0);
            item_value =
                ((ItemUseScreenPlaceTargetsItem *)((u8 *)&query + 0x16))[*(int *)(menu_page_records + 0x34C)]
                    .value;
            category_index = item_value - 0xF0;
            kind = item_records[category_index].effect;
            if (kind < 75) {
                if (kind == 53) {
                    goto special_value;
                }
                goto ordinary_value;
            }
            if (kind < 77) {
                goto special_value;
            }
            goto ordinary_value;

        special_value:
            result = 1;
            goto map_result;
        ordinary_value:
            result = 0;
        map_result:
            if (result == 0) {
                goto map_to_one;
            }
            result = 3;
            goto dispatch;
        map_to_one:
            result = 1;
            goto dispatch;
        }
    }

result_2:
    result = 2;

dispatch:
    switch (result) {
    case 0:
        mask = 0;
        for (i = 0; i < *(s8 *)(((u8 *)&menu_screen_table) + 0x0C); i++) {
            mask |= 1u << i;
        }
        if (field_menu_ship_target_available() != 0) {
            mask |= 0x10;
        }
        state->lists[0].enabled = mask;
        state->lists[0].selected = 0;
        inventory_query_run(&query2, (s8)((u8 *)&game_progress)[*(int *)(config + 0x7C) + 0x328],
                    state->lists[1].selected, state->lists[4].selected, 1);
        if (state->lists[0].selected == 4) {
            value =
                ((ItemUseScreenPlaceTargetsItem *)((u8 *)&query2 + 0x16))[*(int *)(config_entry + 4)].value;
            field_menu_set_help_text(item_category4_help_texts[value]);
        } else {
            field_menu_set_help_text(HOST(((QueryResource *)((u8 *)&query2 + 0x20))[*(int *)(config_entry + 4)]
                                 .value));
        }
        break;
    case 1:
        mask = 0;
        for (i = 0; i < *(s8 *)(((u8 *)&menu_screen_table) + 0x0C); i++) {
            mask |= 1u << i;
        }
        state->lists[0].enabled = mask;
        state->lists[0].selected = 0;
        break;
    case 2:
        state->lists[0].enabled = 0x10;
        state->lists[0].selected = 4;
        break;
    case 3:
        state->lists[0].enabled = 1;
        state->lists[0].selected = 0;
        break;
    }

    menu_record_set_five_flags(&state->lists[0].flags, 1, 0, 0, 0, 0);
}

/* --- 0x80182DF4: apply the selected item or art to its target and pick the menu sound --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so the party member index list is the guest address at retail +0x00,
 * read through HOST(), and the s8 party count is retail +0x0C (the decomp's Party view,
 * with an 8-byte pointer, put the count at host +0x14).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Maps the configuration mode (+0x16C, sub-mode +0x35C) to a use kind, checks that the
 * selected query row is enabled and usable on its target (one member, the whole party or
 * the ship: HP/MP below maximum, or item_use_stat_below_cap for effects 54..60), plays sound 3 when
 * it is not, else applies it through party_use_from_menu and plays the sound its effect calls
 * for: 20/21 for whether a target can still take the effect, for effects 53/75/76 16
 * when the record word +0xC8 changed to a value other than 32, else 2.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* One row of the menu query filled by field_menu_build_current_query (stride 0x14). */

/* Configuration entry returned by field_menu_build_current_query (cursor at +0x04). */

/* Character record in game_progress (stride 0x5C); field names follow party_member_record. */

/* MP counterpart of item_use_target_hp_below_max's party-member test (no index bound). */
static inline s32 MemberMpBelowMax(int index_wide)
{
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    CharacterRecord *member = &((CharacterRecord *)&game_progress)[((s8 *)HOST(menu_screen_table.members_00))[index]];

    return member->max_mp > member->mp;
}

static inline s8 PartySlot(s32 index)
{
    s8 *slots = (s8 *)((CharacterRecord *)&game_progress) + 0x328;

    return slots[index];
}

static inline s8 CurrentRowEnabled(MenuQuery *query)
{
    MenuPageRecord *cursor = field_menu_build_current_query(query);

    return query->rows[cursor->lists[0].selected].enabled_00;
}

static inline s16 CurrentRowTarget(MenuQuery *query)
{
    MenuPageRecord *cursor = field_menu_build_current_query(query);

    return query->rows[cursor->lists[0].selected].target_04;
}

static inline s16 CurrentRowItem(MenuQuery *query)
{
    MenuPageRecord *cursor = field_menu_build_current_query(query);

    return query->rows[cursor->lists[0].selected].item_06;
}

/* Retail rebuilds the query a second time (result unused) before reading the
   row selected by the first call; the two helpers below keep that call. */
static inline s16 RefreshedRowItem(MenuQuery *query)
{
    MenuPageRecord *cursor = field_menu_build_current_query(query);

    field_menu_build_current_query(query);
    return query->rows[cursor->lists[0].selected].item_06;
}

static inline s16 RefreshedRowEffect(MenuQuery *query)
{
    MenuPageRecord *cursor = field_menu_build_current_query(query);

    field_menu_build_current_query(query);
    return query->rows[cursor->lists[0].selected].effect_08;
}

void item_use_screen_apply_to_target(void)
{
    s32 target;
    s32 slot;
    s32 valid;
    s32 item;
    s32 current_value;
    s32 effect;
    s32 kind;
    s32 row_effect;
    CharacterRecord *records = ((CharacterRecord *)&game_progress);
    MenuQuery query;
    MenuPageRecord *cursor;
    s32 category;
    s32 prior_value;
    MenuConfig *config = &(*(MenuConfig *)&menu_page_records);
    s32 member;
    s32 i;

    cursor = MENU_PAGE();

    switch (config->mode_16C) {
    case 0:
        switch (config->special_35C) {
        case 0:
            kind = 1;
            break;
        case 4:
            kind = 5;
            break;
        default:
            kind = 1;
            break;
        }
        break;
    case 1:
        kind = 0;
        break;
    case 2:
        kind = 4;
        break;
    case 3:
        kind = 3;
        break;
    }

    /* Is the selected row usable on its current target? */
    valid = 0;
    if (CurrentRowEnabled(&query) == 1) {
        switch (CurrentRowTarget(&query)) {
        case 1:
            row_effect = RefreshedRowEffect(&query);
            switch (row_effect) {
            case 31:
            case 32:
                valid = ((s32 (*)(s8))item_use_target_hp_below_max)(cursor->lists[0].selected);
                break;
            case 48:
            case 49:
                valid = MemberMpBelowMax(cursor->lists[0].selected);
                break;
            case 50:
            case 51:
                valid = ((s32 (*)(s8))item_use_target_hp_below_max)(cursor->lists[0].selected);
                if (valid != 1) {
                    valid = MemberMpBelowMax(cursor->lists[0].selected);
                }
                break;
            case 54:
            case 55:
            case 56:
            case 57:
            case 58:
            case 59:
            case 60:
                row_effect = RefreshedRowEffect(&query);
                valid = item_use_stat_below_cap(row_effect, cursor->lists[0].selected);
                break;
            }
            break;

        case 2:
            row_effect = RefreshedRowEffect(&query);
            switch (row_effect) {
            case 31:
            case 32:
                for (i = 0; i < menu_screen_table.count_0C; i++) {
                    valid = ((s32 (*)(s8))item_use_target_hp_below_max)(i);
                    if (valid == 1) {
                        break;
                    }
                }
                break;
            case 48:
            case 49:
            {
                for (i = 0; i < menu_screen_table.count_0C; i++) {
                    valid = MemberMpBelowMax(i);
                    if (valid == 1) {
                        break;
                    }
                }
                break;
            }
            case 50:
            case 51:
            {
                for (i = 0; i < menu_screen_table.count_0C; i++) {
                    valid = MemberMpBelowMax(i);
                    if (valid == 1) {
                        break;
                    }
                    valid = ((s32 (*)(s8))item_use_target_hp_below_max)(i);
                    if (valid == 1) {
                        break;
                    }
                }
                break;
            }
            }
            break;

        case 0xF0:
            row_effect = RefreshedRowEffect(&query);
            switch (row_effect) {
            case 100:
            case 101:
                valid = ((s32 (*)(s8))item_use_target_hp_below_max)(cursor->lists[0].selected);
                break;
            case 115:
                valid = 1;
                break;
            }
            break;

        case 0:
            valid = 1;
            break;
        }

        item = CurrentRowItem(&query);
    }

    if (valid == 0) {
        field_menu_resolve_resource_slot(3);
        return;
    }

    /* Apply it, then decide which menu sound to play. */
    member = cursor->lists[0].selected;
    valid = 0;
    if (member < 4) {
        slot = PartySlot(member);
    } else {
        slot = 6;
    }

    prior_value = *(s16 *)((u8 *)records + 0xC8);
    target = CurrentRowTarget(&query);
    party_use_from_menu(PartySlot(config->member_07C), slot, kind,
                RefreshedRowItem(&query), target);

    current_value = *(s16 *)((u8 *)records + 0xC8);

    if (kind == 0) {
        effect = magic_records[item].effect;
    } else {
        category = item_category(item);
        switch (category) {
        case 3:
            effect = item_records[item - 0xF0].effect;
            break;
        case 7:
            effect = ship_item_records[item - 0x1E0].effect_12;
            break;
        case 0:
        case 1:
        case 2:
        default:
            effect = -1;
            break;
        }
    }

    switch (effect) {
    case 31:
    case 32:
        switch (CurrentRowTarget(&query)) {
        case 1:
            valid = ((s32 (*)(s8))item_use_target_hp_below_max)(cursor->lists[0].selected);
            break;
        case 2:
            for (i = 0; i < menu_screen_table.count_0C; i++) {
                valid = ((s32 (*)(s8))item_use_target_hp_below_max)(i);
                if (valid == 1) {
                    break;
                }
            }
            break;
        }
        break;

    case 48:
    case 49:
        switch (CurrentRowTarget(&query)) {
        case 1:
            valid = MemberMpBelowMax(cursor->lists[0].selected);
            break;
        case 2:
            for (i = 0; i < menu_screen_table.count_0C; i++) {
                valid = MemberMpBelowMax(i);
                if (valid == 1) {
                    break;
                }
            }
            break;
        }
        break;

    case 50:
    case 51:
        switch (CurrentRowTarget(&query)) {
        case 1:
            valid = ((s32 (*)(s8))item_use_target_hp_below_max)(cursor->lists[0].selected);
            if (valid != 1) {
                valid = MemberMpBelowMax(cursor->lists[0].selected);
            }
            break;
        case 2:
            for (i = 0; i < menu_screen_table.count_0C; i++) {
                valid = MemberMpBelowMax(i);
                if (valid == 1) {
                    break;
                }
                valid = ((s32 (*)(s8))item_use_target_hp_below_max)(i);
                if (valid == 1) {
                    break;
                }
            }
            break;
        }
        break;

    case 100:
    case 101:
        switch (CurrentRowTarget(&query)) {
        case 0xF0:
            valid = ((s32 (*)(s8))item_use_target_hp_below_max)(cursor->lists[0].selected);
            break;
        }
        break;

    case 115:
        valid = 1;
        break;

    case 0:
        valid = 1;
        break;

    case 53:
    case 75:
    case 76:
        if (prior_value != current_value && current_value != 32) {
            field_menu_resolve_resource_slot(16);
        } else {
            field_menu_resolve_resource_slot(2);
        }
        return;

    default:
        field_menu_resolve_resource_slot(2);
        return;
    }

    /* Retail narrows the sound id to s16 (extsh at +0x940). */
    field_menu_resolve_resource_slot((s16)(valid == 0 ? 21 : 20));
}

/* --- 0x80183750: is a party member's or the ship's HP below its maximum --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h),
 * so the party member index list (+0x00) and the ship record (+0x04) are guest
 * addresses, read through HOST().
 * Port rule: preserve retail ABI and data assumptions
 * and the field_menu_ship_max_hp entry of "Retail bugs the port must handle" (its result is taken
 * as the int it leaves in r3, as the decomp declares it); Decision 0008 and
 * Decision 0012.
 *
 * For an index below four it returns the member record's s16 +0x1A > +0x18 (record
 * game_progress + 0x5C * indices[index]); otherwise 0 unless field_menu_ship_target_available holds, then
 * whether field_menu_ship_max_hp's maximum exceeds the ship's current HP (+0x14).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* field_menu_ship_max_hp is defined void but leaves the ship's maximum HP (the
   ship_stats_maximum_hp result) in r3. */

int item_use_target_hp_below_max(int index_wide) {
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index < 4) {
        s8 *indices = (s8 *)MENU_AT(0);
        s8 record_index = indices[index];
        u8 *record = ((u8 *)&game_progress) + record_index * 0x5C;

        return *(s16 *)(record + 0x1A) > *(s16 *)(record + 0x18);
    }

    if (field_menu_ship_target_available() == 0) {
        return 0;
    }

    {
        u8 *ship = (u8 *)MENU_AT(4);

        /* Ship maximum HP above current HP (+0x14). */
        return field_menu_ship_max_hp() > *(int *)(ship + 0x14);
    }
}

/* --- 0x80183800: whether an item can still raise a member's stat --- */

/*
 * item_use_stat_below_cap: whether an item can still raise a member's stat.
 *
 * Game: the item-use screen's check for the permanent stat items (effects 54 to 60): true while
 *   the stat is below its cap, 999 for effects 54 to 58, 9999 for 59 (maximum HP) and 99 for 60.
 * In: selector (the item effect), index (the party slot).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int item_use_stat_below_cap(int selector, int index)
{
    int value = item_use_stat_value(
        selector, *(s8 *)(((u8 *)&game_progress) + index + 0x328));

    switch (selector) {
    case 54:
    case 55:
    case 56:
    case 57:
    case 58:
        return (s16)value < 999;
    case 59:
        return (s16)value < 9999;
    case 60:
        return (s16)value < 99;
    default:
        return 0;
    }
}

/* --- 0x801838C8: the stat a stat-raising item changes --- */

/*
 * item_use_stat_value: the stat a stat-raising item changes.
 *
 * Game: reads the member's number an item effect raises: 54 to 58 the five halfwords at
 *   +0x48..+0x50 of the derived record (party_derived_stats, 0x78 bytes a member), 59 maximum HP (member
 *   record +0x1A), 60 the signed byte at member record +0x0E.
 * In: selector (the effect), index (the member).
 * Out: the value, 0 for other effects.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int item_use_stat_value(int selector, int index) {
    int result = 0;
    unsigned char* compact = ((u8 *)&game_progress) + index * 0x5C;
    unsigned char* extended = party_derived_stats + index * 0x78;

    switch (selector) {
    case 54:
        result = *(short*)(extended + 0x48);
        break;
    case 55:
        result = *(short*)(extended + 0x4A);
        break;
    case 56:
        result = *(short*)(extended + 0x4C);
        break;
    case 57:
        result = *(short*)(extended + 0x4E);
        break;
    case 58:
        result = *(short*)(extended + 0x50);
        break;
    case 59:
        result = *(short*)(compact + 0x1A);
        break;
    case 60:
        result = *(signed char*)(compact + 0xE);
        break;
    }

    return result;
}
