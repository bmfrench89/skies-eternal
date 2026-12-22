/*
 * search_slot_screen: the search-slot screen.
 */

#include "menu_payload.h"
#include "menu_page.h"

typedef signed char s8;

typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;

typedef struct SearchSlotScreenStepRecord {
    u8 pad_00[0x14];
    f32 x_14;
    f32 y_18;
} SearchSlotScreenStepRecord;

extern int search_slot_step_direction;
extern u8 *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern s32 named_route_load(s32 index);
extern s32 named_route_start_load(const char *name, s8 index);
extern void field_sprite_group_queue(const void *source, s32 value, f32 first, f32 second, f32 third);
extern void *field_menu_resolve_resource_slot(int slot);
extern s32 field_menu_list_mode_is_1(void);
extern int field_menu_list_columns(void);
extern s32 field_menu_list_node_8d_or_8f(void);
extern s32 field_menu_list_node_87_or_88(void);
extern s32 field_menu_two_state_mode_word(void);
extern s32 field_menu_format_list_selection(char *name);
extern int field_menu_list_entry_found(int value, int limit, int mode);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern s32 field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(s32 value);
extern void menu_record_set_five_flags(u32 *flags, s8 first_wide, s8 second_wide, s8 third_wide, s8 fourth_wide, s8 fifth_wide);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern s32 menu_input_fires(void *table, s32 value);
extern void panel_record_set_animation_state(PanelRecord *record, s32 state, s32 delay);
extern void panel_record_start_two_axis(PanelRecord *record, s32 duration, s32 sound, f32 target_x, f32 target_y);
extern void *sprite_file_find_group(void *table, s32 index);

s32 search_slot_screen_step(void);
int search_slot_screen_step_navigation(void);
void search_slot_screen_reset(void);
void search_slot_screen_place_windows(void);

/* --- 0x801739B8: search-slot screen state step --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node words (retail
 * +0x10 + 4 * id) are guest addresses read through HOST() (the raw view read 8-byte
 * pointers); a node is a host task (task.h), whose payload is slot 0 at host +0x28, not
 * raw +0x24; the menu root field_menu_root is a host task (task.h), whose holder is slot 0
 * at host +0x28, not raw +0x24. Phase 1 stores 0 to both record words for a mode other
 * than 0 or 1, which retail leaves unassigned.
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle" (search_slot_screen_step); Decision 0008, Decision 0009 (task
 * header) and Decision 0012.
 *
 * Steps the state word at table +0x334: opens the screen (shows the slot nodes from
 * field_menu_list_node_87_or_88/field_menu_list_node_8d_or_8f, hides +0x1AC, places them with search_slot_screen_place_windows and starts the
 * slot window), in phase 1 also sets the record's colour/flag words (+0x0C, +0x4C) by
 * mode; waits for the transition; runs the input step search_slot_screen_step_navigation while drawing the two
 * arrows (sprite groups 0x44/0x43) beside the slot window; then saves through
 * named_route_start_load toward screen 0x11, or closes toward screen 0x0F.
 */

static inline void search_slot_screen_step_open(void)
{
    GuestPtr *nodes;
    PanelRecord *record;
    s32 index;

    field_menu_release_node_boxes_and_modes();
    index = field_menu_list_node_87_or_88();
    nodes = (GuestPtr *)(MENU_BYTES + 0x10);
    MENU_PAYLOAD(HOST(nodes[index]))->shown = 1;
    MENU_PAYLOAD(HOST(nodes[index]))->draw.depth = -5290.0f;
    MENU_PAYLOAD(HOST(nodes[field_menu_list_node_8d_or_8f()]))->shown = 1;
    MENU_PAYLOAD(MENU_AT(0x1AC))->shown = 0;
    search_slot_screen_place_windows();
    record = &MENU_PAYLOAD(HOST(nodes[field_menu_list_node_8d_or_8f()]))->panel;
    panel_record_start_two_axis(record, 6, 4, -8.0f, 123.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

static inline void search_slot_screen_step_setup(void)
{
    u32 *flags;
    s32 color;
    s32 mask;

    search_slot_screen_step_open();
    flags = ((u32 *)MENU_PAGE());
    switch (field_menu_two_state_mode_word()) {
    case 0:
        color = 0x3F;
        mask = 0xF;
        break;
    case 1:
        color = 0xFF;
        mask = 0x7FF;
        break;
    default:
        /* Retail stores whatever r29/r30 held. */
        color = 0;
        mask = 0;
        break;
    }
    flags[3] = color;
    flags[0x13] = mask;
    menu_record_set_five_flags(flags, 1, 0, 0, 0, 1);
    flags[0x1B] = 6;
}

s32 search_slot_screen_step(void)
{
    u8 *global = MENU_BYTES;
    GuestPtr *nodes;
    PanelRecord *record;
    PanelRecord *position;
    u8 *menu;
    s32 result;
    SearchSlotScreenStepRecord *sprite;
    s32 index;
    char name[0x30];

    switch (*(u32 *)(global + 0x334)) {
    case 0:
        search_slot_screen_step_open();
        search_slot_screen_reset();
        *(u32 *)(global + 0x334) = 2;
        break;
    case 1:
        search_slot_screen_step_setup();
        *(u32 *)(global + 0x334) = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x334) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x334) = 3;
        }
        break;
    case 3:
        result = search_slot_screen_step_navigation();
        menu = MENU_BYTES;
        position = &MENU_PAYLOAD(MENU_AT(0x10 + field_menu_list_node_8d_or_8f() * 4))->panel;
        sprite = sprite_file_find_group(field_menu_sprites2, 0x44);
        sprite->x_14 = 18.0f + position->x;
        sprite->y_18 = 89.0f + position->y;
        field_sprite_group_queue(sprite, 0, -3790.0f, 1.0f, *(f32 *)(menu + 0x350));
        sprite = sprite_file_find_group(field_menu_sprites2, 0x43);
        sprite->x_14 = 522.0f + position->x;
        sprite->y_18 = 89.0f + position->y;
        field_sprite_group_queue(sprite, 0, -3790.0f, 1.0f, *(f32 *)(menu + 0x350));
        switch (result) {
        case -1:
            *(u32 *)(global + 0x334) = 0x18;
            break;
        case 1:
            *(u32 *)(global + 0x334) = 0xC;
            break;
        }
        break;
    case 0xC:
        record = &MENU_PAYLOAD(MENU_AT(0x10 + field_menu_list_node_8d_or_8f() * 4))->panel;
        panel_record_start_two_axis(record, 6, 5, -648.0f, 123.0f);
        panel_record_set_animation_state(record, 0xF, 0);
        MENU_PAYLOAD(MENU_AT(0x1AC))->shown = 0;
        field_menu_format_list_selection(name);
        named_route_start_load(name, field_menu_list_mode_is_1());
        *(u32 *)(global + 0x334) = 0x12;
        break;
    case 0x12:
        if (field_menu_any_node_box_busy() == 0 && field_menu_list_mode_is_1() == named_route_load(field_menu_list_mode_is_1())) {
            *(u32 *)(MENU_BYTES + 0x338) = 0;
            field_menu_screen = 0x11;
            field_menu_select_screen_record(0x11);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
        }
        break;
    case 0x18:
        index = field_menu_list_node_87_or_88();
        nodes = (GuestPtr *)(MENU_BYTES + 0x10);
        record = &MENU_PAYLOAD(HOST(nodes[index]))->panel;
        panel_record_start_two_axis(record, 6, 5, -348.0f, 61.0f);
        panel_record_set_animation_state(record, 0xF, 0);
        record = &MENU_PAYLOAD(HOST(nodes[field_menu_list_node_8d_or_8f()]))->panel;
        panel_record_start_two_axis(record, 6, -1, -648.0f, 123.0f);
        panel_record_set_animation_state(record, 0xF, 0);
        MENU_PAYLOAD(MENU_AT(0x1AC))->shown = 0;
        *(u32 *)(global + 0x334) = 0x13;
        break;
    case 0x13:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x330) = 1;
            field_menu_screen = 0xF;
            field_menu_select_screen_record(0xF);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x330) = 1;
            field_menu_screen = 0xF;
            field_menu_select_screen_record(0xF);
        }
        break;
    }
    return 0;
}

/* --- 0x80173F30: step the indexed record's navigation and confirmation --- */

#define UI_ENTRY(id) ((SkiesTask *)MENU_NODE(id))

#define TASK_1AC ((SkiesTask *)MENU_NODE(0x67))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h),
 * so node `id` is the guest address at retail +0x10 + 4 * id, read through HOST() (the
 * struct view read 8-byte node words); node 0x67 is the struct's task_1AC (retail
 * +0x1AC).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Hides node 0x67's payload; in mode 3 and 4 it scrolls the slot page (+0x44, previous
 * in +0x48) by search_slot_step_direction behind the slot window's transition; in mode 6 it shows node
 * 0x67, moves the selection (+0x04) on the shoulder inputs, the page on the side inputs
 * (starting a page scroll at the page edges), and confirms (returns 1 when field_menu_list_entry_found
 * accepts) or cancels (returns -1); returns 0 otherwise.
 */

/* Node `id` of the table, and node 0x67 (retail table +0x1AC). */

int search_slot_screen_step_navigation(void) {
    MenuPageRecord *record = MENU_PAGE();

    *((u32 *)TASK_SLOT0(TASK_1AC)) = 0;

    switch (record->mode) {
    case 3:
        if (field_menu_any_node_box_busy() == 0) {
            record->lists[4].previous = record->lists[4].selected;
            record->lists[4].selected = menu_mask_next_enabled(record->lists[4].enabled,
                                           search_slot_step_direction,
                                           record->lists[4].selected, 0, 0x10);
            {
                void *ui_record =
                    ((u8 *)TASK_SLOT0(UI_ENTRY(field_menu_list_node_8d_or_8f()))) + 8;
                panel_record_start_two_axis(ui_record, 6, 4, -8.0f, 123.0f);
                panel_record_set_animation_state(ui_record, 0xF, 0);
            }
            record->mode = 4;
        } else if (menu_input_fires(menu_pad_index, 7) != 0 ||
                   menu_input_fires(menu_pad_index, 6) != 0) {
            field_menu_release_node_boxes();
            record->lists[4].previous = record->lists[4].selected;
            record->lists[4].selected = menu_mask_next_enabled(record->lists[4].enabled,
                                           search_slot_step_direction,
                                           record->lists[4].selected, 0, 0x10);
            {
                void *ui_record =
                    ((u8 *)TASK_SLOT0(UI_ENTRY(field_menu_list_node_8d_or_8f()))) + 8;
                panel_record_start_two_axis(ui_record, 6, 4, -8.0f, 123.0f);
                panel_record_set_animation_state(ui_record, 0xF, 0);
            }
            record->mode = 4;
        }
        break;

    case 4:
        if (field_menu_any_node_box_busy() == 0) {
            record->mode = 6;
        } else if (menu_input_fires(menu_pad_index, 7) != 0 ||
                   menu_input_fires(menu_pad_index, 6) != 0) {
            field_menu_release_node_boxes();
            record->mode = 6;
        }
        break;

    case 6:
        *((u32 *)TASK_SLOT0(TASK_1AC)) = 1;

        if (menu_input_fires(menu_pad_index, 5) != 0) {
            record->lists[0].previous = record->lists[0].selected;
            record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, 1,
                                           record->lists[0].selected, 0, 0x10);
            goto dispatch_zero;
        }

        if (menu_input_fires(menu_pad_index, 4) != 0) {
            record->lists[0].previous = record->lists[0].selected;
            record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, -1,
                                           record->lists[0].selected, 0, 0x10);
            goto dispatch_zero;
        }

        if (menu_input_fires(menu_pad_index, 7) != 0) {
            if ((record->lists[4].selected & 1) == 1 || record->lists[4].selected == 10) {
                search_slot_step_direction = 1;
                record->mode = 3;
                /* Retail reuses the record's variable for the list window's panel record. */
                record = (MenuPageRecord *)
                    (((u8 *)TASK_SLOT0(UI_ENTRY(field_menu_list_node_8d_or_8f()))) + 8);
                panel_record_start_two_axis((PanelRecord *)record, 6, 5, -648.0f, 123.0f);
                panel_record_set_animation_state((PanelRecord *)record, 0xF, 0);
                break;
            }

            record->lists[4].previous = record->lists[4].selected;
            record->lists[4].selected = menu_mask_next_enabled(record->lists[4].enabled, 1,
                                           record->lists[4].selected, 0, 0x10);
            if (record->lists[4].previous != record->lists[4].selected) {
                field_menu_resolve_resource_slot(0);
            }
            break;
        }

        if (menu_input_fires(menu_pad_index, 6) != 0) {
            if ((record->lists[4].selected & 1) == 0) {
                search_slot_step_direction = -1;
                record->mode = 3;
                /* Retail reuses the record's variable for the list window's panel record. */
                record = (MenuPageRecord *)
                    (((u8 *)TASK_SLOT0(UI_ENTRY(field_menu_list_node_8d_or_8f()))) + 8);
                panel_record_start_two_axis((PanelRecord *)record, 6, 5, -648.0f, 123.0f);
                panel_record_set_animation_state((PanelRecord *)record, 0xF, 0);
                break;
            }

            record->lists[4].previous = record->lists[4].selected;
            record->lists[4].selected = menu_mask_next_enabled(record->lists[4].enabled, -1,
                                           record->lists[4].selected, 0, 0x10);
            if (record->lists[4].previous != record->lists[4].selected) {
                field_menu_resolve_resource_slot(0);
            }
            break;
        }

        if (menu_input_fires(menu_pad_index, 2) != 0) {
            if (field_menu_list_entry_found(record->lists[4].selected, record->lists[0].selected,
                            field_menu_list_columns()) != 0) {
                field_menu_resolve_resource_slot(2);
                return 1;
            }
            field_menu_resolve_resource_slot(3);
        } else if (menu_input_fires(menu_pad_index, 1) != 0) {
            return -1;
        }
        break;
    }

    goto done;

dispatch_zero:
    field_menu_resolve_resource_slot(0);

done:
    return 0;
}

/* --- 0x8017439C: reset the search slot screen --- */

/*
 * search_slot_screen_reset: reset the search slot screen.
 *
 * Game: gives the screen its option masks by the list mode (0: 0x3F and 0xF; 1, the discoveries:
 *   0xFF and 0x7FF) and clears its selection.
 * In: none. Reads field_menu_two_state_mode_word.
 * Out: none.
 * Side effects: writes the active screen record: +0x0C, +0x4C, the five flags, +0x6C = 6, +4 and
 *   +0x44 = 0.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void search_slot_screen_reset(void) {
    u32 field_0C;
    u32 field_4C;
    MenuPageRecord *target = MENU_PAGE();

    switch (field_menu_two_state_mode_word()) {
    case 0:
        field_0C = 0x3F;
        field_4C = 0xF;
        break;
    case 1:
        field_0C = 0xFF;
        field_4C = 0x7FF;
        break;
    }

    target->lists[0].enabled = field_0C;
    target->lists[4].enabled = field_4C;
    ((void (*)(u32 *, int, int, int, int, int))menu_record_set_five_flags)(&target->lists[0].flags, 1, 0, 0, 0, 1);
    target->mode = 6;
    target->lists[0].selected = 0;
    target->lists[4].selected = 0;
}

/* --- 0x80174444: place the search-slot windows --- */

#define TABLE_NODE(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so table word k (node k -
 * 4) is a guest address read through HOST() (the pointer-array view read 8-byte words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Publishes start/end positions (panel_record_set_target, panel_record_set_position) to the box records (payload
 * +0x08) of the outer and inner slot windows (field_menu_list_node_87_or_88, field_menu_list_node_8d_or_8f) and of node
 * 0x67.
 */

/* Word k of the table (node k - 4). */

void search_slot_screen_place_windows(void)
{
    SkiesTask *node;
    float *payload;

    node = TABLE_NODE(field_menu_list_node_87_or_88() + 4);
    payload = (float *)(((u8 *)TASK_SLOT0(node)) + 8);
    panel_record_set_target(payload, -8.0f, 61.0f);
    panel_record_set_position(payload, -8.0f, 61.0f);

    node = TABLE_NODE(field_menu_list_node_8d_or_8f() + 4);
    payload = (float *)(((u8 *)TASK_SLOT0(node)) + 8);
    panel_record_set_target(payload, -648.0f, 123.0f);
    panel_record_set_position(payload, -648.0f, 123.0f);

    node = TABLE_NODE(0x6B);
    payload = (float *)(((u8 *)TASK_SLOT0(node)) + 8);
    panel_record_set_target(payload, 48.0f, 131.0f);
    panel_record_set_position(payload, 48.0f, 131.0f);
}
