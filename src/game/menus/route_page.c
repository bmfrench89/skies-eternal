/*
 * route_page: the two-entry route page.
 */

#include "menu_payload.h"
#include "menu_page.h"

typedef signed short s16;

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;

typedef int (*RoutePageRefreshOptionsCallback)(void);

typedef struct RoutePageRefreshOptionsState {
    u32 flags_00;
    u32 pad_04[2];
    u32 flags_0C;
    unsigned char pad_10[0x3C];
    u32 field_4C;
} RoutePageRefreshOptionsState;

extern RoutePageRefreshOptionsCallback route_page_option_available[];
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_menu_resolve_resource_slot(int slot);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(u32 *flags, int first_wide, int second_wide, int third_wide, int fourth_wide, int fifth_wide);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_set_animation_state(PanelRecord *record, int state, u16 delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, f32 target_x, f32 target_y);
extern void panel_record_reset_to_lower(PanelRecord *record);

int route_page_run(void);
int route_page_step_cursor(void);
void route_page_refresh_options(void);
void route_page_setup_records(void);
void route_page_slide_records_out(void);
void route_page_slide_unselected_out(void);
void route_page_place_records_state1(void);
void route_page_place_records_state0(void);

/* --- 0x8017AB38: run the two-entry route page's state machine --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words
 * its byte view reads at retail +0x10 + 4 * id are guest addresses, read through MENU_AT();
 * its state words stay scalars at their retail offsets; a node's payload is its task's slot
 * 0, at host +0x28 (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES();
 * the menu root field_menu_root is a SkiesTask whose slot 0 (host +0x28) holds the page
 * state's holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Dispatches the state word +0x330: states 0/1 enable nodes 0x1A, 0x87 and 0x88, set the
 * two entries' +0x74 offsets and refresh the records (route_page_place_records_state0 and the entry placement,
 * or route_page_place_records_state1/route_page_setup_records), then route_page_refresh_options and state 2; states 2, 18 and 19 follow the
 * field_menu_any_node_box_busy/menu_input_fires confirm pattern; state 3 maps route_page_step_cursor's -1/1 to 24/12, which
 * run route_page_slide_records_out/route_page_slide_unselected_out; the exits pick field_menu_select_screen_record(0x10) (cursor rows 0/1, clearing
 * +0x334) or field_menu_select_screen_record(2) (clearing +0x2FC). Returns 0.
 */

static inline void route_page_run_place_entries(void)
{
    int i;
    PanelRecord *record;
    MenuPageRecord *cursor;

    cursor = MENU_PAGE();
    for (i = 0; i < 2; i++) {
        record = &MENU_PAYLOAD(MENU_AT(0x22C + i * 4))->panel;
        panel_record_start_two_axis(record, 6, 4, -8.0f, (f32)((i + 1) * 0x40 + 0x3D));
        if (cursor->lists[0].selected == i) {
            ((void (*)(void *, s16, u16))panel_record_set_animation_state)(record, 10, i);
        } else {
            ((void (*)(void *, s16, u16))panel_record_set_animation_state)(record, 15, i + 1);
        }
    }
}

int route_page_run(void)
{
    u8 *global;
    int result;

    global = MENU_BYTES;

    switch (*(u32 *)(global + 0x330)) {
    case 0:
        field_menu_release_node_boxes_and_modes();
        MENU_PAYLOAD(MENU_AT(0x78))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x22C))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x230))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x22C))->draw.depth = -5290.0f;
        MENU_PAYLOAD(MENU_AT(0x230))->draw.depth = -5140.0f;
        route_page_place_records_state0();
        route_page_run_place_entries();
        route_page_refresh_options();
        *(u32 *)(global + 0x330) = 2;
        break;
    case 1:
        field_menu_release_node_boxes_and_modes();
        MENU_PAYLOAD(MENU_AT(0x78))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x22C))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x230))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x22C))->draw.depth = -5290.0f;
        MENU_PAYLOAD(MENU_AT(0x230))->draw.depth = -5140.0f;
        route_page_place_records_state1();
        route_page_setup_records();
        route_page_refresh_options();
        *(u32 *)(global + 0x330) = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x330) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x330) = 3;
        }
        break;
    case 3:
        result = route_page_step_cursor();
        switch (result) {
        case -1:
            *(u32 *)(global + 0x330) = 0x18;
            break;
        case 1:
            *(u32 *)(global + 0x330) = 0x0C;
            break;
        }
        break;
    case 12:
        route_page_slide_unselected_out();
        *(u32 *)(global + 0x330) = 0x12;
        break;
    case 18:
        if (field_menu_any_node_box_busy() == 0) {
            MenuPageRecord *state = MENU_PAGE();
            int value = state->lists[0].selected;

            switch (value) {
            case 0:
                *(u32 *)(MENU_BYTES + 0x334) = 0;
                field_menu_screen = 0x10;
                field_menu_select_screen_record(0x10);
                break;
            case 1:
                *(u32 *)(MENU_BYTES + 0x334) = 0;
                field_menu_screen = 0x10;
                field_menu_select_screen_record(0x10);
                break;
            default:
                *(u32 *)(MENU_BYTES + 0x2FC) = 0;
                field_menu_screen = 2;
                field_menu_select_screen_record(2);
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
            case 0:
                *(u32 *)(MENU_BYTES + 0x334) = 0;
                field_menu_screen = 0x10;
                field_menu_select_screen_record(0x10);
                break;
            case 1:
                *(u32 *)(MENU_BYTES + 0x334) = 0;
                field_menu_screen = 0x10;
                field_menu_select_screen_record(0x10);
                break;
            default:
                *(u32 *)(MENU_BYTES + 0x2FC) = 0;
                field_menu_screen = 2;
                field_menu_select_screen_record(2);
                break;
            }
        }
        break;
    case 24:
        route_page_slide_records_out();
        *(u32 *)(global + 0x330) = 0x13;
        break;
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x2FC) = 0;
            field_menu_screen = 2;
            field_menu_select_screen_record(2);
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x2FC) = 0;
            field_menu_screen = 2;
            field_menu_select_screen_record(2);
        }
        break;
    }

    return 0;
}

/* --- 0x8017AFA0: step the route page's cursor and redraw its entries --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so its
 * nodes are the guest addresses at retail +0x10 + 4 * id (MENU_NODE()), where the decomp's
 * struct view had 8-byte pointers; the node view's payload pointer after `u8 pad_00[0x24]`
 * already sits at the host task's slot 0 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Inputs 5/4 step the cursor (menu_mask_next_enabled over the record's mask, 0..7), mark the new entry
 * (node 0x87 + cursor) 0x15 and the previous one 0x14, and call field_menu_resolve_resource_slot(4); input 2
 * calls field_menu_resolve_resource_slot(2) and returns 1, input 1 field_menu_resolve_resource_slot(5) and returns -1; otherwise
 * returns 0.
 */

int route_page_step_cursor(void)
{
    int index;
    u8 *ui_record;
    MenuPageRecord *record = MENU_PAGE();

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

    if (menu_input_fires(menu_pad_index, 2) != 0) {
        field_menu_resolve_resource_slot(2);
        return 1;
    }

    if (menu_input_fires(menu_pad_index, 1) != 0) {
        field_menu_resolve_resource_slot(5);
        return -1;
    }

    goto done;

dispatch:
    index = record->lists[0].selected + 0x87;
    ui_record = ((u8 *)TASK_SLOT0((SkiesTask *)MENU_NODE(index))) + 8;
    ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x15, 0);
    field_menu_resolve_resource_slot(4);
    index = record->lists[0].previous + 0x87;
    ui_record = ((u8 *)TASK_SLOT0((SkiesTask *)MENU_NODE(index))) + 8;
    ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x14, 0);

done:
    return 0;
}

/* --- 0x8017B0F8: refresh the route page's options --- */

/*
 * route_page_refresh_options: refresh the route page's options.
 *
 * Game: asks each of the screen's two option checks (route_page_option_available) whether its option is available
 *   and stores the answers as a bit mask, so unavailable options are greyed out.
 * In: none. Reads the active screen record (field_menu_root +0x24, first entry).
 * Out: none.
 * Side effects: writes the mask at record +0x0C, clears +0x4C and resets the record's five flags
 *   (menu_record_set_five_flags).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_page_refresh_options(void)
{
    int i;
    int index;
    u32 mask;
    RoutePageRefreshOptionsState *state;
    u32 bit;

    state = ((void *)MENU_PAGE());
    mask = 0;
    index = -1;
    i = 0;
    bit = 1;
    do {
        if (route_page_option_available[i]()) {
            mask |= bit << i;
            if (index != -1) {
                index = i;
            }
        }
        i++;
    } while (i < 2);
    state->flags_0C = mask;
    state->field_4C = 0;
    menu_record_set_five_flags(&state->flags_00, 1, 0, 0, 0, 1);
}

/* --- 0x8017B19C: set up the route page's entry and option records --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * node words its pointer-array view indexes by retail word (node id + 4) are guest
 * addresses, read through HOST(MENU_WORD()); a node's payload is its task's slot 0, at host
 * +0x28 (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the menu
 * root field_menu_root is a SkiesTask whose slot 0 (host +0x28) holds the page state's holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Configures node 0x1A's record (duration 6, mode -1, lbl_8034B040/lbl_8034B050, selector
 * 0), then nodes 0x87/0x88 with mode 4 and y = (i + 1) * 0x40 + 0x3D, selecting 0x0A for
 * the state's cursor row (+0x04) and 0x0F otherwise.
 */

void route_page_setup_records(void)
{
    int i;
    MenuPageRecord *state;
    PanelRecord *record;
    f32 value;

    state = MENU_PAGE();

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x1E)))->panel;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 61.0f);
    panel_record_set_animation_state(record, 0x0F, 0);

    for (i = 0; i < 2; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x8B + i)))->panel;
        value = (f32)((i + 1) * 0x40 + 0x3D);
        panel_record_start_two_axis(record, 6, 4, -8.0f, value);
        if (state->lists[0].selected == i) {
            panel_record_set_animation_state(record, 0x0A, (u16)i);
        } else {
            panel_record_set_animation_state(record, 0x0F, (u16)i);
        }
    }
}

/* --- 0x8017B2AC: slide the route page's entry and option records out --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node
 * words its pointer-array view indexes by retail word (node id + 4) are guest addresses,
 * read through HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28
 * (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the menu root
 * field_menu_root is a SkiesTask whose slot 0 (host +0x28) holds the page state's holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Configures node 0x1A's record (duration 6, mode -1), then nodes 0x87/0x88 with mode 5 and
 * y = (i + 1) * 0x40 + 0x3D, selector 0x0F on both branches of the cursor test.
 */

void route_page_slide_records_out(void)
{
    int i;
    MenuPageRecord *state;
    PanelRecord *record;
    float value;

    state = MENU_PAGE();

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x1E)))->panel;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 61.0f);
    panel_record_set_animation_state(record, 0x0F, 0);

    for (i = 0; i < 2; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x8B + i)))->panel;
        value = (float)(((i + 1) << 6) + 0x3D);
        panel_record_start_two_axis(record, 6, 5, -348.0f, value);
        if (state->lists[0].selected == i) {
            panel_record_set_animation_state(record, 0x0F, (unsigned short)i);
        } else {
            panel_record_set_animation_state(record, 0x0F, (unsigned short)i);
        }
    }
}

/* --- 0x8017B3BC: slide the route page's unselected option out --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words
 * its pointer-array view indexes by retail word (node id + 4) are guest addresses, read
 * through HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28
 * (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES(); the menu root
 * field_menu_root is a SkiesTask whose slot 0 (host +0x28) holds the page state's holder.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Configures node 0x1A's record (mode -1, lbl_8034B054/lbl_8034B050), then nodes 0x87/0x88:
 * the state's cursor row (+0x04) gets mode 4 and lbl_8034B040/lbl_8034B050, the other mode
 * 5 and y = (i + 1) * 0x40 + 0x3D; both selector 0x0F.
 */

void route_page_slide_unselected_out(void)
{
    int i;
    MenuPageRecord *state;
    PanelRecord *record;
    float value;

    state = MENU_PAGE();

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x1E)))->panel;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    for (i = 0; i < 2; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x8B + i)))->panel;
        value = (float)(((i + 1) << 6) + 0x3D);
        if (i == state->lists[0].selected) {
            panel_record_start_two_axis(record, 6, 4, -8.0f, 61.0f);
            panel_record_set_animation_state(record, 0xF, (unsigned short)i);
        } else {
            panel_record_start_two_axis(record, 6, 5, -348.0f, value);
            panel_record_set_animation_state(record, 0xF, (unsigned short)i);
        }
    }
}

/* --- 0x8017B4E4: place the route page's records for the state-1 transition --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * the node words its pointer-array view indexes by retail word (node id + 4) are guest
 * addresses, read through HOST(MENU_WORD()); a node's payload is its task's slot 0, at host
 * +0x28 (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Applies the lbl_8034B054/lbl_8034B050 pair to node 0x1A's record, then resets the records
 * of nodes 0x87/0x88 (panel_record_reset_to_lower) and places them at y = 0x7D and 0xBD through
 * panel_record_set_target/panel_record_set_position.
 */

void route_page_place_records_state1(void)
{
    int i;
    u8 *node;
    PanelRecord *record;
    float value;

    node = HOST(MENU_WORD(0x1E));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_set_target(record, -348.0f, 61.0f);
    panel_record_set_position(record, -348.0f, 61.0f);

    for (i = 0; i < 2; i++) {
        node = HOST(MENU_WORD(0x8B + i));
        record = &MENU_PAYLOAD(node)->panel;
        value = (float)(((i + 1) << 6) + 0x3D);
        panel_record_reset_to_lower(record);
        panel_record_set_target(record, -348.0f, value);
        panel_record_set_position(record, -348.0f, value);
    }
}

/* --- 0x8017B5EC: place the route page's records for the state-0 transition --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * the node words its pointer-array view indexes by retail word (node id + 4) are guest
 * addresses, read through HOST(MENU_WORD()); a node's payload is its task's slot 0, at host
 * +0x28 (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Applies the lbl_8034B040/lbl_8034B050 pair to node 0x1A's record, then resets the records
 * of nodes 0x87/0x88 (panel_record_reset_to_lower) and places them at y = 0x7D and 0xBD through
 * panel_record_set_target/panel_record_set_position.
 */

void route_page_place_records_state0(void)
{
    int i;
    u8 *node;
    PanelRecord *record;
    float value;

    node = HOST(MENU_WORD(0x1E));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_set_target(record, -8.0f, 61.0f);
    panel_record_set_position(record, -8.0f, 61.0f);

    for (i = 0; i < 2; i++) {
        node = HOST(MENU_WORD(0x8B + i));
        record = &MENU_PAYLOAD(node)->panel;
        value = (float)(((i + 1) << 6) + 0x3D);
        panel_record_reset_to_lower(record);
        panel_record_set_target(record, -348.0f, value);
        panel_record_set_position(record, -348.0f, value);
    }
}
