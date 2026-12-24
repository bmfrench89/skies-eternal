/*
 * selection_editor: the selection screen with the two-mode editor.
 */

#include "menu_payload.h"
#include "menu_page.h"
#include "game_progress.h"
#include "field_menu_sprites2.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef signed char s8;
typedef float f32;

typedef struct SelectionEditorRunTwoModeQueryEntry {
    int field_00;
    int field_04;
    u8 field_08;
    u8 field_09;
    u8 unknown_0A[2];
    GuestPtr field_0C; /* the help text */
    s8 field_10;
    u8 unknown_11[3];
} SelectionEditorRunTwoModeQueryEntry;

typedef struct SelectionEditorRunTwoModePayload {
    u32 field_00;
    u8 unknown_04[0x70];
    float field_74;
} SelectionEditorRunTwoModePayload;

typedef struct SelectionEditorRunTwoModeConfig {
    u8 unknown_00[0x7C];
    int offset_7C;
} SelectionEditorRunTwoModeConfig;

typedef struct SelectionEditorRunTwoModeSelectorTable {
    u8 unknown_00[0x328];
    s8 entries[1];
} SelectionEditorRunTwoModeSelectorTable;

typedef struct SelectionEditorRunTwoModeRecordHolder {
    MenuPageRecord *record_00;
} SelectionEditorRunTwoModeRecordHolder;

typedef struct SelectionEditorMarkNodesReadyConfig {
    u8 pad_00[0x7C];
    u32 index_7C;
    u8 pad_80[0xEC];
    u32 index_16C;
} SelectionEditorMarkNodesReadyConfig;

typedef struct SelectionEditorSetupOptionStateQuery {
    int field_00;
    int result_04;
    u8 field_08;
    u8 field_09;
    s8 result_0A;
    u8 field_0B;
    u8 mode0_output[0x80];
} SelectionEditorSetupOptionStateQuery;

typedef struct SelectionEditorSetupOptionStateRecord {
    u8 pad_00[0x74];
    float field_74;
} SelectionEditorSetupOptionStateRecord;

typedef struct SelectionEditorSetupOptionStateConfig {
    u8 pad_00[0x7C];
    u32 index_7C;
} SelectionEditorSetupOptionStateConfig;

_Static_assert(sizeof(SelectionEditorRunTwoModeQueryEntry) == 0x14, "the query entries keep their retail 0x14-byte stride");

extern u8 menu_page_records[];
extern FieldMenuSprites2 *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_sprite_group_queue(const void *source, int value, f32 first, f32 second, f32 third);
extern void field_menu_resolve_resource_slot(int slot);
extern void inventory_sort_with_toggle(int category, int flip_order);
extern void inventory_sort_flip_order(int category);
extern s8 field_menu_count_set_bits(u32 value);
extern void field_menu_set_help_text(void *value);
extern int field_menu_refresh_query(SelectionEditorRunTwoModeQueryEntry *entry);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int index);
extern void menu_record_set_five_flags(u32 *flags, s8 first_wide, s8 second_wide, s8 third_wide, s8 fourth_wide, s8 fifth_wide);
extern int inventory_query_page_count(s8 selector, s8 selected, int mode, s8 page_wide);
extern int inventory_query_row_count(s8 member_wide, s8 selected, int mode, s8 page_wide);
extern void inventory_query_run(SelectionEditorRunTwoModeQueryEntry *entry, s8 selector, int value, int flags, int mode);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *manager, int slot);
extern void panel_record_set_animation_state(PanelRecord *record, int state, int delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern void panel_record_reset_to_upper(PanelRecord *record);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, u32 index);

int selection_editor_run_phases(void);
void selection_editor_place_markers(void);
int selection_editor_run_two_mode(void);
void inventory_sort_apply_choice(void);
void selection_editor_setup_closing_records(void);
void selection_editor_animate_opening_records(void);
void selection_editor_reset_menu_records(void);
void selection_editor_set_option_records(void);
void selection_editor_mark_nodes_ready(void);
void selection_editor_setup_option_state(void);

/* --- 0x80176D70: run the selection screen's phase machine --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id`
 * is the guest address in word id + 4, read through HOST() (the pointer-array view read
 * 8-byte words), and the phase words +0x300/+0x30C/+0x310 are read in place; a node is a
 * host task (task.h), whose payload is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Dispatches phases 0, 1, 2, 3, 12, 18, 19 and 24 of table word +0x310: sets up the
 * sibling screens, animates the two configuration-selected records (+0x7C and +0x16C),
 * polls field_menu_any_node_box_busy and manager slots 1/2, maps selection_editor_run_two_mode's result to phases 24 and 12,
 * and publishes modes 6 and 3 through field_menu_select_screen_record. Returns 0.
 */

static inline u8 *SelectionEditorRunPhasesEntry(u32 index, u32 offset)
{
    return (u8 *)HOST(MENU_WORD(index + offset));
}

int selection_editor_run_phases(void)
{
    u8 *record = MENU_PAGE_BYTES();
    u8 *global = MENU_BYTES;

    switch (*(u32 *)((u8 *)global + 0x310)) {
    case 0:
        selection_editor_setup_option_state();
        selection_editor_mark_nodes_ready();
        selection_editor_set_option_records();
        selection_editor_animate_opening_records();
        *(u32 *)((u8 *)global + 0x310) = 2;
        break;

    case 1:
    {
        u8 *payload;
        u8 *ui_record;
        u32 index;

        selection_editor_mark_nodes_ready();
        MENU_PAYLOAD(MENU_AT(0x194))->shown = 1;
        selection_editor_reset_menu_records();

        index = *(u32 *)(menu_page_records + 0x7C);
        ui_record = (u8 *)HOST(MENU_WORD(index + 4));
        payload = MENU_PAYLOAD_BYTES(ui_record);
        ui_record = payload + 8;
        panel_record_start_two_axis(ui_record, 6, 4, -8.0f, 61.0f);
        panel_record_set_animation_state(ui_record, 0xF, 0);

        index = *(u32 *)(menu_page_records + 0x16C);
        ui_record = (u8 *)HOST(MENU_WORD(index + 0x23));
        payload = MENU_PAYLOAD_BYTES(ui_record);
        ui_record = payload + 8;
        panel_record_start_two_axis(ui_record, 6, 4, -8.0f, 125.0f);
        panel_record_set_animation_state(ui_record, 0xF, 1);

        *(u32 *)(record + 0x6C) = 1;
        ((void (*)(void *, int, int, int, int, int))menu_record_set_five_flags)(record, 1, 0, 0, 0, 1);
        *(u32 *)((u8 *)global + 0x310) = 2;
        break;
    }

    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)((u8 *)global + 0x310) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)((u8 *)global + 0x310) = 3;
        }
        break;

    case 3:
    {
        int result = selection_editor_run_two_mode();

        selection_editor_place_markers();
        switch (result) {
        case -1:
            *(u32 *)((u8 *)global + 0x310) = 0x18;
            break;
        case 1:
            *(u32 *)((u8 *)global + 0x310) = 0x0C;
            break;
        }
        break;
    }

    case 12:
    {
        u32 index;
        void *second_record;

        index = *(u32 *)(menu_page_records + 0x7C);
        record = SelectionEditorRunPhasesEntry(index, 4);
        record = MENU_PAYLOAD_BYTES(record) + 8;
        panel_record_start_two_axis(record, 6, 5, -348.0f, 61.0f);
        panel_record_set_animation_state(record, 0xF, 0);

        index = *(u32 *)(menu_page_records + 0x16C);
        second_record = SelectionEditorRunPhasesEntry(index, 0x23);
        second_record = (void *)(MENU_PAYLOAD_BYTES(second_record) + 8);
        panel_record_start_two_axis(second_record, 6, 5, -348.0f, 125.0f);
        panel_record_set_animation_state(second_record, 0xF, 1);

        *(u32 *)((u8 *)global + 0x310) = 0x12;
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
        selection_editor_setup_closing_records();
        *(u32 *)((u8 *)global + 0x310) = 0x13;
        break;

    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x300) = 0;
            field_menu_screen = 3;
            field_menu_select_screen_record(3);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x300) = 0;
            field_menu_screen = 3;
            field_menu_select_screen_record(3);
        }
        break;
    }

    return 0;
}

/* --- 0x80177134: place the selection markers beside the selected entry --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so node 0x33 is the guest address at retail +0xDC, read through
 * HOST(), and the alpha words +0x354/+0x358 are read in place; the node and the menu
 * root field_menu_root are host tasks (task.h), whose slot 0 (payload, holder) is host
 * +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * In state mode 0, when field_menu_count_set_bits reports more than one flag bit, queues markers 0x44
 * and 0x43 at the record's x (payload +8 +0x24) plus 0x30 per selected index; in mode 1,
 * when inventory_query_page_count reports more than one entry, queues markers 0x62 and 0x63 at the
 * record's position.
 */

/* Places markers 0x44/0x43 (mode 0) or 0x62/0x63 (mode 1) beside the selected
   entry. The entry data block starts 8 bytes into the payload, as in the
   equipment_page_draw_arrows/transition_screen_place_page_markers family. */
void selection_editor_place_markers(void)
{
    MenuPageRecord *state;
    u8 *global;
    PanelRecord *record;
    u8 *resource;
    u8 *table;
    f32 value;

    global = MENU_BYTES;
    record = &MENU_PAYLOAD(MENU_AT(0xDC))->panel;
    table = menu_page_records;
    state = MENU_PAGE();

    switch (state->mode) {
    case 0:
        if (field_menu_count_set_bits(state->lists[1].enabled) > 1) {
            value = 5.0f + record->top_right_x +
                    (f32)(state->lists[1].selected * 0x30);
            resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x44);
            *(f32 *)(resource + 0x14) = value;
            *(f32 *)(resource + 0x18) = 179.0f;
            field_sprite_group_queue(resource, 0, -3100.0f, 1.0f,
                        *(f32 *)(global + 0x354));

            value = 47.0f + record->top_right_x +
                    (f32)(state->lists[1].selected * 0x30);
            resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x43);
            *(f32 *)(resource + 0x14) = value;
            *(f32 *)(resource + 0x18) = 179.0f;
            field_sprite_group_queue(resource, 0, -3100.0f, 1.0f,
                        *(f32 *)(global + 0x354));
        }
        break;

    case 1:
        if (inventory_query_page_count(((u8 *)&game_progress)[*(int *)(table + 0x7C) + 0x328],
                        state->lists[1].selected, 0, state->lists[4].selected) > 1) {
            resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x62);
            *(f32 *)(resource + 0x14) = 24.0f + record->top_right_x;
            *(f32 *)(resource + 0x18) = 156.0f + record->top_right_y;
            field_sprite_group_queue(resource, 0, -3100.0f, 1.0f,
                        *(f32 *)(global + 0x358));

            resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x63);
            *(f32 *)(resource + 0x14) = 272.0f + record->top_right_x;
            *(f32 *)(resource + 0x18) = 156.0f + record->top_right_y;
            field_sprite_group_queue(resource, 0, -3100.0f, 1.0f,
                        *(f32 *)(global + 0x358));
        }
        break;
    }
}

/* --- 0x80177348: run the two-mode selection editor --- */

#define SELECTION_EDITOR_RUN_TWO_MODE_TABLE_WORD(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is
 * the guest address in word id + 4, read through HOST() (the pointer-array view read
 * 8-byte words); the menu root field_menu_root is a host task (task.h), whose holder is
 * slot 0 at host +0x28, not raw +0x24. The seven-entry query keeps its retail 0x14-byte
 * stride (inventory_query_run fills six 0x14-byte rows after the header), so the help word an
 * entry's +0x0C overlays (a row's +0x10) is the text's guest address, passed to
 * field_menu_set_help_text through HOST(); the decomp's `void *` made the entries 0x20 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Takes the limits of record +0x04 and +0x44 from inventory_query_row_count/inventory_query_page_count for the
 * leading member's selector. Mode 1 rebuilds the seven-entry query, publishes the
 * selected entry's help word, marks node 0x61 and moves +0x04 (inputs 5/4, leaving the
 * mode at either end) or +0x44 (inputs 7/6), confirms (input 2, returning 1 when
 * field_menu_refresh_query accepts) or cancels (input 1). Mode 0 moves +0x14 through menu_mask_next_enabled,
 * shifting payload +0x74 of nodes 0x34 + old/new by two steps each, and enters mode 1
 * (inputs 2/4/5) or returns -1 (input 1).
 */

/* Table word k (node k - 4). */

int selection_editor_run_two_mode(void)
{
    const s8 *selectors;
    const u8 *config;
    int selector;
    MenuPageRecord *record;
    int field_04_limit;
    int field_44_limit;
    SelectionEditorRunTwoModeQueryEntry entries[7];

    config = menu_page_records;
    record = MENU_PAGE();
    selectors = (*(SelectionEditorRunTwoModeSelectorTable *)&game_progress).entries;
    selector = selectors[*(int *)(config + 0x7C)];
    field_04_limit = inventory_query_row_count(
        selector, (s8)record->lists[1].selected, 0,
        (s8)record->lists[4].selected);
    field_44_limit = inventory_query_page_count(
        selector, (s8)record->lists[1].selected, 0,
        (s8)record->lists[4].selected);

    if (menu_input_fires(menu_pad_index, 9) != 0) {
        inventory_sort_apply_choice();
        field_menu_resolve_resource_slot(0);
    }

    switch (record->mode) {
    case 1:
        inventory_query_run(entries, (s8)selectors[*(int *)(config + 0x7C)],
                    record->lists[1].selected,
                    record->lists[4].selected, 0);
        field_menu_set_help_text(HOST(entries[record->lists[0].selected + 1].field_0C));
        ((SelectionEditorRunTwoModePayload *)TASK_SLOT0(SELECTION_EDITOR_RUN_TWO_MODE_TABLE_WORD(0x65)))->field_00 = 1;
        menu_record_set_five_flags((u32 *)record, 1, 0, 0, 0, 1);

        if (menu_input_fires(menu_pad_index, 5) != 0) {
            record->lists[0].previous = record->lists[0].selected;
            record->lists[0].selected += 1;
            if (record->lists[0].selected < field_04_limit) {
                goto compare_field_04;
            }
            ((SelectionEditorRunTwoModePayload *)TASK_SLOT0(SELECTION_EDITOR_RUN_TWO_MODE_TABLE_WORD(0x65)))->field_00 = 0;
            record->lists[0].selected = 0;
            field_menu_resolve_resource_slot(0);
            record->mode = 0;
            return 0;
        }

        if (menu_input_fires(menu_pad_index, 4) != 0) {
            record->lists[0].previous = record->lists[0].selected;
            record->lists[0].selected -= 1;
            if (record->lists[0].selected >= 0) {
                goto compare_field_04;
            }
            ((SelectionEditorRunTwoModePayload *)TASK_SLOT0(SELECTION_EDITOR_RUN_TWO_MODE_TABLE_WORD(0x65)))->field_00 = 0;
            record->lists[0].selected = field_04_limit - 1;
            field_menu_resolve_resource_slot(0);
            record->mode = 0;
            return 0;
        }

        if (menu_input_fires(menu_pad_index, 7) != 0) {
            record->lists[4].previous = record->lists[4].selected;
            record->lists[4].selected += 1;
            if (record->lists[4].selected >= field_44_limit) {
                record->lists[4].selected = 0;
            }
            goto compare_field_44;
        }

        if (menu_input_fires(menu_pad_index, 6) != 0) {
            record->lists[4].previous = record->lists[4].selected;
            record->lists[4].selected -= 1;
            if (record->lists[4].selected < 0) {
                record->lists[4].selected = field_44_limit - 1;
            }
            goto compare_field_44;
        }

        if (menu_input_fires(menu_pad_index, 2) != 0) {
            if (field_menu_refresh_query(entries) == 1) {
                field_menu_resolve_resource_slot(4);
                return 1;
            }
            field_menu_resolve_resource_slot(3);
            goto return_zero;
        }

        if (menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_resolve_resource_slot(5);
            record->mode = 0;
            return 0;
        }
        goto return_zero;

    case 0:
        field_menu_set_help_text(0);
        ((SelectionEditorRunTwoModePayload *)TASK_SLOT0(SELECTION_EDITOR_RUN_TWO_MODE_TABLE_WORD(0x65)))->field_00 = 0;
        record->mode = 0;
        menu_record_set_five_flags((u32 *)record, 0, 1, 0, 0, 0);

        if (menu_input_fires(menu_pad_index, 7) != 0) {
            record->lists[1].previous = record->lists[1].selected;
            record->lists[1].selected = menu_mask_next_enabled(record->lists[1].enabled, 1,
                                           record->lists[1].selected, 0, 7);
            goto compare_field_14;
        }

        if (menu_input_fires(menu_pad_index, 6) != 0) {
            record->lists[1].previous = record->lists[1].selected;
            record->lists[1].selected = menu_mask_next_enabled(record->lists[1].enabled, -1,
                                           record->lists[1].selected, 0, 7);
            goto compare_field_14;
        }

        if (menu_input_fires(menu_pad_index, 2) != 0) {
            field_menu_resolve_resource_slot(2);
            record->mode = 1;
            return 0;
        }

        if (menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_resolve_resource_slot(5);
            return -1;
        }

        if (menu_input_fires(menu_pad_index, 4) != 0) {
            field_menu_resolve_resource_slot(0);
            record->mode = 1;
            record->lists[0].selected = inventory_query_row_count(
                                   (s8)selectors[*(int *)(config + 0x7C)],
                                   (s8)record->lists[1].selected, 0,
                                   (s8)record->lists[4].selected) - 1;
            return 0;
        }

        if (menu_input_fires(menu_pad_index, 5) != 0) {
            field_menu_resolve_resource_slot(0);
            record->mode = 1;
            record->lists[0].selected = 0;
            return 0;
        }
        goto return_zero;

    default:
        goto compare_field_04;
    }

    goto return_zero;

compare_field_04:
    if (record->lists[0].previous != record->lists[0].selected) {
        field_menu_resolve_resource_slot(0);
    }
    goto return_zero;

compare_field_44:
    if (record->lists[4].previous != record->lists[4].selected) {
        field_menu_resolve_resource_slot(0);
        record->lists[0].selected = 0;
        record->lists[0].previous = 0;
    }
    goto return_zero;

compare_field_14:
    if (record->lists[1].previous != record->lists[1].selected) {
        GuestPtr *table;
        int index;

        field_menu_resolve_resource_slot(0);
        record->lists[0].selected = 0;
        record->lists[0].previous = 0;
        record->lists[4].selected = 0;
        record->lists[4].previous = 0;

        table = &MENU_WORD(4);

        index = record->lists[1].previous + 0x34;
        ((SelectionEditorRunTwoModePayload *)TASK_SLOT0((SkiesTask *)HOST(table[index])))->field_74 -= 150.0f;
        ((SelectionEditorRunTwoModePayload *)TASK_SLOT0((SkiesTask *)HOST(table[index])))->field_74 -= 150.0f;
        index = record->lists[1].selected + 0x34;
        ((SelectionEditorRunTwoModePayload *)TASK_SLOT0((SkiesTask *)HOST(table[index])))->field_74 += 150.0f;
        ((SelectionEditorRunTwoModePayload *)TASK_SLOT0((SkiesTask *)HOST(table[index])))->field_74 += 150.0f;
    }
    goto return_zero;

return_zero:
    return 0;
}

/* --- 0x801778AC: apply the sort chosen on the inventory screen --- */

/*
 * inventory_sort_apply_choice: apply the sort chosen on the inventory screen.
 *
 * Game: by the sort menu's selection: 0 to 3 and 5 flip the order of sort 3, 0, 1, 2 or 4, and 4
 *   applies sorts 5, 6 and 7 in turn.
 * In: none. Reads the active screen record's state (+0x14).
 * Out: none.
 * Side effects: calls inventory_sort_flip_order or inventory_sort_with_toggle.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void inventory_sort_apply_choice(void)
{
    int state;

    state = MENU_PAGE()->lists[1].selected;
    switch (state) {
    case 0:
        inventory_sort_flip_order(3);
        break;
    case 1:
        inventory_sort_flip_order(0);
        break;
    case 2:
        inventory_sort_flip_order(1);
        break;
    case 3:
        inventory_sort_flip_order(2);
        break;
    case 4:
        inventory_sort_with_toggle(5, 1);
        inventory_sort_with_toggle(6, 0);
        inventory_sort_with_toggle(7, 0);
        break;
    case 5:
        inventory_sort_flip_order(4);
        break;
    }
}

/* --- 0x8017796C: set up the selection screen's closing animation records --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so word k is a node's guest address, read through HOST() (the
 * pointer-array view read 8-byte words); nodes and the menu root field_menu_root are host
 * tasks (task.h), whose slot 0 (payload, holder) is host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Animates the record (payload +8) of the node in word +0x16C + 0x23 of the
 * configuration, of word 0x37, of words 0x38..0x3D whose bit is set in state +0x1C, and
 * of word 0x64, each through panel_record_start_two_axis and panel_record_set_animation_state.
 */

void selection_editor_setup_closing_records(void)
{
    PanelRecord *record;
    MenuPageRecord *state;
    int index;
    PanelRecord *first_record;

    state = MENU_PAGE();

    first_record = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x16C) + 0x23)))->panel;
    panel_record_start_two_axis(first_record, 6, 5, -348.0f, 125.0f);
    panel_record_set_animation_state(first_record, 0xF, 0);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x37)))->panel;
    panel_record_start_two_axis(record, 6, -1, 668.0f, 204.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    for (index = 0; index < 6; index++) {
        if (state->lists[1].enabled & (1u << index)) {
            record = &MENU_PAYLOAD(HOST(MENU_WORD(0x38 + index)))->panel;
            panel_record_start_two_axis(record, 6, -1, 668.0f, 204.0f);
            panel_record_set_animation_state(record, 0xF, 0);
        }
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x80177AC8: animate the selection screen's opening records --- */

#define SELECTION_EDITOR_ANIMATE_OPENING_RECORDS_TABLE_WORD(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * word k is a node's guest address, read through HOST() (the pointer-array view read
 * 8-byte words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Animates the record (payload +8) of the node in word 0x37, of words 0x38..0x3D whose
 * bit is set in state +0x1C, and of word 0x64, each through panel_record_start_two_axis and panel_record_set_animation_state.
 */

/* Table word k (node k - 4). */

void selection_editor_animate_opening_records(void)
{
    int i;
    MenuPageRecord *state;
    void *record;

    state = MENU_PAGE();

    record = ((u8 *)TASK_SLOT0(SELECTION_EDITOR_ANIMATE_OPENING_RECORDS_TABLE_WORD(0x37))) + 8;
    panel_record_start_two_axis(record, 6, 4, 328.0f, 204.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    for (i = 0; i < 6; i++) {
        if ((state->lists[1].enabled & (1u << i)) != 0) {
            record = ((u8 *)TASK_SLOT0(SELECTION_EDITOR_ANIMATE_OPENING_RECORDS_TABLE_WORD(0x38 + i))) + 8;
            panel_record_start_two_axis(record, 6, -1, 328.0f, 204.0f);
            panel_record_set_animation_state(record, 0xF, 0);
        }
    }

    record = ((u8 *)TASK_SLOT0(SELECTION_EDITOR_ANIMATE_OPENING_RECORDS_TABLE_WORD(0x64))) + 8;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x80177BD4: reset two configuration-selected menu records --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words);
 * a node is a host task (task.h), whose payload is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Resets the record (payload +8) of the nodes in table words +0x7C + 4 and +0x16C + 0x23
 * of the configuration (panel_record_reset_to_upper) and applies its float pair through panel_record_set_target and
 * panel_record_set_position.
 */

void selection_editor_reset_menu_records(void)
{
    u8 *node;
    PanelRecord *record;
    u32 index;

    index = *(u32 *)(menu_page_records + 0x7C);
    node = (u8 *)HOST(MENU_WORD(index + 4));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_reset_to_upper(record);
    panel_record_set_target(record, -348.0f, 61.0f);
    panel_record_set_position(record, -348.0f, 61.0f);

    index = *(u32 *)(menu_page_records + 0x16C);
    node = (u8 *)HOST(MENU_WORD(index + 0x23));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_reset_to_upper(record);
    panel_record_set_target(record, -348.0f, 125.0f);
    panel_record_set_position(record, -348.0f, 125.0f);
}

/* --- 0x80177C98: set the selection screen's option and closing records --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words);
 * a node is a host task (task.h), whose payload is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Applies the common float pair to the records (payload +8) of table words 0x37..0x3D
 * through panel_record_set_target and panel_record_set_position, then the retail pairs to words 0x65 and 0x64.
 */

void selection_editor_set_option_records(void)
{
    int i;
    PanelRecord *record;

    for (i = 0; i < 7; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x37 + i)))->panel;
        panel_record_set_target(record, 668.0f, 204.0f);
        panel_record_set_position(record, 668.0f, 204.0f);
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x65)))->panel;
    panel_record_set_target(record, 328.0f, 204.0f);
    panel_record_set_position(record, 328.0f, 204.0f);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}

/* --- 0x80177D7C: mark the selection screen's nodes ready --- */

#define SELECTION_EDITOR_MARK_NODES_READY_TABLE_WORD(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Calls field_menu_release_node_boxes_and_modes, sets the payload mode word of the nodes in table words +0x7C + 4
 * and +0x16C + 0x23 of the configuration, 0x37, 0x38..0x3D for the bits set in state
 * +0x1C and 0x64 to 1, and clears word 0x65's.
 */

/* Table word k (node k - 4). */

void selection_editor_mark_nodes_ready(void)
{
    MenuPageRecord *state;
    int i;

    state = MENU_PAGE();
    field_menu_release_node_boxes_and_modes();

    *(u32 *)((u8 *)TASK_SLOT0(SELECTION_EDITOR_MARK_NODES_READY_TABLE_WORD((*(SelectionEditorMarkNodesReadyConfig *)&menu_page_records).index_7C + 4))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(SELECTION_EDITOR_MARK_NODES_READY_TABLE_WORD((*(SelectionEditorMarkNodesReadyConfig *)&menu_page_records).index_16C + 0x23))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(SELECTION_EDITOR_MARK_NODES_READY_TABLE_WORD(0x37))) = 1;

    for (i = 0; i < 6; i++) {
        if ((state->lists[1].enabled & (1u << i)) != 0) {
            *(u32 *)((u8 *)TASK_SLOT0(SELECTION_EDITOR_MARK_NODES_READY_TABLE_WORD(0x38 + i))) = 1;
        }
    }

    *(u32 *)((u8 *)TASK_SLOT0(SELECTION_EDITOR_MARK_NODES_READY_TABLE_WORD(0x64))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(SELECTION_EDITOR_MARK_NODES_READY_TABLE_WORD(0x65))) = 0;
}

/* --- 0x80177EFC: set up the option-selection state --- */

#define ENTRY(entries, k) ((SkiesTask *)HOST((entries)[k]))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id`
 * is the guest address at retail +0x10 + 4 * id, read through HOST(); the decomp's
 * struct view put the nodes at 8 host bytes each.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Clears state +0x14/+0x1C/+0x44, resets payload +0x74 of nodes 0x34..0x39, selects the
 * first column whose inventory_query_run query succeeds (raising its node's +0x74 twice), stores
 * the query result and the mask of available columns, clears mode +0x6C and publishes the
 * state flags.
 */

/* Node k of the table, from a pointer to its node words. */

void selection_editor_setup_option_state(void)
{
    GuestPtr *entries;
    int i;
    int selector;
    MenuPageRecord *state;
    SelectionEditorSetupOptionStateQuery query;
    int j;
    int index;
    u32 mask;

    state = MENU_PAGE();
    state->lists[1].selected = 0;
    state->lists[1].enabled = 0;
    state->lists[4].selected = 0;

    selector = ((s8 *)&game_progress)[(*(SelectionEditorSetupOptionStateConfig *)&menu_page_records).index_7C + 0x328];

    inventory_query_run(&query, selector, state->lists[1].selected,
                state->lists[4].selected, 0);

    entries = menu_screen_table.nodes_10;
    ((SelectionEditorSetupOptionStateRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x34))))->field_74 = -4000.0f;
    ((SelectionEditorSetupOptionStateRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x35))))->field_74 = -4000.0f;
    ((SelectionEditorSetupOptionStateRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x36))))->field_74 = -4000.0f;
    ((SelectionEditorSetupOptionStateRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x37))))->field_74 = -4000.0f;
    ((SelectionEditorSetupOptionStateRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x38))))->field_74 = -4000.0f;
    ((SelectionEditorSetupOptionStateRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x39))))->field_74 = -4000.0f;

    for (i = 0; i < 6; i++) {
        inventory_query_run(&query, selector, i, 0, 0);
        if (query.result_04 != -1) {
            state->lists[1].selected = i;
            state->lists[4].selected = 0;
            break;
        }
    }

    mask = 0;
    index = state->lists[1].selected + 0x34;
    ((SelectionEditorSetupOptionStateRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, index))))->field_74 += 150.0f;
    ((SelectionEditorSetupOptionStateRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, index))))->field_74 += 150.0f;
    state->lists[4].enabled = query.result_0A;

    for (j = 0; j < 6; j++) {
        inventory_query_run(&query, selector, j, 0, 0);
        if (query.result_04 != -1) {
            mask |= 1u << j;
        }
    }

    state->lists[1].enabled = mask;
    state->mode = 0;
    menu_record_set_five_flags(&state->lists[0].flags, 0, 1, 0, 0, 0);
    field_menu_set_help_text(0);
}
