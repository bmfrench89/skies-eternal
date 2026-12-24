/*
 * equipment_page: the equipment list and compare pages.
 */

#include "menu_payload.h"
#include "menu_page.h"
#include "field_menu_sprites2.h"

typedef signed char s8;

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;

typedef struct EquipmentPageStoreSelectionEntry {
    u8 pad_00[0x18];
    s16 field_18;
    u8 pad_1A[0x08];
    s16 field_22;
} EquipmentPageStoreSelectionEntry;

typedef struct EquipmentPageStoreSelectionConfig {
    u8 pad_000[0x52C];
    int index_52C;
    u8 pad_530[0x1C];
    int mode_54C;
} EquipmentPageStoreSelectionConfig;

typedef struct EquipmentPageCompareInputPayload {
    u32 enabled_00;
} EquipmentPageCompareInputPayload;

typedef struct EquipmentPageCompareInputConfig {
    u8 pad_000[0x52C];
    u32 member_52C;
    u8 pad_530[0x1C];
    u32 category_54C;
} EquipmentPageCompareInputConfig;

typedef struct EquipmentPageSetupComparePayload {
    u32 enabled_00;
    u8 pad_04[4];
    u8 record_08[1];
} EquipmentPageSetupComparePayload;

typedef struct EquipmentPageSetupCompareConfig {
    u8 pad_000[0x1E4];
    u32 slot_1E4;
    u8 pad_1E8[0x1C];
    u32 value_204;
    u8 pad_208[0x324];
    u32 member_52C;
    u8 pad_530[0x1C];
    u32 category_54C;
} EquipmentPageSetupCompareConfig;

typedef struct EquipmentPageResetSelectionQueryItem {
    u8 state_00;
    u8 field_01;
    u8 field_02;
    u8 field_03;
    u8 field_04;
    u8 field_05;
    u16 value_06;
    u8 field_08;
    u8 field_09;
    u8 field_0A;
    u8 field_0B;
    u32 value_0C;
    u32 value_10;
} EquipmentPageResetSelectionQueryItem;

typedef struct EquipmentPageResetSelectionQueryEntry {
    int field_00;
    int field_04;
    u8 field_08;
    s8 result_09;
    u8 field_0A;
    u8 field_0B;
    u32 field_0C;
    EquipmentPageResetSelectionQueryItem items[6];
} EquipmentPageResetSelectionQueryEntry;

extern u8 menu_page_records[];
extern FieldMenuSprites2 *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern u32 equipment_changes_shown;
extern void *menu_pad_index;

extern void command_list_entry_init(void *descriptor, s8 byte_02, s8 byte_01, s8 byte_00, s8 variant);
extern void field_menu_resolve_resource_slot(int slot);
extern int equipment_page_count_pages(void);
extern s16 equipment_page_selected_id(void);
extern void field_menu_recompute_ship_stats(void);
extern void equipment_page_compare_hook_stub(void);
extern void field_menu_set_help_text(void *value);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(u32 *flags, s8 first_wide, s8 second_wide, s8 third_wide, s8 fourth_wide, s8 fifth_wide);
extern int inventory_query_row_count(s8 selector, s8 value, int mode, s8 flags);
extern void inventory_query_run(void *entry, s8 selector, int value, int flags, int mode);
extern void panel_record_set_brightness(PanelRecord *record, f32 scale);
extern void panel_record_set_dimming(PanelRecord *record, u8 enabled);
extern void panel_record_set_position(PanelRecord *record, f32 x, f32 y);
extern void panel_record_set_target(PanelRecord *record, f32 x, f32 y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_set_animation_state(PanelRecord *record, int state, u16 delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern void sprite_group_draw_quads_state2_default(void *list, u32 state_flags, u32 mode, u32 flags, f32 depth, f32 auxiliary, f32 rgb, f32 alpha);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, u32 index);
extern u32 item_description_text(s16 value);

int equipment_page_run(void);
void equipment_page_store_selection(void);
void equipment_page_draw_arrows(void);
int equipment_page_compare_input(void);
void equipment_page_slide_in(void);
void equipment_page_slide_back(void);
void equipment_page_place_records(void);
void equipment_page_setup_compare(void);
void equipment_page_reset_selection(void);

/* --- 0x8017B6F4: run the equipment list page's state machine --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words
 * its byte view reads at retail +0x10 + 4 * id are guest addresses, read through MENU_AT();
 * its state words stay scalars at their retail offsets; a node's payload is its task's slot
 * 0, at host +0x28 (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES();
 * the kind's record at payload +0xBC (node 0x54's list state, handed to command_list_entry_init) is a
 * guest address, read through HOST(); the menu root field_menu_root is a SkiesTask whose slot
 * 0 (host +0x28) holds the page state's holder.
 * item_description_text returns the description text's guest address as a u32, as defined
 * (the decomp declared `void *`), passed to field_menu_set_help_text through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Rebuilds the state's available (+0x4C, from inventory_query_run's count) and selectable (+0x0C,
 * inventory_query_row_count) masks, then dispatches the state word +0x324: state 0 runs equipment_page_reset_selection,
 * equipment_page_setup_compare, equipment_page_place_records and equipment_page_slide_back, refreshes node 0x54's list (command_list_entry_init) and
 * the description (field_menu_set_help_text of item_description_text, or 0), then state 2; states 2, 18 and 19
 * follow the field_menu_any_node_box_busy/menu_input_fires confirm pattern; state 3 runs equipment_page_compare_input and
 * equipment_page_draw_arrows and maps -1 (clearing node 0x65's mode) to 24 and 1 to 12; 24 runs
 * equipment_page_slide_in; the exits select field_menu_select_screen_record(0x0C) (clearing +0x324) or field_menu_select_screen_record(0x0B)
 * (setting +0x320). Returns 0.
 */

int equipment_page_run(void)
{
    u8 query[0x88];
    MenuPageRecord *state;
    int i;
    int count;
    int result;
    s32 index;
    u8 *global;
    u8 *config;

    config = menu_page_records;
    state = MENU_PAGE();
    index = *(s32 *)(config + 0x52C);

    inventory_query_run(query, (s8)index, *(s32 *)(config + 0x54C) + 6,
                state->lists[4].selected, 4);

    state->lists[4].enabled = 0;
    for (i = 0; i < (s8)query[9]; i++) {
        state->lists[4].enabled |= 1 << i;
    }

    state->lists[0].enabled = 0;
    count = inventory_query_row_count((s8)index,
                        (s8)(*(s32 *)(config + 0x54C) + 6), 4,
                        (s8)state->lists[4].selected);
    for (i = 0; i < count; i++) {
        state->lists[0].enabled |= 1 << i;
    }

    global = MENU_BYTES;
    switch (*(u32 *)(global + 0x324)) {
    case 0:
        equipment_page_reset_selection();
        equipment_page_setup_compare();
        equipment_page_place_records();
        equipment_page_slide_back();
        command_list_entry_init(
            HOST(*(GuestPtr *)(MENU_PAYLOAD_BYTES(MENU_AT(0x160)) + 0xBC)),
            (s8)*(s32 *)(config + 0x52C),
            (s8)(*(s32 *)(config + 0x54C) + 6), 4,
            (s8)state->lists[4].selected);
        result = equipment_page_selected_id();
        if (result != -1) {
            field_menu_set_help_text(HOST(item_description_text((s16)result)));
        } else {
            field_menu_set_help_text((void *)0);
        }
        *(u32 *)(global + 0x324) = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x324) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x324) = 3;
        }
        break;
    case 3:
    {
        int phase = equipment_page_compare_input();

        ((int (*)(void))equipment_page_draw_arrows)();
        switch (phase) {
        case -1:
            *(u32 *)(global + 0x324) = 0x18;
            MENU_PAYLOAD(MENU_AT(0x1A4))->shown = 0;
            break;
        case 1:
            *(u32 *)(global + 0x324) = 0x0C;
            break;
        }
        break;
    }
    case 12:
        *(u32 *)(global + 0x324) = 0x12;
        break;
    case 18:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x324) = 0;
            field_menu_screen = 0x0C;
            field_menu_select_screen_record(0x0C);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x324) = 0;
            field_menu_screen = 0x0C;
            field_menu_select_screen_record(0x0C);
        }
        break;
    case 24:
        equipment_page_slide_in();
        *(u32 *)(global + 0x324) = 0x13;
        break;
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x320) = 1;
            field_menu_screen = 0x0B;
            field_menu_select_screen_record(0x0B);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x320) = 1;
            field_menu_screen = 0x0B;
            field_menu_select_screen_record(0x0B);
        }
        break;
    }

    return 0;
}

/* --- 0x8017BB1C: store the selection in the screen's record at +0x04 --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so its
 * word 1 (retail +0x04, the record field_menu_fill_party_descriptor publishes) is a guest address, read through
 * HOST(MENU_WORD(1)) where the decomp's pointer-array view read 8 bytes at host +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0012.
 *
 * Resolves the s16 slot of the configured member (menu_page_records +0x52C) in that record: in
 * mode 0 (+0x54C) it stores equipment_page_selected_id's result at +0x18 and calls field_menu_resolve_resource_slot(0x16); in
 * mode 1 it clears +0x22 to -1 (field_menu_resolve_resource_slot(2)) when it already holds the result, else
 * stores it (field_menu_resolve_resource_slot(0x16)); then field_menu_recompute_ship_stats.
 */

void equipment_page_store_selection(void)
{
    u8 *table;
    EquipmentPageStoreSelectionEntry *entry;
    EquipmentPageStoreSelectionConfig *config;
    int result;
    int mode;
    s16 current;

    table = HOST(MENU_WORD(1));
    config = (EquipmentPageStoreSelectionConfig *)((u8 *)&(*(EquipmentPageStoreSelectionConfig *)&menu_page_records) + 0);
    result = equipment_page_selected_id();
    entry = (EquipmentPageStoreSelectionEntry *)(table + (config->index_52C << 1));
    current = entry->field_22;
    mode = config->mode_54C;

    switch (mode) {
    case 0:
        entry->field_18 = (s16)result;
        field_menu_resolve_resource_slot(0x16);
        break;
    case 1:
        if (current == result) {
            entry->field_22 = -1;
            field_menu_resolve_resource_slot(2);
        } else {
            entry->field_22 = (s16)result;
            field_menu_resolve_resource_slot(0x16);
        }
        break;
    }

    field_menu_recompute_ship_stats();
}

/* --- 0x8017BBC8: draw the paired page arrows beside the selected entry --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * node words its byte view reads at retail +0x10 + 4 * id are guest addresses, read through
 * MENU_AT(); its state words stay scalars at their retail offsets; a node's payload is its
 * task's slot 0, at host +0x28 (SkiesTask, task.h) rather than raw +0x24, read through
 * MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * When equipment_page_count_pages reports more than one item, places sprite groups 0x62 and 0x63 at node
 * 0x4F's record +0x24/+0x28 plus their constants and draws them with sprite_group_draw_quads_state2_default at the
 * screen's alpha (+0x358).
 */

/* Draws resources 0x62/0x63 next to the selected entry's position when the
   query reports more than one item; the entry data block starts 8 bytes into
   the payload, matching the party_status_place_state_markers/two_tab_list_draw_arrows family. */
void equipment_page_draw_arrows(void)
{
    PanelRecord *data;
    u8 *global;
    u8 *resource;

    global = MENU_BYTES;
    data = &MENU_PAYLOAD(MENU_AT(0x14C))->panel;

    if (equipment_page_count_pages() > 1) {
        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x62);
        *(f32 *)(resource + 0x14) = 24.0f + data->top_right_x;
        *(f32 *)(resource + 0x18) = 156.0f + data->top_right_y;
        sprite_group_draw_quads_state2_default(resource, 0, 0, 1, -3100.0f, 0.0f, 1.0f,
                    *(f32 *)(global + 0x358));

        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x63);
        *(f32 *)(resource + 0x14) = 272.0f + data->top_right_x;
        *(f32 *)(resource + 0x18) = 156.0f + data->top_right_y;
        sprite_group_draw_quads_state2_default(resource, 0, 0, 1, -3100.0f, 0.0f, 1.0f,
                    *(f32 *)(global + 0x358));
    }
}

/* --- 0x8017BCA8: handle the equipment compare page's input --- */

#define EQUIPMENT_PAGE_COMPARE_INPUT_NODE(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); the node view's payload pointer after `u8 pad_00[0x24]` already sits
 * at the host task's slot 0 (task.h).
 * item_description_text returns the description text's guest address as a u32, as defined
 * (the decomp declared `void *`), passed to field_menu_set_help_text through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Shows node 0x65 when inventory_query_row_count reports entries for the configured member, category and
 * page (otherwise hides it and clears the cursor), passes the equipment_page_selected_id selection (or 0)
 * to field_menu_set_help_text; inputs 5/4 step the cursor, notifying on change; 7/6 step the page,
 * clearing the cursor on change; input 2 runs equipment_page_store_selection when entries exist; input 1 calls
 * field_menu_resolve_resource_slot(5) and returns -1. Returns 0 otherwise.
 */

/* Word k of the screen table (node k - 4), a guest address. */

/* Menu configuration block, viewed through EquipmentPageCompareInputConfig. */

/* Page input handler (sibling of settings_screen_step_cursor): enables node 0x69 when
   inventory_query_row_count reports entries for the configured member/category and the
   record's page (otherwise disables it and clears the record's cursor), and
   passes the equipment_page_selected_id selection (or null) to field_menu_set_help_text. Inputs 5/4 step
   the cursor, notifying on change; 7/6 step the page, clearing the cursor on
   change; input 2 runs equipment_page_store_selection when entries exist; input 1 returns -1. */
int equipment_page_compare_input(void)
{
    EquipmentPageCompareInputConfig *config;
    MenuPageRecord *record;
    int count;
    int index;

    config = (EquipmentPageCompareInputConfig *)menu_page_records;
    record = MENU_PAGE();
    count = inventory_query_row_count((s8)config->member_52C, (s8)(config->category_54C + 6),
                        4, (s8)record->lists[4].selected);
    if (count <= 0) {
        ((EquipmentPageCompareInputPayload *)TASK_SLOT0(EQUIPMENT_PAGE_COMPARE_INPUT_NODE(0x69)))->enabled_00 = 0;
        record->lists[0].selected = 0;
    } else {
        ((EquipmentPageCompareInputPayload *)TASK_SLOT0(EQUIPMENT_PAGE_COMPARE_INPUT_NODE(0x69)))->enabled_00 = 1;
    }
    index = equipment_page_selected_id();
    if (index != -1) {
        field_menu_set_help_text(HOST(item_description_text(index)));
    } else {
        field_menu_set_help_text(0);
    }

    if (menu_input_fires(menu_pad_index, 5) != 0) {
        record->lists[0].previous = record->lists[0].selected;
        record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, 1,
                                       record->lists[0].selected, 0, 7);
        if (record->lists[0].previous != record->lists[0].selected) {
            goto notify_zero;
        }
        goto done;
    }

    if (menu_input_fires(menu_pad_index, 4) != 0) {
        record->lists[0].previous = record->lists[0].selected;
        record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, -1,
                                       record->lists[0].selected, 0, 7);
        if (record->lists[0].previous != record->lists[0].selected) {
            goto notify_zero;
        }
        goto done;
    }

    if (menu_input_fires(menu_pad_index, 7) != 0) {
        record->lists[4].previous = record->lists[4].selected;
        record->lists[4].selected = menu_mask_next_enabled(record->lists[4].enabled, 1,
                                       record->lists[4].selected, 0, 7);
        if (record->lists[4].previous != record->lists[4].selected) {
            goto reset_zero;
        }
        goto notify_zero;
    }

    if (menu_input_fires(menu_pad_index, 6) != 0) {
        record->lists[4].previous = record->lists[4].selected;
        record->lists[4].selected = menu_mask_next_enabled(record->lists[4].enabled, -1,
                                       record->lists[4].selected, 0, 7);
        if (record->lists[4].previous != record->lists[4].selected) {
            goto reset_zero;
        }
        goto notify_zero;
    }

    if (menu_input_fires(menu_pad_index, 2) != 0) {
        if (count <= 0) {
            goto done;
        }
        goto confirm;
    }

    if (menu_input_fires(menu_pad_index, 1) != 0) {
        field_menu_resolve_resource_slot(5);
        return -1;
    }
    goto done;

notify_zero:
    equipment_page_compare_hook_stub();
    field_menu_resolve_resource_slot(0);
    goto done;

reset_zero:
    record->lists[0].selected = 0;
    equipment_page_compare_hook_stub();
    field_menu_resolve_resource_slot(0);
    goto done;

confirm:
    equipment_page_store_selection();

done:
    return 0;
}

/* --- 0x8017BF14: slide the equipment page's records in --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Picks the mode's pair of records (menu_page_records +0x54C: nodes 0x70/0x71 or 0x72/0x73) and
 * companion (0x74 or 0x75), configures them, the seven shared records of nodes 0x4F..0x55
 * and node 0x60's closing record with their forward-transition constants. A mode other than
 * 0 or 1 leaves the base unassigned, as in retail.
 */

void equipment_page_slide_in(void)
{
    int i;
    int base;
    PanelRecord *record;
    float value;

    switch (*(int *)(menu_page_records + 0x54C)) {
    case 0:
        base = 0x70;
        break;
    case 1:
        base = 0x72;
        break;
    }

    for (i = 0; i < 2; i++) {
        value = (float)((i + 2) * 0x40 + 0x3D);
        record = &MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->panel;
        panel_record_start_two_axis(record, 6, 5, -348.0f, value);
        panel_record_set_animation_state(record, 0x0A, (u16)i);
    }

    switch (*(int *)(menu_page_records + 0x54C)) {
    case 0:
        base = 0x74;
        break;
    case 1:
        base = 0x75;
        break;
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(base + 4)))->panel;
    panel_record_start_two_axis(record, 6, -1, 668.0f, 61.0f);
    panel_record_set_animation_state(record, 0x0F, 0);

    for (i = 0; i < 7; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x53 + i)))->panel;
        panel_record_start_two_axis(record, 6, -1, 668.0f, 204.0f);
        panel_record_set_animation_state(record, 0x0F, 0);
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state(record, 0x0F, 0);
}

/* --- 0x8017C0EC: slide the equipment page's records back --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Configures the same mode-selected pair, companion, seven shared records and closing
 * record as equipment_page_slide_in with the reverse-transition modes and constants. A mode other than
 * 0 or 1 leaves the base unassigned, as in retail.
 */

void equipment_page_slide_back(void)
{
    int i;
    int base;
    PanelRecord *record;

    switch (*(int *)(menu_page_records + 0x54C)) {
    case 0:
        base = 0x70;
        break;
    case 1:
        base = 0x72;
        break;
    }

    for (i = 0; i < 2; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->panel;
        panel_record_start_two_axis(record, 6, 4, -8.0f,
                    (f32)((i + 2) * 0x40 + 0x3D));
        ((void (*)(void *, u16, u16))panel_record_set_animation_state)(record, 0x0A, (u16)i);
    }

    switch (*(int *)(menu_page_records + 0x54C)) {
    case 0:
        base = 0x74;
        break;
    case 1:
        base = 0x75;
        break;
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(base + 4)))->panel;
    panel_record_start_two_axis(record, 6, 4, 328.0f, 61.0f);
    ((void (*)(void *, u16, u16))panel_record_set_animation_state)(record, 0x0F, 0);

    for (i = 0; i < 7; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x53 + i)))->panel;
        panel_record_start_two_axis(record, 6, -1, 328.0f, 204.0f);
        ((void (*)(void *, u16, u16))panel_record_set_animation_state)(record, 0x0F, 0);
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    ((void (*)(void *, u16, u16))panel_record_set_animation_state)(record, 0x0F, 0);
}

/* --- 0x8017C2C4: place the equipment page's records --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its byte
 * and pointer-array views reads at retail +0x10 + 4 * id are guest addresses, read through
 * MENU_AT() and HOST(MENU_WORD()); its state words stay scalars at their retail offsets; a
 * node's payload is its task's slot 0, at host +0x28 (SkiesTask, task.h) rather than raw
 * +0x24, read through MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Sends each record's coordinate pair through panel_record_set_target and panel_record_set_position: nodes 0x70..0x73
 * at y = (i + 2) * 0x40 + 0x3D, the companions 0x74/0x75, the seven shared records
 * 0x4F..0x55, then nodes 0x65 and 0x60.
 */

void equipment_page_place_records(void)
{
    int i;
    f32 value;
    PanelRecord *record;

    for (i = 0; i < 2; i++) {
        record = &MENU_PAYLOAD(MENU_AT((0x70 + i) * 4 + 0x10))->panel;
        value = (f32)((i + 2) * 0x40 + 0x3D);
        panel_record_set_target(record, -348.0f, value);
        panel_record_set_position(record, -348.0f, value);
    }

    for (i = 0; i < 2; i++) {
        record = &MENU_PAYLOAD(MENU_AT((0x72 + i) * 4 + 0x10))->panel;
        value = (f32)((i + 2) * 0x40 + 0x3D);
        panel_record_set_target(record, -348.0f, value);
        panel_record_set_position(record, -348.0f, value);
    }

    for (i = 0; i < 2; i++) {
        record = &MENU_PAYLOAD(MENU_AT((0x74 + i) * 4 + 0x10))->panel;
        panel_record_set_target(record, 668.0f, 61.0f);
        panel_record_set_position(record, 668.0f, 61.0f);
    }

    for (i = 0; i < 7; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x53 + i)))->panel;
        panel_record_set_target(record, 668.0f, 204.0f);
        panel_record_set_position(record, 668.0f, 204.0f);
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x69)))->panel;
    panel_record_set_target(record, 328.0f, 204.0f);
    panel_record_set_position(record, 328.0f, 204.0f);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}

/* --- 0x8017C510: set up the equipment compare page --- */

#define EQUIPMENT_PAGE_SETUP_COMPARE_NODE(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); the node view's payload pointer after `u8 pad_00[0x24]` already sits
 * at the host task's slot 0 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * After field_menu_release_node_boxes_and_modes it shows the page's nodes (4, the configured slot's 0x78 + slot,
 * 0x70..0x75), copies the configured value into the page state and hides 0x71/0x73 when
 * inventory_query_row_count reports nothing for the member/category/page; it hides and resets the seven
 * records of nodes 0x4F..0x55, then shows 0x4F, 0x54 and 0x60 and hides 0x65.
 */

/* Word k of the screen table: a 0x10-byte header (four words) followed by the nodes,
   guest addresses (menu_payload.h). */

/* Menu configuration block, viewed through EquipmentPageSetupCompareConfig. */

/* Page setup (sibling of transition_screen_show_records): shows the page nodes (entry 8, the
   configured slot's node 0x7C + slot, 0x74..0x79), copies the configured value
   into the menu state and hides 0x75/0x77 when inventory_query_row_count reports nothing
   for the member/category/page; then hides and resets the seven records of
   entries 0x53..0x59 and shows 0x53, 0x58 and 0x64, hiding 0x69. */
void equipment_page_setup_compare(void)
{
    EquipmentPageSetupCompareConfig *config;
    MenuPageRecord *state;
    int i;
    u8 *record;

    config = (EquipmentPageSetupCompareConfig *)menu_page_records;
    state = MENU_PAGE();
    field_menu_release_node_boxes_and_modes();

    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(8)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x7C + config->slot_1E4)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x74)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x75)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x78)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x76)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x77)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x79)))->enabled_00 = 1;

    state->lists[2].selected = config->value_204;
    if (inventory_query_row_count((s8)config->member_52C, (s8)(config->category_54C + 6), 4,
                    (s8)state->lists[4].selected) <= 0) {
        ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x75)))->enabled_00 = 0;
        ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x77)))->enabled_00 = 0;
    }

    for (i = 0; i < 7; i++) {
        ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x53 + i)))->enabled_00 = 0;
        record = ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x53 + i)))->record_08;
        panel_record_set_dimming(record, 0);
        panel_record_set_brightness(record, 1.0f);
    }

    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x53)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x58)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x64)))->enabled_00 = 1;
    ((EquipmentPageSetupComparePayload *)TASK_SLOT0(EQUIPMENT_PAGE_SETUP_COMPARE_NODE(0x69)))->enabled_00 = 0;
}

/* --- 0x8017C6BC: reset the equipment page's selection state --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the menu root field_menu_root is
 * a SkiesTask whose slot 0 (host +0x28) holds the page state's holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Sets the +0x74 offsets of nodes 0x50..0x55 (node 0x54's twice advanced), clears the
 * cursor, copies the configured tab, rebuilds the available (+0x4C) and selectable (+0x0C)
 * masks from inventory_query_run and inventory_query_row_count, publishes the default transition flags
 * (menu_record_set_five_flags), clears equipment_changes_shown and the description.
 */

void equipment_page_reset_selection(void)
{
    EquipmentPageResetSelectionQueryEntry entry;
    u8 *config;
    MenuPageRecord *state;
    int selector;
    int i;
    int count;

    config = menu_page_records;
    state = MENU_PAGE();

    MENU_PAYLOAD(HOST(MENU_WORD(0x54)))->draw.depth = -4000.0f;
    MENU_PAYLOAD(HOST(MENU_WORD(0x55)))->draw.depth = -4000.0f;
    MENU_PAYLOAD(HOST(MENU_WORD(0x56)))->draw.depth = -4000.0f;
    MENU_PAYLOAD(HOST(MENU_WORD(0x57)))->draw.depth = -4000.0f;
    MENU_PAYLOAD(HOST(MENU_WORD(0x58)))->draw.depth = -4000.0f;
    MENU_PAYLOAD(HOST(MENU_WORD(0x59)))->draw.depth = -4000.0f;

    state->lists[0].selected = 0;
    MENU_PAYLOAD(HOST(MENU_WORD(0x58)))->draw.depth += 150.0f;
    MENU_PAYLOAD(HOST(MENU_WORD(0x58)))->draw.depth += 150.0f;

    state->lists[2].selected = *(u32 *)(config + 0x204);
    selector = *(int *)(config + 0x52C);
    inventory_query_run(&entry, (s8)selector, *(int *)(config + 0x54C) + 6,
                state->lists[4].selected, 4);

    state->lists[4].selected = 0;
    state->lists[4].enabled = 0;
    for (i = 0; i < entry.result_09; i++) {
        state->lists[4].enabled |= 1 << i;
    }

    state->lists[0].selected = 0;
    state->lists[0].enabled = 0;
    count = inventory_query_row_count((s8)selector,
                        (s8)(*(int *)(config + 0x54C) + 6), 4,
                        (s8)state->lists[4].selected);
    for (i = 0; i < count; i++) {
        state->lists[0].enabled |= 1 << i;
    }

    menu_record_set_five_flags(&state->lists[0].flags, 1, 0, 0, 0, 1);
    equipment_changes_shown = 0;
    field_menu_set_help_text(0);
}
