/*
 * formation_screen: the formation screen.
 */

#include "menu_payload.h"
#include "menu_page.h"

typedef unsigned char u8;

typedef unsigned int u32;

typedef int (*FormationScreenRunTransitionsCallback)(void);

typedef struct CallbackCursor {
    int index;
    FormationScreenRunTransitionsCallback *callback;
    GuestPtr *entry;
} CallbackCursor;

extern FormationScreenRunTransitionsCallback formation_slot_available[5];
extern int formation_mode_changed;
extern u8 *field_menu_root;
extern int field_menu_screen;
extern int formation_mode;
extern void *menu_pad_index;

extern void field_menu_resolve_resource_slot(int slot);
extern int flags_ac8_count_set(void);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(u32 *flags, int first, int second, int third, int fourth, int fifth);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_set_animation_state(PanelRecord *record, int state, unsigned short delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern void panel_record_reset_to_lower(PanelRecord *record);

int formation_screen_run_transitions(void);
void formation_screen_open_choice(void);
int formation_screen_input(void);
void formation_screen_follow_mode_change(void);
void formation_screen_refresh_options(void);
void formation_screen_place_rows(void);
void formation_screen_place_rows_selected_apart(void);
void formation_screen_place_rows_alternate(void);
void formation_screen_reset_rows(void);

/* --- 0x80184F68: run the formation screen's transitions --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so its node words
 * are guest addresses, read through HOST(), and the cursor walks them as 4-byte words
 * (GuestPtr) from retail +0x78 (the decomp walked 8-byte pointers and read 8 bytes at
 * each); a node is a host task (task.h), whose payload is slot 0 at host +0x28, not raw
 * +0x24. The state words (+0x2F8, +0x2FC) stay scalars at their retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Dispatches the state word +0x2FC: 0 switches on the nodes of the four modes whose
 * callback (formation_slot_available) holds (+0x78 + 4 i) and the summary node (+0x88), sets node
 * +0x7C's depth (+0x74), records flags_ac8_count_set, sets up the modes and goes to 2; 2 waits
 * for field_menu_any_node_box_busy (or input 2/1, which ends it) and goes to 3; 3 runs formation_screen_input and goes
 * to 0x18 on -1, 0x0C on 1; 0x0C refreshes the rows and goes to 0x12, which waits likewise
 * and runs formation_screen_open_choice; 0x18 places the rows and goes to 0x13, which waits likewise,
 * clears +0x2F8 and publishes screen 1.
 */

int formation_screen_run_transitions(void)
{
    u8 *global = MENU_BYTES;

    switch (*(u32 *)(global + 0x2FC)) {
    case 0:
    {
        CallbackCursor cursor;

        field_menu_release_node_boxes_and_modes();
        cursor.index = 0;
        cursor.callback = formation_slot_available;
        cursor.entry = &MENU_WORD(0);
        for (; cursor.index < 4;
             cursor.index++, cursor.callback++, cursor.entry++) {
            if ((*cursor.callback)() != 0) {
                MENU_PAYLOAD(HOST(*(GuestPtr *)((u8 *)cursor.entry + 0x78)))->shown = 1;
            }
        }
        MENU_PAYLOAD(MENU_AT(0x7C))->draw.depth = -6040.0f;
        MENU_PAYLOAD(MENU_AT(0x88))->shown = 1;
        formation_mode = flags_ac8_count_set();
        formation_screen_refresh_options();
        formation_screen_reset_rows();
        formation_screen_place_rows_alternate();
        *(u32 *)(global + 0x2FC) = 2;
        break;
    }
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x2FC) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x2FC) = 3;
        }
        break;
    case 3:
    {
        int result = formation_screen_input();

        switch (result) {
        case -1:
            *(u32 *)(global + 0x2FC) = 0x18;
            break;
        case 1:
            *(u32 *)(global + 0x2FC) = 0x0C;
            break;
        }
        break;
    }
    case 0x0C:
        formation_screen_place_rows_selected_apart();
        *(u32 *)(global + 0x2FC) = 0x12;
        break;
    case 0x12:
        if (field_menu_any_node_box_busy() == 0) {
            formation_screen_open_choice();
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            formation_screen_open_choice();
        }
        break;
    case 0x18:
        formation_screen_place_rows();
        *(u32 *)(global + 0x2FC) = 0x13;
        break;
    case 0x13:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x2F8) = 0;
            field_menu_screen = 1;
            field_menu_select_screen_record(1);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x2F8) = 0;
            field_menu_screen = 1;
            field_menu_select_screen_record(1);
        }
        break;
    }

    return 0;
}

/* --- 0x801851C8: open the screen chosen on the formation screen --- */

/*
 * formation_screen_open_choice: open the screen chosen on the formation screen.
 *
 * Game: by the formation screen's selected option, resets that screen's word in menu_screen_table and
 *   makes it the current screen record: options 4 and 5 screen 1, 0 screen 0xF, 1 screen 0xD, 2
 *   screen 0x13, 3 screen 0x12, others screen 3.
 * In: none. Reads the active screen record's selection (+4).
 * Out: none.
 * Side effects: writes field_menu_screen and calls field_menu_select_screen_record.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void formation_screen_open_choice(void)
{
    int state;

    state = MENU_PAGE()->lists[0].selected;
    switch (state) {
    case 4:
    case 5:
        *(int *)(((u8 *)&menu_screen_table) + 0x2F8) = 0;
        field_menu_screen = 1;
        field_menu_select_screen_record(1);
        break;
    case 0:
        *(int *)(((u8 *)&menu_screen_table) + 0x330) = 0;
        field_menu_screen = 0xF;
        field_menu_select_screen_record(0xF);
        break;
    case 1:
        *(int *)(((u8 *)&menu_screen_table) + 0x328) = 0;
        field_menu_screen = 0xD;
        field_menu_select_screen_record(0xD);
        break;
    case 2:
        *(int *)(((u8 *)&menu_screen_table) + 0x340) = 0;
        field_menu_screen = 0x13;
        field_menu_select_screen_record(0x13);
        break;
    case 3:
        *(int *)(((u8 *)&menu_screen_table) + 0x33C) = 0;
        field_menu_screen = 0x12;
        field_menu_select_screen_record(0x12);
        break;
    default:
        *(int *)(((u8 *)&menu_screen_table) + 0x300) = 0;
        field_menu_screen = 3;
        field_menu_select_screen_record(3);
        break;
    }
}

/* --- 0x801852F8: handle the formation screen's input --- */

#define FORMATION_SCREEN_INPUT_ENTRY(id) ((SkiesTask *)MENU_NODE(id))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is
 * the guest address at retail +0x10 + 4 * id, read through HOST() (the struct view put
 * the nodes at host +0x10, 8 bytes each); a node is a host task (task.h) whose payload is
 * slot 0 at host +0x28, as the entry view already declares it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Lets formation_screen_follow_mode_change follow the mode, and while its transition runs (formation_mode_changed) waits
 * for field_menu_any_node_box_busy to clear it. Inputs 5/4 step the selection (+0x04, through menu_mask_next_enabled
 * over the mask +0x0C, 0..7) and restyle the new and old mode nodes (0x1A + selection;
 * 0x15/0x14); input 2 plays sound 2 and returns 1, input 1 returns -1, inputs 0x11/0x10
 * select 4 and return 1; else 0.
 */

int formation_screen_input(void)
{
    int index;
    u8 *ui_record;
    MenuPageRecord *record = MENU_PAGE();

    formation_screen_follow_mode_change();
    if (formation_mode_changed == 1) {
        if (field_menu_any_node_box_busy() == 0) {
            formation_mode_changed = 0;
        }
        goto done;
    }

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
        return -1;
    }

    if (menu_input_fires(menu_pad_index, 0x11) == 0 &&
        menu_input_fires(menu_pad_index, 0x10) == 0) {
        goto done;
    }

    record->lists[0].previous = record->lists[0].selected;
    record->lists[0].selected = 4;
    field_menu_resolve_resource_slot(2);
    return 1;

dispatch:
    index = record->lists[0].selected + 0x1A;
    ui_record = ((u8 *)TASK_SLOT0(FORMATION_SCREEN_INPUT_ENTRY(index))) + 8;
    ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x15, 0);
    field_menu_resolve_resource_slot(4);
    index = record->lists[0].previous + 0x1A;
    ui_record = ((u8 *)TASK_SLOT0(FORMATION_SCREEN_INPUT_ENTRY(index))) + 8;
    ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x14, 0);

done:
    return 0;
}

/* --- 0x801854B8: follow a change of the formation mode --- */

#define FORMATION_SCREEN_FOLLOW_MODE_CHANGE_ENTRY(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the nodes it
 * indexes by retail word (0x1E, 0x20) are guest addresses, read through HOST() (the
 * pointer-array view read 8-byte words at host +8k); a node is a host task (task.h) whose
 * payload is slot 0 at host +0x28, as the entry view already declares it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * When flags_ac8_count_set differs from the last mode (formation_mode) it starts the transition
 * (formation_mode_changed) and switches word 0x20's node on: leaving mode 1 it moves the node out
 * (style 10), clears the state's mask bit 4 and, when the selection (+0x04) is 2, moves it
 * to 0 and restyles word 0x1E's node (21, sound 4); otherwise it resets the node to its
 * start, moves it in (style 15, or 10 for selection 2) and sets mask bit 4. It then
 * records the mode.
 */

void formation_screen_follow_mode_change(void)
{
    int mode;
    int previous;
    MenuPageRecord *state;
    u8 *payload;
    float *record;

    state = MENU_PAGE();
    mode = flags_ac8_count_set();
    previous = formation_mode;
    if (mode != previous) {
        formation_mode_changed = 1;
        if (previous == 1) {
            payload = ((u8 *)TASK_SLOT0(FORMATION_SCREEN_FOLLOW_MODE_CHANGE_ENTRY(0x20)));
            *(int *)payload = 1;
            record = (float *)(((u8 *)TASK_SLOT0(FORMATION_SCREEN_FOLLOW_MODE_CHANGE_ENTRY(0x20))) + 8);
            panel_record_start_two_axis(record, 6, 5, -348.0f, 189.0f);
            ((void (*)(void *, int, int))panel_record_set_animation_state)(record, 10, 0);
            state->lists[0].enabled &= ~4;
            if (state->lists[0].selected == 2) {
                state->lists[0].selected = 0;
                record = (float *)(((u8 *)TASK_SLOT0(FORMATION_SCREEN_FOLLOW_MODE_CHANGE_ENTRY(0x1E))) + 8);
                ((void (*)(void *, int, int))panel_record_set_animation_state)(record, 21, 0);
                field_menu_resolve_resource_slot(4);
            }
        } else {
            payload = ((u8 *)TASK_SLOT0(FORMATION_SCREEN_FOLLOW_MODE_CHANGE_ENTRY(0x20)));
            *(int *)payload = 1;
            record = (float *)(((u8 *)TASK_SLOT0(FORMATION_SCREEN_FOLLOW_MODE_CHANGE_ENTRY(0x20))) + 8);
            panel_record_set_target(record, -348.0f, 189.0f);
            panel_record_set_position(record, -348.0f, 189.0f);
            panel_record_reset_to_lower(record);
            panel_record_start_two_axis(record, 6, 4, -8.0f, 189.0f);
            ((void (*)(void *, int, int))panel_record_set_animation_state)(record, 15, 0);
            state->lists[0].enabled |= 4;
            if (state->lists[0].selected == 2) {
                ((void (*)(void *, int, int))panel_record_set_animation_state)(record, 10, 0);
            }
        }
    }
    formation_mode = mode;
}

/* --- 0x8018564C: refresh the formation screen's options --- */

/*
 * formation_screen_refresh_options: refresh the formation screen's options.
 *
 * Game: asks each of the screen's five option checks (formation_slot_available) whether its option is
 *   available and stores the answers as a bit mask, so unavailable options are greyed out.
 * In: none. Reads the active screen record (field_menu_root +0x24, first entry).
 * Out: none.
 * Side effects: writes the mask at record +0x0C, clears +0x4C and resets the record's five flags
 *   (menu_record_set_five_flags); moves the selection (+4) to the first available option when its
 *   own is not; clears formation_mode_changed.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void formation_screen_refresh_options(void)
{
    int index;
    int first;
    u32 mask;
    u32 bit;
    MenuPageRecord *state;

    mask = 0;
    first = -1;
    index = 0;
    bit = 1;
    state = MENU_PAGE();
    for (index = 0; index < 5; index++) {
        if (formation_slot_available[index]() != 0) {
            mask |= bit << index;
            if (first == -1) {
                first = index;
            }
        }
    }
    state->lists[0].enabled = mask;
    if (formation_slot_available[state->lists[0].selected]() == 0) {
        state->lists[0].selected = first;
    }
    state->lists[4].enabled = 0;
    menu_record_set_five_flags(&state->lists[0].flags, 1, 0, 0, 0, 1);
    (*(u32 *)&formation_mode_changed) = 0;
}

/* --- 0x80185724: place the mode rows and the summary row --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the nodes
 * it indexes by retail word (0x1E + i, 0x22) are guest addresses, read through HOST()
 * and walked as 4-byte words (the pointer-array view read 8-byte words at host +8k); a
 * node and the menu root field_menu_root are host tasks (task.h), whose slot 0 (the
 * payload; the root's state holder) is at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Tests the four mode callbacks (formation_slot_available), updates each enabled mode node (word
 * 0x1E + i) with its 61 + i * 64 transition value and selector-dependent marker, then
 * updates the summary node (word 0x22) with the shared float pair and marker 5/6.
 */

void formation_screen_place_rows(void)
{
    FormationScreenRunTransitionsCallback *enabled;
    GuestPtr *entry;
    int value;
    PanelRecord *final_record;
    int i;
    PanelRecord *record;
    MenuPageRecord *state;

    i = 0;
    value = 61;
    entry = &MENU_WORD(0);
    enabled = formation_slot_available;
    state = MENU_PAGE();
    for (; i < 4; i++, value += 64) {
        if (enabled[i]() != 0) {
            record = &MENU_PAYLOAD(HOST(entry[0x1E + i]))->panel;
            panel_record_start_two_axis(record, 6, 5, -348.0f, (float)value);
            if (state->lists[0].selected == i) {
                panel_record_set_animation_state(record, 0xA, (unsigned short)i);
            } else {
                panel_record_set_animation_state(record, 0xF, (unsigned short)(i + 1));
            }
        }
    }

    final_record = &MENU_PAYLOAD(HOST(MENU_WORD(0x22)))->panel;
    panel_record_start_two_axis(final_record, 6, 5, -348.0f, 381.0f);
    if (state->lists[0].selected == 4) {
        panel_record_set_animation_state(final_record, 0xA, 5);
    } else {
        panel_record_set_animation_state(final_record, 0xF, 6);
    }
}

/* --- 0x80185864: place the mode rows, the selected one apart --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * the nodes it indexes by retail word (0x1E + i, 0x22) are guest addresses, read
 * through HOST() and walked as 4-byte words (the pointer-array view read 8-byte words
 * at host +8k); a node and the menu root field_menu_root are host tasks (task.h), whose
 * slot 0 (the payload; the root's state holder) is at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Tests the four mode callbacks (formation_slot_available), updates each enabled mode node (word
 * 0x1E + i) with the 61 + i * 64 transition value, selected-mode marker 0xF/i, or
 * unselected marker 0xF/i + 1, then updates the summary node (word 0x22) with the shared
 * float pair and marker 0xA/5 or 0xF/6.
 */

void formation_screen_place_rows_selected_apart(void)
{
    FormationScreenRunTransitionsCallback *enabled;
    GuestPtr *entry;
    int value;
    float position;
    PanelRecord *final_record;
    int i;
    PanelRecord *record;
    MenuPageRecord *state;

    i = 0;
    value = 61;
    entry = &MENU_WORD(0);
    enabled = formation_slot_available;
    state = MENU_PAGE();
    for (; i < 4; i++, value += 64) {
        if (enabled[i]() != 0) {
            position = (float)value;
            record = &MENU_PAYLOAD(HOST(entry[0x1E + i]))->panel;
            if (i == state->lists[0].selected) {
                panel_record_start_two_axis(record, 6, 4, -8.0f, 61.0f);
                panel_record_set_animation_state(record, 0xF, (unsigned short)i);
            } else {
                panel_record_start_two_axis(record, 6, 5, -348.0f, position);
                panel_record_set_animation_state(record, 0xF, (unsigned short)(i + 1));
            }
        }
    }

    final_record = &MENU_PAYLOAD(HOST(MENU_WORD(0x22)))->panel;
    panel_record_start_two_axis(final_record, 6, 5, -348.0f, 381.0f);
    if (state->lists[0].selected == 4) {
        panel_record_set_animation_state(final_record, 0xA, 5);
    } else {
        panel_record_set_animation_state(final_record, 0xF, 6);
    }
}

/* --- 0x801859BC: place the mode rows at the alternate endpoints --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h),
 * so the nodes it indexes by retail word (0x1E + i, 0x22) are guest addresses, read
 * through HOST() and walked as 4-byte words (the pointer-array view read 8-byte words
 * at host +8k); a node and the menu root field_menu_root are host tasks (task.h), whose
 * slot 0 (the payload; the root's state holder) is at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Tests the four mode callbacks (formation_slot_available), updates each enabled mode node (word
 * 0x1E + i) with its 61 + i * 64 transition value and selector-dependent marker using
 * the alternate endpoint pair, then updates the summary node (word 0x22) with the shared
 * endpoint pair and marker 5/6.
 */

void formation_screen_place_rows_alternate(void)
{
    FormationScreenRunTransitionsCallback *enabled;
    GuestPtr *entry;
    int value;
    PanelRecord *final_record;
    int i;
    PanelRecord *record;
    MenuPageRecord *state;

    i = 0;
    value = 61;
    entry = &MENU_WORD(0);
    enabled = formation_slot_available;
    state = MENU_PAGE();
    for (; i < 4; i++, value += 64) {
        if (enabled[i]() != 0) {
            record = &MENU_PAYLOAD(HOST(entry[0x1E + i]))->panel;
            panel_record_start_two_axis(record, 6, 4, -8.0f, (float)value);
            if (state->lists[0].selected == i) {
                panel_record_set_animation_state(record, 0xA, (unsigned short)i);
            } else {
                panel_record_set_animation_state(record, 0xF, (unsigned short)(i + 1));
            }
        }
    }

    final_record = &MENU_PAYLOAD(HOST(MENU_WORD(0x22)))->panel;
    panel_record_start_two_axis(final_record, 6, 4, -8.0f, 381.0f);
    if (state->lists[0].selected == 4) {
        panel_record_set_animation_state(final_record, 0xA, 5);
    } else {
        panel_record_set_animation_state(final_record, 0xF, 6);
    }
}

/* --- 0x80185AFC: reset the enabled mode rows and the summary row --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * nodes it reads by retail byte offset (+0x78 + 4 i, +0x88) are guest addresses, read
 * through HOST() (the decomp read 8 bytes there); a node is a host task (task.h), whose
 * payload is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Tests each mode callback (formation_slot_available), resets the enabled mode's payload record (+8)
 * through panel_record_reset_to_lower and sets both its endpoint pairs to (lbl_8034B224, 61 + i * 64),
 * then does the same for the summary record with the shared final pair.
 */

void formation_screen_reset_rows(void) {
    int i;
    float value;
    void *record;

    for (i = 0; i < 4; i++) {
        if (formation_slot_available[i]() != 0) {
            record = MENU_PAYLOAD_BYTES(MENU_AT(0x78 + i * 4)) + 8;
            value = (float)(i * 64 + 61);
            panel_record_reset_to_lower(record);
            panel_record_set_target((float *)record, -348.0f, value);
            panel_record_set_position((float *)record, -348.0f, value);
        }
    }

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x88)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_set_target((float *)record, -348.0f, 381.0f);
    panel_record_set_position((float *)record, -348.0f, 381.0f);
}
