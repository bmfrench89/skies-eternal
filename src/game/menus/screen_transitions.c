/*
 * screen_transitions: a menu screen's transitions and the transition screen.
 */

#include "menu_payload.h"
#include "task.h"
#include "menu_page.h"
#include "field_menu_sprites2.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef float f32;
typedef signed int s32;
typedef signed char s8;
typedef unsigned short u16;

typedef struct TransitionScreenInputPayload {
    u8 pad_00[8];
    u8 record_08[0x6C];
    f32 offset_74;
} TransitionScreenInputPayload;


extern u8 menu_page_records[];
extern FieldMenuSprites2 *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_sprite_group_queue(const void *source, int value, f32 first, f32 second, f32 third);
extern void field_menu_resolve_resource_slot(s32 sound);
extern int transition_screen_always_false(void);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int index);
extern void menu_record_set_five_flags(u32 *flags, s8 first_wide, s8 second_wide, s8 third_wide, s8 fourth_wide, s8 fifth_wide);
extern void panel_record_set_brightness(PanelRecord *record, float scale);
extern void panel_record_set_dimming(PanelRecord *record, u8 enabled);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern s32 menu_mask_next_enabled(u32 list, s32 step, s32 index, s32 unused, s32 limit);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_set_animation_state(PanelRecord *record, int state, u16 delay);
extern void panel_record_start_two_axis(PanelRecord *record, s32 duration, s32 sound, f32 target_x, f32 target_y);
extern void panel_record_reset_to_lower(PanelRecord *record);
extern void panel_record_reset_to_upper(PanelRecord *record);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, u32 index);

void transition_screen_show_state0_records(void);
int transition_screen_run(void);
void transition_screen_place_page_markers(void);
s32 transition_screen_input(void);
void transition_screen_init_state(void);
void transition_screen_slide_out_confirm(void);
void transition_screen_slide_out_cancel(void);
void transition_screen_slide_in(void);
void transition_screen_place_records(void);
void transition_screen_show_records(void);

/* --- 0x8017E174: show the state-0 screen's records --- */

#define TRANSITION_SCREEN_SHOW_STATE0_RECORDS_NODE(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so word k (node k - 4) of
 * its pointer-array view is the node's guest address, read through HOST() where the
 * decomp read an 8-byte pointer at host +8k. The node view already puts the payload at
 * host +0x28 (task slot 0).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * After field_menu_release_node_boxes_and_modes, sets the mode word +0x00 of the payloads at words 8, +0x1E4 + 0x7C
 * (menu_page_records), 0x72, 0x73, the eight rows at words 0x7E..0x85 and 0x64 to 1, resetting
 * each row's record (panel_record_set_dimming(record, 1), panel_record_set_brightness with lbl_8034B100).
 */

/* The node at retail word k of the screen table. */

void transition_screen_show_state0_records(void)
{
    int i;
    u8 *record;

    field_menu_release_node_boxes_and_modes();

    *(u32 *)((u8 *)TASK_SLOT0(TRANSITION_SCREEN_SHOW_STATE0_RECORDS_NODE(8))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(TRANSITION_SCREEN_SHOW_STATE0_RECORDS_NODE(*(u32 *)(menu_page_records + 0x1E4) + 0x7C))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(TRANSITION_SCREEN_SHOW_STATE0_RECORDS_NODE(0x72))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(TRANSITION_SCREEN_SHOW_STATE0_RECORDS_NODE(0x73))) = 1;

    for (i = 0; i < 8; i++) {
        *(u32 *)((u8 *)TASK_SLOT0(TRANSITION_SCREEN_SHOW_STATE0_RECORDS_NODE(0x7E + i))) = 1;
        record = ((u8 *)TASK_SLOT0(TRANSITION_SCREEN_SHOW_STATE0_RECORDS_NODE(0x7E + i))) + 8;
        panel_record_set_dimming(record, 1);
        panel_record_set_brightness((float *)record, 0.7f);
    }

    *(u32 *)((u8 *)TASK_SLOT0(TRANSITION_SCREEN_SHOW_STATE0_RECORDS_NODE(0x64))) = 1;
}

/* --- 0x8017E260: menu screen transitions --- */

/*
 * Departure from the decomp: the menu
 * root field_menu_root is a host task (task.h) whose slot 0, the holder of the selection
 * state, is at host +0x28, not raw +0x24 (as party_status_run_transitions and confirm_screen_setup_skill_table read it). The
 * screen table's state words (word 0xC1, words 0xBD + k) are scalars at their retail
 * offsets and stay as they are.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * Dispatches the state word 0xC1: 0 sets up the four helpers and goes to 2; 2 waits for
 * field_menu_any_node_box_busy (or input 2/1, which ends it) and goes to 3; 3 runs transition_screen_input and
 * transition_screen_place_page_markers and goes to 0x18 on -1, 0x0C on 1; 0x0C refreshes the rows and goes to
 * 0x12; 0x12 waits likewise, then clears state word 0xBD + 0x0B and publishes screen
 * 0x0B (every selection +0x04 gives 0x0B); 0x18 places the rows and goes to 0x13, which
 * waits likewise, clears word 0xBE and publishes screen 1.
 */

/*
 * transition_screen_run: runs a menu screen's transitions.
 *
 * Game: a menu screen's open, refresh and close steps (which screen is not recorded; it publishes
 *   screens 0x0B and 1).
 * In: none; the menu root field_menu_root (slot 0 holds the selection state) and the screen table's
 *   state words 0xC1 and 0xBD + k.
 * Out: the transition's result (not traced).
 * Side effects: steps state word 0xC1 through 0, 2, 3, 0x0C, 0x12, 0x18 and 0x13, clearing state
 *   words and publishing the next screen.
 * Confirmed: read from code. It was one of the 4 overrides that already compiled to the decomp's
 *   IR (retired in PR #54, the development notes), then came back to read
 *   slot 0 at host +0x28 in the never-run audit (PR #85).
 */
int transition_screen_run(void)
{
    MenuPageRecord *state = MENU_PAGE();

    switch (((u32 *)&menu_screen_table)[0xC1]) {
    case 0:
        transition_screen_init_state();
        transition_screen_show_records();
        transition_screen_place_records();
        transition_screen_slide_in();
        ((u32 *)&menu_screen_table)[0xC1] = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            ((u32 *)&menu_screen_table)[0xC1] = 3;
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            ((u32 *)&menu_screen_table)[0xC1] = 3;
        }
        break;
    case 3:
    {
        int result = transition_screen_input();

        transition_screen_place_page_markers();
        switch (result) {
        case -1:
            ((u32 *)&menu_screen_table)[0xC1] = 24;
            break;
        case 1:
            ((u32 *)&menu_screen_table)[0xC1] = 12;
            break;
        }
        break;
    }
    case 12:
        transition_screen_slide_out_confirm();
        ((u32 *)&menu_screen_table)[0xC1] = 18;
        break;
    case 18:
    {
        int next;

        switch (state->lists[0].selected) {
        case 0:
            next = 0x0B;
            break;
        case 1:
            next = 0x0B;
            break;
        case 2:
            next = 0x0B;
            break;
        default:
            next = 0x0B;
            break;
        }
        if (field_menu_any_node_box_busy() == 0) {
            field_menu_screen = next;
            ((u32 *)&menu_screen_table)[next + 0xBD] = 0;
            field_menu_select_screen_record(next);
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            field_menu_screen = next;
            ((u32 *)&menu_screen_table)[next + 0xBD] = 0;
            field_menu_select_screen_record(next);
        }
        break;
    }
    case 24:
        transition_screen_slide_out_cancel();
        ((u32 *)&menu_screen_table)[0xC1] = 19;
        break;
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            ((u32 *)&menu_screen_table)[0xBE] = 0;
            field_menu_screen = 1;
            field_menu_select_screen_record(1);
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            ((u32 *)&menu_screen_table)[0xBE] = 0;
            field_menu_screen = 1;
            field_menu_select_screen_record(1);
        }
        break;
    }

    return 0;
}

/* --- 0x8017E4E4: place the transition screen's page markers --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node
 * words +0x1F8/+0x20C its byte view reads are guest addresses, read through MENU_AT(); a
 * node's payload is its task's slot 0, at host +0x28 (SkiesTask, task.h), where the
 * decomp read raw +0x24. The menu root field_menu_root is a SkiesTask too: its slot 0 holds
 * the holder of the screen state (a menu_page_records record, field_menu_select_screen_record), read there. The
 * table's alpha word +0x350 is a scalar at its retail offset.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Takes the first row of the current page (state +0x24: node 0x7A for page 0, 0x7F for
 * page 1) and places sprite groups 0x62 and 0x63 of field_menu_sprites2 beside it (origin +0x14
 * and +0x18 from the row's box origin, payload +0x2C/+0x30), drawing each with
 * field_sprite_group_queue at the table's alpha +0x350. Another page leaves the row unassigned, as
 * retail does.
 */

void transition_screen_place_page_markers(void)
{
    MenuPageRecord *state;
    PanelRecord *record;
    u8 *resource;
    u8 *global;
    f32 value;
    f32 position;

    state = MENU_PAGE();
    global = MENU_BYTES;
    switch (state->lists[2].selected) {
    case 0:
        value = -64.0f;
        record = &MENU_PAYLOAD(MENU_AT(0x1F8))->panel;
        break;
    case 1:
        value = -64.0f;
        record = &MENU_PAYLOAD(MENU_AT(0x20C))->panel;
        break;
    }

    resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x62);
    *(f32 *)(resource + 0x14) = 24.0f + record->top_right_x;
    position = -16.0f + record->top_right_y;
    *(f32 *)(resource + 0x18) = position + value;
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                *(f32 *)(global + 0x350));

    resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x63);
    *(f32 *)(resource + 0x14) = 272.0f + record->top_right_x;
    position = -16.0f + record->top_right_y;
    *(f32 *)(resource + 0x18) = position + value;
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                *(f32 *)(global + 0x350));
}

/* --- 0x8017E5FC: run the transition screen's input --- */

#define TRANSITION_SCREEN_INPUT_NODE(address) ((SkiesTask *)HOST(address))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so its node words are
 * guest addresses (GuestPtr, read through HOST()) where the decomp's table view declared
 * 8-byte pointers; the node view already puts the payload at host +0x28 (task slot 0).
 * The menu root field_menu_root is a host task (SkiesTask, task.h) whose slot 0, the holder
 * of the screen state, is at host +0x28, not raw +0x24. The state is a menu_page_records
 * record (field_menu_select_screen_record), retail data at its retail layout: its words +0x0C and +0x2C are
 * the cursor and page masks menu_mask_next_enabled takes as u32 (the decomp declared them `void *`,
 * which moved every field after +0x0C), so they are u32 here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Mode 6 (+0x6C) does nothing. Inputs 5/4 step the cursor +0x04 within mask +0x0C
 * (menu_mask_next_enabled, previous at +0x08) and, when it moved, highlight the new option (node
 * 0x78 + cursor, panel_record_set_animation_state 0x15) and restore the old one (0x14) around sound 4. Inputs
 * 7/6 step the page +0x24 within mask +0x2C (previous at +0x28), slide the new page's
 * rows in (page 0: nodes 0x7A..0x7E, page 1: 0x7F..0x81; float +0x74 raised by
 * lbl_8034B124), the previous page's out, and play sound 4. Input 2 returns 1 (sound 2),
 * input 1 returns -1 (sound 5); otherwise 0.
 */

/* The node whose guest address a screen table word holds. */

static inline void transition_screen_input_select(MenuPageRecord *state)
{
    s32 slot = state->lists[0].selected + 0x78;
    GuestPtr *nodes = menu_screen_table.nodes_10;

    ((void (*)(void *, s32, s32))panel_record_set_animation_state)(((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(nodes[slot])))->record_08, 0x15, 0);
    field_menu_resolve_resource_slot(4);
    slot = state->lists[0].previous + 0x78;
    ((void (*)(void *, s32, s32))panel_record_set_animation_state)(((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(nodes[slot])))->record_08, 0x14, 0);
}

static inline void transition_screen_input_hide_page(s32 page)
{
    s32 i;
    GuestPtr *node;
    u8 *record;

    switch (page) {
    case 0:
        for (i = 0; i < 5; i++) {
            node = &menu_screen_table.nodes_10[0x7A + i];
            record = ((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(*node)))->record_08;
            panel_record_finish_animation(record);
            panel_record_start_two_axis(record, 6, -1, 668.0f, (f32)((i + 1) * 0x40 + 0x3D));
            ((void (*)(void *, s32, s32))panel_record_set_animation_state)(record, 10, 0);
            ((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(*node)))->offset_74 -= 150.0f;
        }
        break;
    case 1:
        for (i = 0; i < 3; i++) {
            node = &menu_screen_table.nodes_10[0x7F + i];
            record = ((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(*node)))->record_08;
            panel_record_finish_animation(record);
            panel_record_start_two_axis(record, 6, -1, 668.0f, (f32)((i + 1) * 0x40 + 0x3D));
            ((void (*)(void *, s32, s32))panel_record_set_animation_state)(record, 10, 0);
            ((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(*node)))->offset_74 -= 150.0f;
        }
        break;
    }
}

s32 transition_screen_input(void)
{
    MenuPageRecord *state = MENU_PAGE();

    if (state->mode == 6) {
        goto done;
    }
    if (menu_input_fires(menu_pad_index, 5) != 0) {
        state->lists[0].previous = state->lists[0].selected;
        state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, 1, state->lists[0].selected, 0, 7);
        if (state->lists[0].selected != state->lists[0].previous) {
            goto changed;
        }
        goto done;
    }
    if (menu_input_fires(menu_pad_index, 4) != 0) {
        state->lists[0].previous = state->lists[0].selected;
        state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, -1, state->lists[0].selected, 0, 7);
        if (state->lists[0].selected != state->lists[0].previous) {
            goto changed;
        }
        goto done;
    }
    if (menu_input_fires(menu_pad_index, 7) != 0) {
        state->lists[2].previous = state->lists[2].selected;
        state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, 1, state->lists[2].selected, 0, 7);
        goto pages;
    }
    if (menu_input_fires(menu_pad_index, 6) != 0) {
        state->lists[2].previous = state->lists[2].selected;
        state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, -1, state->lists[2].selected, 0, 7);
        goto pages;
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

changed:
    transition_screen_input_select(state);
    goto done;

pages:
    switch (state->lists[2].selected) {
    case 0:
        {
            u8 *record;
            GuestPtr *node;
            s32 i;

            for (i = 0; i < 5; i++) {
                node = &menu_screen_table.nodes_10[0x7A + i];
                record = ((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(*node)))->record_08;
                panel_record_finish_animation(record);
                panel_record_reset_to_upper(record);
                panel_record_start_two_axis(record, 6, -1, 328.0f, (f32)((i + 1) * 0x40 + 0x3D));
                ((void (*)(void *, s32, s32))panel_record_set_animation_state)(record, 5, 0);
                ((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(*node)))->offset_74 += 150.0f;
            }
        }
        break;
    case 1:
        {
            s32 i;
            u8 *record;
            GuestPtr *node;

            for (i = 0; i < 3; i++) {
                node = &menu_screen_table.nodes_10[0x7F + i];
                record = ((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(*node)))->record_08;
                panel_record_finish_animation(record);
                panel_record_reset_to_upper(record);
                panel_record_start_two_axis(record, 6, -1, 328.0f, (f32)((i + 1) * 0x40 + 0x3D));
                ((void (*)(void *, s32, s32))panel_record_set_animation_state)(record, 5, 0);
                ((TransitionScreenInputPayload *)TASK_SLOT0(TRANSITION_SCREEN_INPUT_NODE(*node)))->offset_74 += 150.0f;
            }
        }
        break;
    }
    transition_screen_input_hide_page(state->lists[2].previous);
    field_menu_resolve_resource_slot(4);
done:
    return 0;
}

/* --- 0x8017EAEC: initialise the transition screen's state --- */

#define PAYLOAD(k) MENU_PAYLOAD_BYTES(HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k
 * (node k - 4) is the node's guest address, read through HOST() where the decomp read an
 * 8-byte pointer at host +8k; a node's payload is its task's slot 0, at host +0x28
 * (SkiesTask, task.h), where the decomp read raw +0x24. The menu root field_menu_root is a
 * SkiesTask too: its slot 0 holds the holder of the screen state (a menu_page_records record,
 * field_menu_select_screen_record), read there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Clears the state's cursor (+0x04) and previous cursor (+0x08), sets its mask +0x0C to
 * 3 when transition_screen_always_false returns 1 (it never does) and 1 otherwise, and its page mask +0x2C
 * to 3, sets the state's flags with menu_record_set_five_flags(state, 1, 0, 0, 0, 1) and sets the float
 * +0x74 of the eight rows at words 0x7E..0x85 to lbl_8034B138.
 */

/* The payload of the node at retail word k of the screen table. */

void transition_screen_init_state(void)
{
    int i;
    MenuPageRecord *state;

    state = MENU_PAGE();
    state->lists[0].selected = 0;
    state->lists[0].previous = 0;
    if (transition_screen_always_false() == 1) {
        state->lists[0].enabled = 3;
    } else {
        state->lists[0].enabled = 1;
    }
    state->lists[2].enabled = 3;
    menu_record_set_five_flags(&state->lists[0].flags, 1, 0, 0, 0, 1);

    for (i = 0; i < 8; i++) {
        *(float *)(PAYLOAD(0x7E + i) + 0x74) =
            -6190.0f;
    }
}

/* --- 0x8017EBD8: slide the transition screen's records out after a confirm --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so word k (node k - 4) is the node's guest address, read through
 * HOST() where the decomp read an 8-byte pointer at host +8k; a node's payload is its
 * task's slot 0, at host +0x28 (SkiesTask, task.h), where the decomp read raw +0x24. The
 * menu root field_menu_root is a SkiesTask too: its slot 0 holds the holder of the screen
 * state (a menu_page_records record, field_menu_select_screen_record), read there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Starts the slide (panel_record_start_two_axis, then panel_record_set_animation_state with 0xF) of word 8, of the two
 * options at words 0x7C/0x7D present in the state's mask +0x0C (the selected one at
 * +0x04 to lbl_8034B144, the other back to its row), of word 0x70 and of the current
 * page's rows (page +0x24: five from word 0x7E or three from word 0x83, reset first),
 * lowering each row's float +0x74 by lbl_8034B124.
 */

/* The payload of the node at retail word k of the screen table. */

void transition_screen_slide_out_confirm(void)
{
    s32 i;
    s32 base;
    s32 count;
    s32 offset;
    MenuPageRecord *state;
    void *record;

    state = MENU_PAGE();

    record = PAYLOAD(8) + 8;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    for (i = 0; i < 2; i++) {
        if ((state->lists[0].enabled & (1 << i)) != 0) {
            record = PAYLOAD(0x7C + i) + 8;
            if (i == state->lists[0].selected) {
                panel_record_start_two_axis(record, 6, -1, -8.0f,
                            125.0f);
                panel_record_set_animation_state(record, 0xF, i + 2);
            } else {
                panel_record_start_two_axis(record, 6, -1, -348.0f,
                            (f32)((i + 1) * 0x40 + 0x3D));
                panel_record_set_animation_state(record, 0xF, i + 2);
            }
        }
    }

    record = PAYLOAD(0x70) + 8;
    panel_record_start_two_axis(record, 6, -1, 668.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    switch (state->lists[2].selected) {
    case 0:
        base = 0x7A;
        count = 5;
        offset = 1;
        break;
    case 1:
        base = 0x7F;
        count = 3;
        offset = 1;
        break;
    }

    for (i = 0; i < count; i++) {
        record = PAYLOAD(base + i + 4) + 8;
        panel_record_reset_to_lower(record);
        panel_record_start_two_axis(record, 6, 5, 668.0f,
                    (f32)((offset + i) * 0x40 + 0x3D));
        panel_record_set_animation_state(record, 0xF, i + offset);
        *(f32 *)(PAYLOAD(base + i + 4) + 0x74) -=
            150.0f;
    }
}

/* --- 0x8017EE48: slide the transition screen's records out after a cancel --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so word k (node k - 4) is the node's guest address, read through
 * HOST() where the decomp read an 8-byte pointer at host +8k; a node's payload is its
 * task's slot 0, at host +0x28 (SkiesTask, task.h), where the decomp read raw +0x24. The
 * menu root field_menu_root is a SkiesTask too: its slot 0 holds the holder of the screen
 * state (a menu_page_records record, field_menu_select_screen_record), read there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Like transition_screen_slide_out_confirm without the selection: starts the slide of word 8, of the two options
 * at words 0x7C/0x7D present in the state's mask +0x0C, of word 0x70 and of the current
 * page's rows (page +0x24: five from word 0x7E or three from word 0x83, reset first),
 * raising each row's float +0x74 by lbl_8034B124.
 */

/* The payload of the node at retail word k of the screen table. */

void transition_screen_slide_out_cancel(void)
{
    s32 i;
    s32 base;
    s32 count;
    s32 offset;
    MenuPageRecord *state;
    void *record;

    state = MENU_PAGE();

    record = PAYLOAD(8) + 8;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    for (i = 0; i < 2; i++) {
        if ((state->lists[0].enabled & (1 << i)) != 0) {
            record = PAYLOAD(0x7C + i) + 8;
            panel_record_start_two_axis(record, 6, -1, -348.0f,
                        (f32)((i + 1) * 0x40 + 0x3D));
            panel_record_set_animation_state(record, 0xF, i + 2);
        }
    }

    record = PAYLOAD(0x70) + 8;
    panel_record_start_two_axis(record, 6, -1, 668.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    switch (state->lists[2].selected) {
    case 0:
        base = 0x7A;
        count = 5;
        offset = 1;
        break;
    case 1:
        base = 0x7F;
        count = 3;
        offset = 1;
        break;
    }

    for (i = 0; i < count; i++) {
        record = PAYLOAD(base + i + 4) + 8;
        panel_record_reset_to_lower(record);
        panel_record_start_two_axis(record, 6, 5, 668.0f,
                    (f32)((offset + i) * 0x40 + 0x3D));
        panel_record_set_animation_state(record, 0xF, i + offset);
        *(f32 *)(PAYLOAD(base + i + 4) + 0x74) +=
            150.0f;
    }
}

/* --- 0x8017F07C: slide the transition screen's records in --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k
 * (node k - 4) is the node's guest address, read through HOST() where the decomp read an
 * 8-byte pointer at host +8k; a node's payload is its task's slot 0, at host +0x28
 * (SkiesTask, task.h), where the decomp read raw +0x24. The menu root field_menu_root is a
 * SkiesTask too: its slot 0 holds the holder of the screen state (a menu_page_records record,
 * field_menu_select_screen_record), read there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Starts the slide (panel_record_start_two_axis, then panel_record_set_animation_state) of word 8, of the two options at
 * words 0x7C/0x7D present in the state's mask +0x0C (the cursor +0x04 highlighted with
 * 0xA), of word 0x70, of the current page's rows (page +0x24: five from word 0x7E or
 * three from word 0x83, reset first; float +0x74 raised by lbl_8034B124) and of word
 * 0x64.
 */

/* The payload of the node at retail word k of the screen table. */

void transition_screen_slide_in(void)
{
    s32 i;
    s32 base;
    s32 count;
    s32 offset;
    MenuPageRecord *state;
    void *record;

    state = MENU_PAGE();

    record = PAYLOAD(8) + 8;
    panel_record_start_two_axis(record, 6, -1, -8.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    for (i = 0; i < 2; i++) {
        if ((state->lists[0].enabled & (1 << i)) != 0) {
            record = PAYLOAD(0x7C + i) + 8;
            panel_record_start_two_axis(record, 6, -1, -8.0f,
                        (f32)((i + 1) * 0x40 + 0x3D));
            if (state->lists[0].selected == i) {
                panel_record_set_animation_state(record, 0xA, i + 1);
            } else {
                panel_record_set_animation_state(record, 0xF, i + 4);
            }
        }
    }

    record = PAYLOAD(0x70) + 8;
    panel_record_start_two_axis(record, 6, -1, 328.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    switch (state->lists[2].selected) {
    case 0:
        base = 0x7A;
        count = 5;
        offset = 1;
        break;
    case 1:
        base = 0x7F;
        count = 3;
        offset = 1;
        break;
    }

    for (i = 0; i < count; i++) {
        record = PAYLOAD(base + i + 4) + 8;
        panel_record_reset_to_lower(record);
        panel_record_start_two_axis(record, 6, 4, 328.0f,
                    (f32)((offset + i) * 0x40 + 0x3D));
        panel_record_set_animation_state(record, 0xF, i + offset);
        *(f32 *)(PAYLOAD(base + i + 4) + 0x74) +=
            150.0f;
    }

    record = PAYLOAD(0x64) + 8;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x8017F310: place the transition screen's records --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k (node k
 * - 4) is the node's guest address, read through HOST() where the decomp read an 8-byte
 * pointer at host +8k; a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h), where the decomp read raw +0x24. The menu root field_menu_root is a SkiesTask
 * too: its slot 0 holds the holder of the screen state (a menu_page_records record,
 * field_menu_select_screen_record), read there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Moves and anchors (panel_record_set_target then panel_record_set_position) the record of the selected member
 * (word menu_page_records +0x7C + 4), the two options at words 0x7C/0x7D present in the
 * state's mask +0x0C, word 0x70 and the eight rows at words 0x7E..0x85 (y = 0x3D + 0x40
 * (i + 1) in a column of five and one of three).
 */

/* The payload of the node at retail word k of the screen table. */

void transition_screen_place_records(void)
{
    int i;
    MenuPageRecord *state;
    float *record;
    float value;

    state = MENU_PAGE();

    record = (float *)(PAYLOAD(*(u32 *)(menu_page_records + 0x7C) + 4) + 8);
    panel_record_set_target(record, -8.0f, 61.0f);
    panel_record_set_position(record, -8.0f, 61.0f);

    for (i = 0; i < 2; i++) {
        if ((state->lists[0].enabled & (1 << i)) != 0) {
            record = (float *)(PAYLOAD(0x7C + i) + 8);
            value = (float)((i + 1) * 0x40 + 0x3D);
            panel_record_set_target(record, -348.0f, value);
            panel_record_set_position(record, -348.0f, value);
        }
    }

    record = (float *)(PAYLOAD(0x70) + 8);
    panel_record_set_target(record, 668.0f, 61.0f);
    panel_record_set_position(record, 668.0f, 61.0f);

    for (i = 0; i < 5; i++) {
        record = (float *)(PAYLOAD(0x7E + i) + 8);
        value = (float)((i + 1) * 0x40 + 0x3D);
        panel_record_set_target(record, 668.0f, value);
        panel_record_set_position(record, 668.0f, value);
    }

    for (i = 5; i < 8; i++) {
        record = (float *)(PAYLOAD(0x7E + i) + 8);
        value = (float)((i - 4) * 0x40 + 0x3D);
        panel_record_set_target(record, 668.0f, value);
        panel_record_set_position(record, 668.0f, value);
    }
}

/* --- 0x8017F540: show the transition screen's records --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k (node k
 * - 4) is the node's guest address, read through HOST() where the decomp read an 8-byte
 * pointer at host +8k; a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h), where the decomp read raw +0x24. The menu root field_menu_root is a SkiesTask
 * too: its slot 0 holds the holder of the screen state (a menu_page_records record,
 * field_menu_select_screen_record), read there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * After field_menu_release_node_boxes_and_modes, sets the mode word +0x00 of word 8's payload, of the options at
 * words 0x7C/0x7D present in the state's mask +0x0C, of word 0x70 and of the eight rows
 * at words 0x7E..0x85 to 1, resetting each row's record (panel_record_set_dimming(record, 0),
 * panel_record_set_brightness with lbl_8034B118).
 */

/* The payload of the node at retail word k of the screen table. */

void transition_screen_show_records(void)
{
    int i;
    MenuPageRecord *state;
    u8 *record;

    state = MENU_PAGE();
    field_menu_release_node_boxes_and_modes();

    *(u32 *)(PAYLOAD(8)) = 1;
    for (i = 0; i < 2; i++) {
        if ((state->lists[0].enabled & (1 << i)) != 0) {
            *(u32 *)(PAYLOAD(0x7C + i)) = 1;
        }
    }

    *(u32 *)(PAYLOAD(0x70)) = 1;
    for (i = 0; i < 8; i++) {
        *(u32 *)(PAYLOAD(0x7E + i)) = 1;
        record = PAYLOAD(0x7E + i) + 8;
        panel_record_set_dimming(record, 0);
        panel_record_set_brightness((float *)record, 1.0f);
    }
}
