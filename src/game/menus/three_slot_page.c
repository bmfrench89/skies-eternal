/*
 * three_slot_page: the three-slot selection page.
 */

#include "menu_payload.h"
#include "menu_page.h"
#include "character_record.h"
#include "game_progress.h"

typedef signed char s8;

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;
typedef double f64;

typedef struct Config {
    u8 unknown00[0x7C];
    s32 slot;
} Config;

typedef struct ThreeSlotPageShowNodesConfig {
    u8 pad_00[0x7C];
    u32 index_7C;
    u8 pad_80[0xEC];
    u32 index_16C;
} ThreeSlotPageShowNodesConfig;

extern u8 menu_page_records[];
extern void *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_sprite_group_queue(const void *source, int value, f32 first, f32 second, f32 third);
extern void menu_output_record_init(void *output, s8 value, s8 index, s8 active, f32 amount);
extern void field_menu_resolve_resource_slot(int slot);
extern void field_menu_set_help_text(void *value);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_set_status_panel_selection(s8 value);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(u32 *flags, s8 first_wide, s8 second_wide, s8 third_wide, s8 fourth_wide, s8 fifth_wide);
extern void field_menu_fill_stat_row(s8 slot, s32 value, s8 state);
extern void panel_record_set_position(PanelRecord *record, f32 x, f32 y);
extern void panel_record_set_target(PanelRecord *record, f32 x, f32 y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_set_animation_state(PanelRecord *record, u16 state, u16 delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern void panel_record_reset_to_lower(PanelRecord *record);
extern void panel_record_reset_to_upper(PanelRecord *record);
extern void *sprite_file_find_group(void *table, int index);
extern u32 item_description_text(s16 value);

int three_slot_page_run_phases(void);
int three_slot_page_input(void);
void three_slot_page_member_window_transition(void);
void three_slot_page_setup_stat_column(void);
void three_slot_page_slide_member_window(int value_wide, int mode_wide);
void three_slot_page_close(void);
void three_slot_page_close_windows(void);
void three_slot_page_open_windows(void);
void three_slot_page_place_windows(void);
void three_slot_page_show_nodes(void);

/* --- 0x80174518: three-slot selection page phase machine --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so table word k
 * (node k - 4) is a guest address read through HOST() (the pointer-array view read
 * 8-byte words); a node is a host task (task.h), whose payload is slot 0 at host +0x28,
 * not raw +0x24; the 0xC0-byte node payload keeps its retail layout, so the kind's
 * record at +0xBC is a guest address read through HOST() (an 8-byte pointer there reads
 * past the block). The phase words and the party count are scalars read in place.
 * item_description_text returns the description text's guest address as a u32, as defined
 * (the decomp declared `void *`), passed to field_menu_set_help_text through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle" (three_slot_page_run_phases); Decision 0008, Decision 0009 (task
 * header) and Decision 0012.
 *
 * Switches on the phase word at table +0x314. Phase 0 resets the slot state from
 * settings +0x7C and the party count, opens the page (three_slot_page_show_nodes, three_slot_page_place_windows,
 * three_slot_page_open_windows), fills the three equipment slots (nodes 0x5A..0x5C) from the leading
 * member's record and shows the selected slot's help text; when state +4 is outside 0..2
 * it shows slot 2's, the value the loop left (retail). Phase 3 runs three_slot_page_input and,
 * with more than one member, draws the arrows (sprite groups 0x45/0x46) beside the
 * member window; it then closes toward screen 9 (confirm) or 3 (cancel). Returns 0.
 */

static inline void build_mask(u32 *out, s8 *count)
{
    s32 i;
    u32 mask;

    *out = mask = 0;
    for (i = 0; i < *count; i++) {
        mask |= 1 << i;
    }
    *out = mask;
}

int three_slot_page_run_phases(void)
{
    u8 *settings;
    u8 *global;
    MenuPageRecord *state;
    u8 *record;
    s32 i;
    int selected;
    void *inner;
    s32 value;
    int mode;
    int result;
    u8 *base;
    PanelRecord *payload;
    u8 *resource;

    state = MENU_PAGE();
    settings = menu_page_records;
    global = MENU_BYTES;

    switch (*(u32 *)(global + 0x314)) {
    case 0:
        state->lists[2].selected = *(u32 *)(settings + 0x7C);
        state->lists[2].previous = *(u32 *)(settings + 0x7C);
        build_mask(&state->lists[2].enabled, (s8 *)(global + 0x0C));
        menu_record_set_five_flags(&state->lists[0].flags, 1, 0, 0, 1, 0);
        field_menu_set_help_text(0);
        three_slot_page_show_nodes();
        three_slot_page_place_windows();
        three_slot_page_open_windows();

        selected = ((s8 *)&game_progress)[*(u32 *)(settings + 0x7C) + 0x328];
        field_menu_set_status_panel_selection(selected);
        record = (u8 *)((s8 *)&game_progress) + selected * 0x5C;
        for (i = 0; i < 3; i++) {
            inner = HOST(*(GuestPtr *)(MENU_PAYLOAD_BYTES(HOST(MENU_WORD(0x5E + i))) + 0xBC));
            switch (i) {
            case 0:
                value = *(s16 *)(record + 0x10);
                mode = 0;
                break;
            case 1:
                value = *(s16 *)(record + 0x12);
                mode = 1;
                break;
            case 2:
                value = *(s16 *)(record + 0x14);
                mode = 2;
                break;
            }
            field_menu_fill_stat_row(mode, value, (s8)(i + 1));
            menu_output_record_init(inner, (s8)i, mode, (s8)(i + 1), 1.0f);
        }

        switch (state->lists[0].selected) {
        case 0:
            value = *(s16 *)(record + 0x10);
            break;
        case 1:
            value = *(s16 *)(record + 0x12);
            break;
        case 2:
            value = *(s16 *)(record + 0x14);
            break;
        }
        if (value != -1) {
            field_menu_set_help_text(HOST(item_description_text((s16)value)));
        } else {
            field_menu_set_help_text(0);
        }
        *(u32 *)(global + 0x314) = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x314) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x314) = 3;
        }
        break;
    case 3:
        result = three_slot_page_input();
        base = MENU_BYTES;
        if (*(s8 *)(base + 0x0C) > 1) {
            payload = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(settings + 0x7C) + 4)))->panel;

            resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x45);
            *(f32 *)(resource + 0x14) = 24.0f + payload->top_right_x;
            *(f32 *)(resource + 0x18) = -16.0f + payload->top_right_y;
            field_sprite_group_queue(resource, 0, -5850.0f, 1.0f, *(f32 *)(base + 0x34C));

            resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x46);
            *(f32 *)(resource + 0x14) = 272.0f + payload->top_right_x;
            *(f32 *)(resource + 0x18) = -16.0f + payload->top_right_y;
            field_sprite_group_queue(resource, 0, -5850.0f, 1.0f, *(f32 *)(base + 0x34C));
        }
        switch (result) {
        case -1:
            *(u32 *)(global + 0x314) = 24;
            break;
        case 1:
            *(u32 *)(global + 0x314) = 12;
            break;
        }
        break;
    case 12:
        three_slot_page_close_windows();
        *(u32 *)(global + 0x314) = 18;
        break;
    case 18:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x318) = 0;
            field_menu_screen = 9;
            field_menu_select_screen_record(9);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x318) = 0;
            field_menu_screen = 9;
            field_menu_select_screen_record(9);
        }
        break;
    case 24:
        three_slot_page_close();
        *(u32 *)(global + 0x314) = 19;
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

/* --- 0x80174A18: three-slot selection page input --- */

#define THREE_SLOT_PAGE_INPUT_TABLE_ENTRY(id) ((SkiesTask *)MENU_NODE(id))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is the guest
 * address at retail +0x10 + 4 * id, read through HOST() (the struct view read 8-byte
 * node words).
 * item_description_text returns the description text's guest address as a u32, as defined
 * (the decomp declared `void *`), passed to field_menu_set_help_text through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Refreshes the selected slot's help text, then in companion mode 6 runs three_slot_page_member_window_transition;
 * otherwise moves the slot (+0x04, previous in +0x08) on the shoulder inputs and
 * restarts the two slot windows (nodes 0x5A + slot), confirms (returns 1) or cancels
 * (returns -1), or moves the member (+0x24) on inputs 0x11/0x10 and enters mode 6.
 * Returns 0 otherwise.
 */

/* Node `id` of the table. */

int three_slot_page_input(void)
{
    MenuPageRecord *state;
    int selected;
    s32 index;
    u8 *ui_record;
    u8 *record;
    s32 value;

    state = MENU_PAGE();
    selected = ((s8 *)&game_progress)[*(u32 *)(menu_page_records + 0x7C) + 0x328];
    field_menu_set_status_panel_selection(selected);

    record = (u8 *)((s8 *)&game_progress) + selected * 0x5C;
    switch (state->lists[0].selected) {
    case 0:
        value = *(s16 *)(record + 0x10);
        break;
    case 1:
        value = *(s16 *)(record + 0x12);
        break;
    case 2:
        value = *(s16 *)(record + 0x14);
        break;
    }
    if (value != -1) {
        field_menu_set_help_text(HOST(item_description_text((s16)value)));
    } else {
        field_menu_set_help_text(0);
    }

    switch (state->mode) {
    case 6:
        three_slot_page_member_window_transition();
        break;
    default:
        if (menu_input_fires(menu_pad_index, 5) != 0) {
            state->lists[0].previous = state->lists[0].selected;
            state->lists[0].selected += 1;
            if (state->lists[0].selected >= 3) {
                state->lists[0].selected = 0;
            }
        } else if (menu_input_fires(menu_pad_index, 4) != 0) {
            state->lists[0].previous = state->lists[0].selected;
            state->lists[0].selected -= 1;
            if (state->lists[0].selected < 0) {
                state->lists[0].selected = 2;
            }
        } else {
            if (menu_input_fires(menu_pad_index, 2) != 0) {
                field_menu_resolve_resource_slot(2);
                return 1;
            }
            if (menu_input_fires(menu_pad_index, 1) != 0) {
                field_menu_resolve_resource_slot(5);
                return -1;
            }
            if (menu_input_fires(menu_pad_index, 0x11) != 0) {
                state->lists[2].previous = state->lists[2].selected;
                state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, -1, state->lists[2].selected, 0, 7);
            } else if (menu_input_fires(menu_pad_index, 0x10) != 0) {
                state->lists[2].previous = state->lists[2].selected;
                state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, 1, state->lists[2].selected, 0, 7);
            } else {
                break;
            }
            goto set_companion;
        }
        index = state->lists[0].selected + 0x5A;
        ui_record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_INPUT_TABLE_ENTRY(index))) + 8;
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x15, 0);
        field_menu_resolve_resource_slot(4);
        index = state->lists[0].previous + 0x5A;
        ui_record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_INPUT_TABLE_ENTRY(index))) + 8;
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x14, 0);
        break;
    set_companion:
        state->mode = 6;
        break;
    }
    return 0;
}

/* --- 0x80174CB0: five-phase member window transition --- */

/*
 * Departure from the decomp: the
 * menu root field_menu_root is a host task (task.h), whose holder is slot 0 at host +0x28,
 * not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * Opens the member window page (three_slot_page_slide_member_window mode 1), waits for the transition or a
 * shoulder input (0x11/0x10), refreshes the stat column (three_slot_page_setup_stat_column), closes the page
 * (mode 0), waits again and hands back with +0x6C = 2.
 */

static inline MenuPageRecord *ThreeSlotPageMemberWindowTransitionState(void) {
    SkiesTask *root = (SkiesTask *)(*(void * *)&field_menu_root);
    MenuPageRecord **holder = (MenuPageRecord **)root->slots[0];
    return *holder;
}

static inline int ThreeSlotPageMemberWindowTransitionPhase(MenuPageRecord *state) {
    return state->step;
}

static inline int ThreeSlotPageMemberWindowTransitionSelector(MenuPageRecord *state) {
    return state->lists[4].selected;
}

static inline void ThreeSlotPageMemberWindowTransitionSetPhase(MenuPageRecord *state, int value) {
    state->step = value;
}

static inline void ThreeSlotPageMemberWindowTransitionSetCompanion(MenuPageRecord *state, int value) {
    state->mode = value;
}

void three_slot_page_member_window_transition(void) {
    MenuPageRecord *state = ThreeSlotPageMemberWindowTransitionState();

    switch (ThreeSlotPageMemberWindowTransitionPhase(state)) {
    case 0:
        ((void (*)(s8, int))three_slot_page_slide_member_window)((s8)ThreeSlotPageMemberWindowTransitionSelector(state), 1);
        ThreeSlotPageMemberWindowTransitionSetPhase(state, ThreeSlotPageMemberWindowTransitionPhase(state) + 1);
        break;
    case 1:
        if (field_menu_any_node_box_busy() == 0) {
            three_slot_page_setup_stat_column();
            ThreeSlotPageMemberWindowTransitionSetPhase(state, ThreeSlotPageMemberWindowTransitionPhase(state) + 1);
        } else if (menu_input_fires(menu_pad_index, 17) ||
                   menu_input_fires(menu_pad_index, 16)) {
            field_menu_release_node_boxes();
            three_slot_page_setup_stat_column();
            ThreeSlotPageMemberWindowTransitionSetPhase(state, ThreeSlotPageMemberWindowTransitionPhase(state) + 1);
        }
        break;
    case 2:
        ((void (*)(s8, int))three_slot_page_slide_member_window)((s8)ThreeSlotPageMemberWindowTransitionSelector(state), 0);
        ThreeSlotPageMemberWindowTransitionSetPhase(state, ThreeSlotPageMemberWindowTransitionPhase(state) + 1);
        break;
    case 3:
        if (field_menu_any_node_box_busy() == 0) {
            ThreeSlotPageMemberWindowTransitionSetPhase(state, ThreeSlotPageMemberWindowTransitionPhase(state) + 1);
        } else if (menu_input_fires(menu_pad_index, 17) ||
                   menu_input_fires(menu_pad_index, 16)) {
            field_menu_release_node_boxes();
            ThreeSlotPageMemberWindowTransitionSetPhase(state, ThreeSlotPageMemberWindowTransitionPhase(state) + 1);
        }
        break;
    case 4:
        ThreeSlotPageMemberWindowTransitionSetPhase(state, 0);
        ThreeSlotPageMemberWindowTransitionSetCompanion(state, 2);
        break;
    }
}

/* --- 0x80174E18: stat column setup --- */

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is the guest
 * address at retail +0x10 + 4 * id, read through HOST() (the struct view read 8-byte
 * node words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Stores the first party member's slot (+0x24) in settings +0x7C, places the member's
 * window (node `slot`) and restarts its transition (panel_record_reset_to_upper), and publishes the
 * member's three equipment ids through field_menu_fill_stat_row.
 */

void three_slot_page_setup_stat_column(void)
{
    Config *config = &(*(Config *)&menu_page_records);
    s32 slot;
    CharacterRecord *row;
    s32 character;
    u8 *record;
    s32 i;
    s16 value;
    u8 kind;

    slot = MENU_PAGE()->lists[2].selected;
    config->slot = slot;
    character = ((s8 *)&game_progress)[0x328 + slot];
    record = ((u8 *)TASK_SLOT0((SkiesTask *)MENU_NODE(slot))) + 8;
    panel_record_set_target(record, -348.0f, 61.0f);
    panel_record_set_position(record, -348.0f, 61.0f);
    panel_record_reset_to_upper(record);
    row = (CharacterRecord *)(((s8 *)&game_progress) + character * 0x5C);
    for (i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            value = row->weapon;
            kind = 0;
            break;
        case 1:
            value = row->armor;
            kind = 1;
            break;
        case 2:
            value = row->accessory;
            kind = 2;
            break;
        }
        ((void (*)(s8, s16, s8))field_menu_fill_stat_row)(kind, value, i + 1);
    }
}

/* --- 0x80174F40: slide the member window page --- */

#define THREE_SLOT_PAGE_SLIDE_MEMBER_WINDOW_TABLE_ENTRY(id) ((SkiesTask *)MENU_NODE(id))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so node `id` is the guest
 * address at retail +0x10 + 4 * id, read through HOST() (the struct view read 8-byte
 * node words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Mode 0 slides the window of the member at state +0x24 out (target 4), mode 1 the one
 * at +0x28 in (target 5); node 0x68, the three slot windows 0x5A..0x5C (0x58 apart) and
 * node 0x60 follow. For another mode retail starts the transitions of an unassigned
 * record (callers pass 0 or 1).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Node `id` of the table. */

void three_slot_page_slide_member_window(int value_wide, int mode_wide)
{
    s8 value = (s8)value_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    MenuPageRecord *state;
    int i;
    int animation_mode;
    float first;
    float second;
    float third;
    float fourth;
    float fifth;
    float sixth;
    float *record;
    MenuScreen *global;

    state = MENU_PAGE();

    switch (mode) {
    case 0:
        record = (float *)(((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SLIDE_MEMBER_WINDOW_TABLE_ENTRY(state->lists[2].selected))) + 8);
        first = -8.0f;
        second = 61.0f;
        third = 24.0f;
        fourth = 384.0f;
        fifth = 328.0f;
        sixth = 194.0f;
        animation_mode = 4;
        break;
    case 1:
        record = (float *)(((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SLIDE_MEMBER_WINDOW_TABLE_ENTRY(state->lists[2].previous))) + 8);
        first = -348.0f;
        second = 61.0f;
        third = 632.0f;
        fourth = 480.0f;
        fifth = 668.0f;
        sixth = 194.0f;
        animation_mode = 5;
        break;
    }

    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, -1, first, second);
    ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 0xF, 0);

    record = (float *)(((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SLIDE_MEMBER_WINDOW_TABLE_ENTRY(0x68))) + 8);
    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, -1, first, sixth);
    ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 0xF, 1);

    global = &menu_screen_table;
    for (i = 0; i < 3; i++) {
        record = (float *)(((u8 *)TASK_SLOT0((SkiesTask *)HOST(global->nodes_10[0x5A + i]))) + 8);
        panel_record_finish_animation(record);
        panel_record_start_two_axis(record, 6, animation_mode, fifth,
                    second + (float)(i * 0x58));
        ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 0xF, (unsigned short)i);
    }

    record = (float *)(((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SLIDE_MEMBER_WINDOW_TABLE_ENTRY(0x60))) + 8);
    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, -1, third, fourth);
    ((void (*)(void *, int, unsigned short))panel_record_set_animation_state)(record, 0xF, 0);
}

/* --- 0x8017519C: close the three-slot selection page --- */

#define THREE_SLOT_PAGE_CLOSE_TABLE_NODE(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so table word k
 * (node k - 4) is a guest address read through HOST() (the pointer-array view read
 * 8-byte words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Starts the closing transitions of the box records (payload +0x08) of nodes 0x22 and
 * 0x68, the three slot windows (0x58 apart, target 5) and node 0x60.
 */

/* Word k of the table (node k - 4). */

void three_slot_page_close(void)
{
    int index;
    u8 *record;

    record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_CLOSE_TABLE_NODE(0x26))) + 8;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 125.0f);
    panel_record_set_animation_state((u16 *)record, 0xF, 0);

    record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_CLOSE_TABLE_NODE(0x6C))) + 8;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 194.0f);
    panel_record_set_animation_state((u16 *)record, 0xF, 1);

    for (index = 0; index < 3; index++) {
        record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_CLOSE_TABLE_NODE(0x5E + index))) + 8;
        panel_record_start_two_axis(record, 6, 5, 668.0f,
                    (float)(index * 0x58 + 0x3D));
        panel_record_set_animation_state((u16 *)record, 0xF, index);
    }

    record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_CLOSE_TABLE_NODE(0x64))) + 8;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state((u16 *)record, 0xF, 0);
}

/* --- 0x801752F4: close the three slot windows --- */

#define THREE_SLOT_PAGE_CLOSE_WINDOWS_TABLE_NODE(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so table word k (node k -
 * 4) is a guest address read through HOST() (the pointer-array view read 8-byte words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Starts the closing transitions of the three slot windows' box records (payload +0x08,
 * 0x58 apart, target 5) and node 0x60's.
 */

/* Word k of the table (node k - 4). */

void three_slot_page_close_windows(void)
{
    int i;
    u8 *record;

    for (i = 0; i < 3; i++) {
        record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_CLOSE_WINDOWS_TABLE_NODE(0x5E + i))) + 8;

        panel_record_start_two_axis(record, 6, 5, 668.0f,
                    (f32)(i * 0x58 + 0x3D));
        panel_record_set_animation_state((u16 *)record, 0xF, i);
    }

    record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_CLOSE_WINDOWS_TABLE_NODE(0x64))) + 8;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state((u16 *)record, 0xF, 0);
}

/* --- 0x801753D4: open the three-slot page windows --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node word at each
 * retail offset is a guest address read through HOST() (the raw view read 8-byte
 * pointers there); a node is a host task (task.h), whose payload is slot 0 at host
 * +0x28, not raw +0x24; the menu root field_menu_root is a host task (task.h), whose holder
 * is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Starts the transitions of the box records (payload +0x08) of node 0x68, the three slot
 * windows (0x58 apart, target 4; the selected slot at state +4 first) and the help
 * window (table +0x190).
 */

void three_slot_page_open_windows(void)
{
    int i;
    MenuPageRecord *state;
    u8 *record;

    state = MENU_PAGE();

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x1B0)) + 8;
    ((void (*)(void *, s16, s16, f32, f32))panel_record_start_two_axis)(record, 6, -1, -8.0f, 194.0f);
    ((void (*)(u16 *, s16, u16))panel_record_set_animation_state)((u16 *)record, 0x0A, 0);

    for (i = 0; i < 3; i++) {
        record = MENU_PAYLOAD_BYTES(MENU_AT(0x178 + i * 4)) + 8;
        ((void (*)(void *, s16, s16, f32, f32))panel_record_start_two_axis)(record, 6, 4, 328.0f,
                    (f32)(i * 0x58 + 0x3D));
        if (i == state->lists[0].selected) {
            ((void (*)(u16 *, s16, u16))panel_record_set_animation_state)((u16 *)record, 0x0A, i);
        } else {
            ((void (*)(u16 *, s16, u16))panel_record_set_animation_state)((u16 *)record, 0x0F, i + 1);
        }
    }

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x190)) + 8;
    ((void (*)(void *, s16, s16, f32, f32))panel_record_start_two_axis)(record, 6, -1, 24.0f, 384.0f);
    ((void (*)(u16 *, s16, u16))panel_record_set_animation_state)((u16 *)record, 0x0F, 0);
}

/* --- 0x80175520: place the three-slot page windows --- */

#define THREE_SLOT_PAGE_PLACE_WINDOWS_TABLE_NODE(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so table word k
 * (node k - 4) is a guest address read through HOST() (the pointer-array view read
 * 8-byte words).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Resets (panel_record_reset_to_lower) and places (panel_record_set_target, panel_record_set_position) the box records (payload
 * +0x08) of the three slot windows (0x58 apart), nodes 0x68/0x69 (0x40 apart) and node
 * 0x60.
 */

/* Word k of the table (node k - 4). */

void three_slot_page_place_windows(void)
{
    int i;
    u8 *record;
    f32 position;

    for (i = 0; i < 3; i++) {
        record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_PLACE_WINDOWS_TABLE_NODE(0x5E + i))) + 8;
        position = (f32)(i * 0x58 + 0x3D);
        panel_record_reset_to_lower(record);
        panel_record_set_target(record, 668.0f, position);
        panel_record_set_position(record, 668.0f, position);
    }

    for (i = 0; i < 2; i++) {
        record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_PLACE_WINDOWS_TABLE_NODE(0x6C + i))) + 8;
        position = (f32)(i * 0x40 + 0xC2);
        panel_record_reset_to_lower(record);
        panel_record_set_target(record, -348.0f, position);
        panel_record_set_position(record, -348.0f, position);
    }

    record = ((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_PLACE_WINDOWS_TABLE_NODE(0x64))) + 8;
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}

/* --- 0x8017567C: show the three-slot page nodes --- */

#define THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so table word k (node k -
 * 4) is a guest address read through HOST() (the pointer-array view read 8-byte words);
 * the party count (+0x0C) is a scalar read in place.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Hides the menu nodes (field_menu_release_node_boxes_and_modes), then shows (payload +0x00 = 1) the current
 * member's window, every party member's window, the node at settings +0x16C + 0x1F,
 * nodes 0x68/0x69, the three slot windows 0x5A..0x5C and node 0x60.
 */

/* Word k of the table (node k - 4). */

void three_slot_page_show_nodes(void)
{
    ThreeSlotPageShowNodesConfig *config = (ThreeSlotPageShowNodesConfig *)menu_page_records;
    int i;

    field_menu_release_node_boxes_and_modes();

    *(u32 *)((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(*(u32 *)(menu_page_records + 0x7C) + 4))) = 1;
    for (i = 0; i < (s8)*(u8 *)(MENU_BYTES + 0x0C); i++) {
        *(u32 *)((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(i + 4))) = 1;
    }

    *(u32 *)((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(config->index_16C + 0x23))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(0x6C))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(0x6D))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(0x5E))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(0x5F))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(0x60))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(THREE_SLOT_PAGE_SHOW_NODES_TABLE_NODE(0x64))) = 1;
}
