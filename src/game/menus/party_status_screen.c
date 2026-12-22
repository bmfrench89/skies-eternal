/*
 * party_status_screen: the party status screen.
 */

#include "task.h"
#include "menu_payload.h"
#include "menu_page.h"
#include "game_progress.h"
#include "field_menu_sprites2.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef unsigned short u16;
typedef signed int s32;

extern FieldMenuSprites2 *field_menu_sprites2;
extern u8 *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_sprite_group_queue(const void *source, int value, f32 first, f32 second, f32 third);
extern void field_menu_resolve_resource_slot(int slot);
extern int party_status_always_true(void);
extern void field_menu_tint_icon_by_member(s8 selector, void *resource);
extern int field_menu_ship_target_available(void);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(u32 *flags, s8 first_wide, s8 second_wide, s8 third_wide, s8 fourth_wide, s8 fifth_wide);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_set_animation_state(PanelRecord *record, u16 state, u16 delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern void panel_record_reset_to_lower(PanelRecord *record);
extern void panel_record_reset_to_upper(PanelRecord *record);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, unsigned int index);

int party_status_run_transitions(void);
void party_status_place_state_markers(void);
int party_status_input(void);
void party_status_set_targets(void);
void party_status_place_rows(void);
void party_status_animate_rows(void);
void party_status_place_rows_cursor(void);
void party_status_reset_rows(void);
void party_status_switch_nodes_on(void);
void party_status_give_member_icons(void);

/* --- 0x8018394C: run the party status screen's transitions --- */

/*
 * Departure from the decomp: the menu root field_menu_root is a host task (task.h) whose slot 0, the holder of the
 * selection state, is at host +0x28, not raw +0x24. The screen table's state words
 * (+0x2F4 .. +0x320) are scalars at their retail offsets and stay as they are.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * Dispatches the state word +0x2F8: 0 sets up the five element helpers and goes to 2;
 * 2 waits for field_menu_any_node_box_busy (or input 2/1, which ends it) and goes to 3; 3 runs
 * party_status_input and party_status_place_state_markers and goes to 0x18 on -1, 0x0C on 1; 0x0C refreshes the
 * rows and goes to 0x12; 0x12 waits likewise, then clears the state word the selection
 * (+0x04: 4, 5, other) names and publishes screen 0x0B, 2 or 3; 0x18 places the rows and
 * goes to 0x13, which waits likewise, clears +0x2F4 and publishes screen 0.
 */

int party_status_run_transitions(void)
{
    u8 *global;
    int result;

    global = ((u8 *)&menu_screen_table);

    switch (*(u32 *)(global + 0x2F8)) {
    case 0:
        party_status_switch_nodes_on();
        party_status_reset_rows();
        party_status_place_rows_cursor();
        party_status_set_targets();
        party_status_give_member_icons();
        *(u32 *)(global + 0x2F8) = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x2F8) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x2F8) = 3;
        }
        break;
    case 3:
        result = party_status_input();
        party_status_place_state_markers();
        switch (result) {
        case -1:
            *(u32 *)(global + 0x2F8) = 0x18;
            break;
        case 1:
            *(u32 *)(global + 0x2F8) = 0x0C;
            break;
        }
        break;
    case 12:
        party_status_animate_rows();
        *(u32 *)(global + 0x2F8) = 0x12;
        break;
    case 18:
        if (field_menu_any_node_box_busy() == 0) {
            MenuPageRecord *state = MENU_PAGE();
            int value = state->lists[0].selected;

            switch (value) {
            case 4:
                *(u32 *)(((u8 *)&menu_screen_table) + 0x320) = 0;
                field_menu_screen = 0x0B;
                field_menu_select_screen_record(0x0B);
                break;
            case 5:
                *(u32 *)(((u8 *)&menu_screen_table) + 0x2FC) = 0;
                field_menu_screen = 2;
                field_menu_select_screen_record(2);
                break;
            default:
                *(u32 *)(((u8 *)&menu_screen_table) + 0x300) = 0;
                field_menu_screen = 3;
                field_menu_select_screen_record(3);
                break;
            }
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            MenuPageRecord *state;
            int value;

            field_menu_release_node_boxes();
            state = MENU_PAGE();
            value = state->lists[0].selected;
            switch (value) {
            case 4:
                *(u32 *)(((u8 *)&menu_screen_table) + 0x320) = 0;
                field_menu_screen = 0x0B;
                field_menu_select_screen_record(0x0B);
                break;
            case 5:
                *(u32 *)(((u8 *)&menu_screen_table) + 0x2FC) = 0;
                field_menu_screen = 2;
                field_menu_select_screen_record(2);
                break;
            default:
                *(u32 *)(((u8 *)&menu_screen_table) + 0x300) = 0;
                field_menu_screen = 3;
                field_menu_select_screen_record(3);
                break;
            }
        }
        break;
    case 24:
        party_status_place_rows();
        *(u32 *)(global + 0x2F8) = 0x13;
        break;
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(((u8 *)&menu_screen_table) + 0x2F4) = 0;
            field_menu_screen = 0;
            field_menu_select_screen_record(0);
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(((u8 *)&menu_screen_table) + 0x2F4) = 0;
            field_menu_screen = 0;
            field_menu_select_screen_record(0);
        }
        break;
    }

    return 0;
}

/* --- 0x80183C54: place the two state markers on the selected element --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * the element nodes (ids 6 .. 10, retail +0x28 .. +0x38) are guest addresses, read
 * through HOST(); a node and the menu root field_menu_root are host tasks (task.h), whose
 * slot 0 (the payload; the root's state holder) is at host +0x28, not raw +0x24. The
 * depth state word +0x350 stays a scalar at its retail offset.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Picks the payload record (+8) of node 6 + the state's +0x44 (0..4), places sprite
 * groups 98 and 99 at the payload's +0x2C/+0x30 plus the retail offsets and draws each
 * through field_sprite_group_queue at the table's depth.
 */

void party_status_place_state_markers(void)
{
    PanelRecord *data;
    u8 *global;
    u8 *resource;
    int state;

    global = MENU_BYTES;
    state = MENU_PAGE()->lists[4].selected;

    switch (state) {
    case 0:
        data = &MENU_PAYLOAD(MENU_AT(0x28))->panel;
        break;
    case 1:
        data = &MENU_PAYLOAD(MENU_AT(0x2C))->panel;
        break;
    case 2:
        data = &MENU_PAYLOAD(MENU_AT(0x30))->panel;
        break;
    case 3:
        data = &MENU_PAYLOAD(MENU_AT(0x34))->panel;
        break;
    case 4:
        data = &MENU_PAYLOAD(MENU_AT(0x38))->panel;
        break;
    }

    resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 98);
    *(f32 *)(resource + 0x14) = 24.0f + data->top_right_x;
    *(f32 *)(resource + 0x18) = -16.0f + data->top_right_y;
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                *(f32 *)(global + 0x350));

    resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 99);
    *(f32 *)(resource + 0x14) = 272.0f + data->top_right_x;
    *(f32 *)(resource + 0x18) = -16.0f + data->top_right_y;
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                *(f32 *)(global + 0x350));
}

/* --- 0x80183D90: handle the party status screen's input --- */

#define ENTRY(id) ((SkiesTask *)MENU_NODE(id))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is
 * the guest address at retail +0x10 + 4 * id, read through HOST() (the struct view put
 * the nodes at host +0x10, 8 bytes each); a node is a host task (task.h) whose payload is
 * slot 0 at host +0x28, as the entry view already declares it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Inputs 5/4 step the selection (+0x04, through menu_mask_next_enabled over the mask +0x0C, 0..7)
 * and restyle the new and old rows (0x15/0x14); inputs 7/6 cycle the element column
 * (+0x44, 0..4) and the ship column (+0x14, 0..1), animating each member's old and new
 * element node (6 + 5 i + column) and the ship nodes (0x6C + column). Input 2 plays sound
 * 2 and returns 1, input 1 returns -1, inputs 0x11/0x10 select 5 and return 1; else 0.
 */

int party_status_input(void)
{
    int i;
    int value;
    int index;
    MenuPageRecord *record;
    u8 *ui_record;

    record = MENU_PAGE();

    if (menu_input_fires(menu_pad_index, 5) != 0) {
        record->lists[0].previous = record->lists[0].selected;
        record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, 1,
                                       record->lists[0].selected, 0, 7);
        goto dispatch;
    }

    if (menu_input_fires(menu_pad_index, 4) != 0) {
        record->lists[0].previous = record->lists[0].selected;
        record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, -1,
                                       record->lists[0].selected, 0, 7);
        goto dispatch;
    }

    if (menu_input_fires(menu_pad_index, 7) != 0) {
        record->lists[4].previous = record->lists[4].selected;
        record->lists[4].selected++;
        if (record->lists[4].selected >= 5) {
            record->lists[4].selected = 0;
        }
        record->lists[1].previous = record->lists[1].selected;
        record->lists[1].selected++;
        if (record->lists[1].selected >= 2) {
            record->lists[1].selected = 0;
        }
        goto animate;
    }

    if (menu_input_fires(menu_pad_index, 6) != 0) {
        record->lists[4].previous = record->lists[4].selected;
        record->lists[4].selected--;
        if (record->lists[4].selected < 0) {
            record->lists[4].selected = 4;
        }
        record->lists[1].previous = record->lists[1].selected;
        record->lists[1].selected--;
        if (record->lists[1].selected < 0) {
            record->lists[1].selected = 1;
        }
        goto animate;
    }

    if (menu_input_fires(menu_pad_index, 2) != 0) {
        field_menu_resolve_resource_slot(2);
        return 1;
    }

    if (menu_input_fires(menu_pad_index, 1) != 0) {
        return -1;
    }

    if (menu_input_fires(menu_pad_index, 0x11) == 0 &&
        menu_input_fires(menu_pad_index, 0x10) == 0) {
        goto done;
    }

    record->lists[0].previous = record->lists[0].selected;
    record->lists[0].selected = 5;
    field_menu_resolve_resource_slot(2);
    return 1;

dispatch:
    ui_record = ((u8 *)TASK_SLOT0(ENTRY((u32)record->lists[0].selected))) + 8;
    ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x15, 0);
    field_menu_resolve_resource_slot(4);
    ui_record = ((u8 *)TASK_SLOT0(ENTRY((u32)record->lists[0].previous))) + 8;
    ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x14, 0);
    goto done;

animate:
    for (i = 0;
         i < *(signed char *)((u8 *)&menu_screen_table + 0x0C);
         i++) {
        index = 6 + i * 5;
        value = i * 0x40 + 0x3D;
        ui_record = ((u8 *)TASK_SLOT0(ENTRY(record->lists[4].previous + index))) + 8;
        panel_record_finish_animation(ui_record);
        if (i == 0) {
            panel_record_start_two_axis(ui_record, 6, 4, 668.0f, (float)value);
        } else {
            panel_record_start_two_axis(ui_record, 6, -1, 668.0f, (float)value);
        }
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x0A, 0);

        ui_record = ((u8 *)TASK_SLOT0(ENTRY(record->lists[4].selected + index))) + 8;
        panel_record_finish_animation(ui_record);
        panel_record_start_two_axis(ui_record, 6, -1, 328.0f, (float)value);
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 5, 0);
    }

    if (field_menu_ship_target_available() != 0) {
        index = record->lists[1].previous + 0x6C;
        ui_record = ((u8 *)TASK_SLOT0(ENTRY(index))) + 8;
        panel_record_finish_animation(ui_record);
        panel_record_start_two_axis(ui_record, 6, -1, 668.0f, 317.0f);
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x0A, 0);

        index = record->lists[1].selected + 0x6C;
        ui_record = ((u8 *)TASK_SLOT0(ENTRY(index))) + 8;
        panel_record_finish_animation(ui_record);
        panel_record_start_two_axis(ui_record, 6, -1, 328.0f, 317.0f);
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 5, 0);
    }

done:
    return 0;
}

/* --- 0x801841DC: set the party status screen's selectable targets --- */

/*
 * Departure from the decomp: the menu root field_menu_root is a host task (task.h) whose slot 0, the holder
 * of the selection state, is at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * Builds the state's mask (+0x0C) from one bit per party member (the table's s8 count
 * +0x0C), 0x10 when field_menu_ship_target_available holds and 0x20 when party_status_always_true returns 1, sets +0x4C and
 * +0x1C to 0x1F and applies the flags through menu_record_set_five_flags.
 */

void party_status_set_targets(void)
{
    MenuPageRecord *state;
    s8 count;
    int i;
    u32 mask;

    state = MENU_PAGE();
    count = *(s8 *)(((u8 *)&menu_screen_table) + 0x0C);
    mask = 0;
    for (i = 0; i < count; i++) {
        mask |= 1u << i;
    }
    state->lists[0].enabled = mask;

    if (field_menu_ship_target_available() != 0) {
        state->lists[0].enabled |= 0x10;
    }
    if (party_status_always_true() == 1) {
        state->lists[0].enabled |= 0x20;
    }

    state->lists[4].enabled = 0x1F;
    state->lists[1].enabled = 0x1F;
    menu_record_set_five_flags(&state->lists[0].flags, 1, 0, 0, 0, 1);
}

/* --- 0x80184330: place the party status rows and markers --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the nodes it
 * reads by retail byte offset (+0x10 + 4 * id) are guest addresses, read through HOST()
 * (the decomp read 8 bytes there); a node and the menu root field_menu_root are host tasks
 * (task.h), whose slot 0 (the payload; the root's state holder) is at host +0x28, not
 * raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Places each payload record (+8) with panel_record_start_two_axis then panel_record_set_animation_state style 0x0F: the
 * member rows (nodes 0 .. count - 1) at x lbl_8034B210, y 0x3D + 0x40 i; when
 * field_menu_ship_target_available holds the ship row (node 4) and the selected ship column (node 0x6C +
 * the state's +0x14); the members' element nodes (6 + 5 i + the state's +0x44); and
 * when party_status_always_true returns 1, node 5.
 */

/* Places the menu row, selection and column markers. */
void party_status_place_rows(void)
{
    MenuPageRecord *state;
    u8 *global;
    int i;
    PanelRecord *record;

    state = MENU_PAGE();
    global = MENU_BYTES;

    for (i = 0; i < (s8)global[0x0C]; i++) {
        record = &MENU_PAYLOAD(MENU_AT(0x10 + i * 4))->panel;
        panel_record_start_two_axis(record, 6, 5, -348.0f, (f32)(i * 0x40 + 0x3D));
        panel_record_set_animation_state(record, 0x0F, (u16)i);
    }

    if (field_menu_ship_target_available() != 0) {
        record = &MENU_PAYLOAD(MENU_AT(0x20))->panel;
        panel_record_start_two_axis(record, 6, 5, -348.0f, 317.0f);
        panel_record_set_animation_state(record, 0x0F, 4);

        record = &MENU_PAYLOAD(MENU_AT(0x1C0 + state->lists[1].selected * 4))->panel;
        panel_record_start_two_axis(record, 6, 4, 668.0f, 317.0f);
        panel_record_set_animation_state(record, 0x0F, 4);
    }

    for (i = 0; i < (s8)global[0x0C]; i++) {
        record = &MENU_PAYLOAD(MENU_AT(0x10 + (state->lists[4].selected + (i * 5 + 6)) * 4))->panel;
        panel_record_start_two_axis(record, 6, -1, 668.0f, (f32)(i * 0x40 + 0x3D));
        panel_record_set_animation_state(record, 0x0F, (u16)i);
    }

    if (party_status_always_true() == 1) {
        record = &MENU_PAYLOAD(MENU_AT(0x24))->panel;
        panel_record_start_two_axis(record, 6, 5, -348.0f, 381.0f);
        panel_record_set_animation_state(record, 0x0F, 6);
    }
}

/* --- 0x80184558: animate the party status rows to the selection --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * node `id` is the guest address at retail +0x10 + 4 * id, read through HOST() (the
 * struct view put the nodes at host +0x10, 8 bytes each); a node and the menu root
 * field_menu_root are host tasks (task.h), whose slot 0 (the payload; the root's state
 * holder) is at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Animates each member row's payload record (+8): the selected one (the state's +0x04)
 * to the selected endpoint with mode 4, the others with mode 5 to y 61 + 64 i, all with
 * marker style 15. When field_menu_ship_target_available holds, the ship row (node 4) likewise and the ship
 * column node 0x6C + the state's +0x14; then the members' element nodes (6 + 5 i + the
 * state's +0x44) with mode -1; and node 5 when party_status_always_true returns 1.
 */

void party_status_animate_rows(void) {
    MenuPageRecord *state = MENU_PAGE();
    int i;
    PanelRecord *record;
    for (i = 0; i < *(signed char *)((u8 *)&menu_screen_table + 0x0C); i++) {
        record = &MENU_PAYLOAD(MENU_NODE(i))->panel;
        if (i == state->lists[0].selected) {
            panel_record_start_two_axis(record, 6, 4, -8.0f, 61.0f);
            ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 15, (unsigned short)i);
        } else {
            panel_record_start_two_axis(record, 6, 5, -348.0f, (float)(i * 64 + 61));
            ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 15, (unsigned short)i);
        }
    }
    if (field_menu_ship_target_available() != 0) {
        record = &MENU_PAYLOAD(MENU_NODE(4))->panel;
        if (state->lists[0].selected == 4) {
            panel_record_start_two_axis(record, 6, 4, -8.0f, 61.0f);
            ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 15, 4);
        } else {
            panel_record_start_two_axis(record, 6, 5, -348.0f, 317.0f);
            ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 15, 4);
        }
        record = &MENU_PAYLOAD(MENU_NODE(0x6C + state->lists[1].selected))->panel;
        panel_record_start_two_axis(record, 6, 5, 668.0f, 317.0f);
        ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 15, 4);
    }
    for (i = 0; i < *(signed char *)((u8 *)&menu_screen_table + 0x0C); i++) {
        record = &MENU_PAYLOAD(MENU_NODE(6 + i * 5 + state->lists[4].selected))->panel;
        panel_record_start_two_axis(record, 6, -1, 668.0f, (float)(i * 64 + 61));
        ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 15, (unsigned short)i);
    }
    if (party_status_always_true() == 1) {
        record = &MENU_PAYLOAD(MENU_NODE(5))->panel;
        panel_record_start_two_axis(record, 6, 5, -348.0f, 381.0f);
        ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 15, 6);
    }
}

/* --- 0x801847F0: place the party status rows and markers, cursor variant --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so the nodes it reads by retail byte offset (+0x10 + 4 * id) are
 * guest addresses, read through HOST() (the decomp read 8 bytes there); a node and the
 * menu root field_menu_root are host tasks (task.h), whose slot 0 (the payload; the root's
 * state holder) is at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Cursor variant of party_status_place_rows: places the menu rows, selection and column markers at
 * the alternate positions and gives the row under the cursor (state->cursor_04) the
 * highlighted style 0x0A instead of 0x0F.
 */

/*
 * Cursor variant of party_status_place_rows: places the menu rows, selection and column markers at the alternate positions and
 * gives the row under the cursor (state->cursor_04) the highlighted style 0x0A instead of 0x0F.
 */
void party_status_place_rows_cursor(void)
{
    MenuPageRecord *state;
    u8 *global;
    int i;
    PanelRecord *record;

    state = MENU_PAGE();
    global = MENU_BYTES;

    for (i = 0; i < (s8)global[0x0C]; i++) {
        record = &MENU_PAYLOAD(MENU_AT(0x10 + i * 4))->panel;
        panel_record_start_two_axis(record, 6, -1, -8.0f, (f32)(i * 0x40 + 0x3D));
        if (state->lists[0].selected == i) {
            panel_record_set_animation_state(record, 0x0A, (u16)i);
        } else {
            panel_record_set_animation_state(record, 0x0F, (u16)i);
        }
    }

    if (field_menu_ship_target_available() != 0) {
        record = &MENU_PAYLOAD(MENU_AT(0x20))->panel;
        panel_record_start_two_axis(record, 6, 4, -8.0f, 317.0f);
        if (state->lists[0].selected == 4) {
            panel_record_set_animation_state(record, 0x0A, 4);
        } else {
            panel_record_set_animation_state(record, 0x0F, 4);
        }

        record = &MENU_PAYLOAD(MENU_AT(0x1C0 + state->lists[1].selected * 4))->panel;
        panel_record_start_two_axis(record, 6, -1, 328.0f, 317.0f);
        panel_record_set_animation_state(record, 0x0F, 4);
    }

    for (i = 0; i < (s8)global[0x0C]; i++) {
        record = &MENU_PAYLOAD(MENU_AT(0x10 + (state->lists[4].selected + (i * 5 + 6)) * 4))->panel;
        panel_record_start_two_axis(record, 6, 4, 328.0f, (f32)(i * 0x40 + 0x3D));
        panel_record_set_animation_state(record, 0x0F, (u16)i);
    }

    if (party_status_always_true() == 1) {
        record = &MENU_PAYLOAD(MENU_AT(0x24))->panel;
        panel_record_start_two_axis(record, 6, 4, -8.0f, 381.0f);
        if (state->lists[0].selected == 5) {
            panel_record_set_animation_state(record, 0x0A, 5);
        } else {
            panel_record_set_animation_state(record, 0x0F, 5);
        }
    }
}

/* --- 0x80184A78: reset the party status rows to their start positions --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * node `id` is the guest address at retail +0x10 + 4 * id, read through HOST() (the
 * struct view put the nodes at host +0x10, 8 bytes each); a node is a host task
 * (task.h), whose payload is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Resets each member row's payload record (+8) (panel_record_reset_to_lower) and sets both its endpoint
 * pairs to (lbl_8034B210, 0x3D + 0x40 i); when field_menu_ship_target_available holds, the ship row (node 4)
 * and the ship column nodes 0x6C/0x6D (panel_record_reset_to_upper); each member's five element nodes
 * (6 + 5 i + j) at (lbl_8034B1FC, 0x3D + 0x40 i); and node 5 when party_status_always_true returns 1.
 */

void party_status_reset_rows(void)
{
    int i;
    int j;
    PanelRecord *record;
    float value;

    for (i = 0; i < *(signed char *)((u8 *)&menu_screen_table + 0x0C); i++) {
        record = &MENU_PAYLOAD(MENU_NODE(i))->panel;
        value = (float)(i * 0x40 + 0x3D);
        panel_record_reset_to_lower(record);
        panel_record_set_target(record, -348.0f, value);
        panel_record_set_position(record, -348.0f, value);
    }

    if (field_menu_ship_target_available() != 0) {
        record = &MENU_PAYLOAD(MENU_NODE(4))->panel;
        panel_record_reset_to_lower(record);
        panel_record_set_target(record, -348.0f, 317.0f);
        panel_record_set_position(record, -348.0f, 317.0f);

        record = &MENU_PAYLOAD(MENU_NODE(0x6C))->panel;
        panel_record_reset_to_upper(record);
        panel_record_set_target(record, 668.0f, 317.0f);
        panel_record_set_position(record, 668.0f, 317.0f);

        record = &MENU_PAYLOAD(MENU_NODE(0x6D))->panel;
        panel_record_reset_to_upper(record);
        panel_record_set_target(record, 668.0f, 317.0f);
        panel_record_set_position(record, 668.0f, 317.0f);
    }

    for (i = 0; i < *(signed char *)((u8 *)&menu_screen_table + 0x0C); i++) {
        for (j = 0; j < 5; j++) {
            record = &MENU_PAYLOAD(MENU_NODE(6 + i * 5 + j))->panel;
            value = (float)(i * 0x40 + 0x3D);
            panel_record_reset_to_upper(record);
            panel_record_set_target(record, 668.0f, value);
            panel_record_set_position(record, 668.0f, value);
        }
    }

    if (party_status_always_true() == 1) {
        record = &MENU_PAYLOAD(MENU_NODE(5))->panel;
        panel_record_set_target(record, -348.0f, 381.0f);
        panel_record_set_position(record, -348.0f, 381.0f);
    }
}

/* --- 0x80184CE8: switch the party status nodes on --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is
 * the guest address at retail +0x10 + 4 * id, read through HOST() (the struct view put
 * the nodes at host +0x10, 8 bytes each); a node is a host task (task.h), whose payload
 * is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * After field_menu_release_node_boxes_and_modes, sets the payload mode (+0x00) to 1 for each member row and its five
 * element nodes (6 + 5 i + j), for the ship row and ship column nodes (4, 0x6C, 0x6D)
 * when field_menu_ship_target_available holds, and for node 5 when party_status_always_true returns 1.
 */

void party_status_switch_nodes_on(void)
{
    int i;
    int j;
    MenuPayload *payload;

    field_menu_release_node_boxes_and_modes();
    for (i = 0; i < *(s8 *)((u8 *)&menu_screen_table + 0x0C); i++) {
        payload = MENU_PAYLOAD(MENU_NODE(i));
        payload->shown = 1;
        for (j = 0; j < 5; j++) {
            MENU_PAYLOAD(MENU_NODE(6 + i * 5 + j))->shown = 1;
        }
    }
    if (field_menu_ship_target_available() != 0) {
        MENU_PAYLOAD(MENU_NODE(4))->shown = 1;
        MENU_PAYLOAD(MENU_NODE(0x6C))->shown = 1;
        MENU_PAYLOAD(MENU_NODE(0x6D))->shown = 1;
    }
    if (party_status_always_true() == 1) {
        payload = MENU_PAYLOAD(MENU_NODE(5));
        payload->shown = 1;
    }
}

/* --- 0x80184E2C: give each party member's element node its member icon --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h),
 * so the element nodes it reads by retail byte offset (+0x30 + 0x14 i, node 8 + 5 i)
 * are guest addresses, read through HOST(); a node is a host task (task.h), whose
 * payload is slot 0 at host +0x28, not raw +0x24. The payload keeps its retail layout:
 * its draw state's first layer word array (+0x94) is a guest address, and its words
 * hold the guest addresses of sprite groups (sprite_file_find_group returns a host pointer).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * For each of the table's s8 count +0x0C members, picks sprite group 0x2B .. 0x30 by the
 * member index (game_progress + 0x328 + i; 0x2B for any other), tints it through
 * field_menu_tint_icon_by_member and stores it as word 1 of the node's first layer.
 */

void party_status_give_member_icons(void)
{
    void *resource;
    u8 *node;
    int selector;
    int i;

    for (i = 0; i < menu_screen_table.count_0C; i++) {
        node = (u8 *)MENU_AT(0x30 + i * 0x14);
        selector = *(s8 *)(((u8 *)&game_progress) + 0x328 + i);
        switch (selector) {
        case 0:
            resource = sprite_file_find_group(field_menu_sprites2, 0x2B);
            break;
        case 1:
            resource = sprite_file_find_group(field_menu_sprites2, 0x2C);
            break;
        case 2:
            resource = sprite_file_find_group(field_menu_sprites2, 0x2D);
            break;
        case 3:
            resource = sprite_file_find_group(field_menu_sprites2, 0x2E);
            break;
        case 4:
            resource = sprite_file_find_group(field_menu_sprites2, 0x2F);
            break;
        case 5:
            resource = sprite_file_find_group(field_menu_sprites2, 0x30);
            break;
        default:
            resource = sprite_file_find_group(field_menu_sprites2, 0x2B);
            break;
        }

        field_menu_tint_icon_by_member(selector, resource);
        ((u32 *)HOST(*(GuestPtr *)(MENU_PAYLOAD_BYTES(node) + 0x94)))[1] = GUEST(resource);
    }
}
