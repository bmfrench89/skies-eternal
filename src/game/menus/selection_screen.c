/*
 * selection_screen: the query-row selection screen and its six-entry display.
 */

#include "menu_payload.h"
#include "menu_page.h"
#include "character_record.h"
#include "game_progress.h"
#include "field_menu_sprites2.h"

typedef signed char s8;

typedef unsigned char u8;
typedef short s16;
typedef float f32;
typedef unsigned int u32;
typedef signed int s32;
typedef unsigned short u16;

typedef struct Config {
    u8 pad[0x7C];
    int selector;
    u8 pad80[0x344];
    int page;
} Config;

typedef struct Row {
    u8 pad[6];
    s16 id;
    u8 tail[12];
} Row;

typedef struct Query {
    u8 pad[16];
    Row rows[6];
} Query;

typedef struct SelectionScreenRunPhasesConfig {
    u8 pad_000[0x7C];
    int selector_07C;
    u8 pad_080[0xEC];
    int selector_16C;
    u8 pad_170[0x254];
    int index_3C4;
} SelectionScreenRunPhasesConfig;

typedef struct SelectionScreenRunPhasesSelectorTable {
    u8 pad_000[0x328];
    s8 selectors_328[1];
} SelectionScreenRunPhasesSelectorTable;

typedef struct SelectionScreenRunPhasesPayload {
    u8 pad_00[0xBC];
    GuestPtr field_BC;
} SelectionScreenRunPhasesPayload;

typedef struct SelectionScreenRunPhasesNode {
    u8 pad_00[0x24];
    SelectionScreenRunPhasesPayload *payload_24;
} SelectionScreenRunPhasesNode;

typedef struct SelectionScreenRunPhasesQueryRow {
    u8 field_00;
    u8 field_01;
    u8 field_02;
    u8 field_03;
    u8 field_04;
    u8 field_05;
    unsigned short field_06;
    u8 field_08;
    u8 field_09;
    u8 field_0A;
    u8 field_0B;
    u32 field_0C;
    u32 value_10;
} SelectionScreenRunPhasesQueryRow;

typedef struct SelectionScreenRunPhasesQuery {
    int field_00;
    int field_04;
    u8 field_08;
    u8 field_09;
    u8 field_0A;
    u8 field_0B;
    u32 field_0C;
    SelectionScreenRunPhasesQueryRow rows[6];
} SelectionScreenRunPhasesQuery;

typedef struct SelectionScreenNavigateConfig {
    u32 fields_00_78[31];
    int field_7C;
    u32 fields_80_3C0[209];
    int field_3C4;
} SelectionScreenNavigateConfig;

typedef struct SelectionScreenNavigateUiNode {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    u32 field_0C;
    u32 field_10;
    u32 field_14;
    u32 field_18;
    u32 field_1C;
    u32 field_20;
    int *payload_24;
} SelectionScreenNavigateUiNode;

typedef struct SelectionScreenOpenEmptyPageConfig {
    u8 pad_00[0x3C4];
    int index_3C4;
} SelectionScreenOpenEmptyPageConfig;

typedef struct SelectionScreenSetupSixEntryDisplayPayload {
    u8 pad_00[0x74];
    float field_74;
} SelectionScreenSetupSixEntryDisplayPayload;

typedef struct SelectionScreenSetupSixEntryDisplayEntry {
    int field_00;
    int field_04;
    u8 field_08;
    u8 pad_09;
    s8 field_0A;
    u8 pad_0B[0x85];
} SelectionScreenSetupSixEntryDisplayEntry;

typedef struct SelectionScreenSetupSixEntryDisplayRecord {
    u8 pad_00[0x0F];
    s8 field_0F;
} SelectionScreenSetupSixEntryDisplayRecord;

_Static_assert(sizeof(SelectionScreenRunPhasesPayload) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");
_Static_assert(sizeof(SelectionScreenRunPhasesQueryRow) == 0x14, "query rows are 0x14 bytes (inventory_query_equipment_rows)");
_Static_assert(__builtin_offsetof(SelectionScreenRunPhasesQuery, rows) == 0x10, "the rows start at query +0x10");

extern u8 menu_page_records[];
extern FieldMenuSprites2 *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern int field_menu_screen;
extern int equipment_changes_shown;
extern void *menu_pad_index;

extern void command_row_bind_selection_record(void *, void *);
extern int moon_stones_owned_mask_byte(void *payload);
extern void command_list_entry_init(void *, s8, s8, s8, s8);
extern void *field_menu_resolve_resource_slot(int slot);
extern void field_menu_apply_query_row_to_stats(void);
extern void field_menu_set_help_text(void *);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int);
extern void menu_record_set_five_flags(void *record, int first_wide, int second_wide, int third_wide, int fourth_wide, int fifth_wide);
extern void selection_screen_commit_stub(void);
extern int inventory_query_page_count(s8 selector, s8 selected, int mode, s8 page_wide);
extern int inventory_query_row_count(s8, s8, int, int);
extern void inventory_query_run(Query *query, s8 selector, int value, int flags, int mode);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *, int);
extern void panel_record_set_animation_state(PanelRecord *record, int state, int delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, f32 target_x, f32 target_y);
extern void sprite_group_draw_quads_state2_default(void *resource, s32 a, s32 b, s32 c, f32 first, f32 second, f32 third, f32 fourth);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, u32 index);
extern void party_refresh_summary(void);

void selection_screen_commit_row(void);
int selection_screen_run_phases(void);
void selection_screen_place_effect_pair(void);
int selection_screen_navigate(void);
void selection_screen_open_empty_page(void);
void selection_screen_close_page(void);
void selection_screen_setup_animation_records(void);
void selection_screen_setup_payload_records(void);
void selection_screen_mark_nodes_ready(void);
void selection_screen_setup_six_entry_display(void);

/* --- 0x80175774: commit the highlighted query row for the current page --- */

#define SELECTION_SCREEN_COMMIT_ROW_TABLE_NODE(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h),
 * so table word k (node k - 4) is a guest address read through HOST() (the pointer-array
 * view read 8-byte words). selection_screen_commit_stub is the empty stub retail calls for its untouched
 * r3, so the selector entry stores the record's +0x14 value directly.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)" (selection_screen_commit_stub); Decision 0008 and Decision 0012.
 *
 * Page 1 toggles the confirm markers (table words 0x6D/0x63) and, when equipment_changes_shown is
 * set, stores the chosen row and +0x14 into the selector entry; pages 2 and 3 toggle the
 * second/third choice, clearing it to -1 when the same row is chosen again.
 */

/* Selection-screen record, config and query layouts shared with selection_screen_navigate. */

/* 0x5C-byte selector entry in game_progress. */

/* Word k of the table (node k - 4). */

/* Commits the highlighted query row for the current page: page 1 toggles the
   confirm markers (slots 0x6D/0x63) and stores the choice and its value into
   the selector entry; pages 2 and 3 toggle the second/third choice, clearing it
   to -1 when the same row is chosen again. */
void selection_screen_commit_row(void)
{
    Query query;
    Config *config = &(*(Config *)&menu_page_records);
    MenuPageRecord *record = MENU_PAGE();
    int selector = ((s8 *)((u8 *)&game_progress) + 0x328)[config->selector];
    CharacterRecord *entry = (CharacterRecord *)((u8 *)&game_progress) + selector;
    int choice;
    void *marker;

    inventory_query_run(&query, selector, config->page + 1, record->lists[4].selected, 3);
    choice = query.rows[record->lists[0].selected].id;

    switch (config->page + 1) {
    case 1:
        if (record->mode == 1) {
            equipment_changes_shown = 1;
            marker = (u8 *)((void *)TASK_SLOT0(SELECTION_SCREEN_COMMIT_ROW_TABLE_NODE(0x1B4 / 4))) + 8;
            panel_record_start_two_axis(marker, 6, 4, -348.0f, 258.0f);
            panel_record_set_animation_state(marker, 10, 0);
            marker = (u8 *)((void *)TASK_SLOT0(SELECTION_SCREEN_COMMIT_ROW_TABLE_NODE(0x18C / 4))) + 8;
            panel_record_start_two_axis(marker, 6, -1, -8.0f, 258.0f);
            panel_record_set_animation_state(marker, 10, 0);
            record->mode = 6;
            field_menu_resolve_resource_slot(2);
        } else {
            if (equipment_changes_shown == 1) {
                entry->weapon = choice;
                selection_screen_commit_stub();
                entry->weapon_element = (u8)record->lists[1].selected;
                party_refresh_summary();
                field_menu_resolve_resource_slot(0x16);
            }
            marker = (u8 *)((void *)TASK_SLOT0(SELECTION_SCREEN_COMMIT_ROW_TABLE_NODE(0x18C / 4))) + 8;
            panel_record_start_two_axis(marker, 6, 4, -348.0f, 258.0f);
            panel_record_set_animation_state(marker, 10, 0);
            marker = (u8 *)((void *)TASK_SLOT0(SELECTION_SCREEN_COMMIT_ROW_TABLE_NODE(0x1B4 / 4))) + 8;
            panel_record_start_two_axis(marker, 6, -1, -8.0f, 258.0f);
            panel_record_set_animation_state(marker, 10, 0);
            record->mode = 6;
            equipment_changes_shown = 0;
        }
        break;

    case 2:
        if (choice == entry->armor) {
            choice = -1;
        }
        entry->armor = choice;
        party_refresh_summary();
        if (choice == -1) {
            field_menu_resolve_resource_slot(2);
        } else {
            field_menu_resolve_resource_slot(0x16);
        }
        break;

    case 3:
        if (choice == entry->accessory) {
            choice = -1;
        }
        entry->accessory = choice;
        party_refresh_summary();
        if (choice == -1) {
            field_menu_resolve_resource_slot(2);
        } else {
            field_menu_resolve_resource_slot(0x16);
        }
        break;
    }
}

/* --- 0x801759F0: selection-screen phase machine --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so table word k (node k -
 * 4) is a guest address read through HOST() (the pointer-array view read 8-byte words);
 * a node is a host task (task.h), whose payload is slot 0 at host +0x28, not raw +0x24;
 * the 0xC0-byte node payload keeps its retail layout, so the kind's record at +0xBC is a
 * guest address read through HOST() (an 8-byte pointer there reads past the block); the
 * query buffer is inventory_query_run's (0x14-byte rows from +0x10, inventory_query_equipment_rows), so a row's
 * +0x10 word is the text's guest address that item_description_text returned, passed on to
 * field_menu_set_help_text through HOST() (the decomp's `void *` made the rows 0x18 bytes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Switches on the phase word at table +0x318. Phases 0/1 set up the list (selection_screen_setup_six_entry_display,
 * selection_screen_mark_nodes_ready), the descriptor of node +0x3C4 + 0x43 (command_list_entry_init) and the record of
 * node 0x5F (command_row_bind_selection_record), show the selected row's help text and open the page
 * (selection_screen_setup_animation_records when the query has rows, else selection_screen_open_empty_page). Phase 3 runs selection_screen_navigate and
 * selection_screen_place_effect_pair, then closes toward screen 6 (confirm) or 8 (cancel). Returns 0.
 */

static inline u8 *SelectionScreenRunPhasesEntry(u32 index, u32 offset)
{
    return (u8 *)HOST(MENU_WORD(index + offset));
}

int selection_screen_run_phases(void)
{
    u8 *record = MENU_PAGE_BYTES();
    SelectionScreenRunPhasesConfig *settings = &(*(SelectionScreenRunPhasesConfig *)&menu_page_records);
    u8 *global = MENU_BYTES;
    int result;

    switch (*(u32 *)(global + 0x318)) {
    case 0:
    case 1:
    {
        SelectionScreenRunPhasesQuery query;
        int value;
        const s8 *table;
        int index;
        void *descriptor;

        selection_screen_setup_six_entry_display();
        selection_screen_mark_nodes_ready();
        index = settings->index_3C4;
        descriptor = HOST(((SelectionScreenRunPhasesNode *)HOST(MENU_WORD(index + 0x47)))->payload_24->field_BC);
        table = (*(SelectionScreenRunPhasesSelectorTable *)&game_progress).selectors_328;
        value = table[settings->selector_07C];

        command_list_entry_init(descriptor, (s8)value, (s8)(index + 1), 3, 0);
        command_row_bind_selection_record(
            HOST(*(GuestPtr *)(MENU_PAYLOAD_BYTES(MENU_AT(0x18C)) + 0xBC)),
            record);
        value = table[settings->selector_07C];
        inventory_query_run(
            &query,
            (s8)value,
            settings->index_3C4 + 1, *(u32 *)(record + 0x44),
            3);
        field_menu_set_help_text(HOST(query.rows[*(u32 *)(record + 4)].value_10));
        field_menu_apply_query_row_to_stats();
        if (inventory_query_row_count((s8)value,
                        (s8)(settings->index_3C4 + 1), 3, 0) > 0) {
            selection_screen_setup_payload_records();
            selection_screen_setup_animation_records();
            *(u32 *)(global + 0x318) = 2;
        } else {
            selection_screen_setup_payload_records();
            selection_screen_open_empty_page();
            *(u32 *)(global + 0x318) = 2;
        }
        break;
    }
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x318) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x318) = 3;
        }
        break;
    case 3:
    {
        result = selection_screen_navigate();

        ((int (*)(void))selection_screen_place_effect_pair)();
        switch (result) {
        case -1:
            MENU_PAYLOAD(MENU_AT(0x19C))->shown = 0;
            *(u32 *)(global + 0x318) = 24;
            break;
        case 1:
            *(u32 *)(global + 0x318) = 12;
            break;
        }
        break;
    }
    case 12:
    {
        u32 index;
        void *record3;

        index = (*(SelectionScreenRunPhasesConfig *)&menu_page_records).selector_07C;
        record = SelectionScreenRunPhasesEntry(index, 4);
        record = MENU_PAYLOAD_BYTES(record) + 8;
        panel_record_start_two_axis(record, 6, 4, -348.0f, 61.0f);
        panel_record_set_animation_state(record, 15, 0);
        index = (*(SelectionScreenRunPhasesConfig *)&menu_page_records).selector_16C;
        record3 = SelectionScreenRunPhasesEntry(index, 0x23);
        record3 = (void *)(MENU_PAYLOAD_BYTES(record3) + 8);
        panel_record_start_two_axis(record3, 6, 4, -348.0f, 125.0f);
        panel_record_set_animation_state(record3, 15, 1);
        *(u32 *)(global + 0x318) = 18;
        break;
    }
    case 18:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x30C) = 0;
            field_menu_screen = 6;
            field_menu_select_screen_record(6);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x30C) = 0;
            field_menu_screen = 6;
            field_menu_select_screen_record(6);
        }
        break;
    case 24:
        selection_screen_close_page();
        *(u32 *)(global + 0x318) = 19;
        break;
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x314) = 0;
            field_menu_screen = 8;
            field_menu_select_screen_record(8);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x314) = 0;
            field_menu_screen = 8;
            field_menu_select_screen_record(8);
        }
        break;
    }

    return 0;
}

/* --- 0x80175DC4: effect pair placement beside the 0x114 node --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node
 * word at each retail offset is a guest address read through HOST() (the raw view read
 * 8-byte pointers there); a node is a host task (task.h), whose payload is slot 0 at
 * host +0x28, not raw +0x24; the menu root field_menu_root is a host task (task.h), whose
 * holder is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * When inventory_query_page_count reports more than one value for the current member's selector, it
 * places sprite groups 0x62/0x63 beside the box record of the node at table +0x114,
 * offset by the pool floats, and draws them with sprite_group_draw_quads_state2_default at the alpha in table
 * +0x358.
 */

/* Spawns effects 0x62/0x63 beside the 0x114 node when inventory_query_page_count reports more
   than one value. The entry data block starts 8 bytes into the node payload. */
void selection_screen_place_effect_pair(void)
{
    u8 *config;
    u8 *global;
    PanelRecord *record;
    u8 *resource;
    MenuPageRecord *state;
    s32 selector;

    config = menu_page_records;
    global = MENU_BYTES;
    state = MENU_PAGE();
    record = &MENU_PAYLOAD(MENU_AT(0x114))->panel;
    selector = ((s8 *)&game_progress)[0x328 + *(u32 *)(config + 0x7C)];
    if (inventory_query_page_count(selector, (s8)(*(u32 *)(config + 0x3C4) + 1), 3,
                    (s8)state->lists[4].selected) > 1) {
        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 98);
        *(f32 *)(resource + 0x14) = 24.0f + record->top_right_x;
        *(f32 *)(resource + 0x18) = 156.0f + record->top_right_y;
        sprite_group_draw_quads_state2_default(resource, 0, 0, 1, -3100.0f, 0.0f, 1.0f,
                    *(f32 *)(global + 0x358));

        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 99);
        *(f32 *)(resource + 0x14) = 272.0f + record->top_right_x;
        *(f32 *)(resource + 0x18) = 156.0f + record->top_right_y;
        sprite_group_draw_quads_state2_default(resource, 0, 0, 1, -3100.0f, 0.0f, 1.0f,
                    *(f32 *)(global + 0x358));
    }
}

/* --- 0x80175EE8: selection record navigation --- */

#define NODE_19C ((SelectionScreenNavigateUiNode *)MENU_NODE(0x63))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is the guest
 * address at retail +0x10 + 4 * id, read through HOST() (the struct view read 8-byte
 * node words); node 0x63 is the struct's node_19C (retail +0x19C, which the view put at
 * host +0x1A0); the query buffer is inventory_query_run's (0x14-byte rows from +0x10,
 * inventory_query_equipment_rows), so a row's +0x10 word is the text's guest address that item_description_text
 * returned, passed on to field_menu_set_help_text through HOST() (the decomp's `void *` made the rows
 * 0x18 bytes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Counts the rows and pages of the current query (inventory_query_row_count, inventory_query_page_count), shows node
 * 0x63 only when there are rows and the selected row's help text; mode 1 moves the row
 * (+0x04) and page (+0x44) and confirms through selection_screen_commit_row or cancels (returns -1),
 * mode 0 moves the column (+0x14) and confirms or backs out through selection_screen_commit_row, mode 6
 * waits for the transition. Returns 0 otherwise.
 */

/* Shared selection-screen record and query layouts. */

/* Node 0x63, retail table +0x19C. */

int selection_screen_navigate(void)
{
    const s8 *selectors;
    SelectionScreenNavigateConfig *config;
    int selector;
    MenuPageRecord *record;
    int count;
    int value_count;
    SelectionScreenRunPhasesQuery entry;

    config = &(*(SelectionScreenNavigateConfig *)&menu_page_records);
    record = (MenuPageRecord *)MENU_PAGE();
    selectors = ((s8 *)&game_progress) + 0x328;
    selector = selectors[config->field_7C];
    count = ((int (*)(s8, s8, int, s8))inventory_query_row_count)(selector, (s8)(config->field_3C4 + 1), 3,
                        (s8)record->lists[4].selected);
    value_count = inventory_query_page_count(selector, (s8)(config->field_3C4 + 1), 3,
                              (s8)record->lists[4].selected);

    if (count <= 0) {
        NODE_19C->payload_24[0] = 0;
        record->lists[0].selected = 0;
    } else {
        NODE_19C->payload_24[0] = 1;
    }

    inventory_query_run(
        &entry,
        (s8)selectors[config->field_7C], config->field_3C4 + 1,
        record->lists[4].selected, 3);
    field_menu_set_help_text(HOST(entry.rows[record->lists[0].selected].value_10));

    if (count <= 0) {
        if (menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_resolve_resource_slot(5);
            return -1;
        }
        goto done;
    }

    switch (record->mode) {
    case 1:
        record->mode = 1;
        menu_record_set_five_flags(record, 1, 0, 0, 0, 1);

        if (menu_input_fires(menu_pad_index, 5) != 0) {
            record->lists[0].previous = record->lists[0].selected;
            record->lists[0].selected = record->lists[0].selected + 1;
            if (record->lists[0].selected >= count) {
                record->lists[0].selected = 0;
            }
            if (record->lists[0].previous != record->lists[0].selected) {
                goto dispatch_index;
            }
            goto done;
        }

        if (menu_input_fires(menu_pad_index, 4) != 0) {
            record->lists[0].previous = record->lists[0].selected;
            record->lists[0].selected = record->lists[0].selected - 1;
            if (record->lists[0].selected < 0) {
                record->lists[0].selected = count - 1;
            }
            if (record->lists[0].previous != record->lists[0].selected) {
                goto dispatch_index;
            }
            goto done;
        }

        if (menu_input_fires(menu_pad_index, 7) != 0) {
            record->lists[4].previous = record->lists[4].selected;
            record->lists[4].selected = record->lists[4].selected + 1;
            if (record->lists[4].selected >= value_count) {
                record->lists[4].selected = 0;
            }
            if (record->lists[4].previous != record->lists[4].selected) {
                goto dispatch_secondary;
            }
            goto done;
        }

        if (menu_input_fires(menu_pad_index, 6) != 0) {
            record->lists[4].previous = record->lists[4].selected;
            record->lists[4].selected = record->lists[4].selected - 1;
            if (record->lists[4].selected < 0) {
                record->lists[4].selected = value_count - 1;
            }
            if (record->lists[4].previous != record->lists[4].selected) {
                goto dispatch_secondary;
            }
            goto done;
        }

        if (menu_input_fires(menu_pad_index, 2) != 0) {
            if (config->field_3C4 == 0) {
                equipment_changes_shown = 1;
            } else {
                equipment_changes_shown = 0;
            }
            goto dispatch_state;
        }

        if (menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_resolve_resource_slot(5);
            return -1;
        }
        goto done;

    case 0:
        record->mode = 0;
        menu_record_set_five_flags(record, 0, 1, 0, 0, 0);

        if (menu_input_fires(menu_pad_index, 7) != 0) {
            record->lists[1].previous = record->lists[1].selected;
            record->lists[1].selected = menu_mask_next_enabled(record->lists[1].enabled, 1,
                                           record->lists[1].selected, 0, 7);
            if (record->lists[1].previous != record->lists[1].selected) {
                goto dispatch_index;
            }
            goto done;
        }

        if (menu_input_fires(menu_pad_index, 6) != 0) {
            record->lists[1].previous = record->lists[1].selected;
            record->lists[1].selected = menu_mask_next_enabled(record->lists[1].enabled, -1,
                                           record->lists[1].selected, 0, 7);
            if (record->lists[1].previous != record->lists[1].selected) {
                goto dispatch_index;
            }
            goto done;
        }

        if (menu_input_fires(menu_pad_index, 2) != 0) {
            equipment_changes_shown = 1;
            goto dispatch_state;
        }

        if (menu_input_fires(menu_pad_index, 1) != 0) {
            equipment_changes_shown = 0;
            goto dispatch_state;
        }
        goto done;

    case 6:
        if (field_menu_any_node_box_busy() == 0) {
            if (equipment_changes_shown == 1) {
                record->mode = 0;
            } else {
                record->mode = 1;
            }
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            if (equipment_changes_shown == 1) {
                record->mode = 0;
            } else {
                record->mode = 1;
            }
        }
        goto done;
    }

    goto done;

dispatch_index:
    field_menu_apply_query_row_to_stats();
    field_menu_resolve_resource_slot(0);
    goto done;

dispatch_secondary:
    record->lists[0].selected = 0;
    field_menu_apply_query_row_to_stats();
    field_menu_resolve_resource_slot(0);
    goto done;

dispatch_state:
    selection_screen_commit_row();
    goto done;

done:
    return 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801763B8: open the empty selection page --- */

#define SELECTION_SCREEN_OPEN_EMPTY_PAGE_TABLE_ENTRY(id) ((SkiesTask *)MENU_NODE(id))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is the guest
 * address at retail +0x10 + 4 * id, read through HOST() (the struct view read 8-byte
 * node words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Starts the transitions of the box records (payload +0x08) of nodes 0x5D and 0x41
 * (target 4), the node at settings +0x3C4 + 0x43 and node 0x60.
 */

/* Node `id` of the table. */

void selection_screen_open_empty_page(void)
{
    void *record;
    int index;

    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_OPEN_EMPTY_PAGE_TABLE_ENTRY(0x5D))) + 8;
    panel_record_start_two_axis(record, 6, 4, 328.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_OPEN_EMPTY_PAGE_TABLE_ENTRY(0x41))) + 8;
    panel_record_start_two_axis(record, 6, 4, 328.0f, 204.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    index = (*(SelectionScreenOpenEmptyPageConfig *)&menu_page_records).index_3C4 + 0x43;
    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_OPEN_EMPTY_PAGE_TABLE_ENTRY(index))) + 8;
    panel_record_start_two_axis(record, 6, -1, 328.0f, 204.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_OPEN_EMPTY_PAGE_TABLE_ENTRY(0x60))) + 8;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x801764E4: close the selection page --- */

#define SELECTION_SCREEN_CLOSE_PAGE_TABLE_ENTRY(id) ((SkiesTask *)MENU_NODE(id))

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is the guest
 * address at retail +0x10 + 4 * id, read through HOST() (the struct view read 8-byte
 * node words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Starts the transitions of the box records (payload +0x08) of nodes 0x68/0x69 and 0x5D
 * (target 4), 0x5E, 0x41, the node at settings +0x3C4 + 0x43 and node 0x60.
 */

/* Node `id` of the table. */

void selection_screen_close_page(void)
{
    void *record;
    int index;

    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_CLOSE_PAGE_TABLE_ENTRY(0x68))) + 8;
    panel_record_start_two_axis(record, 6, 4, -348.0f, 194.0f);
    panel_record_set_animation_state(record, 0x0A, 1);

    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_CLOSE_PAGE_TABLE_ENTRY(0x69))) + 8;
    panel_record_start_two_axis(record, 6, 4, -348.0f, 258.0f);
    panel_record_set_animation_state(record, 0x0A, 2);

    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_CLOSE_PAGE_TABLE_ENTRY(0x5D))) + 8;
    panel_record_start_two_axis(record, 6, 4, 668.0f, 61.0f);
    panel_record_set_animation_state(record, 0x0F, 0);

    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_CLOSE_PAGE_TABLE_ENTRY(0x5E))) + 8;
    panel_record_start_two_axis(record, 6, -1, 668.0f, 143.0f);
    panel_record_set_animation_state(record, 0x0F, 0);

    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_CLOSE_PAGE_TABLE_ENTRY(0x41))) + 8;
    panel_record_start_two_axis(record, 6, -1, 668.0f, 204.0f);
    panel_record_set_animation_state(record, 0x0F, 1);

    index = (*(SelectionScreenOpenEmptyPageConfig *)&menu_page_records).index_3C4 + 0x43;
    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_CLOSE_PAGE_TABLE_ENTRY(index))) + 8;
    panel_record_start_two_axis(record, 6, -1, 668.0f, 204.0f);
    panel_record_set_animation_state(record, 0x0F, 1);

    record = ((u8 *)TASK_SLOT0(SELECTION_SCREEN_CLOSE_PAGE_TABLE_ENTRY(0x60))) + 8;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state(record, 0x0F, 0);
}

/* --- 0x801766C4: set up six menu animation records --- */

#define NODE(id) ((SkiesTask *)MENU_NODE(id))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so a node is the
 * guest address at retail +0x10 + 4 * id, read through HOST(); the decomp's struct view
 * put the nodes at 8 host bytes each.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Configures three fixed nodes, the node at the configuration index (+0x3C4) plus 0x43
 * and two more fixed nodes; each record is the node's payload +8 and gets one
 * panel_record_start_two_axis / panel_record_set_animation_state pair.
 */

void selection_screen_setup_animation_records(void)
{
    void *record;
    int index;

    record = ((u8 *)TASK_SLOT0(NODE(0x5D))) + 8;
    panel_record_start_two_axis(record, 6, 4, 328.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = ((u8 *)TASK_SLOT0(NODE(0x5E))) + 8;
    panel_record_start_two_axis(record, 6, -1, 328.0f, 143.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = ((u8 *)TASK_SLOT0(NODE(0x41))) + 8;
    panel_record_start_two_axis(record, 6, 4, 328.0f, 204.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    index = (*(SelectionScreenOpenEmptyPageConfig *)&menu_page_records).index_3C4 + 0x43;
    record = ((u8 *)TASK_SLOT0(NODE(index))) + 8;
    panel_record_start_two_axis(record, 6, -1, 328.0f, 204.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    record = ((u8 *)TASK_SLOT0(NODE(0x60))) + 8;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = ((u8 *)TASK_SLOT0(NODE(0x69))) + 8;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 258.0f);
    panel_record_set_animation_state(record, 0xA, 1);
}

/* --- 0x80176868: set up eight menu payload records --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so a node is the
 * guest address at retail +0x10 + 4 * id, read through HOST() (the struct view put the
 * nodes at host +0x20, 8 bytes each), and a node is a host task (task.h), whose payload
 * is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Resolves five fixed nodes, the node at the configuration index (+0x3C4) plus 0x43 and
 * two more fixed nodes, and applies each retail float pair to the payload record (+8)
 * through panel_record_set_target and panel_record_set_position.
 */

void selection_screen_setup_payload_records(void)
{
    u8 *node;
    MenuPayload *payload;
    PanelRecord *record;
    u32 index;

    node = (u8 *)MENU_AT(0x1B4);
    payload = MENU_PAYLOAD(node);
    record = &payload->panel;
    panel_record_set_target(record, -348.0f, 258.0f);
    panel_record_set_position(record, -348.0f, 258.0f);

    node = (u8 *)MENU_AT(0x18C);
    payload = MENU_PAYLOAD(node);
    record = &payload->panel;
    panel_record_set_target(record, -348.0f, 258.0f);
    panel_record_set_position(record, -348.0f, 258.0f);

    node = (u8 *)MENU_AT(0x184);
    payload = MENU_PAYLOAD(node);
    record = &payload->panel;
    panel_record_set_target(record, 668.0f, 61.0f);
    panel_record_set_position(record, 668.0f, 61.0f);

    node = (u8 *)MENU_AT(0x188);
    payload = MENU_PAYLOAD(node);
    record = &payload->panel;
    panel_record_set_target(record, 668.0f, 143.0f);
    panel_record_set_position(record, 668.0f, 143.0f);

    node = (u8 *)MENU_AT(0x114);
    payload = MENU_PAYLOAD(node);
    record = &payload->panel;
    panel_record_set_target(record, 668.0f, 204.0f);
    panel_record_set_position(record, 668.0f, 204.0f);

    index = *(u32 *)(menu_page_records + 0x3C4) + 0x43;
    node = (u8 *)MENU_NODE(index);
    payload = MENU_PAYLOAD(node);
    record = &payload->panel;
    panel_record_set_target(record, 668.0f, 204.0f);
    panel_record_set_position(record, 668.0f, 204.0f);

    node = (u8 *)MENU_AT(0x19C);
    payload = MENU_PAYLOAD(node);
    record = &payload->panel;
    panel_record_set_target(record, 328.0f, 204.0f);
    panel_record_set_position(record, 328.0f, 204.0f);

    node = (u8 *)MENU_AT(0x190);
    payload = MENU_PAYLOAD(node);
    record = &payload->panel;
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}

/* --- 0x80176A44: mark the transition's menu nodes ready --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is
 * the guest address in word id + 4, read through HOST() (the pointer-array view read
 * 8-byte words); nodes and the menu root field_menu_root are host tasks (task.h), whose
 * slot 0 (the node's payload, the root's holder) is host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Calls field_menu_release_node_boxes_and_modes, sets the payload mode word of the nodes in table words 4 + the
 * configuration's +0x7C, 0x23 + its +0x16C and 0x47 + its +0x3C4 and in the fixed words
 * 0x45, 0x61..0x64, 0x6C and 0x6D to 1, clears word 0x67's, and sets the root state's
 * +0x6C to 1.
 */

static inline u32 *SelectionScreenMarkNodesReadyPayloadAt(GuestPtr node)
{
    return (u32 *)MENU_PAYLOAD_BYTES(HOST(node));
}

void selection_screen_mark_nodes_ready(void)
{
    MenuPageRecord *state = MENU_PAGE();
    GuestPtr *table;
    u32 table_index;

    field_menu_release_node_boxes_and_modes();

    table = &MENU_WORD(4);
    SelectionScreenMarkNodesReadyPayloadAt(table[*(u32 *)(menu_page_records + 0x7C)])[0] = 1;
    SelectionScreenMarkNodesReadyPayloadAt(MENU_WORD(*(u32 *)(menu_page_records + 0x16C) + 0x23))[0] = 1;
    SelectionScreenMarkNodesReadyPayloadAt(MENU_WORD(0x6C))[0] = 1;
    SelectionScreenMarkNodesReadyPayloadAt(MENU_WORD(0x6D))[0] = 1;
    SelectionScreenMarkNodesReadyPayloadAt(MENU_WORD(0x63))[0] = 1;
    SelectionScreenMarkNodesReadyPayloadAt(MENU_WORD(0x61))[0] = 1;
    SelectionScreenMarkNodesReadyPayloadAt(MENU_WORD(0x62))[0] = 1;
    SelectionScreenMarkNodesReadyPayloadAt(MENU_WORD(0x45))[0] = 1;
    table_index = *(u32 *)(menu_page_records + 0x3C4);
    table_index += 0x43;
    SelectionScreenMarkNodesReadyPayloadAt(table[table_index])[0] = 1;
    SelectionScreenMarkNodesReadyPayloadAt(MENU_WORD(0x64))[0] = 1;
    SelectionScreenMarkNodesReadyPayloadAt(MENU_WORD(0x67))[0] = 0;
    state->mode = 1;
}

/* --- 0x80176B3C: set up the six-entry selection display --- */

#define SELECTION_SCREEN_SETUP_SIX_ENTRY_DISPLAY_TABLE_NODE(table, k) ((SkiesTask *)HOST((table)[k]))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id`
 * is the guest address in word id + 4, read through HOST() (the pointer-array view read
 * 8-byte words); the menu root field_menu_root is a host task (task.h), whose holder is
 * slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Resets payload +0x74 of nodes 0x42..0x47, clears state +0x04, raises the payload of
 * node +0x3C4 + 0x43 twice, takes moon_stones_owned_mask_byte's six-bit result into state +0x1C, stores
 * the leading member's record byte +0x0F and the query result, publishes the state
 * flags through menu_record_set_five_flags, clears equipment_changes_shown and runs field_menu_set_help_text.
 */

/* Node k of the table from word 4 on. */

static inline SelectionScreenSetupSixEntryDisplayPayload *SelectionScreenSetupSixEntryDisplayPayloadAt(SkiesTask *node)
{
    return ((SelectionScreenSetupSixEntryDisplayPayload *)TASK_SLOT0(node));
}

void selection_screen_setup_six_entry_display(void)
{
    u8 *config;
    MenuPageRecord *state;
    GuestPtr *table;
    u32 index;
    u32 bit;
    u32 mask;
    u32 flags;
    SkiesTask *node;
    SelectionScreenSetupSixEntryDisplayPayload *payload;
    SelectionScreenSetupSixEntryDisplayEntry entry;

    config = menu_page_records;
    state = MENU_PAGE();
    table = &MENU_WORD(4);

    payload = SelectionScreenSetupSixEntryDisplayPayloadAt(SELECTION_SCREEN_SETUP_SIX_ENTRY_DISPLAY_TABLE_NODE(table, 0x42));
    payload->field_74 = -4000.0f;
    payload = SelectionScreenSetupSixEntryDisplayPayloadAt(SELECTION_SCREEN_SETUP_SIX_ENTRY_DISPLAY_TABLE_NODE(table, 0x43));
    payload->field_74 = -4000.0f;
    payload = SelectionScreenSetupSixEntryDisplayPayloadAt(SELECTION_SCREEN_SETUP_SIX_ENTRY_DISPLAY_TABLE_NODE(table, 0x44));
    payload->field_74 = -4000.0f;
    payload = SelectionScreenSetupSixEntryDisplayPayloadAt(SELECTION_SCREEN_SETUP_SIX_ENTRY_DISPLAY_TABLE_NODE(table, 0x45));
    payload->field_74 = -4000.0f;
    payload = SelectionScreenSetupSixEntryDisplayPayloadAt(SELECTION_SCREEN_SETUP_SIX_ENTRY_DISPLAY_TABLE_NODE(table, 0x46));
    payload->field_74 = -4000.0f;
    payload = SelectionScreenSetupSixEntryDisplayPayloadAt(SELECTION_SCREEN_SETUP_SIX_ENTRY_DISPLAY_TABLE_NODE(table, 0x47));
    payload->field_74 = -4000.0f;

    *(u32 *)((u8 *)state + 0x04) = 0;

    index = *(u32 *)(config + 0x3C4) + 0x43;
    node = SELECTION_SCREEN_SETUP_SIX_ENTRY_DISPLAY_TABLE_NODE(table, index);
    payload = SelectionScreenSetupSixEntryDisplayPayloadAt(node);
    payload->field_74 += 150.0f;
    node = SELECTION_SCREEN_SETUP_SIX_ENTRY_DISPLAY_TABLE_NODE(table, index);
    payload = SelectionScreenSetupSixEntryDisplayPayloadAt(node);
    payload->field_74 += 150.0f;

    state->lists[1].enabled = moon_stones_owned_mask_byte(payload);
    mask = 1;
    flags = state->lists[1].enabled;

    for (bit = 0; bit < 6; bit++) {
        switch ((int)((flags & (mask << bit)) != 0)) {
        case 1:
            goto flags_done;
        default:
            break;
        }
    }

flags_done:
    state->lists[1].selected =
        ((SelectionScreenSetupSixEntryDisplayRecord *)
             (((u8 *)&game_progress) +
              ((s8)((u8 *)&game_progress)[*(u32 *)(config + 0x7C) + 0x328] *
               0x5C)))
            ->field_0F;
    state->lists[4].selected = 0;

    inventory_query_run(&entry,
                (s8)((u8 *)&game_progress)[*(u32 *)(config + 0x7C) + 0x328],
                *(u32 *)(config + 0x3C4) + 1,
                state->lists[4].selected,
                3);

    state->lists[4].enabled = entry.field_0A;
    ((void (*)(u32 *, s8, s8, s8, s8, s8))menu_record_set_five_flags)((u32 *)state, 1, 0, 0, 0, 1);
    (*(u32 *)&equipment_changes_shown) = 0;
    field_menu_set_help_text(0);
}
