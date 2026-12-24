/*
 * settings_screen: the settings screen.
 */

#include "menu_payload.h"
#include "guest.h"
#include "menu_page.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef signed char s8;
typedef unsigned short u16;
typedef float f32;

typedef struct SettingsScreenRunPhasesInitialEntry {
    u8 pad_00[0x10];
    GuestPtr value_10; /* the help text */
} SettingsScreenRunPhasesInitialEntry;

typedef int (*SettingsScreenRefreshOptionsCallback)(void);

typedef struct SettingsScreenRefreshOptionsState {
    u32 flags_00;
    u32 pad_04[2];
    u32 flags_0C;
    unsigned char pad_10[0x3C];
    u32 field_4C;
} SettingsScreenRefreshOptionsState;

_Static_assert(sizeof(SettingsScreenRunPhasesInitialEntry) == 0x14, "an option entry is 0x14 retail bytes");

extern SettingsScreenRefreshOptionsCallback settings_option_available[];
extern void (*settings_option_apply[])(void);
extern SettingsScreenRunPhasesInitialEntry settings_options[];
extern void *field_menu_sprites3;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_sprite_group_queue(const void *source, int value, float first, float second, float third);
extern void field_menu_resolve_resource_slot(int slot);
extern void field_menu_apply_sound_mode(void);
extern void settings_refresh_option_bytes(void);
extern void field_menu_set_help_text(void *value);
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
extern void *sprite_file_find_group(void *table, int index);

int settings_screen_run_phases(void);
int settings_screen_step_cursor(void);
void settings_screen_refresh_options(void);
void settings_screen_publish_endpoints(void);
void settings_screen_publish_reverse_endpoints(void);
void settings_screen_place_records(void);

/* --- 0x8017A040: run the settings screen's phase machine --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words),
 * and the phase word +0x33C and result word +0x2FC are read in place; nodes and the menu
 * root field_menu_root are host tasks (task.h), whose slot 0 (payload, holder) is host
 * +0x28: the root's own view already reads it there, the raw +0x24 reads did not. The
 * option table settings_options keeps its retail layout (config/data_layouts.json), four
 * 0x14-byte entries {s32 index; label, two choice texts and a help text as guest
 * addresses}, so the help word +0x10 is passed to field_menu_set_help_text through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Publishes the selected entry's help word (settings_options), then dispatches phases 0, 2,
 * 3, 12, 18, 24 and 19 of table word +0x33C: marks table words 0x21, 0x95..0x97 and 0x64
 * ready and sets up the panels; waits for field_menu_any_node_box_busy or inputs 1/2; runs settings_screen_step_cursor,
 * placing cursor 0x49 at the selected row's payload (+0x2C/+0x30/+0x74) in phases 3, 12
 * and 18 and mapping its result to phases 24 and 12; runs the entry's settings_option_apply
 * handler after phase 18 and publishes mode 2 after phase 19. Returns 0.
 *
 * Game: the field menu's Options screen (message speed, sound, vibration, camera): shows
 *   the selected option's help line, places the cursor on its row, and applies a change.
 * In: none. Reads the menu root field_menu_root's slot 0 record (selected option +4, cursor
 *   column +0x44, cursor scale +0x74), the screen table menu_screen_table (phase +0x33C, the
 *   option rows' nodes at words 0x95..0x97), settings_options and the pad (menu_pad_index).
 * Out: 0.
 * Side effects: advances the phase word; queues the cursor sprite group 0x49 of
 *   field_menu_sprites3; calls the selected option's settings_option_apply handler.
 * Confirmed: Endymion's play session of 2026-11-18 (pad38) crashed on opening Options at
 *   the slot 0 record read in phase 3: phases 3, 12 and 18 read the record as
 *   *(u8 **)slot_24[0], one load more than retail's *(*(owner + 0x24)), so they took the
 *   record's first 8 bytes (0x11) as a pointer and faulted at +4. They now read slot_24[0]
 *   like the function's first line; the replay of pad38 then opens Options and moves its
 *   cursor (the development notes, "A hand-written copy of a raw-offset read keeps
 *   retail's number of loads").
 */

int settings_screen_run_phases(void)
{
    MenuPageRecord *state;
    u8 *global;
    u32 table_index;
    u32 phase;

    state = MENU_PAGE();
    table_index = state->lists[0].selected;
    field_menu_set_help_text(HOST(settings_options[table_index].value_10));

    global = MENU_BYTES;
    phase = *(u32 *)(global + 0x33C);

    switch (phase) {
    case 0:
        settings_refresh_option_bytes();
        field_menu_release_node_boxes_and_modes();
        MENU_PAYLOAD(HOST(MENU_WORD(0x21)))->shown = 1;
        MENU_PAYLOAD(HOST(MENU_WORD(0x95)))->shown = 1;
        MENU_PAYLOAD(HOST(MENU_WORD(0x96)))->shown = 1;
        MENU_PAYLOAD(HOST(MENU_WORD(0x97)))->shown = 1;
        MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->shown = 1;
        settings_screen_place_records();
        settings_screen_publish_reverse_endpoints();
        settings_screen_refresh_options();
        *(u32 *)(global + 0x33C) = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x33C) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x33C) = 3;
        }
        break;
    case 3:
    {
        int result;
        MenuPageRecord *state3;
        MenuPayload *payload;
        u8 *resource;
        float value;

        result = settings_screen_step_cursor();
        state3 = MENU_PAGE();
        payload = MENU_PAYLOAD(HOST(MENU_WORD((u32)state3->lists[0].selected + 0x95)));
        value = 5.0f + payload->draw.depth;
        resource = (u8 *)sprite_file_find_group(field_menu_sprites3, 0x49);
        *(float *)(resource + 0x14) =
            (146.0f + payload->panel.top_right_x) +
            (float)(state3->lists[4].selected * 0x70);
        *(float *)(resource + 0x18) =
            17.0f + payload->panel.top_right_y;
        field_sprite_group_queue(resource, 2, value,
                    1.0f,
                    MENU_PAGE()->pulse);

        switch (result) {
        case -1:
            *(u32 *)(global + 0x33C) = 24;
            break;
        case 1:
            *(u32 *)(global + 0x33C) = 12;
            break;
        }
        break;
    }
    case 12:
    {
        MenuPayload *payload;
        MenuPageRecord *state12;
        u8 *resource;
        float value;

        state12 = MENU_PAGE();
        payload = MENU_PAYLOAD(HOST(MENU_WORD((u32)state12->lists[0].selected + 0x95)));
        value = 5.0f + payload->draw.depth;
        resource = (u8 *)sprite_file_find_group(field_menu_sprites3, 0x49);
        *(float *)(resource + 0x14) =
            (146.0f + payload->panel.top_right_x) +
            (float)(state12->lists[4].selected * 0x70);
        *(float *)(resource + 0x18) =
            17.0f + payload->panel.top_right_y;
        field_sprite_group_queue(resource, 2, value,
                    1.0f,
                    MENU_PAGE()->pulse);
        *(u32 *)(global + 0x33C) = 18;
        break;
    }
    case 18:
    {
        MenuPayload *payload;
        MenuPageRecord *state18;
        u8 *resource;
        float value;

        state18 = MENU_PAGE();
        payload = MENU_PAYLOAD(HOST(MENU_WORD((u32)state18->lists[0].selected + 0x95)));
        value = 5.0f + payload->draw.depth;
        resource = (u8 *)sprite_file_find_group(field_menu_sprites3, 0x49);
        *(float *)(resource + 0x14) =
            (146.0f + payload->panel.top_right_x) +
            (float)(state18->lists[4].selected * 0x70);
        *(float *)(resource + 0x18) =
            17.0f + payload->panel.top_right_y;
        field_sprite_group_queue(resource, 2, value,
                    1.0f,
                    MENU_PAGE()->pulse);

        if (field_menu_any_node_box_busy() == 0) {
            state18 = MENU_PAGE();
            settings_option_apply[(u32)state18->lists[0].selected]();
            settings_refresh_option_bytes();
            *(u32 *)(global + 0x33C) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            state18 = MENU_PAGE();
            settings_option_apply[(u32)state18->lists[0].selected]();
            settings_refresh_option_bytes();
            *(u32 *)(global + 0x33C) = 3;
        }
        break;
    }
    case 24:
        settings_screen_publish_endpoints();
        *(u32 *)(global + 0x33C) = 19;
        break;
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x2FC) = 0;
            field_menu_screen = 2;
            field_menu_select_screen_record(2);
            field_menu_apply_sound_mode();
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x2FC) = 0;
            field_menu_screen = 2;
            field_menu_select_screen_record(2);
            field_menu_apply_sound_mode();
        }
        break;
    }

    return 0;
}

/* --- 0x8017A510: step the settings screen's option cursor --- */

/*
 * Departure from the decomp: the
 * option table settings_options keeps its retail layout (config/data_layouts.json), four
 * 0x14-byte entries {s32 index; label, two choice texts and a help text as guest
 * addresses}, so the selected entry's help word +0x10 is passed to field_menu_set_help_text through
 * HOST(); the decomp's `void *` read 8 bytes at a 0x18 stride. The menu root
 * field_menu_root's view already reads its slot 0 at host +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Inputs 5/4 move the record's cursor (+0x04, previous in +0x08) one step within the mask
 * +0x0C over 0..7 (menu_mask_next_enabled), publish the entry's help text and notify slot 0; inputs
 * 7/6 set +0x44 to 1/0 (previous in +0x48) and notify on a change; input 2 notifies
 * slot 2 and returns 1, input 1 slot 5 and returns -1. Returns 0 otherwise.
 */

int settings_screen_step_cursor(void)
{
    MenuPageRecord *record;

    record = MENU_PAGE();

    if (menu_input_fires(menu_pad_index, 5) != 0) {
        record->lists[0].previous = record->lists[0].selected;
        record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, 1,
                                       record->lists[0].selected, 0, 7);
        goto dispatch_zero;
    }

    if (menu_input_fires(menu_pad_index, 4) != 0) {
        record->lists[0].previous = record->lists[0].selected;
        record->lists[0].selected = menu_mask_next_enabled(record->lists[0].enabled, -1,
                                       record->lists[0].selected, 0, 7);
        goto dispatch_zero;
    }

    if (menu_input_fires(menu_pad_index, 7) != 0) {
        record->lists[4].previous = record->lists[4].selected;
        record->lists[4].selected = 1;
        if (record->lists[4].previous != record->lists[4].selected) {
            goto notify_zero;
        }
    } else if (menu_input_fires(menu_pad_index, 6) != 0) {
        record->lists[4].previous = record->lists[4].selected;
        record->lists[4].selected = 0;
        if (record->lists[4].previous != record->lists[4].selected) {
            goto notify_zero;
        }
    } else if (menu_input_fires(menu_pad_index, 2) != 0) {
        field_menu_resolve_resource_slot(2);
        return 1;
    } else if (menu_input_fires(menu_pad_index, 1) != 0) {
        field_menu_resolve_resource_slot(5);
        return -1;
    }

    goto done;

dispatch_zero:
    field_menu_set_help_text(HOST(settings_options[record->lists[0].selected].value_10));
    field_menu_resolve_resource_slot(0);
    goto done;

notify_zero:
    field_menu_resolve_resource_slot(0);

done:
    return 0;
}

/* --- 0x8017A6A4: refresh the settings screen's options --- */

/*
 * settings_screen_refresh_options: refresh the settings screen's options.
 *
 * Game: asks each of the screen's three option checks (settings_option_available) whether its option is
 *   available and stores the answers as a bit mask, so unavailable options are greyed out.
 * In: none. Reads the active screen record (field_menu_root +0x24, first entry).
 * Out: none.
 * Side effects: writes the mask at record +0x0C, clears +0x4C and resets the record's five flags
 *   (menu_record_set_five_flags); clears the help text.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void settings_screen_refresh_options(void)
{
    int i;
    int index;
    u32 mask;
    SettingsScreenRefreshOptionsState *state;
    u32 bit;

    state = ((void *)MENU_PAGE());
    mask = 0;
    index = -1;
    i = 0;
    bit = 1;
    do {
        if (settings_option_available[i]()) {
            mask |= bit << i;
            if (index != -1) {
                index = i;
            }
        }
        i++;
    } while (i < 3);
    state->flags_0C = mask;
    state->field_4C = 0;
    menu_record_set_five_flags(&state->flags_00, 1, 0, 0, 0, 1);
    field_menu_set_help_text(0);
}

/* --- 0x8017A754: publish the opening, option and closing records' endpoint pairs --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h),
 * so the node words its pointer-array view indexes by retail word (node id + 4) are guest
 * addresses, read through HOST(MENU_WORD()); a node's payload is its task's slot 0, at host
 * +0x28 (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Initializes node 0x1D's record (duration 6, mode -1), the three option records of nodes
 * 0x91..0x93 with mode 5 and y = (i + 1) * 0x40 + 0x3D, marked 0x0A when settings_option_available[i]
 * reports 1 and 0x0F otherwise, then node 0x60's closing record.
 */

void settings_screen_publish_endpoints(void)
{
    int i;
    PanelRecord *record;
    f32 value;

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x21)))->panel;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 61.0f);
    panel_record_set_animation_state(record, 0x0F, 0);

    for (i = 0; i < 3; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x95 + i)))->panel;
        value = (f32)((i + 1) * 0x40 + 0x3D);
        panel_record_start_two_axis(record, 6, 5, -398.0f, value);
        if (settings_option_available[i]() == 1) {
            panel_record_set_animation_state(record, 0x0A, 0);
        } else {
            panel_record_set_animation_state(record, 0x0F, 0);
        }
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state(record, 0x0F, 0);
}

/* --- 0x8017A8A8: publish the reverse transition's option endpoint pairs --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * node words its pointer-array view indexes by retail word (node id + 4) are guest
 * addresses, read through HOST(MENU_WORD()); a node's payload is its task's slot 0, at host
 * +0x28 (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Initializes node 0x91's record (mode 4), updates the option records of nodes 0x91..0x93
 * with mode -1 and y = (i + 1) * 0x40 + 0x3D, marked 0x0A when settings_option_available[i] reports 1
 * and 0x0F otherwise, then node 0x60's closing record.
 */

void settings_screen_publish_reverse_endpoints(void)
{
    int i;
    PanelRecord *record;
    f32 value;

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x95)))->panel;
    panel_record_start_two_axis(record, 6, 4, -8.0f, 61.0f);
    panel_record_set_animation_state(record, 0x0F, 0);

    for (i = 0; i < 3; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x95 + i)))->panel;
        value = (f32)((i + 1) * 0x40 + 0x3D);
        panel_record_start_two_axis(record, 6, -1, -8.0f, value);
        if (settings_option_available[i]() == 1) {
            panel_record_set_animation_state(record, 0x0A, 0);
        } else {
            panel_record_set_animation_state(record, 0x0F, 0);
        }
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    panel_record_set_animation_state(record, 0x0F, 0);
}

/* --- 0x8017A9FC: place the opening, option and closing records --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node words
 * its pointer-array view indexes by retail word (node id + 4) are guest addresses, read
 * through HOST(MENU_WORD()); a node's payload is its task's slot 0, at host +0x28
 * (SkiesTask, task.h) rather than raw +0x24, read through MENU_PAYLOAD_BYTES().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Applies the opening pair to node 0x1D's record, resets the option records of nodes
 * 0x91..0x93 (panel_record_reset_to_lower) and gives each y = (i + 1) * 0x40 + 0x3D through
 * panel_record_set_target/panel_record_set_position, then applies the closing pair to node 0x60's record.
 */

void settings_screen_place_records(void)
{
    PanelRecord *record;
    int i;
    float value;
    u8 *node;

    node = HOST(MENU_WORD(0x21));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_set_target(record, -8.0f, 61.0f);
    panel_record_set_position(record, -8.0f, 61.0f);

    for (i = 0; i < 3; i++) {
        node = HOST(MENU_WORD(0x95 + i));
        record = &MENU_PAYLOAD(node)->panel;
        value = (float)(((i + 1) << 6) + 0x3D);
        panel_record_reset_to_lower(record);
        panel_record_set_target(record, -398.0f, value);
        panel_record_set_position(record, -398.0f, value);
    }

    node = HOST(MENU_WORD(0x64));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}
