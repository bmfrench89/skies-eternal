/*
 * two_tab_list: the two-tab list page.
 */

#include "menu_payload.h"
#include "menu_page.h"
#include "field_menu_sprites2.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef signed short s16;
typedef float f32;
typedef unsigned short u16;

typedef struct ShipEquipmentRemoveFromInventoryState {
    u8 pad_00[0x18];
    s16 first_18[5];
    s16 second_22[3];
} ShipEquipmentRemoveFromInventoryState;

extern u8 menu_page_records[];
extern FieldMenuSprites2 *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_sprite_group_queue(const void *source, u32 value, f32 first, f32 second, f32 third);
extern void transition_screen_show_state0_records(void);
extern void field_menu_resolve_resource_slot(int value);
extern void field_menu_set_help_text(void *value);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(u32 *flags, signed char first_wide, signed char second_wide, signed char third_wide, signed char fourth_wide, signed char fifth_wide);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern u32 menu_mask_next_enabled(u32 mask, int direction, int current, int unused, int limit);
extern int menu_input_fires(void *value, int mode);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_set_animation_state(PanelRecord *record, int state, int delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern void panel_record_reset_to_lower(PanelRecord *record);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, u32 index);
extern u32 item_description_text(s16 value);

int two_tab_list_run(void);
void two_tab_list_draw_arrows(void);
int two_tab_list_input(void);
void two_tab_list_reset_state(void);
void two_tab_list_slide_rows_out(void);
void two_tab_list_slide_rows_in(void);
void two_tab_list_slide_page_out(void);
void two_tab_list_slide_page_in(void);
void two_tab_list_place_records(void);
void two_tab_list_place_state0_records(void);

/* --- 0x8017C948: run the two-tab list page's state machine --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the record word
 * +0x04 and the node words its byte view reads at retail +0x10 + 4 * id are guest
 * addresses, read through MENU_AT(); its state words stay scalars at their retail offsets;
 * the menu root field_menu_root is a SkiesTask whose slot 0 (host +0x28) holds the page
 * state's holder.
 * item_description_text returns the description text's guest address as a u32, as defined
 * (the decomp declared `void *`), passed to field_menu_set_help_text through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Dispatches the state word +0x320: states 0/1 run the setup and transition helpers, then
 * state 2 and the description of the selected row (the record's s16 at +0x18 or +0x22 by
 * tab); states 2, 18 and 19 follow the field_menu_any_node_box_busy/menu_input_fires confirm pattern; state 3
 * runs two_tab_list_input and two_tab_list_draw_arrows and maps -1/1 to 24/12, which run
 * two_tab_list_slide_page_out/two_tab_list_slide_rows_out; the exits select field_menu_select_screen_record(0x0C) (clearing +0x324) or
 * field_menu_select_screen_record(1) (clearing +0x2F8). A tab other than 0 or 1 leaves the description id
 * unassigned, as in retail. Returns 0.
 */

int two_tab_list_run(void)
{
    ShipEquipmentRemoveFromInventoryState *table;
    u8 *global;
    int result;
    MenuPageRecord *state;
    int value;

    global = MENU_BYTES;
    state = MENU_PAGE();
    table = (ShipEquipmentRemoveFromInventoryState *)MENU_AT(4);

    switch (*(u32 *)(global + 0x320)) {
    case 0:
        two_tab_list_reset_state();
        transition_screen_show_state0_records();
        two_tab_list_place_state0_records();
        two_tab_list_slide_page_in();
        *(u32 *)(global + 0x320) = 2;
        switch (state->lists[2].selected) {
        case 0:
            result = table->first_18[(u32)state->lists[0].selected];
            break;
        case 1:
            result = table->second_22[(u32)state->lists[0].selected];
            break;
        }
        if (result != -1) {
            field_menu_set_help_text(HOST(item_description_text((s16)result)));
        } else {
            field_menu_set_help_text(0);
        }
        break;

    case 1:
        two_tab_list_reset_state();
        transition_screen_show_state0_records();
        two_tab_list_place_records();
        two_tab_list_slide_rows_in();
        *(u32 *)(global + 0x320) = 2;
        switch (state->lists[2].selected) {
        case 0:
            result = table->first_18[(u32)state->lists[0].selected];
            break;
        case 1:
            result = table->second_22[(u32)state->lists[0].selected];
            break;
        }
        if (result != -1) {
            field_menu_set_help_text(HOST(item_description_text((s16)result)));
        } else {
            field_menu_set_help_text(0);
        }
        break;

    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x320) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x320) = 3;
        }
        break;

    case 3:
        value = two_tab_list_input();
        two_tab_list_draw_arrows();
        switch (value) {
        case -1:
            *(u32 *)(global + 0x320) = 0x18;
            break;
        case 1:
            *(u32 *)(global + 0x320) = 0x0C;
            break;
        }
        break;

    case 0x0C:
        two_tab_list_slide_rows_out();
        *(u32 *)(global + 0x320) = 0x12;
        break;

    case 0x12:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x324) = 0;
            field_menu_screen = 0x0C;
            field_menu_select_screen_record(0x0C);
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x324) = 0;
            field_menu_screen = 0x0C;
            field_menu_select_screen_record(0x0C);
        }
        break;

    case 0x18:
        two_tab_list_slide_page_out();
        *(u32 *)(global + 0x320) = 0x13;
        break;

    case 0x13:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x2F8) = 0;
            field_menu_screen = 1;
            field_menu_select_screen_record(1);
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x2F8) = 0;
            field_menu_screen = 1;
            field_menu_select_screen_record(1);
        }
        break;
    }

    return 0;
}

/* --- 0x8017CC70: draw the two-tab list's page arrows --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its byte
 * view reads at retail +0x10 + 4 * id are guest addresses, read through MENU_AT(); its
 * state words stay scalars at their retail offsets; a node's payload is its task's slot 0,
 * at host +0x28 (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the
 * menu root field_menu_root is a SkiesTask whose slot 0 (host +0x28) holds the page state's
 * holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Picks the tab's record (node 0x7A or 0x7F, by the page state's +0x24), places sprite
 * groups 0x62 and 0x63 at its +0x04/+0x08 plus their constants and draws them with
 * field_sprite_group_queue at the screen's alpha (+0x350). A tab other than 0 or 1 leaves the record
 * unassigned, as in retail.
 */

void two_tab_list_draw_arrows(void)
{
    PanelRecord *data;
    u8 *global;
    u8 *resource;
    f32 offset;
    f32 y;
    int mode;

    mode = MENU_PAGE()->lists[2].selected;
    global = MENU_BYTES;
    switch (mode) {
    case 0:
        offset = 0.0f;
        data = &MENU_PAYLOAD(MENU_AT(0x1F8))->panel;
        break;
    case 1:
        offset = 0.0f;
        data = &MENU_PAYLOAD(MENU_AT(0x20C))->panel;
        break;
    }

    resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x62);
    *(f32 *)(resource + 0x14) = 24.0f + data->x;
    y = -16.0f + data->y;
    *(f32 *)(resource + 0x18) = y + offset;
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                *(f32 *)(global + 0x350));

    resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x63);
    *(f32 *)(resource + 0x14) = 272.0f + data->x;
    y = -16.0f + data->y;
    *(f32 *)(resource + 0x18) = y + offset;
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                *(f32 *)(global + 0x350));
}

/* --- 0x8017CD88: handle the two-tab list page's input --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the record word
 * +0x04 and the nodes at retail +0x10 + 4 * id are guest addresses, read through HOST() and
 * MENU_NODE(), where the decomp's struct view had 8-byte pointers; a node's payload is its
 * task's slot 0, at host +0x28 (SkiesTask, task.h) rather than raw +0x24, read through
 * MENU_PAYLOAD_BYTES(); the menu root field_menu_root is a SkiesTask whose slot 0 (host +0x28) holds
 * the page state's holder.
 * item_description_text returns the description text's guest address as a u32, as defined
 * (the decomp declared `void *`), passed to field_menu_set_help_text through HOST().
 * Port rule: preserve retail ABI and data assumptions and
 * the two_tab_list_input entry of "Retail bugs the port must handle"; Decision 0008, Decision 0009
 * (task header) and Decision 0012.
 *
 * Publishes the selected row's description (the record's s16 at +0x18 or +0x22 by tab),
 * then polls inputs 5, 4, 7, 6, 2, 1: up/down move the row within the tab and re-mark the
 * new and previous rows; right/left switch the tab, record it in menu_page_records
 * (+0x204/+0x208), slide the new tab's rows in and the old tab's out and reset the
 * selection; input 2 calls field_menu_resolve_resource_slot(2) and returns 1, input 1 returns -1. Tab values
 * other than 0 and 1 leave the description id, entry base and row count unassigned, as the
 * porting rules entry records; the host keeps that.
 */

/*
 * Menu page input handler: publishes the description for the selected row,
 * then polls the pad (priority 5, 4, 7, 6, 2, 1).  Up/down (5/4) moves the
 * row within the tab and re-animates the new and previous rows; right/left
 * (7/6) switches the tab, records it in the config block, slides the new
 * tab's rows in and the old tab's rows out, and resets the selection.
 * Button 2 returns 1 after field_menu_resolve_resource_slot(2); button 1 returns -1.
 */
int two_tab_list_input(void)
{
    int j; /* second loop index: its own web, ranked first */
    u8 *config;
    ShipEquipmentRemoveFromInventoryState *table;
    PanelRecord *record;
    int value;
    int base;
    int count;
    MenuPageRecord *state;
    int i;
    int index;

    table = (ShipEquipmentRemoveFromInventoryState *)HOST(menu_screen_table.ship_04);
    config = menu_page_records;
    state = MENU_PAGE();

    switch (state->lists[2].selected) {
    case 0:
        value = table->first_18[state->lists[0].selected];
        break;
    case 1:
        value = table->second_22[state->lists[0].selected];
        break;
    }
    if (value != -1) {
        field_menu_set_help_text(HOST(item_description_text((s16)value)));
    } else {
        field_menu_set_help_text(0);
    }

    if (menu_input_fires(menu_pad_index, 5)) {
        state->lists[0].previous = state->lists[0].selected;
        state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, 1, state->lists[0].selected, 0, 7);
        goto row_changed;
    } else if (menu_input_fires(menu_pad_index, 4)) {
        state->lists[0].previous = state->lists[0].selected;
        state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, -1, state->lists[0].selected, 0, 7);
        goto row_changed;
    } else if (menu_input_fires(menu_pad_index, 7)) {
        state->lists[2].previous = state->lists[2].selected;
        state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, 1, state->lists[2].selected, 0, 7);
        *(int *)(config + 0x208) = state->lists[2].previous;
        *(int *)(config + 0x204) = state->lists[2].selected;
        goto tab_changed;
    } else if (menu_input_fires(menu_pad_index, 6)) {
        state->lists[2].previous = state->lists[2].selected;
        state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, -1, state->lists[2].selected, 0, 7);
        *(int *)(config + 0x208) = state->lists[2].previous;
        *(int *)(config + 0x204) = state->lists[2].selected;
        goto tab_changed;
    } else if (menu_input_fires(menu_pad_index, 2)) {
        field_menu_resolve_resource_slot(2);
        return 1;
    } else if (menu_input_fires(menu_pad_index, 1)) {
        return -1;
    }
    goto done;

row_changed:
    switch (state->lists[2].selected) {
    case 0:
        base = 0x7A;
        break;
    case 1:
        base = 0x7F;
        break;
    }
    record = &MENU_PAYLOAD(MENU_NODE(base + state->lists[0].selected))->panel;
    panel_record_finish_animation(record);
    ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 0x15, 0);
    field_menu_resolve_resource_slot(4);
    record = &MENU_PAYLOAD(MENU_NODE(base + state->lists[0].previous))->panel;
    panel_record_finish_animation(record);
    ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 0x14, 0);
    goto done;

tab_changed:
    switch (state->lists[2].selected) {
    case 0:
        count = 5;
        base = 0x7A;
        break;
    case 1:
        count = 3;
        base = 0x7F;
        break;
    }
    for (i = 0; i < count; i++) {
        /* retail keeps the index live and recomputes the element address
           for the trailing update instead of reusing the first one */
        index = base + i;
        record = &MENU_PAYLOAD(MENU_NODE(index))->panel;
        panel_record_finish_animation(record);
        panel_record_start_two_axis(record, 6, -1, 328.0f, (float)(i * 0x40 + 0x3D));
        panel_record_reset_to_lower(record);
        if (i == 0) {
            ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 0xA, 0);
        } else {
            ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 0xF, 0);
        }
        MENU_PAYLOAD(MENU_NODE(base + i))->draw.depth += 150.0f;
    }

    switch (state->lists[2].previous) {
    case 0:
        state->lists[0].enabled = 7;
        count = 5;
        base = 0x7A;
        break;
    case 1:
        state->lists[0].enabled = 0x1F;
        count = 3;
        base = 0x7F;
        break;
    }
    for (j = 0; j < count; j++) {
        index = base + j;
        record = &MENU_PAYLOAD(MENU_NODE(index))->panel;
        panel_record_finish_animation(record);
        panel_record_start_two_axis(record, 6, -1, 668.0f, (float)(j * 0x40 + 0x3D));
        if (j == state->lists[0].selected) {
            ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 5, 0);
        } else {
            ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 0xF, 0);
        }
        MENU_PAYLOAD(MENU_NODE(base + j))->draw.depth -= 150.0f;
    }
    state->lists[0].selected = 0;
    state->lists[0].previous = 0;
    field_menu_resolve_resource_slot(4);

done:
    return 0;
}

/* --- 0x8017D250: reset the two-tab list's page state --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its byte
 * view reads at retail +0x10 + 4 * id are guest addresses, read through MENU_AT(); its
 * state words stay scalars at their retail offsets; a node's payload is its task's slot 0,
 * at host +0x28 (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the
 * menu root field_menu_root is a SkiesTask whose slot 0 (host +0x28) holds the page state's
 * holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Sets the state's row mask (+0x0C: 0x1F for tab 0, 7 for tab 1) and clears the cursor,
 * sets the tab mask +0x2C to 3 and the tab +0x24 from menu_page_records +0x204, publishes the
 * default transition flags (menu_record_set_five_flags), clears the description and resets the +0x74
 * offsets of nodes 0x7A..0x81.
 */

void two_tab_list_reset_state(void)
{
    u8 *config;
    MenuPageRecord *record;
    u8 *node;
    int mode;
    int i;

    config = menu_page_records;
    record = MENU_PAGE();
    mode = *(int *)(config + 0x204);

    switch (mode) {
    case 0:
        record->lists[0].enabled = 0x1F;
        record->lists[0].selected = 0;
        break;
    case 1:
        record->lists[0].enabled = 7;
        record->lists[0].selected = 0;
        break;
    }

    record->lists[2].enabled = 3;
    record->lists[2].selected = *(u32 *)(config + 0x204);
    menu_record_set_five_flags(&record->lists[0].flags, 1, 0, 0, 0, 1);
    field_menu_set_help_text(0);

    for (i = 0; i < 8; i++) {
        node = MENU_AT(0x1F8 + i * 4);
        MENU_PAYLOAD(node)->draw.depth = -6190.0f;
    }
}

/* --- 0x8017D35C: slide the two-tab list's rows out --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the menu root field_menu_root is
 * a SkiesTask whose slot 0 (host +0x28) holds the page state's holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Picks the tab's rows (nodes 0x7A..0x7E or 0x7F..0x81), configures each with mode -1 and y
 * = i * 0x40 + 0x3D and pulls its +0x74 offset back by lbl_8034B0C4, then configures nodes
 * 0x6E, 0x6F and 0x60. A tab other than 0 or 1 leaves the base and count unassigned, as in
 * retail.
 */

void two_tab_list_slide_rows_out(void)
{
    int i;
    int base;
    int count;
    int offset;
    MenuPageRecord *state;
    PanelRecord *record;

    state = MENU_PAGE();
    switch (state->lists[2].selected) {
    case 0:
        base = 0x7A;
        count = 5;
        offset = 0;
        break;
    case 1:
        base = 0x7F;
        count = 3;
        offset = 0;
        break;
    }

    for (i = 0; i < count; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->panel;
        panel_record_start_two_axis(record, 6, -1, 668.0f,
                    (f32)((offset + i) * 0x40 + 0x3D));
        panel_record_set_animation_state(record, 0xF, 0);
        MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->draw.depth -=
            150.0f;
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x72)))->panel;
    panel_record_start_two_axis(record, 6, 5, -348.0f, 189.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x73)))->panel;
    panel_record_start_two_axis(record, 6, 5, -348.0f, 253.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x8017D534: slide the two-tab list's rows in --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the menu root field_menu_root is
 * a SkiesTask whose slot 0 (host +0x28) holds the page state's holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Configures node 4, the configured slot's node 0x78 + slot, and nodes 0x6E/0x6F, then the
 * tab's rows (nodes 0x7A..0x7E or 0x7F..0x81) with mode 4 and y = i * 0x40 + 0x3D, marking
 * the cursor row 0x0A and advancing each +0x74 offset by lbl_8034B0C4, then node 0x60. A
 * tab other than 0 or 1 leaves the base and count unassigned, as in retail.
 */

void two_tab_list_slide_rows_in(void)
{
    int i;
    int base;
    int count;
    int offset;
    MenuPageRecord *state;
    PanelRecord *record;

    state = MENU_PAGE();

    record = &MENU_PAYLOAD(HOST(MENU_WORD(8)))->panel;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x1E4) + 0x7C)))->panel;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 125.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x72)))->panel;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 189.0f);
    panel_record_set_animation_state(record, 0xA, 2);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x73)))->panel;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 253.0f);
    panel_record_set_animation_state(record, 0xA, 3);

    switch (state->lists[2].selected) {
    case 0:
        base = 0x7A;
        count = 5;
        offset = 0;
        break;
    case 1:
        base = 0x7F;
        count = 3;
        offset = 0;
        break;
    }

    for (i = 0; i < count; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->panel;
        panel_record_start_two_axis(record, 6, 4, 328.0f,
                    (f32)((offset + i) * 0x40 + 0x3D));
        if (i == state->lists[0].selected) {
            panel_record_set_animation_state(record, 0xA, (u16)(i + offset));
        } else {
            panel_record_set_animation_state(record, 0xF, (u16)(i + offset));
        }
        MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->draw.depth +=
            150.0f;
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x8017D7C0: slide the two-tab list page out --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the menu root field_menu_root is
 * a SkiesTask whose slot 0 (host +0x28) holds the page state's holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Configures node 4, the configured slot's node 0x78 + slot and nodes 0x6E/0x6F with their
 * exit constants, then the tab's rows with mode 5 and y = i * 0x40 + 0x3D, pulling each
 * +0x74 offset back by lbl_8034B0C4, then node 0x60. A tab other than 0 or 1 leaves the
 * base and count unassigned, as in retail.
 */

void two_tab_list_slide_page_out(void)
{
    int i;
    int base;
    int count;
    int offset;
    MenuPageRecord *state;
    PanelRecord *record;
    f32 value;

    state = MENU_PAGE();

    record = &MENU_PAYLOAD(HOST(MENU_WORD(8)))->panel;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x1E4) + 0x7C)))->panel;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 125.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x72)))->panel;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 189.0f);
    panel_record_set_animation_state(record, 0xF, 2);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x73)))->panel;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 253.0f);
    panel_record_set_animation_state(record, 0xF, 3);

    switch (state->lists[2].selected) {
    case 0:
        base = 0x7A;
        count = 5;
        offset = 0;
        break;
    case 1:
        base = 0x7F;
        count = 3;
        offset = 0;
        break;
    }

    for (i = 0; i < count; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->panel;
        value = (f32)((offset + i) * 0x40 + 0x3D);
        panel_record_start_two_axis(record, 6, 5, 668.0f, value);
        panel_record_set_animation_state(record, 0xF, (u16)(i + offset));
        MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->draw.depth -=
            150.0f;
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x8017DA28: slide the two-tab list page in --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the menu root field_menu_root is
 * a SkiesTask whose slot 0 (host +0x28) holds the page state's holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Configures node 4, the configured slot's node 0x78 + slot and nodes 0x6E/0x6F (selector
 * 0x0A), then the tab's rows with mode 4 and y = i * 0x40 + 0x3D, marking the cursor row
 * 0x0A and advancing each +0x74 offset by lbl_8034B0C4, then node 0x60. A tab other than 0
 * or 1 leaves the base and count unassigned, as in retail.
 */

void two_tab_list_slide_page_in(void)
{
    int i;
    int base;
    int count;
    int offset;
    MenuPageRecord *state;
    PanelRecord *record;

    state = MENU_PAGE();

    record = &MENU_PAYLOAD(HOST(MENU_WORD(8)))->panel;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x1E4) + 0x7C)))->panel;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 125.0f);
    panel_record_set_animation_state(record, 0xA, 1);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x72)))->panel;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 189.0f);
    panel_record_set_animation_state(record, 0xA, 2);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x73)))->panel;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 253.0f);
    panel_record_set_animation_state(record, 0xA, 3);

    switch (state->lists[2].selected) {
    case 0:
        base = 0x7A;
        count = 5;
        offset = 0;
        break;
    case 1:
        base = 0x7F;
        count = 3;
        offset = 0;
        break;
    }

    for (i = 0; i < count; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->panel;
        panel_record_start_two_axis(record, 6, 4, 328.0f,
                    (f32)((offset + i) * 0x40 + 0x3D));
        if (i == state->lists[0].selected) {
            panel_record_set_animation_state(record, 0xA, (u16)(i + offset));
        } else {
            panel_record_set_animation_state(record, 0xF, (u16)(i + offset));
        }
        MENU_PAYLOAD(HOST(MENU_WORD(base + i + 4)))->draw.depth +=
            150.0f;
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x8017DCB4: place the two-tab list page's records --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words its
 * pointer-array view indexes by retail word (node id + 4) are guest addresses, read through
 * HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Sends each record's coordinate pair through panel_record_set_target and panel_record_set_position: the node of
 * menu_page_records +0x7C, the configured slot's node 0x78 + slot, nodes 0x6E/0x6F, the rows of
 * nodes 0x7A..0x81 (reset with panel_record_reset_to_lower, y = i * 0x40 + 0x3D per tab), then node 0x60.
 */

void two_tab_list_place_records(void)
{
    int i;
    u32 index;
    PanelRecord *record;
    float value;

    index = *(u32 *)(menu_page_records + 0x7C);
    record = &MENU_PAYLOAD(HOST(MENU_WORD(index + 4)))->panel;
    panel_record_set_target(record, -8.0f, 61.0f);
    panel_record_set_position(record, -8.0f, 61.0f);

    index = *(u32 *)(menu_page_records + 0x1E4);
    record = &MENU_PAYLOAD(HOST(MENU_WORD(index + 0x7C)))->panel;
    panel_record_set_target(record, -8.0f, 125.0f);
    panel_record_set_position(record, -8.0f, 125.0f);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x72)))->panel;
    panel_record_set_target(record, -348.0f, 189.0f);
    panel_record_set_position(record, -348.0f, 189.0f);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x73)))->panel;
    panel_record_set_target(record, -348.0f, 253.0f);
    panel_record_set_position(record, -348.0f, 253.0f);

    for (i = 0; i < 5; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x7E + i)))->panel;
        panel_record_reset_to_lower(record);
        value = (float)(i * 0x40 + 0x3D);
        panel_record_set_target(record, 668.0f, value);
        panel_record_set_position(record, 668.0f, value);
    }

    for (i = 5; i < 8; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x7E + i)))->panel;
        panel_record_reset_to_lower(record);
        value = (float)((i - 5) * 0x40 + 0x3D);
        panel_record_set_target(record, 668.0f, value);
        panel_record_set_position(record, 668.0f, value);
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}

/* --- 0x8017DF14: place the records of the state-0 screen --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k (node k
 * - 4) is the node's guest address, read through HOST() where the decomp read an 8-byte
 * pointer at host +8k; a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h), where the decomp read raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Moves and anchors (panel_record_set_target then panel_record_set_position) the record of the selected member
 * (word menu_page_records +0x7C + 4), the record of word +0x1E4 + 0x7C, words 0x72 and 0x73,
 * the eight rows at words 0x7E..0x85 (reset with panel_record_reset_to_lower first; y = 0x3D + 0x40 i in
 * a column of five and one of three) and word 0x64.
 */

void two_tab_list_place_state0_records(void)
{
    int i;
    u8 *node;
    PanelRecord *record;
    float value;

    node = HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x7C) + 4));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_set_target(record, -8.0f, 61.0f);
    panel_record_set_position(record, -8.0f, 61.0f);

    node = HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x1E4) + 0x7C));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_set_target(record, -348.0f, 125.0f);
    panel_record_set_position(record, -348.0f, 125.0f);

    node = HOST(MENU_WORD(0x72));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_set_target(record, -348.0f, 189.0f);
    panel_record_set_position(record, -348.0f, 189.0f);

    node = HOST(MENU_WORD(0x73));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_set_target(record, -348.0f, 253.0f);
    panel_record_set_position(record, -348.0f, 253.0f);

    for (i = 0; i < 5; i++) {
        node = HOST(MENU_WORD(0x7E + i));
        record = &MENU_PAYLOAD(node)->panel;
        panel_record_reset_to_lower(record);
        value = (float)(i * 0x40 + 0x3D);
        panel_record_set_target(record, 668.0f, value);
        panel_record_set_position(record, 668.0f, value);
    }

    for (i = 5; i < 8; i++) {
        node = HOST(MENU_WORD(0x7E + i));
        record = &MENU_PAYLOAD(node)->panel;
        panel_record_reset_to_lower(record);
        value = (float)((i - 5) * 0x40 + 0x3D);
        panel_record_set_target(record, 668.0f, value);
        panel_record_set_position(record, 668.0f, value);
    }

    node = HOST(MENU_WORD(0x64));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}
