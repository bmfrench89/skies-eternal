/*
 * card_screen: the field menu's card screen and its member window pages.
 */

#include "menu_payload.h"
#include "menu_page.h"

typedef signed char s8;

typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;
typedef signed int s32;
typedef unsigned short u16;

typedef struct CardScreenInputStepNode {
    u8 pad_00[0x24];
    u8 *payload_24;
} CardScreenInputStepNode;

typedef struct MemberWindowPageTaskView {
    u8 pad_00[0x08];
    s32 value_08;
    u8 pad_0C[0x04];
    s32 value_10;
} MemberWindowPageTaskView;

typedef struct MemberWindowPageTaskPanel {
    u8 pad_00[0x5C];
    u32 mask_5C;
} MemberWindowPageTaskPanel;

typedef struct MemberWindowPageTaskPayload {
    u8 pad_00[0xBC];
    GuestPtr view_BC;
} MemberWindowPageTaskPayload;

typedef struct MemberWindowPageTaskNode {
    u8 pad_00[0x24];
    MemberWindowPageTaskPayload *payload_24;
} MemberWindowPageTaskNode;

typedef struct MemberWindowPageTaskConfig {
    u8 pad_000[0x61C];
    s32 member_61C;
} MemberWindowPageTaskConfig;

typedef struct MemberWindowPageAnimateRecord {
    u8 pad_00[0x04];
    f32 start_x_04;
    f32 start_y_08;
    f32 end_x_0C;
    f32 end_y_10;
    f32 step_x_14;
    f32 step_y_18;
    u8 pad_1C[0x42 - 0x1C];
    u16 duration_42;
    u8 pad_44[0x48 - 0x44];
    u16 target_48;
} MemberWindowPageAnimateRecord;

typedef struct MemberWindowPageAnimatePayload {
    u8 pad_00[0x08];
    MemberWindowPageAnimateRecord record_08;
    u8 pad_54[0xBC - 0x54];
    GuestPtr view_BC;
} MemberWindowPageAnimatePayload;

typedef struct MemberWindowPageAnimateNode {
    u8 pad_00[0x24];
    MemberWindowPageAnimatePayload *payload_24;
} MemberWindowPageAnimateNode;

typedef struct MemberWindowPageAnimateConfig {
    u8 pad_000[0x61C];
    u32 member_61C;
} MemberWindowPageAnimateConfig;

typedef struct CardScreenFillSkillTablePair {
    s32 first;
    s32 second;
} CardScreenFillSkillTablePair;

_Static_assert(sizeof(MemberWindowPageTaskPayload) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");
_Static_assert(__builtin_offsetof(MemberWindowPageAnimatePayload, record_08) == 0x08, "the box record is payload +0x08");
_Static_assert(sizeof(MemberWindowPageAnimatePayload) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");

extern u8 menu_page_records[];
extern void *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_sprite_group_queue(const void *source, int value, f32 first, f32 second, f32 third);
extern void skill_table_copy_pairs(void *state, CardScreenFillSkillTablePair *source);
extern void field_menu_resolve_resource_slot(int slot);
extern s32 crew_role_off_duty_member(s32 member);
extern s32 crew_role_shown_member(s32 member);
extern void crew_snapshot_duty_states(s8 *flags);
extern void *crew_member_description(s8 value);
extern void field_menu_store_table_cell(CardScreenFillSkillTablePair *base, s32 row, s32 column, s32 value);
extern void field_menu_recompute_ship_stats(void);
extern void field_menu_set_help_text(void *value);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(u32 *flags, s32 a, s32 b, s32 c, s32 d, s32 e);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_finish_animation(MemberWindowPageAnimateRecord *record);
extern void panel_record_set_animation_state(MemberWindowPageAnimateRecord *record, s16 duration, s16 selector);
extern void panel_record_start_two_axis(PanelRecord *record, s16 duration, s16 sound, f32 target_x, f32 target_y);
extern void panel_record_reset_to_lower(MemberWindowPageAnimateRecord *record);
extern void *sprite_file_find_group(void *table, int index);
extern void flag_425_clear(int slot);
extern void flag_425_set(int slot);
extern int flag_425_test(s8 value);
extern int flag_40f_test(s8 selector);

int card_screen_state_step(void);
int card_screen_input_step(void);
void member_window_page_task(void);
void member_window_page_animate(int member_wide, int mode_wide);
void card_screen_open_list_page(void);
void card_screen_fill_skill_table(void);
void card_screen_start_resource_transitions(void);
void card_screen_start_sibling_transitions(void);
void card_screen_place_shared_windows(void);

/* --- 0x80171C80: card screen state step --- */

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h), so the node words at
 * retail +0x10 + 4 * id are guest addresses, read through HOST(), while the state words
 * (+0x2FC, +0x328, +0x32C, +0x350) stay in place; a node is a host task (SkiesTask,
 * task.h) whose payload is slot 0 at host +0x28, and the menu root field_menu_root's slot 0
 * (its holder block of one host pointer) is there too, not at the raw +0x24 the decomp
 * reads.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Steps state word +0x32C: state 0 activates the screen's nodes (payload mode 1; node 0x1B
 * also gets depth +0x74), runs the setup calls and enters state 2; state 2 goes to 3 on
 * completion or confirm; state 3 runs card_screen_input_step, places the markers 0x45/0x46 beside
 * node 0x85 and maps -1 to state 24 and 1 to 12; state 12 places the markers, swaps the
 * selected card pair's flags (crew_snapshot_duty_states, flag_425_set/flag_425_clear) and returns to 3;
 * state 18 clears +0x2FC and switches to screen 2; state 24 runs card_screen_start_resource_transitions, then 19;
 * state 19 clears +0x328 and switches to screen 0x0D.
 */

/* Places markers 0x45/0x46 beside the 0x224 node. Its entry data block starts
   8 bytes into the payload, as in selection_screen_place_effect_pair/selection_editor_place_markers/equipment_page_draw_arrows. */
static inline void card_screen_state_step_place_markers(void)
{
    u8 *base = MENU_BYTES;
    PanelRecord *record = &MENU_PAYLOAD(MENU_AT(0x224))->panel;
    u8 *resource;

    resource = sprite_file_find_group(field_menu_sprites2, 0x45);
    *(f32 *)(resource + 0x14) = 24.0f + record->x;
    *(f32 *)(resource + 0x18) = -16.0f + record->y;
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f, *(f32 *)(base + 0x350));

    resource = sprite_file_find_group(field_menu_sprites2, 0x46);
    *(f32 *)(resource + 0x14) = 272.0f + record->x;
    *(f32 *)(resource + 0x18) = -16.0f + record->y;
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f, *(f32 *)(base + 0x350));
}

int card_screen_state_step(void)
{
    u8 *global = MENU_BYTES;

    switch (*(u32 *)(global + 0x32C)) {
    case 0:
        field_menu_release_node_boxes_and_modes();
        MENU_PAYLOAD(MENU_AT(0x7C))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x7C))->draw.depth = -7990.0f;
        MENU_PAYLOAD(MENU_AT(0x20))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x1E8))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x1EC))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x21C))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x224))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x220))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x228))->shown = 1;
        MENU_PAYLOAD(MENU_AT(0x190))->shown = 1;
        field_menu_set_help_text(0);
        card_screen_place_shared_windows();
        card_screen_start_sibling_transitions();
        card_screen_open_list_page();
        *(u32 *)(global + 0x32C) = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x32C) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x32C) = 3;
        }
        break;
    case 3: {
        int result;

        result = card_screen_input_step();
        card_screen_state_step_place_markers();
        switch (result) {
        case -1:
            *(u32 *)(global + 0x32C) = 0x18;
            break;
        case 1:
            *(u32 *)(global + 0x32C) = 0x0C;
            break;
        }
        break;
    }
    case 12: {
        MenuPageRecord *state;
        s8 flags[0x18];
        int slot;

        card_screen_state_step_place_markers();
        state = MENU_PAGE();
        crew_snapshot_duty_states(flags);
        slot = state->lists[4].selected * 2;
        if (flags[slot] != -1) {
            if (flags[slot] == 0) {
                if (flags[slot + 1] == 1) {
                    flag_425_set(slot);
                    flag_425_clear(state->lists[4].selected * 2 + 1);
                }
            } else if (flags[slot + 1] == 0) {
                flag_425_clear(slot);
                flag_425_set(state->lists[4].selected * 2 + 1);
            }
        }
        field_menu_recompute_ship_stats();
        card_screen_fill_skill_table();
        *(u32 *)(global + 0x32C) = 3;
        break;
    }
    case 18:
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
    case 24:
        card_screen_start_resource_transitions();
        *(u32 *)(global + 0x32C) = 0x13;
        break;
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x328) = 0;
            field_menu_screen = 0x0D;
            field_menu_select_screen_record(0x0D);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x328) = 0;
            field_menu_screen = 0x0D;
            field_menu_select_screen_record(0x0D);
        }
        break;
    }

    return 0;
}

/* --- 0x801720EC: card screen input step --- */

#define ENTRY(id) ((CardScreenInputStepNode *)HOST(menu_screen_table.nodes_10[id]))

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h, MenuScreen), so node
 * `id` is a guest address at retail +0x10 + 4 * id (the decomp's struct view put it at
 * host +0x10 + 8 * id), read through HOST(); the menu payload keeps its retail 0xC0-byte
 * layout, so the kind's record at +0xBC is a guest address (the decomp's 8-byte load read
 * past the block's retail +0xBC word). The node and menu root views already read slot 0 at
 * host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Shows the selected card's text (crew_member_description of the card id at +0x10 of node
 * 0x85 + selection's record). In phase 6 runs member_window_page_task. Otherwise the cursor inputs
 * move the selection (0..0x18 through the mask) and re-animate nodes 0x83/0x85 + new and
 * old; confirm returns 1 unless flag_425_test rejects the card; cancel returns -1; the
 * character inputs move the character and enter phase 6. Returns 0 otherwise.
 */

/* menu_screen_table: screen globals; node table at 0x10 (menu_payload.h). */

int card_screen_input_step(void)
{
    MenuPageRecord *state;
    s32 index;
    u8 *ui_record;
    u8 *record;

    state = MENU_PAGE();
    record = HOST(*(GuestPtr *)(ENTRY((s8)state->lists[0].selected + 0x85)->payload_24 + 0xBC));
    field_menu_set_help_text(crew_member_description((s8)*(s32 *)(record + 0x10)));

    switch (state->mode) {
    case 6:
        member_window_page_task();
        break;
    default:
        if (menu_input_fires(menu_pad_index, 5) != 0) {
            state->lists[0].previous = state->lists[0].selected;
            state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, 1, state->lists[0].selected, 0, 0x18);
            if (state->lists[0].selected != state->lists[0].previous) {
                goto redraw;
            }
            break;
        } else if (menu_input_fires(menu_pad_index, 4) != 0) {
            state->lists[0].previous = state->lists[0].selected;
            state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, -1, state->lists[0].selected, 0, 0x18);
            if (state->lists[0].selected != state->lists[0].previous) {
                goto redraw;
            }
            break;
        } else {
            if (menu_input_fires(menu_pad_index, 2) != 0) {
                record = HOST(*(GuestPtr *)(ENTRY(state->lists[0].selected + 0x85)->payload_24 + 0xBC));
                if (flag_425_test((s8)*(s32 *)(record + 0x10)) != 0) {
                    break;
                }
                field_menu_resolve_resource_slot(2);
                return 1;
            }
            if (menu_input_fires(menu_pad_index, 1) != 0) {
                field_menu_resolve_resource_slot(5);
                return -1;
            }
            if (menu_input_fires(menu_pad_index, 0x11) != 0) {
                state->lists[4].previous = state->lists[4].selected;
                state->lists[4].selected = menu_mask_next_enabled(state->lists[4].enabled, -1, state->lists[4].selected, 0, 0x18);
            } else if (menu_input_fires(menu_pad_index, 0x10) != 0) {
                state->lists[4].previous = state->lists[4].selected;
                state->lists[4].selected = menu_mask_next_enabled(state->lists[4].enabled, 1, state->lists[4].selected, 0, 0x18);
            } else {
                break;
            }
            goto set_companion;
        }
    redraw:
        index = state->lists[0].selected + 0x83;
        ui_record = ENTRY(index)->payload_24 + 8;
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x15, 0);
        field_menu_resolve_resource_slot(4);
        index = state->lists[0].selected + 0x85;
        ui_record = ENTRY(index)->payload_24 + 8;
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x15, 0);
        index = state->lists[0].previous + 0x83;
        ui_record = ENTRY(index)->payload_24 + 8;
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x14, 0);
        index = state->lists[0].previous + 0x85;
        ui_record = ENTRY(index)->payload_24 + 8;
        ((void (*)(void *, int, int))panel_record_set_animation_state)(ui_record, 0x14, 0);
        break;
    set_companion:
        state->mode = 6;
        break;
    }
    return 0;
}

/* --- 0x801723A4: member window page task --- */

#define MEMBER_WINDOW_PAGE_TASK_TABLE_NODE(k) ((MemberWindowPageTaskNode *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail layout (menu_payload.h), so table word k (node k - 4) is
 * a guest address read through HOST() (the pointer-array view read 8-byte words); the
 * 0xC0-byte node payload keeps its retail layout, so the kind's record at +0xBC is a
 * guest address read through HOST() (an 8-byte pointer there reads past the block).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * A five-step task on the menu state's +0x70: opens the member window page (member_window_page_animate
 * mode 1), waits for the transition or a shoulder input (0x10/0x11), refreshes the four
 * member windows (nodes 0x85/0x83/0x86/0x84) from crew_role_shown_member and crew_role_off_duty_member and the
 * member's mode from the panel mask of node 0x82's record, closes the page (mode 0),
 * waits again and hands back with +0x6C = 2.
 */

/* Word k of the table (node k - 4). */

static inline MemberWindowPageTaskView *window_view(s32 index)
{
    return HOST(MEMBER_WINDOW_PAGE_TASK_TABLE_NODE(index)->payload_24->view_BC);
}

/* Refresh the four member windows and the current member record. */
static inline void refresh_member(MemberWindowPageTaskPanel *panel)
{
    MenuPageRecord *member = MENU_PAGE();
    MemberWindowPageTaskNode *node = MEMBER_WINDOW_PAGE_TASK_TABLE_NODE(0x89);
    MemberWindowPageTaskView *view = HOST(node->payload_24->view_BC);
    MemberWindowPageTaskConfig *config = &(*(MemberWindowPageTaskConfig *)&menu_page_records);

    view->value_10 = crew_role_shown_member(member->lists[4].selected);
    view = window_view(0x87);
    view->value_08 = crew_role_shown_member(member->lists[4].selected);
    view = window_view(0x8A);
    view->value_10 = crew_role_off_duty_member(member->lists[4].selected);
    view = window_view(0x88);
    view->value_08 = crew_role_off_duty_member(member->lists[4].selected);
    config->member_61C = member->lists[4].selected;
    if (panel->mask_5C & (1 << member->lists[4].selected)) {
        member->lists[0].enabled = 3;
    } else {
        member->lists[0].enabled = 1;
    }
    member->lists[0].selected = 0;
    member->lists[0].previous = 0;
}

static inline void refresh_panels(void)
{
    MemberWindowPageTaskPanel *panel = HOST(MEMBER_WINDOW_PAGE_TASK_TABLE_NODE(0x86)->payload_24->view_BC);

    refresh_member(panel);
}

void member_window_page_task(void)
{
    MenuPageRecord *state = MENU_PAGE();

    switch (state->step) {
    case 0:
        member_window_page_animate((s8)state->lists[4].selected, 1);
        state->step++;
        break;
    case 1:
        if (field_menu_any_node_box_busy() == 0) {
            refresh_panels();
            state->step++;
            break;
        }
        if (menu_input_fires(menu_pad_index, 0x11) == 0 && menu_input_fires(menu_pad_index, 0x10) == 0) {
            break;
        }
        field_menu_release_node_boxes();
        refresh_panels();
        state->step++;
        break;
    case 2:
        member_window_page_animate((s8)state->lists[4].selected, 0);
        state->step++;
        break;
    case 3:
        if (field_menu_any_node_box_busy() == 0) {
            state->step++;
            break;
        }
        if (menu_input_fires(menu_pad_index, 0x11) == 0 && menu_input_fires(menu_pad_index, 0x10) == 0) {
            break;
        }
        field_menu_release_node_boxes();
        state->step++;
        break;
    case 4:
        state->step = 0;
        state->mode = 2;
        break;
    }
}

/* --- 0x801726B4: animate the member window page open/closed --- */

#define MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(k) ((MemberWindowPageAnimateNode *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so table word
 * k (node k - 4) is a guest address read through HOST() (the pointer-array view read
 * 8-byte words); the 0xC0-byte node payload keeps its retail layout, so the panel record
 * at +0xBC is a guest address read through HOST() (the view's 8-byte pointer landed at
 * host +0xC0, past the block).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Mode 0 resets and opens the four member windows (nodes 0x85/0x83 always, 0x86/0x84
 * when the current member's bit is set in node 0x82's panel mask) toward their mode-0
 * endpoints; mode 1 slides them from the mode-1 column. Node 0x60 always follows. Other
 * modes leave the endpoints unset (retail behaviour; the caller only passes 0 or 1).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Window transition record; layout as read by panel_record_start_two_axis. */

/* Word k of the table (node k - 4). */

/*
 * Start the member-window slide transition. Mode 0 resets and opens the four
 * member windows (0x89/0x87 always, 0x8A/0x88 when the current member's bit is
 * set in the panel mask) toward their mode-0 endpoints; mode 1 slides them
 * from the mode-1 column. Window 0x64 always follows. Other modes leave the
 * endpoints unset (retail behaviour; the caller only passes 0 or 1).
 */
void member_window_page_animate(int member_wide, int mode_wide)
{
    s8 member = (s8)member_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    MemberWindowPageAnimateConfig *config;
    s16 target;
    MemberWindowPageTaskPanel *panel;
    MemberWindowPageAnimateRecord *record;
    f32 start0;
    f32 end0;
    f32 start1;
    f32 end1;
    f32 start2;
    f32 end2;
    f32 start3;
    f32 end3;
    f32 start4;
    f32 end4;

    config = &(*(MemberWindowPageAnimateConfig *)&menu_page_records);
    panel = HOST(MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x86)->payload_24->view_BC);

    switch (mode) {
    case 0:
        panel_record_reset_to_lower(&MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x89)->payload_24->record_08);
        panel_record_reset_to_lower(&MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x87)->payload_24->record_08);
        panel_record_reset_to_lower(&MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x8A)->payload_24->record_08);
        panel_record_reset_to_lower(&MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x88)->payload_24->record_08);
        start0 = 328.0f;
        target = 4;
        end0 = 61.0f;
        start1 = start0;
        end1 = 119.0f;
        start2 = start0;
        end2 = 183.0f;
        start3 = start0;
        end3 = 241.0f;
        start4 = 24.0f;
        end4 = 384.0f;
        break;
    case 1:
        start0 = 668.0f;
        target = 5;
        end0 = 61.0f;
        start1 = start0;
        end1 = 119.0f;
        start2 = start0;
        end2 = 183.0f;
        start3 = start0;
        end3 = 241.0f;
        start4 = 632.0f;
        end4 = 480.0f;
        break;
    }

    record = &MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x89)->payload_24->record_08;
    panel_record_finish_animation(record);
    ((void (*)(MemberWindowPageAnimateRecord *, u16, s16, f32, f32))panel_record_start_two_axis)(record, 6, target, start0, end0);
    panel_record_set_animation_state(record, 0xA, 1);

    record = &MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x87)->payload_24->record_08;
    panel_record_finish_animation(record);
    ((void (*)(MemberWindowPageAnimateRecord *, u16, s16, f32, f32))panel_record_start_two_axis)(record, 6, -1, start1, end1);
    panel_record_set_animation_state(record, 0xA, 1);

    if (panel->mask_5C & (1 << config->member_61C)) {
        record = &MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x8A)->payload_24->record_08;
        panel_record_finish_animation(record);
        ((void (*)(MemberWindowPageAnimateRecord *, u16, s16, f32, f32))panel_record_start_two_axis)(record, 6, target, start2, end2);
        panel_record_set_animation_state(record, 0xF, 2);

        record = &MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x88)->payload_24->record_08;
        panel_record_finish_animation(record);
        ((void (*)(MemberWindowPageAnimateRecord *, u16, s16, f32, f32))panel_record_start_two_axis)(record, 6, -1, start3, end3);
        panel_record_set_animation_state(record, 0xF, 2);
    }

    record = &MEMBER_WINDOW_PAGE_ANIMATE_TABLE_NODE(0x64)->payload_24->record_08;
    panel_record_finish_animation(record);
    ((void (*)(MemberWindowPageAnimateRecord *, u16, s16, f32, f32))panel_record_start_two_axis)(record, 6, -1, start4, end4);
    panel_record_set_animation_state(record, 0xF, 1);
}

/* --- 0x801729D0: open a list page --- */

#define KIND_RECORD(node) ((u8 *)HOST(*(GuestPtr *)((node)->payload_24 + 0xBC)))

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail layout (menu_payload.h), so table word k (node k - 4) is
 * a guest address read through HOST() (the pointer-array view read 8-byte words); the
 * 0xC0-byte node payload keeps its retail layout, so the kind's record at +0xBC is a
 * guest address read through HOST() (an 8-byte pointer there reads past the block). The
 * member index at state +0x44 is read as the s32 that crew_role_shown_member and crew_role_off_duty_member take
 * (the decomp read an 8-byte pointer there).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Resets the list state from node 0x82's record (mode 1 or 3 from its mask and the
 * member at settings +0x61C, selection mask from +0x58), publishes it through
 * menu_record_set_five_flags, refreshes the four member windows (nodes 0x85/0x83/0x86/0x84) and shows
 * the help text of the selected row's entry.
 */

/* The kind's record of a node (payload +0xBC). */

static inline u8 *SelectionEditorRunPhasesEntry(u32 index, u32 offset)
{
    return (u8 *)HOST(MENU_WORD(index + offset));
}

static inline void card_screen_open_list_page_body(void)
{
    MenuPageRecord *state = MENU_PAGE();
    u8 *config = menu_page_records;
    u8 *payload = KIND_RECORD((CardScreenInputStepNode *)HOST(MENU_WORD(0x86)));
    u8 *view;
    MenuPageRecord *child;

    state->lists[0].enabled = 0;
    if (*(u32 *)(payload + 0x5C) & (1 << *(u32 *)(config + 0x61C))) {
        state->lists[0].enabled = 3;
    } else {
        state->lists[0].enabled = 1;
    }
    state->lists[0].selected = 0;
    state->lists[0].previous = 0;
    state->lists[4].enabled = *(u32 *)(payload + 0x58);
    state->lists[4].selected = *(u32 *)(config + 0x61C);
    menu_record_set_five_flags(&state->lists[0].flags, 1, 0, 0, 0, 1);
    child = MENU_PAGE();
    view = KIND_RECORD((CardScreenInputStepNode *)HOST(MENU_WORD(0x89)));
    *(s32 *)(view + 0x10) = crew_role_shown_member(child->lists[4].selected);
    view = KIND_RECORD((CardScreenInputStepNode *)HOST(MENU_WORD(0x87)));
    *(s32 *)(view + 0x08) = crew_role_shown_member(child->lists[4].selected);
    view = KIND_RECORD((CardScreenInputStepNode *)HOST(MENU_WORD(0x8A)));
    *(s32 *)(view + 0x10) = crew_role_off_duty_member(child->lists[4].selected);
    view = KIND_RECORD((CardScreenInputStepNode *)HOST(MENU_WORD(0x88)));
    *(s32 *)(view + 0x08) = crew_role_off_duty_member(child->lists[4].selected);
    view = KIND_RECORD((CardScreenInputStepNode *)SelectionEditorRunPhasesEntry((s8)state->lists[0].selected, 0x89));
    field_menu_set_help_text(crew_member_description((s8)*(u32 *)(view + 0x10)));
}

void card_screen_open_list_page(void)
{
    card_screen_open_list_page_body();
}

/* --- 0x80172B54: fill the skill selection table --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node word at each
 * retail offset is a guest address read through HOST() (the raw view read 8-byte
 * pointers there); a node is a host task (task.h), whose payload is slot 0 at host
 * +0x28, not raw +0x24; the 0xC0-byte node payload keeps its retail layout, so the
 * kind's record at +0xBC is a guest address read through HOST() (an 8-byte pointer there
 * reads past the block).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Clears an 11 x 2 table of selectors to -1, fills each row from flag_40f_test and
 * flag_425_test (column 0 or 1 by the second) and hands it to skill_table_copy_pairs with the kind's
 * record of node 0x82 (table +0x218).
 */

void card_screen_fill_skill_table(void)
{
    CardScreenFillSkillTablePair table[11];
    void *state;
    s32 row;
    s32 column;
    s32 selector;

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
}

/* --- 0x80172C60: start the resource screen's window transitions --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h),
 * so the node word at each retail offset is a guest address read through HOST() (the raw
 * view read 8-byte pointers there); a node is a host task (task.h), whose payload is
 * slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Starts the transitions (panel_record_start_two_axis, panel_record_set_animation_state) of the box records (payload +0x08)
 * of eight nodes: three toward target 5, four reset (panel_record_reset_to_lower) toward their columns
 * and the help window (table +0x190).
 */

void card_screen_start_resource_transitions(void)
{
    void *record;

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x20)) + 8;
    panel_record_start_two_axis(record, 6, 5, -348.0f, 125.0f);
    panel_record_set_animation_state((s16 *)record, 0xF, 0);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x1E8)) + 8;
    panel_record_start_two_axis(record, 6, 5, -348.0f, 189.0f);
    panel_record_set_animation_state((s16 *)record, 0xF, 1);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x1EC)) + 8;
    panel_record_start_two_axis(record, 6, 5, -348.0f, 253.0f);
    panel_record_set_animation_state((s16 *)record, 0xF, 2);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x224)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, -1, 668.0f, 61.0f);
    panel_record_set_animation_state((s16 *)record, 0xF, 0);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x21C)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, -1, 668.0f, 119.0f);
    panel_record_set_animation_state((s16 *)record, 0xF, 0);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x228)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, -1, 668.0f, 183.0f);
    panel_record_set_animation_state((s16 *)record, 0xF, 1);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x220)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, -1, 668.0f, 241.0f);
    panel_record_set_animation_state((s16 *)record, 0xF, 1);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x190)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state((s16 *)record, 0xF, 1);
}

/* --- 0x80172E8C: start the sibling window transitions --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node word
 * at each retail offset is a guest address read through HOST() (the raw view read 8-byte
 * pointers there); a node is a host task (task.h), whose payload is slot 0 at host
 * +0x28, not raw +0x24; the 0xC0-byte node payload keeps its retail layout, so the
 * kind's record at +0xBC is a guest address read through HOST() (an 8-byte pointer there
 * reads past the block).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Resets and starts the transitions of the box records (payload +0x08) of the screen's
 * windows toward target 4; the two windows at +0x228/+0x220 only when the member at
 * settings +0x61C has its bit in the mask (+0x5C) of node 0x82's record.
 */

void card_screen_start_sibling_transitions(void)
{
    u8 *target;
    u8 *record;

    target = MENU_PAYLOAD_BYTES(MENU_AT(0x218));
    target = (u8 *)HOST(*(GuestPtr *)(target + 0xBC));

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x20)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, 4, -8.0f, 125.0f);
    panel_record_set_animation_state((s16 *)record, 0x0A, 0);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x1E8)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, 4, -8.0f, 189.0f);
    panel_record_set_animation_state((s16 *)record, 0x0A, 1);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x1EC)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, 4, -8.0f, 253.0f);
    panel_record_set_animation_state((s16 *)record, 0x0A, 2);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x224)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, -1, 328.0f, 61.0f);
    panel_record_set_animation_state((s16 *)record, 0x0A, 0);

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x21C)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, -1, 328.0f, 119.0f);
    panel_record_set_animation_state((s16 *)record, 0x0A, 0);

    if ((*(u32 *)(target + 0x5C) &
         (1u << *(u32 *)(menu_page_records + 0x61C))) != 0) {
        record = MENU_PAYLOAD_BYTES(MENU_AT(0x228)) + 8;
        panel_record_reset_to_lower(record);
        panel_record_start_two_axis(record, 6, -1, 328.0f, 183.0f);
        panel_record_set_animation_state((s16 *)record, 0x0F, 1);

        record = MENU_PAYLOAD_BYTES(MENU_AT(0x220)) + 8;
        panel_record_reset_to_lower(record);
        panel_record_start_two_axis(record, 6, -1, 328.0f, 241.0f);
        panel_record_set_animation_state((s16 *)record, 0x0F, 1);
    }

    record = MENU_PAYLOAD_BYTES(MENU_AT(0x190)) + 8;
    panel_record_reset_to_lower(record);
    panel_record_start_two_axis(record, 6, 4, 24.0f, 384.0f);
    panel_record_set_animation_state((s16 *)record, 0x0F, 1);
}

/* --- 0x80173104: place eight shared window records --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the node word
 * at each retail offset is a guest address read through HOST() (the raw view read 8-byte
 * pointers there); a node is a host task (task.h), whose payload is slot 0 at host
 * +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Publishes paired start/end positions (panel_record_set_target, panel_record_set_position) to the box records
 * (payload +0x08) of eight nodes.
 */

void card_screen_place_shared_windows(void)
{
    PanelRecord *record;

    record = &MENU_PAYLOAD(MENU_AT(0x20))->panel;
    panel_record_set_target(record, -348.0f, 125.0f);
    panel_record_set_position(record, -348.0f, 125.0f);

    record = &MENU_PAYLOAD(MENU_AT(0x1E8))->panel;
    panel_record_set_target(record, -348.0f, 189.0f);
    panel_record_set_position(record, -348.0f, 189.0f);

    record = &MENU_PAYLOAD(MENU_AT(0x1EC))->panel;
    panel_record_set_target(record, -348.0f, 253.0f);
    panel_record_set_position(record, -348.0f, 253.0f);

    record = &MENU_PAYLOAD(MENU_AT(0x224))->panel;
    panel_record_set_target(record, 668.0f, 61.0f);
    panel_record_set_position(record, 668.0f, 61.0f);

    record = &MENU_PAYLOAD(MENU_AT(0x21C))->panel;
    panel_record_set_target(record, 668.0f, 119.0f);
    panel_record_set_position(record, 668.0f, 119.0f);

    record = &MENU_PAYLOAD(MENU_AT(0x228))->panel;
    panel_record_set_target(record, 668.0f, 183.0f);
    panel_record_set_position(record, 668.0f, 183.0f);

    record = &MENU_PAYLOAD(MENU_AT(0x220))->panel;
    panel_record_set_target(record, 668.0f, 241.0f);
    panel_record_set_position(record, 668.0f, 241.0f);

    record = &MENU_PAYLOAD(MENU_AT(0x190))->panel;
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}
