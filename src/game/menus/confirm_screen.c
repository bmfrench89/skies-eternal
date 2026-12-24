/*
 * confirm_screen: the confirmation screen and the skill selection table.
 */

#include "menu_payload.h"
#include "menu_page.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef signed int s32;
typedef signed char s8;

typedef struct ConfirmScreenStepSelectionPayload {
    u32 state_00;
} ConfirmScreenStepSelectionPayload;

typedef struct ConfirmScreenSetupSkillTablePair {
    s32 first;
    s32 second;
} ConfirmScreenSetupSkillTablePair;

extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void skill_table_copy_pairs(void *state, ConfirmScreenSetupSkillTablePair *source);
extern void *field_menu_resolve_resource_slot(int slot);
extern void field_menu_store_table_cell(ConfirmScreenSetupSkillTablePair *base, s32 row, s32 column, s32 value);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(void *selection, s8 a, s8 b, s8 c, s8 d, s8 e);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *table, int value);
extern void panel_record_set_animation_state(PanelRecord *record, int state, int delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern int flag_425_test(s8 selector);
extern int flag_40f_test(s8 selector);

int confirm_screen_step(void);
int confirm_screen_step_selection(void);
void confirm_screen_setup_skill_table(void);

/* --- 0x801732C8: step the confirmation screen's state machine --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * the node word at each retail offset is a guest address read through HOST() (the raw
 * view read 8-byte pointers there); a node is a host task (task.h), whose payload is
 * slot 0 at host +0x28, not raw +0x24. The state words (+0x2FC, +0x328, +0x32C) are
 * scalars read in place.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Steps the state word at table +0x328: opens the screen (shows the nodes at +0x7C and
 * +0x218, hides +0x1A8, places and starts their windows, fills the selection table with
 * confirm_screen_setup_skill_table), waits for the transition, runs the input step confirm_screen_step_selection, then closes
 * toward screen 0x0E (confirm) or 2 (cancel) and returns 0.
 */

int confirm_screen_step(void)
{
    u8 *global = MENU_BYTES;

    switch (*(u32 *)(global + 0x328)) {
    case 0:
    {
        u8 *record;
        PanelRecord *target;
        u8 *node;

        field_menu_release_node_boxes_and_modes();
        node = MENU_BYTES;
        MENU_PAYLOAD(HOST(*(GuestPtr *)(node + 0x7C)))->shown = 1;
        MENU_PAYLOAD(HOST(*(GuestPtr *)(node + 0x7C)))->draw.depth =
            -7990.0f;
        record = MENU_PAYLOAD_BYTES(HOST(*(GuestPtr *)(node + 0x218)));
        *(u32 *)record = 1;
        record = MENU_PAYLOAD_BYTES(HOST(*(GuestPtr *)(node + 0x1A8)));
        *(u32 *)record = 0;
        record = MENU_PAYLOAD_BYTES(HOST(*(GuestPtr *)(node + 0x218))) + 8;
        panel_record_set_target(record, -496.0f, 124.0f);
        panel_record_set_position(record, -496.0f, 124.0f);
        record = MENU_PAYLOAD_BYTES(HOST(*(GuestPtr *)(node + 0x1A8))) + 8;
        panel_record_set_target(record, 0.0f, 124.0f);
        panel_record_set_position(record, 0.0f, 124.0f);
        target = &MENU_PAYLOAD(HOST(*(GuestPtr *)(node + 0x218)))->panel;
        panel_record_start_two_axis(target, 6, 4, 0.0f, 124.0f);
        panel_record_set_animation_state(target, 0xF, 0);
        confirm_screen_setup_skill_table();
        *(u32 *)(global + 0x328) = 2;
        break;
    }
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x328) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x328) = 3;
        }
        break;
    case 3:
    {
        int result = confirm_screen_step_selection();

        switch (result) {
        case -1:
            *(u32 *)(global + 0x328) = 0x18;
            MENU_PAYLOAD(MENU_AT(0x1A8))->shown = 0;
            break;
        case 1:
            *(u32 *)(global + 0x328) = 0x0C;
            MENU_PAYLOAD(MENU_AT(0x1A8))->shown = 0;
            break;
        }
        break;
    }
    case 12:
    {
        PanelRecord *record = &MENU_PAYLOAD(HOST(*(GuestPtr *)(global + 0x218)))->panel;

        panel_record_start_two_axis(record, 6, 4, -496.0f, 124.0f);
        panel_record_set_animation_state(record, 0xF, 0);
        *(u32 *)(global + 0x328) = 0x12;
        break;
    }
    case 18:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x32C) = 0;
            field_menu_screen = 0x0E;
            field_menu_select_screen_record(0x0E);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x32C) = 0;
            field_menu_screen = 0x0E;
            field_menu_select_screen_record(0x0E);
        }
        break;
    case 24:
    {
        PanelRecord *record = &MENU_PAYLOAD(HOST(*(GuestPtr *)(global + 0x7C)))->panel;

        panel_record_start_two_axis(record, 6, 4, -348.0f, 61.0f);
        panel_record_set_animation_state(record, 0xF, 1);
        record = &MENU_PAYLOAD(MENU_AT(0x218))->panel;
        panel_record_start_two_axis(record, 6, 4, -496.0f, 124.0f);
        panel_record_set_animation_state(record, 0xF, 0);
        *(u32 *)(global + 0x328) = 0x13;
        break;
    }
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x2FC) = 0;
            field_menu_screen = 2;
            field_menu_select_screen_record(2);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x2FC) = 0;
            field_menu_screen = 2;
            field_menu_select_screen_record(2);
        }
        break;
    }

    return 0;
}

/* --- 0x80173688: step the active record's selection input --- */

#define TASK_1A8 ((SkiesTask *)MENU_NODE(0x66))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id`
 * is the guest address at retail +0x10 + 4 * id, read through HOST() (the struct view
 * read 8-byte node words); node 0x66 is the struct's task_1A8 (retail +0x1A8).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Shows node 0x66's payload, then moves the record's selection (+0x04, previous in
 * +0x08) through menu_mask_next_enabled on the shoulder inputs 5/4 and plays sound 0, or confirms
 * (sound 2, returns 1) or cancels (sound 5, returns -1); returns 0 otherwise.
 */

/* Node 0x66, retail table +0x1A8. */

int confirm_screen_step_selection(void) {
    MenuPageRecord *record = MENU_PAGE();

    ((ConfirmScreenStepSelectionPayload *)TASK_SLOT0(TASK_1A8))->state_00 = 1;

    if (menu_input_fires(menu_pad_index, 5) != 0) {
        record->lists[0].previous = record->lists[0].selected;
        record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, 1, record->lists[0].selected, 0, 0x18);
        goto dispatch_zero;
    }

    if (menu_input_fires(menu_pad_index, 4) != 0) {
        record->lists[0].previous = record->lists[0].selected;
        record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, -1, record->lists[0].selected, 0, 0x18);
        goto dispatch_zero;
    }

    if (menu_input_fires(menu_pad_index, 2) != 0) {
        field_menu_resolve_resource_slot(2);
        return 1;
    }

    if (menu_input_fires(menu_pad_index, 1) != 0) {
        field_menu_resolve_resource_slot(5);
        return -1;
    }

    goto done;

dispatch_zero:
    field_menu_resolve_resource_slot(0);

done:
    return 0;
}

/* --- 0x8017379C: set up the skill selection table --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node word at each
 * retail offset is a guest address read through HOST() (the raw view read 8-byte
 * pointers there); a node is a host task (task.h), whose payload is slot 0 at host
 * +0x28, not raw +0x24; the 0xC0-byte node payload keeps its retail layout, so the
 * kind's record at +0xBC is a guest address read through HOST() (an 8-byte pointer there
 * reads past the block); the menu root field_menu_root is a host task (task.h), whose
 * holder is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Fills the 11 x 2 selector table as card_screen_fill_skill_table does and hands it to skill_table_copy_pairs with
 * the kind's record of node 0x82, then takes the record's mask (+0x58) into the
 * selection, selects its lowest set bit, clears +0x4C and publishes the selection flags
 * through menu_record_set_five_flags.
 */

void confirm_screen_setup_skill_table(void)
{
    ConfirmScreenSetupSkillTablePair table[11];
    MenuPageRecord *selection;
    void *state;
    s32 row;
    s32 column;
    s32 selector;
    s32 bit;

    selection = MENU_PAGE();
    state = MENU_PAYLOAD_BYTES(MENU_AT(0x218));
    state = HOST(*(GuestPtr *)((u8 *)state + 0xBC));

    for (row = 0; row < 11; row++) {
        for (column = 0; column < 2; column++) {
            field_menu_store_table_cell(table, row, column, -1);
        }
    }

    for (row = 0; row < 11; row++) {
        for (column = 0; column < 2; column++) {
            selector = row * 2 + column;
            if (flag_40f_test((s8)selector) != 0) {
                if (flag_425_test((s8)selector) != 0) {
                    field_menu_store_table_cell(table, row, 0, selector);
                } else {
                    field_menu_store_table_cell(table, row, 1, selector);
                }
            } else {
                field_menu_store_table_cell(table, row, column, -1);
            }
        }
    }

    skill_table_copy_pairs(state, table);

    selection->lists[0].enabled = *(u32 *)((u8 *)state + 0x58);
    for (bit = 0; bit < 32; bit++) {
        if (selection->lists[0].enabled & (1 << bit)) {
            selection->lists[0].selected = bit;
            break;
        }
    }
    selection->lists[4].enabled = 0;
    menu_record_set_five_flags(selection, 1, 0, 0, 0, 1);
}
