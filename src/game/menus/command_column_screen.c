/*
 * command_column_screen: the command-column screen.
 */

#include "menu_payload.h"
#include "menu_page.h"
#include "game_progress.h"
#include "field_menu_sprites2.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;

typedef struct CommandColumnRunSelectionPayload {
    u32 field_00;
    u8 pad_04[0x70];
    float field_74;
} CommandColumnRunSelectionPayload;

typedef struct CommandColumnRunSelectionConfig {
    u8 pad_00[0x7C];
    int index_7C;
} CommandColumnRunSelectionConfig;

typedef struct CommandColumnRunSelectionResult {
    u8 pad_00[0x10];
    GuestPtr value_10; /* the help text */
} CommandColumnRunSelectionResult;

typedef struct CommandColumnRunSelectionQuery {
    int field_00;
    int field_04;
    u8 field_08;
    u8 pad_09[7];
    CommandColumnRunSelectionResult results[6];
} CommandColumnRunSelectionQuery;

typedef struct CommandColumnRebuildPageItem {
    u8 flags;
    s8 kind;
    u8 pad_02[2];
    s16 value_04;
    s16 id;
    s16 value_08;
    s16 value_0a;
    GuestPtr definition;
    GuestPtr record_10; /* the help text */
} CommandColumnRebuildPageItem;

typedef struct CommandColumnRebuildPageMenu {
    s32 selected;
    s32 category;
    u8 selector;
    u8 status;
    u8 field_0a;
    u8 pad_0b[5];
    CommandColumnRebuildPageItem items_10[6];
} CommandColumnRebuildPageMenu;

typedef struct CommandColumnMarkNodesReadyConfig {
    u8 pad_00[0x7C];
    u32 index_7C;
    u8 pad_80[0xEC];
    u32 index_16C;
} CommandColumnMarkNodesReadyConfig;

typedef struct CommandColumnResetForMemberRow {
    u8 state;
    s8 count;
    u8 unknown_02[2];
    short cost, id, value, priority;
    GuestPtr entry; /* const void * */
    u32 metadata;
} CommandColumnResetForMemberRow;

typedef struct CommandColumnResetForMemberQuery {
    int field_00;
    int result_04;
    u8 field_08;
    u8 field_09;
    s8 result_0A;
    u8 unknown_0B[5];
    CommandColumnResetForMemberRow rows[6];
} CommandColumnResetForMemberQuery;

typedef struct CommandColumnResetForMemberRecord {
    u8 pad_00[0x74];
    float field_74;
} CommandColumnResetForMemberRecord;

typedef struct CommandColumnResetForMemberConfig {
    u8 pad_00[0x7C];
    u32 index_7C;
} CommandColumnResetForMemberConfig;

_Static_assert(sizeof(CommandColumnRunSelectionResult) == 0x14, "a query row is 0x14 retail bytes");
_Static_assert(sizeof(CommandColumnRebuildPageItem) == 0x14, "a query row is 0x14 retail bytes");
_Static_assert(sizeof(CommandColumnResetForMemberRow) == 0x14, "a query row is 0x14 retail bytes");
_Static_assert(sizeof(CommandColumnResetForMemberQuery) == 0x88, "the query is 0x88 retail bytes");

extern u8 menu_page_records[];
extern FieldMenuSprites2 *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_sprite_group_queue(const void *source, int value, float first, float second, float third);
extern void command_list_entry_init(void *record, s8 selected, s8 index, s8 flag, s8 mode);
extern void *field_menu_resolve_resource_slot(int slot);
extern s8 field_menu_count_set_bits(u32 value);
extern void field_menu_set_help_text(void *value);
extern int field_menu_refresh_query(void *entry);
extern void field_menu_release_node_boxes_and_modes(void);
extern int party_member_knows_any_spell(int selector);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(void *record, int first, int second, int third, int fourth, int fifth);
extern int inventory_query_row_count(s8 member_wide, s8 selected, int mode, s8 page_wide);
extern void inventory_query_run(void *entry, s8 selector, int category, int selected, int mode);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern int menu_mask_next_enabled(u32 mask, int step, int value, int minimum, int maximum);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_set_animation_state(PanelRecord *record, int state, int delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern void panel_record_reset_to_upper(PanelRecord *record);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, u32 index);

int command_column_run_phases(void);
void command_column_queue_markers(void);
int command_column_run_selection(void);
void command_column_run_page_switch(void);
void command_column_rebuild_page(void);
void command_column_animate_page(int value_wide, int mode_wide);
void command_column_setup_closing_records(void);
void command_column_setup_opening_records(void);
void command_column_reset_menu_records(void);
void command_column_set_option_records(void);
void command_column_mark_nodes_ready(void);
void command_column_reset_for_member(void);

/* --- 0x801780C8: run the command-column screen's phase machine --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words),
 * and the phase words +0x300/+0x308/+0x30C are read in place; nodes and the menu root
 * field_menu_root are host tasks (task.h), whose slot 0 (payload, holder) is host +0x28,
 * not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Dispatches phases 0..3, 12, 18, 19 and 24 of table word +0x308: resets the page
 * (command_column_reset_for_member) and opens it, animating the two configuration-selected records in phase
 * 1; waits for field_menu_any_node_box_busy or manager slots 1/2; maps command_column_run_selection's result to phases 24
 * and 12; closes the records; clears node 0x62's mode in phase 24 and publishes modes 6
 * and 3 through field_menu_select_screen_record. Returns 0.
 */

int command_column_run_phases(void)
{
    u8 *global = MENU_BYTES;
    u32 phase = *(u32 *)(global + 0x308);

    switch (phase) {
    case 0:
    {
        MenuPageRecord **holder = (MenuPageRecord **)field_menu_root->slots[0];
        MenuPageRecord *state = *holder;

        ((void (*)(void *))command_column_reset_for_member)(holder);
        state->mode = 2;
        menu_record_set_five_flags(state, 1, 1, 0, 0, 0);
        field_menu_set_help_text((void *)0);
        command_column_mark_nodes_ready();
        command_column_set_option_records();
        command_column_setup_opening_records();
        *(u32 *)(global + 0x308) = 2;
        break;
    }
    case 1:
    {
        MenuPageRecord **holder = (MenuPageRecord **)field_menu_root->slots[0];
        MenuPageRecord *state = *holder;
        PanelRecord *record;

        ((void (*)(void *))command_column_reset_for_member)(holder);
        state->mode = 2;
        menu_record_set_five_flags(state, 1, 1, 0, 0, 0);
        field_menu_set_help_text((void *)0);
        command_column_mark_nodes_ready();
        MENU_PAYLOAD(HOST(MENU_WORD(0x66)))->shown = 1;
        command_column_reset_menu_records();

        record = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x7C) + 4)))->panel;
        panel_record_start_two_axis(record, 6, 4, -8.0f, 61.0f);
        panel_record_set_animation_state(record, 0xF, 0);

        record = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x16C) + 0x23)))->panel;
        panel_record_start_two_axis(record, 6, 4, -8.0f, 125.0f);
        panel_record_set_animation_state(record, 0xF, 1);

        *(u32 *)(global + 0x308) = 2;
        break;
    }
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x308) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x308) = 3;
        }
        break;
    case 3:
    {
        int result = command_column_run_selection();

        ((int (*)(void))command_column_queue_markers)();
        switch (result) {
        case -1:
            *(u32 *)(global + 0x308) = 24;
            break;
        case 1:
            *(u32 *)(global + 0x308) = 12;
            break;
        }
        break;
    }
    case 12:
    {
        PanelRecord *record = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x7C) + 4)))->panel;

        panel_record_start_two_axis(record, 6, 5, -348.0f, 61.0f);
        panel_record_set_animation_state(record, 0xF, 0);

        record = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x16C) + 0x23)))->panel;
        panel_record_start_two_axis(record, 6, 5, -348.0f, 125.0f);
        panel_record_set_animation_state(record, 0xF, 1);
        *(u32 *)(global + 0x308) = 18;
        break;
    }
    case 18:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x30C) = 0;
            field_menu_screen = 6;
            field_menu_select_screen_record(6);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x30C) = 0;
            field_menu_screen = 6;
            field_menu_select_screen_record(6);
        }
        break;
    case 24:
    {
        u8 *node = MENU_AT(0x198);
        MenuPayload *payload = MENU_PAYLOAD(node);

        payload->shown = 0;
        command_column_setup_closing_records();
        *(u32 *)(global + 0x308) = 19;
        break;
    }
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

/* --- 0x801784D8: queue the command-column screen's markers --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words),
 * and the party count +0x0C and alpha words +0x34C/+0x354 are read in place; nodes and
 * the menu root field_menu_root are host tasks (task.h), whose slot 0 (payload, holder) is
 * host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * With more than one party member, queues markers 0x45 and 0x46 beside the payload
 * position (+0x2C/+0x30) of the node in word +0x7C + 4 of the configuration; when
 * field_menu_count_set_bits reports more than one flag bit, queues markers 0x44 and 0x43 at word
 * 0x3E's x plus 0x30 per selected index (state +0x14).
 */

void command_column_queue_markers(void)
{
    u8 *node;
    MenuPayload *payload;
    u8 *resource;
    MenuPageRecord *state;
    u8 *global;
    u8 *settings;
    s8 mode;

    global = MENU_BYTES;
    settings = menu_page_records;
    mode = *(s8 *)(global + 0x0C);
    state = MENU_PAGE();

    if (mode > 1) {
        node = (u8 *)HOST(MENU_WORD(*(u32 *)(settings + 0x7C) + 4));
        payload = MENU_PAYLOAD(node);

        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x45);
        *(float *)(resource + 0x14) = 24.0f + payload->panel.top_right_x;
        *(float *)(resource + 0x18) = -16.0f + payload->panel.top_right_y;
        field_sprite_group_queue(resource, 0, -3100.0f, 1.0f,
                    *(float *)(global + 0x34C));

        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x46);
        *(float *)(resource + 0x14) = 272.0f + payload->panel.top_right_x;
        *(float *)(resource + 0x18) = -16.0f + payload->panel.top_right_y;
        field_sprite_group_queue(resource, 0, -3100.0f, 1.0f,
                    *(float *)(global + 0x34C));
    }

    if (field_menu_count_set_bits(state->lists[1].enabled) > 1) {
        float value;

        payload = MENU_PAYLOAD(HOST(MENU_WORD(0x3E)));
        value = (5.0f + payload->panel.top_right_x) +
                (float)(state->lists[1].selected * 0x30);
        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x44);
        *(float *)(resource + 0x14) = value;
        *(float *)(resource + 0x18) = 179.0f;
        field_sprite_group_queue(resource, 0, -3100.0f, 1.0f,
                    *(float *)(global + 0x354));

        value = (47.0f + payload->panel.top_right_x) +
                (float)(state->lists[1].selected * 0x30);
        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x43);
        *(float *)(resource + 0x14) = value;
        *(float *)(resource + 0x18) = 179.0f;
        field_sprite_group_queue(resource, 0, -3100.0f, 1.0f,
                    *(float *)(global + 0x354));
    }
}

/* --- 0x801786C0: run the command-column selection --- */

#define NODE(id) ((SkiesTask *)MENU_NODE(id))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id`
 * is the guest address at retail +0x10 + 4 * id, read through HOST(); the decomp's
 * struct view put the nodes at 8 host bytes each. The query rows keep their retail
 * 0x14-byte layout, so a row's help word +0x10 is the text's guest address, passed to
 * field_menu_set_help_text through HOST(); the decomp's `void *` made the rows 0x18 bytes, past the
 * 0x88-byte query.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Builds the six-record query for the leading member, marks node 0x62 and publishes the
 * selected record's help word; in mode 6 clears node 0x62 and runs command_column_run_page_switch.
 * Otherwise moves the selection (inputs 5/4), the column (inputs 7/6, shifting payload
 * +0x74 of nodes 0x3B + old/new by two steps each) or the page (inputs 0x10/0x11,
 * entering mode 6), confirms (input 2, returning 1 when field_menu_refresh_query accepts) or cancels
 * (input 1, returning -1).
 */

int command_column_run_selection(void)
{
    CommandColumnRunSelectionQuery query;
    MenuPageRecord *state;
    int count;

    state = MENU_PAGE();
    count = inventory_query_row_count(
        (s8)((u8 *)&game_progress)[(*(CommandColumnRunSelectionConfig *)&menu_page_records).index_7C + 0x328],
        (s8)state->lists[1].selected, 1, (s8)state->lists[4].selected);

    ((CommandColumnRunSelectionPayload *)TASK_SLOT0(NODE(0x62)))->field_00 = 1;
    ((void (*)(u32 *, s8, s8, s8, s8, s8))menu_record_set_five_flags)(&state->lists[0].flags, 1, 1, 0, 0, 0);

    inventory_query_run(
        &query,
        (s8)((u8 *)&game_progress)[(*(CommandColumnRunSelectionConfig *)&menu_page_records).index_7C + 0x328],
        state->lists[1].selected,
        state->lists[4].selected,
        1);
    field_menu_set_help_text(HOST(query.results[state->lists[0].selected].value_10));

    switch (state->mode) {
    case 6:
        ((CommandColumnRunSelectionPayload *)TASK_SLOT0(NODE(0x62)))->field_00 = 0;
        ((int (*)(void))command_column_run_page_switch)();
        state->lists[0].selected = 0;
        goto done;
    default:
        goto handle_input;
    }

handle_input:
    if (menu_input_fires(menu_pad_index, 5) != 0) {
        state->lists[0].previous = state->lists[0].selected;
        state->lists[0].selected++;
        if (state->lists[0].selected >= count) {
            state->lists[0].selected = 0;
        }
        goto update_first;
    }

    if (menu_input_fires(menu_pad_index, 4) != 0) {
        state->lists[0].previous = state->lists[0].selected;
        state->lists[0].selected--;
        if (state->lists[0].selected < 0) {
            state->lists[0].selected = count - 1;
        }
        goto update_first;
    }

    if (menu_input_fires(menu_pad_index, 7) != 0) {
        state->lists[1].previous = state->lists[1].selected;
        state->lists[1].selected = menu_mask_next_enabled(state->lists[1].enabled, 1, state->lists[1].selected,
                                      0, 7);
        goto update_second;
    }

    if (menu_input_fires(menu_pad_index, 6) != 0) {
        state->lists[1].previous = state->lists[1].selected;
        state->lists[1].selected = menu_mask_next_enabled(state->lists[1].enabled, -1, state->lists[1].selected,
                                      0, 7);
        goto update_second;
    }

    if (menu_input_fires(menu_pad_index, 0x10) != 0) {
        state->lists[2].previous = state->lists[2].selected;
        state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, 1, state->lists[2].selected,
                                      0, 7);
        goto complete;
    }

    if (menu_input_fires(menu_pad_index, 0x11) != 0) {
        state->lists[2].previous = state->lists[2].selected;
        state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, -1, state->lists[2].selected,
                                      0, 7);
        goto complete;
    }

    if (menu_input_fires(menu_pad_index, 2) != 0) {
        if (field_menu_refresh_query(&query) == 1) {
            field_menu_resolve_resource_slot(2);
            return 1;
        }
        field_menu_resolve_resource_slot(3);
        goto done;
    }

    if (menu_input_fires(menu_pad_index, 1) != 0) {
        field_menu_resolve_resource_slot(5);
        return -1;
    }
    goto done;

update_first:
    if (state->lists[0].previous == state->lists[0].selected) {
        goto done;
    }
    field_menu_resolve_resource_slot(0);
    goto done;

update_second:
    if (state->lists[1].previous == state->lists[1].selected) {
        goto done;
    }
    field_menu_resolve_resource_slot(0);
    state->lists[0].selected = 0;
    state->lists[0].previous = 0;
    {
        int index;

        index = state->lists[1].previous + 0x3B;
        ((CommandColumnRunSelectionPayload *)TASK_SLOT0(NODE(index)))->field_74 -= 150.0f;
        ((CommandColumnRunSelectionPayload *)TASK_SLOT0(NODE(index)))->field_74 -= 150.0f;
        index = state->lists[1].selected + 0x3B;
        ((CommandColumnRunSelectionPayload *)TASK_SLOT0(NODE(index)))->field_74 += 150.0f;
        ((CommandColumnRunSelectionPayload *)TASK_SLOT0(NODE(index)))->field_74 += 150.0f;
    }
    goto done;

complete:
    state->mode = 6;

done:
    return 0;
}

/* --- 0x80178A60: run the page-switch transition --- */

/*
 * Departure from the decomp: the menu root field_menu_root is a host task (task.h), whose holder is slot 0 at host
 * +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * Dispatches the phase at state +0x70: 0 and 2 start the opening and closing animations
 * (command_column_animate_page with the selector +0x44), 1 and 3 wait for field_menu_any_node_box_busy or inputs 16/17
 * (1 also rebuilds the page through command_column_rebuild_page), and 4 resets the phase and sets the
 * companion mode +0x6C to 2.
 */

static inline MenuPageRecord *CommandColumnRunPageSwitchState(void) {
    MenuPageRecord **holder = (MenuPageRecord **)field_menu_root->slots[0];
    return *holder;
}

static inline int CommandColumnRunPageSwitchPhase(MenuPageRecord *state) {
    return state->step;
}

static inline int CommandColumnRunPageSwitchSelector(MenuPageRecord *state) {
    return state->lists[4].selected;
}

static inline void CommandColumnRunPageSwitchSetPhase(MenuPageRecord *state, int value) {
    state->step = value;
}

static inline void CommandColumnRunPageSwitchSetCompanion(MenuPageRecord *state, int value) {
    state->mode = value;
}

void command_column_run_page_switch(void) {
    MenuPageRecord *state = CommandColumnRunPageSwitchState();

    switch (CommandColumnRunPageSwitchPhase(state)) {
    case 0:
        ((void (*)(s8, int))command_column_animate_page)((s8)CommandColumnRunPageSwitchSelector(state), 1);
        CommandColumnRunPageSwitchSetPhase(state, CommandColumnRunPageSwitchPhase(state) + 1);
        break;
    case 1:
        if (field_menu_any_node_box_busy() == 0) {
            command_column_rebuild_page();
            CommandColumnRunPageSwitchSetPhase(state, CommandColumnRunPageSwitchPhase(state) + 1);
        } else if (menu_input_fires(menu_pad_index, 17) ||
                   menu_input_fires(menu_pad_index, 16)) {
            field_menu_release_node_boxes();
            command_column_rebuild_page();
            CommandColumnRunPageSwitchSetPhase(state, CommandColumnRunPageSwitchPhase(state) + 1);
        }
        break;
    case 2:
        ((void (*)(s8, int))command_column_animate_page)((s8)CommandColumnRunPageSwitchSelector(state), 0);
        CommandColumnRunPageSwitchSetPhase(state, CommandColumnRunPageSwitchPhase(state) + 1);
        break;
    case 3:
        if (field_menu_any_node_box_busy() == 0) {
            CommandColumnRunPageSwitchSetPhase(state, CommandColumnRunPageSwitchPhase(state) + 1);
        } else if (menu_input_fires(menu_pad_index, 17) ||
                   menu_input_fires(menu_pad_index, 16)) {
            field_menu_release_node_boxes();
            CommandColumnRunPageSwitchSetPhase(state, CommandColumnRunPageSwitchPhase(state) + 1);
        }
        break;
    case 4:
        CommandColumnRunPageSwitchSetPhase(state, 0);
        CommandColumnRunPageSwitchSetCompanion(state, 2);
        break;
    }
}

/* --- 0x80178BC8: rebuild the command-column page --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so a node is
 * the guest address at retail +0x10 + 4 * id, read through HOST() (the pointer-array
 * view read 8-byte words); a node is a host task (task.h), whose payload is slot 0 at
 * host +0x28, not raw +0x24; the payload keeps its retail 0xC0 bytes, so the kind's
 * record at +0xBC is a guest address, read through HOST(). The query rows keep their
 * retail 0x14-byte layout, so a row's entry word +0x0C and help word +0x10 are guest
 * addresses, the help text passed to field_menu_set_help_text through HOST(); the decomp's pointers
 * made the rows 0x20 bytes, past the 0x88-byte query.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012; "Menu-query selector
 * width (inventory_query_run)".
 *
 * Makes state +0x24 the configuration's member (+0x7C), resets that member's record and
 * the seven column records of nodes 0x3A..0x40, resets the page (command_column_reset_for_member,
 * command_column_mark_nodes_ready), refreshes the columns' kind records through command_list_entry_init, rebuilds the
 * query with the unmasked state word +0x44 and publishes the selected item's help word.
 */

void command_column_rebuild_page(void)
{
    u8 *global;
    s8 *table;
    s32 selected;
    MenuPageRecord *state;
    PanelRecord *entry;
    s32 i;
    PanelRecord *record;
    CommandColumnRebuildPageMenu menu;

    global = menu_page_records;
    state = MENU_PAGE();
    table = ((s8 *)&game_progress) + 0x328;
    selected = table[state->lists[2].selected];
    *(u32 *)(global + 0x7C) = state->lists[2].selected;
    record = &MENU_PAYLOAD(HOST(MENU_WORD(state->lists[2].selected + 4)))->panel;
    panel_record_set_target(record, -348.0f, 61.0f);
    panel_record_set_position(record, -348.0f, 61.0f);
    panel_record_reset_to_upper(record);
    for (i = 0; i < 7; i++) {
        entry = &MENU_PAYLOAD(MENU_AT(0x10 + (i + 0x3A) * 4))->panel;
        panel_record_set_target(entry, 668.0f, 204.0f);
        panel_record_set_position(entry, 668.0f, 204.0f);
    }
    command_column_reset_for_member();
    command_column_mark_nodes_ready();
    for (i = 0; i < 7; i++) {
        command_list_entry_init(HOST(*(GuestPtr *)(MENU_PAYLOAD_BYTES(HOST(MENU_WORD(i + 0x3A + 4))) + 0xBC)),
                    selected, i - 1, 1, 0);
    }
    inventory_query_run(&menu, (s8)table[*(u32 *)(global + 0x7C)], state->lists[1].selected, state->lists[4].selected, 1);
    field_menu_set_help_text(HOST(menu.items_10[state->lists[0].selected].record_10));
}

/* --- 0x80178D2C: animate the command-column page in or out --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words);
 * nodes and the menu root field_menu_root are host tasks (task.h), whose slot 0 (payload,
 * holder) is host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Mode 0 animates the record (payload +8) of the member in state +0x24 out, mode 1 the
 * member in state +0x28 in (panel_record_finish_animation, panel_record_start_two_axis, panel_record_set_animation_state), then table word
 * 0x3E, words 0x3F..0x44 and word 0x64 with the mode's endpoint pairs.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void command_column_animate_page(int value_wide, int mode_wide)
{
    s8 value = (s8)value_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    int index;
    MenuPageRecord *state;
    PanelRecord *record;
    float fixed_first;
    float fixed_second;
    float dynamic_first;
    float dynamic_second;
    float final_first;
    float final_second;
    int animation_mode;

    state = MENU_PAGE();

    switch (mode) {
    case 0:
        record = &MENU_PAYLOAD(HOST(MENU_WORD((u32)state->lists[2].selected + 4)))->panel;
        fixed_first = 328.0f;
        fixed_second = 204.0f;
        dynamic_first = -8.0f;
        dynamic_second = 61.0f;
        final_first = 24.0f;
        final_second = 384.0f;
        animation_mode = 4;
        break;
    case 1:
        record = &MENU_PAYLOAD(HOST(MENU_WORD((u32)state->lists[2].previous + 4)))->panel;
        fixed_first = 668.0f;
        fixed_second = 204.0f;
        dynamic_first = -348.0f;
        dynamic_second = 61.0f;
        final_first = 632.0f;
        final_second = 480.0f;
        animation_mode = 5;
        /* fall through */
    }

    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, animation_mode, dynamic_first,
                dynamic_second);
    panel_record_set_animation_state(record, 0xF, 2);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x3E)))->panel;
    panel_record_start_two_axis(record, 6, animation_mode, fixed_first, fixed_second);
    panel_record_set_animation_state(record, 0xF, 0);

    for (index = 0; index < 6; index++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x3F + index)))->panel;
        panel_record_start_two_axis(record, 6, -1, fixed_first, fixed_second);
        panel_record_set_animation_state(record, 0xF, 0);
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, animation_mode, final_first, final_second);
    panel_record_set_animation_state(record, 0xF, 3);
}

/* --- 0x80178F6C: set up the command-column page's closing records --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words);
 * nodes and the menu root field_menu_root are host tasks (task.h), whose slot 0 (payload,
 * holder) is host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Animates the record (payload +8) of the node in word +0x16C + 0x23 of the
 * configuration, of word 0x3E, of words 0x3F..0x44 whose bit is set in state +0x1C, and
 * of word 0x64 with their retail endpoint pairs.
 */

void command_column_setup_closing_records(void)
{
    int i;
    MenuPageRecord *state;
    PanelRecord *record;

    state = MENU_PAGE();

    record = &MENU_PAYLOAD(HOST(MENU_WORD(*(u32 *)(menu_page_records + 0x16C) + 0x23)))->panel;
    panel_record_start_two_axis(record, 6, 5, -348.0f, 125.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x3E)))->panel;
    panel_record_start_two_axis(record, 6, -1, 668.0f, 204.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    for (i = 0; i < 6; i++) {
        if ((state->lists[1].enabled & (1u << i)) != 0) {
            record = &MENU_PAYLOAD(HOST(MENU_WORD(0x3F + i)))->panel;
            panel_record_start_two_axis(record, 6, -1, 668.0f, 204.0f);
            panel_record_set_animation_state(record, 0xF, 0);
        }
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x801790C8: set up the command-column page's opening records --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words);
 * nodes and the menu root field_menu_root are host tasks (task.h), whose slot 0 (payload,
 * holder) is host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Clears state +0x04/+0x08 and animates the record (payload +8) of the node in table
 * word 0x3E, of words 0x3F..0x44 whose bit is set in state +0x1C, and of word 0x64.
 */

void command_column_setup_opening_records(void)
{
    int index;
    MenuPageRecord *state;
    PanelRecord *record;

    state = MENU_PAGE();
    state->lists[0].selected = 0;
    state->lists[0].previous = 0;

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x3E)))->panel;
    panel_record_start_two_axis(record, 6, 4, 328.0f, 204.0f);
    panel_record_set_animation_state(record, 0x0F, 0);

    for (index = 0; index < 6; index++) {
        if ((state->lists[1].enabled & (1u << index)) != 0) {
            record = &MENU_PAYLOAD(HOST(MENU_WORD(0x3F + index)))->panel;
            panel_record_start_two_axis(record, 6, -1, 328.0f, 204.0f);
            panel_record_set_animation_state(record, 0x0F, 0);
        }
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    panel_record_set_animation_state(record, 0x0F, 0);
}

/* --- 0x801791E0: reset two configuration-selected menu records --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words);
 * a node is a host task (task.h), whose payload is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Resets the record (payload +8) of the nodes in table words +0x7C + 4 and +0x16C + 0x23
 * of the configuration (panel_record_reset_to_upper) and applies its float pair through panel_record_set_target and
 * panel_record_set_position.
 */

void command_column_reset_menu_records(void)
{
    u8 *node;
    PanelRecord *record;
    u32 index;

    index = *(u32 *)(menu_page_records + 0x7C);
    node = (u8 *)HOST(MENU_WORD(index + 4));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_reset_to_upper(record);
    panel_record_set_target(record, -348.0f, 61.0f);
    panel_record_set_position(record, -348.0f, 61.0f);

    index = *(u32 *)(menu_page_records + 0x16C);
    node = (u8 *)HOST(MENU_WORD(index + 0x23));
    record = &MENU_PAYLOAD(node)->panel;
    panel_record_reset_to_upper(record);
    panel_record_set_target(record, -348.0f, 125.0f);
    panel_record_set_position(record, -348.0f, 125.0f);
}

/* --- 0x801792A4: set the command-column page's option and closing records --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words);
 * a node is a host task (task.h), whose payload is slot 0 at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Applies the common float pair to the records (payload +8) of table words 0x3E..0x44
 * through panel_record_set_target and panel_record_set_position, then the retail pairs to words 0x66 and 0x64.
 */

void command_column_set_option_records(void)
{
    int i;
    PanelRecord *record;

    for (i = 0; i < 7; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x3E + i)))->panel;
        panel_record_set_target(record, 668.0f, 204.0f);
        panel_record_set_position(record, 668.0f, 204.0f);
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x66)))->panel;
    panel_record_set_target(record, 328.0f, 204.0f);
    panel_record_set_position(record, 328.0f, 204.0f);

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}

/* --- 0x80179388: mark the command-column page's nodes ready --- */

#define TABLE_WORD(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words),
 * and the party count +0x0C is read in place.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Calls field_menu_release_node_boxes_and_modes and sets the payload mode word of the nodes in table word +0x7C + 4
 * of the configuration, words 4.. for each party member, word +0x16C + 0x23, word 0x3E,
 * words 0x3F..0x44 for the bits set in state +0x1C and word 0x64 to 1, and clears word
 * 0x66's.
 */

/* Table word k (node k - 4). */

void command_column_mark_nodes_ready(void)
{
    CommandColumnMarkNodesReadyConfig *config;
    MenuPageRecord *state;
    int i;

    config = &(*(CommandColumnMarkNodesReadyConfig *)&menu_page_records);
    state = MENU_PAGE();
    field_menu_release_node_boxes_and_modes();

    *(u32 *)((u8 *)TASK_SLOT0(TABLE_WORD(config->index_7C + 4))) = 1;

    for (i = 0; i < *(s8 *)(MENU_BYTES + 0x0C); i++) {
        *(u32 *)((u8 *)TASK_SLOT0(TABLE_WORD(i + 4))) = 1;
    }

    *(u32 *)((u8 *)TASK_SLOT0(TABLE_WORD(config->index_16C + 0x23))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(TABLE_WORD(0x3E))) = 1;

    for (i = 0; i < 6; i++) {
        if ((state->lists[1].enabled & (1u << i)) != 0) {
            *(u32 *)((u8 *)TASK_SLOT0(TABLE_WORD(0x3F + i))) = 1;
        }
    }

    *(u32 *)((u8 *)TASK_SLOT0(TABLE_WORD(0x64))) = 1;
    *(u32 *)((u8 *)TASK_SLOT0(TABLE_WORD(0x66))) = 0;
}

/* --- 0x80179554: reset the command-column page for the current member --- */

#define ENTRY(entries, k) ((SkiesTask *)HOST((entries)[k]))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * node `id` is the guest address at retail +0x10 + 4 * id, read through HOST() (the
 * decomp's struct view put the nodes at 8 host bytes each), and the party count is its
 * +0x0C. The query rows keep their retail 0x14-byte layout, so a row's entry word +0x0C
 * is a guest address; the decomp's pointer made the rows 0x20 bytes, past the 0x88-byte
 * query the builders fill.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012; "Menu-query selector width (inventory_query_run)" (the state
 * word +0x44 is passed unmasked).
 *
 * Clears state +0x14/+0x1C/+0x44, resets payload +0x74 of nodes 0x3B..0x40, selects the
 * first column whose mode-1 query succeeds (raising its node's +0x74 twice, as retail
 * does), stores the query result, the mask of available columns (+0x1C), the member
 * (+0x24/+0x28) and the mask of party slots that can act (+0x2C, party_member_knows_any_spell).
 */

/* Node k of the table, from a pointer to its node words. */

void command_column_reset_for_member(void)
{
    CommandColumnResetForMemberConfig *config;
    GuestPtr *entries;
    int i;
    CommandColumnResetForMemberQuery query;
    int j;
    int index;
    u32 mask;
    int selector;
    MenuPageRecord *state;
    config = &(*(CommandColumnResetForMemberConfig *)&menu_page_records);

    state = MENU_PAGE();
    state->lists[1].selected = 0;
    state->lists[1].enabled = 0;
    state->lists[4].selected = 0;

    selector = ((s8 *)&game_progress)[config->index_7C + 0x328];

    inventory_query_run(&query, selector, state->lists[1].selected,
                state->lists[4].selected, 1);

    entries = menu_screen_table.nodes_10;
    ((CommandColumnResetForMemberRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x3B))))->field_74 = -4000.0f;
    ((CommandColumnResetForMemberRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x3C))))->field_74 = -4000.0f;
    ((CommandColumnResetForMemberRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x3D))))->field_74 = -4000.0f;
    ((CommandColumnResetForMemberRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x3E))))->field_74 = -4000.0f;
    ((CommandColumnResetForMemberRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x3F))))->field_74 = -4000.0f;
    ((CommandColumnResetForMemberRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, 0x40))))->field_74 = -4000.0f;

    for (i = 0; i < 6; i++) {
        inventory_query_run(&query, selector, i, 0, 1);
        if (query.result_04 != -1) {
            state->lists[1].selected = i;
            state->lists[4].selected = 0;
            break;
        }
    }

    mask = 0;
    index = state->lists[1].selected + 0x3B;
    ((CommandColumnResetForMemberRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, index))))->field_74 += 150.0f;
    ((CommandColumnResetForMemberRecord *)((u8 *)TASK_SLOT0(ENTRY(entries, index))))->field_74 += 150.0f;
    state->lists[4].enabled = query.result_0A;

    for (j = 0; j < 6; j++) {
        inventory_query_run(&query, selector, j, 0, 1);
        if (query.result_04 != -1) {
            mask |= 1u << j;
        }
    }

    state->lists[1].enabled = mask;
    state->lists[2].selected = config->index_7C;
    state->lists[2].previous = config->index_7C;
    state->lists[2].enabled = 0;
    /* retail builds the member mask in the entry-index local */
    index = 0;
    for (j = 0; j < menu_screen_table.count_0C; j++) {
        if (party_member_knows_any_spell(((s8 *)&game_progress)[0x328 + j]) != 0) index |= 1u << j;
    }
    state->lists[2].enabled = index;
}
