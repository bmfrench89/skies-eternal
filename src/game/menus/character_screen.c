/*
 * character_screen: the field menu's character screen.
 */

#include "menu_payload.h"
#include "task.h"
#include "menu_page.h"
#include "game_progress.h"
#include "field_menu_sprites2.h"

typedef signed char s8;

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed int s32;
typedef float f32;
typedef signed short s16;
typedef unsigned short u16;

typedef struct ScreenNode {
    u8 pad_00[0x24];
    u8 *payload_24;
} ScreenNode;

typedef struct ScreenGlobals {
    u8 pad_00[0x10];
    GuestPtr nodes_10[0xB9];
    u32 state_2F4[0x10];
} ScreenGlobals;

typedef struct Config {
    u8 unknown00[0x7C];
    s32 slot;
} Config;

typedef struct Payload {
    u8 unknown00[0xBC];
    GuestPtr node;
} Payload;

typedef struct Entry {
    u8 unknown00[0x24];
    u8 *payload;
} Entry;

typedef struct CharacterScreenActivateNodesState {
    u32 active;
} CharacterScreenActivateNodesState;

typedef struct CharacterScreenActivateNodesSelection {
    u8 pad_00[0x7C];
    u32 index_7C;
} CharacterScreenActivateNodesSelection;

_Static_assert(__builtin_offsetof(ScreenGlobals, nodes_10) == 0x10, "node 0 is retail +0x10 (menu_payload.h)");
_Static_assert(__builtin_offsetof(ScreenGlobals, state_2F4) == 0x2F4, "the state words are retail +0x2F4");
_Static_assert(sizeof(ScreenGlobals) <= sizeof(MenuScreen), "menu_screen_table is 0x360 bytes");
_Static_assert(sizeof(Payload) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");

extern u8 menu_page_records[];
extern FieldMenuSprites2 *field_menu_sprites2;
extern u8 *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;
extern const f32 lbl_8034ADB8;

extern void field_sprite_group_queue(const void *source, u32 value, f32 first, f32 second, f32 third);
extern void command_list_entry_init(void *descriptor, int kind, s8 index, s8 mode, s8 variant);
extern void status_panel_fill_member_record(void *node, s32 member, s8 column, s32 group, s32 mode);
extern void field_menu_resolve_resource_slot(int sound);
extern int field_menu_feature_always_on(void);
extern void field_menu_tint_icon_by_member(s8 selector, void *resource);
extern void field_menu_release_node_boxes_and_modes(void);
extern int character_screen_magic_row_state(int index);
extern int party_member_knows_any_spell(int category);
extern void field_menu_set_party_panel_selection(int kind);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int screen);
extern void menu_record_set_five_flags(u32 *flags, s8 first_wide, s8 second_wide, s8 third_wide, s8 fourth_wide, s8 fifth_wide);
extern void panel_record_set_position(PanelRecord *record, f32 x, f32 y);
extern void panel_record_set_target(PanelRecord *record, f32 x, f32 y);
extern u32 menu_mask_next_enabled(u32 mask, int direction, int current, int minimum, int maximum);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_set_animation_state(PanelRecord *record, s16 state, u16 delay);
extern void panel_record_start_two_axis(PanelRecord *record, u16 duration, s16 sound, f32 target_x, f32 target_y);
extern void panel_record_reset_to_upper(PanelRecord *record);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, u32 index);

int character_screen_controller(void);
void character_screen_place_cursors(void);
int character_screen_input_step(void);
void character_screen_switch_character(void);
void character_screen_show_member(void);
void character_screen_slide_in_page(int unused, int mode_wide);
void character_screen_init_state(void);
void character_screen_open_confirm_rows(void);
void character_screen_close_confirm_rows(void);
void character_screen_place_rows(void);
void character_screen_place_node_boxes(void);
void character_screen_activate_nodes(void);
void character_screen_set_member_icon(int selector_wide);

/* --- 0x8016F6A4: character screen controller --- */

#define SCREEN ((ScreenGlobals *)(void *)&menu_screen_table)

#define SCREEN_NODE(id) ((ScreenNode *)HOST(SCREEN->nodes_10[id]))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h, MenuScreen), so
 * the unit's struct view takes node `id` as a guest address at retail +0x10 + 4 * id, read
 * through HOST(), and the state words at retail +0x2F4 (the decomp's 8-byte node pointers
 * put them at host +0x5D8); the menu payload keeps its retail 0xC0-byte layout, so the
 * kind's record at +0xBC is a guest address; the menu root field_menu_root is a host task
 * (SkiesTask, task.h) whose slot 0 (host +0x28, not raw +0x24) is its holder block of one
 * host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle" (character_screen_controller, kept as the decomp has it); Decision
 * 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Steps the screen state word 3: state 0 runs the init calls and field_menu_set_party_panel_selection/character_screen_set_member_icon
 * for the selected member's kind, then state 2; state 2 goes to 3 on completion or
 * confirm; state 3 runs character_screen_input_step and character_screen_place_cursors, mapping -1 to state 24 and 1 to 12;
 * state 12 runs character_screen_open_confirm_rows, then 18; state 18, on completion or confirm, picks (next,
 * mode, variant) from the root's selector, refreshes the variant's seven list records
 * (command_list_entry_init), clears state word `next`, sets field_menu_screen and switches screens
 * (field_menu_select_screen_record); state 24 runs character_screen_close_confirm_rows, then 19; state 19 returns to screen 1.
 */

/* menu_screen_table: screen globals; node table at 0x10, per-screen state words at 0x2F4. */

/* Caller-side views: the
 * kind byte is read as s8 and passed sign-extended (retail `lbzx rK; extsb rK,
 * rK`, `mr r4, r31`), while the accepted callees read a byte (field_menu_set_party_panel_selection u8,
 * character_screen_set_member_icon s8, command_list_entry_init s8). Retail also passes the config slot to
 * character_screen_set_member_icon in r4 (`extsb r4, r0` at 0x8016F728); the accepted callee never
 * reads it. Standing allowance. */

int character_screen_controller(void)
{
    ScreenGlobals *global;
    u8 *config;
    MenuPageRecord *state;
    int i;

    config = menu_page_records;
    state = MENU_PAGE();
    global = SCREEN;

    switch (global->state_2F4[3]) {
    case 0:
        character_screen_init_state();
        character_screen_activate_nodes();
        character_screen_place_node_boxes();
        character_screen_place_rows();
        field_menu_set_party_panel_selection(((s8 *)&game_progress)[*(int *)(config + 0x7C) + 0x328]);
        ((void (*)(int, s8))character_screen_set_member_icon)(((s8 *)&game_progress)[*(int *)(config + 0x7C) + 0x328], *(int *)(config + 0x7C));
        global->state_2F4[3] = 2;
        break;
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            global->state_2F4[3] = 3;
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            global->state_2F4[3] = 3;
        }
        break;
    case 3: {
        int result;

        result = character_screen_input_step();
        character_screen_place_cursors();
        switch (result) {
        case -1:
            global->state_2F4[3] = 24;
            break;
        case 1:
            global->state_2F4[3] = 12;
            break;
        }
        break;
    }
    case 12:
        character_screen_open_confirm_rows();
        global->state_2F4[3] = 18;
        break;
    case 18: {
        /* Unsupported selector values leave these unset, as in retail. */
        int next;
        int mode;
        int variant;
        int kind;

        if (field_menu_any_node_box_busy() == 0) {
            switch (state->lists[0].selected) {
            case 0:
                next = 7;
                mode = 0;
                variant = 0;
                break;
            case 1:
                next = 5;
                mode = 1;
                variant = 1;
                break;
            case 2:
                next = 0xA;
                mode = 2;
                variant = 3;
                break;
            case 3:
                next = 8;
                mode = 3;
                variant = 2;
                break;
            }

            kind = ((s8 *)&game_progress)[*(int *)(config + 0x7C) + 0x328];
            for (i = 0; i < 7; i++) {
                void *descriptor =
                    HOST(*(GuestPtr *)(SCREEN_NODE(variant * 7 + 0x33 + i)->payload_24 + 0xBC));

                switch (mode) {
                case 0:
                case 1:
                    command_list_entry_init(descriptor, kind, i - 1, mode, 0);
                    break;
                case 2:
                case 3:
                    command_list_entry_init(descriptor, kind, i - 1, mode, 0);
                    break;
                }
            }

            field_menu_screen = next;
            SCREEN->state_2F4[next] = 0;
            field_menu_select_screen_record(next);
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            switch (state->lists[0].selected) {
            case 0:
                next = 7;
                mode = 0;
                variant = 0;
                break;
            case 1:
                next = 5;
                mode = 1;
                variant = 1;
                break;
            case 2:
                next = 0xA;
                mode = 2;
                variant = 3;
                break;
            case 3:
                next = 8;
                mode = 3;
                variant = 2;
                break;
            }

            kind = ((s8 *)&game_progress)[*(int *)(config + 0x7C) + 0x328];
            for (i = 0; i < 7; i++) {
                void *descriptor =
                    HOST(*(GuestPtr *)(SCREEN_NODE(variant * 7 + 0x33 + i)->payload_24 + 0xBC));

                switch (mode) {
                case 0:
                case 1:
                    command_list_entry_init(descriptor, kind, i - 1, mode, 0);
                    break;
                case 2:
                case 3:
                    command_list_entry_init(descriptor, kind, i - 1, mode, 0);
                    break;
                }
            }

            field_menu_screen = next;
            SCREEN->state_2F4[next] = 0;
            field_menu_select_screen_record(next);
        }
        break;
    }
    case 24:
        character_screen_close_confirm_rows();
        global->state_2F4[3] = 19;
        break;
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            SCREEN->state_2F4[1] = 0;
            field_menu_screen = 1;
            field_menu_select_screen_record(1);
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            SCREEN->state_2F4[1] = 0;
            field_menu_screen = 1;
            field_menu_select_screen_record(1);
        }
        break;
    }

    return 0;
}

/* --- 0x8016FB2C: place the card-position cursors --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h), so the node
 * words at retail +0x10 + 4 * id are guest addresses, read through HOST(), while the
 * count (+0x0C) and the state words (+0x34C, +0x350) stay in place; a node is a host task
 * (SkiesTask, task.h) whose payload is slot 0 at host +0x28, not the raw +0x24 the decomp
 * reads. The menu root's view already reads its slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle" (character_screen_place_cursors, kept as the decomp has it); Decision
 * 0008, Decision 0009 (task header) and Decision 0012.
 *
 * With more than one party member, places sprite groups 0x45/0x46 at the selected slot
 * node's box origin (+0x24/+0x28 of its record) and emits them (field_sprite_group_queue) with state
 * word +0x34C; then places 0x62/0x63 at the box of node 0x23, 0x27 or 0x2C by the leading
 * member's page (pages outside 0..2 keep the slot branch's box) and emits them with state
 * word +0x350.
 */

/* Places the card-position resources: 0x45/0x46 at the selected slot's
   position when more than one slot is active, then 0x62/0x63 at the
   position chosen by the leading member's page. */
void character_screen_place_cursors(void)
{
    u8 *data;
    u8 *resource;
    u8 *slot;
    Config *config;
    MenuPageRecord *member;
    u8 *global;

    config = &(*(Config *)&menu_page_records);
    member = MENU_PAGE();
    global = MENU_BYTES;
    if (*(s8 *)(global + 0xC) > 1) {
        slot = global + config->slot * 4;
        slot = HOST(*(GuestPtr *)(slot + 0x10));
        slot = MENU_PAYLOAD_BYTES(slot);
        data = slot + 8;
        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x45);
        *(f32 *)(resource + 0x14) = 24.0f + *(f32 *)(data + 0x24);
        *(f32 *)(resource + 0x18) = -16.0f + *(f32 *)(data + 0x28);
        field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                    *(f32 *)(global + 0x34C));
        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x46);
        *(f32 *)(resource + 0x14) = 272.0f + *(f32 *)(data + 0x24);
        *(f32 *)(resource + 0x18) = -16.0f + *(f32 *)(data + 0x28);
        field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                    *(f32 *)(global + 0x34C));
    }
    /* Pages outside 0..2 keep data from the slot branch (unset if it was skipped). */
    switch (member->lists[4].selected) {
    case 0:
        data = MENU_PAYLOAD_BYTES(MENU_AT(0x9C)) + 8;
        break;
    case 1:
        data = MENU_PAYLOAD_BYTES(MENU_AT(0xAC)) + 8;
        break;
    case 2:
        data = MENU_PAYLOAD_BYTES(MENU_AT(0xC0)) + 8;
        break;
    }
    resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x62);
    *(f32 *)(resource + 0x14) = 24.0f + *(f32 *)(data + 0x24);
    *(f32 *)(resource + 0x18) = -16.0f + *(f32 *)(data + 0x28);
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                *(f32 *)(global + 0x350));
    resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x63);
    *(f32 *)(resource + 0x14) = 272.0f + *(f32 *)(data + 0x24);
    *(f32 *)(resource + 0x18) = -16.0f + *(f32 *)(data + 0x28);
    field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                *(f32 *)(global + 0x350));
}

/* --- 0x8016FD10: character screen input step --- */

#define CHARACTER_SCREEN_INPUT_STEP_ENTRY(id) ((ScreenNode *)HOST(menu_screen_table.nodes_10[id]))

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h, MenuScreen), so node
 * `id` is a guest address at retail +0x10 + 4 * id (the decomp's struct view put it at
 * host +0x10 + 8 * id), read through HOST(); the menu root field_menu_root is a host task
 * (SkiesTask, task.h) whose slot 0 (host +0x28, not raw +0x24) is its holder block of one
 * host pointer, the screen state.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * In phase 6 runs character_screen_switch_character. Otherwise the cursor inputs move the selection (re-animating
 * nodes 0x1F + new/old), the tab inputs move the category (sliding the new category's rows
 * in and the old one's out: nodes 0x23.., 0x27.., 0x2C.., and node 0x32 for category 0
 * when the character's member index is 0 and field_menu_feature_always_on is set), the character inputs
 * move the character and enter phase 6; confirm returns 1 and cancel -1, else 0.
 */

/* menu_screen_table: screen globals; node table at 0x10 (menu_payload.h). */

/* Menu input step: moves the cursor, the category tab (showing the new
   category's rows and hiding the old one's) or the character, and returns
   1 on confirm, -1 on cancel, 0 otherwise. */
int character_screen_input_step(void)
{
    MenuPageRecord *state = MENU_PAGE();
    int index;
    u8 *record;
    int hide2;
    int hide1;
    int hide0;
    int show2;
    int show1;
    int show0;

    switch (state->mode) {
    case 6:
        character_screen_switch_character();
        break;
    default:
        if (menu_input_fires(menu_pad_index, 5)) {
            state->lists[0].previous = state->lists[0].selected;
            state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, 1, state->lists[0].selected, 0, 7);
            goto selection_changed;
        } else if (menu_input_fires(menu_pad_index, 4)) {
            state->lists[0].previous = state->lists[0].selected;
            state->lists[0].selected = menu_mask_next_enabled(state->lists[0].enabled, -1, state->lists[0].selected, 0, 7);
            goto selection_changed;
        } else if (menu_input_fires(menu_pad_index, 7)) {
            state->lists[4].previous = state->lists[4].selected;
            state->lists[4].selected = menu_mask_next_enabled(state->lists[4].enabled, 1, state->lists[4].selected, 0, 7);
            goto category_changed;
        } else if (menu_input_fires(menu_pad_index, 6)) {
            state->lists[4].previous = state->lists[4].selected;
            state->lists[4].selected = menu_mask_next_enabled(state->lists[4].enabled, -1, state->lists[4].selected, 0, 7);
            goto category_changed;
        } else if (menu_input_fires(menu_pad_index, 2)) {
            field_menu_resolve_resource_slot(2);
            return 1;
        } else if (menu_input_fires(menu_pad_index, 1)) {
            field_menu_resolve_resource_slot(5);
            return -1;
        } else if (menu_input_fires(menu_pad_index, 0x11)) {
            state->lists[2].previous = state->lists[2].selected;
            state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, -1, state->lists[2].selected, 0, 7);
            goto character_changed;
        } else if (menu_input_fires(menu_pad_index, 0x10)) {
            state->lists[2].previous = state->lists[2].selected;
            state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, 1, state->lists[2].selected, 0, 7);
            goto character_changed;
        }
        break;

    selection_changed:
        index = state->lists[0].selected + 0x1F;
        ((void (*)(void *, s16, s16))panel_record_set_animation_state)(CHARACTER_SCREEN_INPUT_STEP_ENTRY(index)->payload_24 + 8, 0x15, 0);
        field_menu_resolve_resource_slot(4);
        index = state->lists[0].previous + 0x1F;
        ((void (*)(void *, s16, s16))panel_record_set_animation_state)(CHARACTER_SCREEN_INPUT_STEP_ENTRY(index)->payload_24 + 8, 0x14, 0);
        field_menu_resolve_resource_slot(-1);
        break;

    category_changed:
        /* Slide the new category's rows in (rows 61 + 64 * n; the last row of
           categories 0 and 1 sits at the footer position). */
        switch (state->lists[4].selected) {
        case 0:
            for (show0 = 0; show0 < 4; show0++) {
                index = show0 + 0x23;
                record = CHARACTER_SCREEN_INPUT_STEP_ENTRY(index)->payload_24 + 8;
                panel_record_finish_animation(record);
                if (show0 == 3) {
                    panel_record_start_two_axis(record, 6, -1, 328.0f, 381.0f);
                } else {
                    panel_record_start_two_axis(record, 6, -1, 328.0f, (f32)(show0 * 64 + 61));
                }
                ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 5, 0);
            }
            if (((s8 *)&game_progress)[state->lists[2].selected + 0x328] == 0 && field_menu_feature_always_on() != 0) {
                record = CHARACTER_SCREEN_INPUT_STEP_ENTRY(0x32)->payload_24 + 8;
                panel_record_start_two_axis(record, 6, -1, 328.0f, 317.0f);
                ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 5, 0);
            }
            break;
        case 1:
            for (show1 = 0; show1 < 5; show1++) {
                index = show1 + 0x27;
                record = CHARACTER_SCREEN_INPUT_STEP_ENTRY(index)->payload_24 + 8;
                panel_record_finish_animation(record);
                if (show1 == 4) {
                    panel_record_start_two_axis(record, 6, -1, 328.0f, 381.0f);
                } else {
                    panel_record_start_two_axis(record, 6, -1, 328.0f, (f32)(show1 * 64 + 61));
                }
                ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 5, 0);
            }
            break;
        case 2:
            for (show2 = 0; show2 < 6; show2++) {
                index = show2 + 0x2C;
                record = CHARACTER_SCREEN_INPUT_STEP_ENTRY(index)->payload_24 + 8;
                panel_record_finish_animation(record);
                panel_record_start_two_axis(record, 6, -1, 328.0f, (f32)(show2 * 64 + 61));
                ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 5, 0);
            }
            break;
        }

        /* Slide the previous category's rows out. */
        switch (state->lists[4].previous) {
        case 0:
            for (hide0 = 0; hide0 < 4; hide0++) {
                index = hide0 + 0x23;
                record = CHARACTER_SCREEN_INPUT_STEP_ENTRY(index)->payload_24 + 8;
                panel_record_finish_animation(record);
                if (hide0 == 3) {
                    panel_record_start_two_axis(record, 6, -1, 668.0f, 381.0f);
                } else {
                    panel_record_start_two_axis(record, 6, -1, 668.0f, (f32)(hide0 * 64 + 61));
                }
                ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 10, 0);
            }
            if (((s8 *)&game_progress)[state->lists[2].selected + 0x328] == 0 && field_menu_feature_always_on() != 0) {
                record = CHARACTER_SCREEN_INPUT_STEP_ENTRY(0x32)->payload_24 + 8;
                panel_record_start_two_axis(record, 6, -1, 668.0f, 317.0f);
                ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 10, 0);
            }
            break;
        case 1:
            for (hide1 = 0; hide1 < 5; hide1++) {
                index = hide1 + 0x27;
                record = CHARACTER_SCREEN_INPUT_STEP_ENTRY(index)->payload_24 + 8;
                panel_record_finish_animation(record);
                if (hide1 == 4) {
                    panel_record_start_two_axis(record, 6, -1, 668.0f, 381.0f);
                } else {
                    panel_record_start_two_axis(record, 6, -1, 668.0f, (f32)(hide1 * 64 + 61));
                }
                ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 10, 0);
            }
            break;
        case 2:
            for (hide2 = 0; hide2 < 6; hide2++) {
                index = hide2 + 0x2C;
                record = CHARACTER_SCREEN_INPUT_STEP_ENTRY(index)->payload_24 + 8;
                panel_record_finish_animation(record);
                panel_record_start_two_axis(record, 6, -1, 668.0f, (f32)(hide2 * 64 + 61));
                ((void (*)(void *, s16, s16))panel_record_set_animation_state)(record, 10, 0);
            }
            break;
        }
        field_menu_resolve_resource_slot(4);
        break;

    character_changed:
        state->mode = 6;
        break;
    }
    return 0;
}

/* --- 0x80170450: character screen: switch the shown character --- */

/*
 * Departure from the decomp: the menu root field_menu_root is a host task (SkiesTask, task.h), so its slot 0, the holder
 * block of one host pointer to the screen state, is at host +0x28, not the raw +0x24 the
 * decomp reads.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * Phases 0 and 2 slide the page of the state's +0x44 selector in (character_screen_slide_in_page mode 1) and
 * out (mode 0); phases 1 and 3 advance on completion (field_menu_any_node_box_busy == 0) or on input 17/16
 * (field_menu_release_node_boxes first), phase 1 also showing the member (character_screen_show_member); phase 4 resets the
 * phase to 0 and sets +0x6C to 2.
 */

static inline MenuPageRecord *CharacterScreenSwitchCharacterState(void) {
    SkiesTask *root = (SkiesTask *)(*(void * *)&field_menu_root);
    MenuPageRecord **holder = (MenuPageRecord **)root->slots[0];
    return *holder;
}

static inline int CharacterScreenSwitchCharacterPhase(MenuPageRecord *state) {
    return state->step;
}

static inline int CharacterScreenSwitchCharacterSelector(MenuPageRecord *state) {
    return state->lists[4].selected;
}

static inline void CharacterScreenSwitchCharacterSetPhase(MenuPageRecord *state, int value) {
    state->step = value;
}

static inline void CharacterScreenSwitchCharacterSetCompanion(MenuPageRecord *state, int value) {
    state->mode = value;
}

void character_screen_switch_character(void) {
    MenuPageRecord *state = CharacterScreenSwitchCharacterState();

    switch (CharacterScreenSwitchCharacterPhase(state)) {
    case 0:
        ((void (*)(int, int))character_screen_slide_in_page)((s8)CharacterScreenSwitchCharacterSelector(state), 1);
        CharacterScreenSwitchCharacterSetPhase(state, CharacterScreenSwitchCharacterPhase(state) + 1);
        break;
    case 1:
        if (field_menu_any_node_box_busy() == 0) {
            character_screen_show_member();
            CharacterScreenSwitchCharacterSetPhase(state, CharacterScreenSwitchCharacterPhase(state) + 1);
        } else if (menu_input_fires(menu_pad_index, 17) ||
                   menu_input_fires(menu_pad_index, 16)) {
            field_menu_release_node_boxes();
            character_screen_show_member();
            CharacterScreenSwitchCharacterSetPhase(state, CharacterScreenSwitchCharacterPhase(state) + 1);
        }
        break;
    case 2:
        ((void (*)(int, int))character_screen_slide_in_page)((s8)CharacterScreenSwitchCharacterSelector(state), 0);
        CharacterScreenSwitchCharacterSetPhase(state, CharacterScreenSwitchCharacterPhase(state) + 1);
        break;
    case 3:
        if (field_menu_any_node_box_busy() == 0) {
            CharacterScreenSwitchCharacterSetPhase(state, CharacterScreenSwitchCharacterPhase(state) + 1);
        } else if (menu_input_fires(menu_pad_index, 17) ||
                   menu_input_fires(menu_pad_index, 16)) {
            field_menu_release_node_boxes();
            CharacterScreenSwitchCharacterSetPhase(state, CharacterScreenSwitchCharacterPhase(state) + 1);
        }
        break;
    case 4:
        CharacterScreenSwitchCharacterSetPhase(state, 0);
        CharacterScreenSwitchCharacterSetCompanion(state, 2);
        break;
    }
}

/* --- 0x801705B8: character screen: show the selected member --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h), so
 * the decomp's pointer-array view (retail word k, nodes at k = id + 4) holds guest
 * addresses, read through HOST() and walked as GuestPtr words; the menu payload keeps its
 * retail 0xC0-byte layout, so the kind's record at +0xBC is a guest address (the decomp's
 * 8-byte pointer put it past the block). The node and menu root views already read slot 0
 * at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle" (the status_panel_fill_member_record prototype, ABI-equal); Decision
 * 0008 and Decision 0012.
 *
 * Stores the root state's slot (+0x24) in menu_page_records +0x7C, notifies character_screen_set_member_icon with
 * the slot's member, places and refreshes the slot node's box record (+8), then fills the
 * fifteen column records of nodes 0x23..0x31 (status_panel_fill_member_record) as groups of 4, 5 and 6.
 */

/* Node table: a 0x10-byte header (four words) followed by the entries (menu_payload.h). */

/* Shows the member in the given party slot: selects it, places and refreshes the
   slot's node record, then fills the 15 column nodes (entries 0x23..0x31) as
   groups of 4, 5 and 6. */
static inline void showMember(Config *config, s32 slot)
{
    u8 *record;
    s32 i;
    s32 member;
    GuestPtr *entry;

    member = ((s8 *)&game_progress)[0x328 + slot];
    ((void (*)(s32, s8))character_screen_set_member_icon)(member, slot);
    record = ((Entry *)HOST(MENU_WORD(config->slot + 4)))->payload + 8;
    panel_record_set_target(record, -348.0f, 61.0f);
    panel_record_set_position(record, -348.0f, 61.0f);
    panel_record_reset_to_upper(record);
    entry = &MENU_WORD(0);
    for (i = 0; i < 15; i++, entry++) {
        void *node = HOST(((Payload *)((Entry *)HOST(entry[0x27]))->payload)->node);
        if (i >= 0 && i < 4) {
            status_panel_fill_member_record(node, member, i, 0, 1);
        } else if (i >= 4 && i < 9) {
            status_panel_fill_member_record(node, member, i - 4, 1, 1);
        } else {
            status_panel_fill_member_record(node, member, i - 9, 2, 1);
        }
    }
}

void character_screen_show_member(void)
{
    Config *config = &(*(Config *)&menu_page_records);
    s32 slot;

    slot = MENU_PAGE()->lists[2].selected;
    config->slot = slot;
    showMember(config, slot);
}

/* --- 0x80170704: slide in a character page --- */

#define CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(id) ((ScreenNode *)HOST(menu_screen_table.nodes_10[id]))

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h, MenuScreen), so node
 * `id` is a guest address at retail +0x10 + 4 * id (the decomp's struct view put it at
 * host +0x10 + 8 * id), read through HOST(). The node and menu root views already read
 * slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle" (character_screen_slide_in_page, kept as the decomp has it); Decision
 * 0008 and Decision 0012.
 *
 * Mode 0 slides the current character's panel (node `character`) and the category's rows
 * in from the left, mode 1 the previous character's from the right; rows are 64 apart, the
 * last row of categories 0 and 1 at the footer, node 0x32 for category 0 when the
 * character's member index is 0 and field_menu_feature_always_on is set. When the class (party_member_knows_any_spell)
 * changes, shows the class badge (node 0x20) or, in mode 0, resets the selection cursor
 * (nodes 0x1F/0x20) and clears selection mask bit 2.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* menu_screen_table: screen globals; node table at 0x10 (menu_payload.h). */

/* Slides the character panel and the current category's rows in from the
   left (mode 0, current character) or the right (mode 1, previous
   character); when the character's class changes, also shows the class
   badge (entry 0x20) or, in mode 0, resets the selection cursor. */
void character_screen_slide_in_page(int unused, int mode_wide)
{
    s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    int selected;
    s16 transition;
    MenuPageRecord *state;
    int current;
    int i;
    int other;
    int index;
    u8 *record;
    u8 *panel;
    f32 x;
    f32 rowX;
    f32 rowY;
    f32 y;
    f32 specialY;
    f32 endX;
    f32 endY;

    state = MENU_PAGE();
    switch (mode) {
    case 0:
        x = -8.0f;
        endX = x;
        y = 61.0f;
        rowY = y;
        panel = CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(state->lists[2].selected)->payload_24 + 8;
        selected = state->lists[2].selected;
        rowX = 328.0f;
        transition = 4;
        endY = 189.0f;
        break;
    case 1:
        x = -348.0f;
        endX = x;
        y = 61.0f;
        rowY = y;
        panel = CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(state->lists[2].previous)->payload_24 + 8;
        selected = state->lists[2].previous;
        rowX = 668.0f;
        transition = 5;
        endY = 189.0f;
        break;
    }

    record = panel;
    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, -1, x, y);
    panel_record_set_animation_state(record, 15, 2);

    /* Rows 64 units apart; the last row of categories 0 and 1 sits at the
       footer position. */
    switch (state->lists[4].selected) {
    case 0:
        specialY = 320.0f + rowY;
        for (i = 0; i < 4; i++) {
            index = i + 0x23;
            record = CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(index)->payload_24 + 8;
            panel_record_finish_animation(record);
            if (i == 3) {
                panel_record_start_two_axis(record, 6, transition, rowX, specialY);
                panel_record_set_animation_state(record, 15, 5);
            } else {
                panel_record_start_two_axis(record, 6, transition, rowX, rowY + (f32)(i * 64));
                panel_record_set_animation_state(record, 15, i);
            }
        }
        if (((s8 *)&game_progress)[selected + 0x328] == 0 && field_menu_feature_always_on() != 0) {
            record = CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(0x32)->payload_24 + 8;
            panel_record_start_two_axis(record, 6, transition, rowX, 256.0f + rowY);
            panel_record_set_animation_state(record, 15, 4);
        }
        break;
    case 1:
        specialY = 320.0f + rowY;
        for (i = 0; i < 5; i++) {
            index = i + 0x27;
            record = CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(index)->payload_24 + 8;
            panel_record_finish_animation(record);
            if (i == 4) {
                panel_record_start_two_axis(record, 6, transition, rowX, specialY);
                panel_record_set_animation_state(record, 15, 5);
            } else {
                panel_record_start_two_axis(record, 6, transition, rowX, rowY + (f32)(i * 64));
                panel_record_set_animation_state(record, 15, i);
            }
        }
        break;
    case 2:
        for (i = 0; i < 6; i++) {
            index = i + 0x2C;
            record = CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(index)->payload_24 + 8;
            panel_record_finish_animation(record);
            panel_record_start_two_axis(record, 6, transition, rowX, rowY + (f32)(i * 64));
            panel_record_set_animation_state(record, 15, i);
        }
        break;
    }

    other = party_member_knows_any_spell(((s8 *)&game_progress)[state->lists[2].previous + 0x328]);
    current = party_member_knows_any_spell(((s8 *)&game_progress)[state->lists[2].selected + 0x328]);
    if (current != other) {
        switch (mode) {
        case 0:
            if (party_member_knows_any_spell(((s8 *)&game_progress)[state->lists[2].selected + 0x328]) == 1) {
                record = CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(0x20)->payload_24 + 8;
                panel_record_finish_animation(record);
                panel_record_start_two_axis(record, 6, -1, endX, endY);
                panel_record_set_animation_state(record, 15, 1);
                state->lists[0].enabled |= 2;
            } else {
                if (state->lists[0].selected == 1) {
                    state->lists[0].selected = 0;
                    state->lists[0].previous = 0;
                    panel_record_set_animation_state(CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(0x1F)->payload_24 + 8, 21, 0);
                    panel_record_set_animation_state(CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(0x20)->payload_24 + 8, 20, 0);
                }
                state->lists[0].enabled &= ~2u;
            }
            break;
        case 1:
            if (party_member_knows_any_spell(((s8 *)&game_progress)[state->lists[2].previous + 0x328]) == 1) {
                record = CHARACTER_SCREEN_SLIDE_IN_PAGE_ENTRY(0x20)->payload_24 + 8;
                panel_record_finish_animation(record);
                panel_record_start_two_axis(record, 6, -1, endX, endY);
                panel_record_set_animation_state(record, 15, 1);
            }
            break;
        }
    }
}

/* --- 0x80170C64: character screen: initialise the screen state --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the menu root field_menu_root is a host task (SkiesTask, task.h), so its slot 0,
 * the holder block of one host pointer to the screen state, is at host +0x28, not the raw
 * +0x24 the decomp reads. The screen table's party count (+0x0C) is a scalar read in place
 * (menu_payload.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * Stores the selected member's class (character_screen_magic_row_state) at +0x0C, 7 at +0x4C and the selected
 * slot (menu_page_records +0x7C) at +0x24/+0x28, builds the party mask at +0x2C from the count
 * and applies the flag tuple (1, 0, 0, 1, 1) through menu_record_set_five_flags.
 */

void character_screen_init_state(void)
{
    u8 *config;
    MenuPageRecord *record;
    s8 count;
    u32 mask;
    int i;

    config = menu_page_records;
    record = MENU_PAGE();

    record->lists[0].enabled =
        character_screen_magic_row_state(((s8 *)&game_progress)[*(int *)(config + 0x7C) + 0x328]);
    record->lists[4].enabled = 7;
    record->lists[2].selected = *(u32 *)(config + 0x7C);
    record->lists[2].previous = *(u32 *)(config + 0x7C);
    record->lists[2].enabled = 0;

    count = *(s8 *)(((u8 *)&menu_screen_table) + 0x0C);
    mask = 0;
    for (i = 0; i < count; i++) {
        mask |= 1u << i;
    }
    record->lists[2].enabled = mask;

    menu_record_set_five_flags(&record->lists[0].flags, 1, 0, 0, 1, 1);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80170DCC: character screen: open the confirm rows --- */

#define CHARACTER_SCREEN_OPEN_CONFIRM_ROWS_NODE_WORD(k) ((ScreenNode *)HOST(MENU_WORD(k)))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h), so the
 * decomp's pointer-array view (retail word k, nodes at k = id + 4) holds guest addresses,
 * read through HOST(). The node and menu root views already read slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Re-places the enabled party rows (nodes 0x1F..0x22; the selected one at the selection
 * position), then slides the state's category rows (nodes 0x23.., 0x27.. or 0x2C.., 64
 * apart, the last of categories 0 and 1 at the footer, node 0x32 for category 0 when the
 * character's member index is 0 and field_menu_feature_always_on is set) to their open positions.
 */

static inline PanelRecord *CharacterScreenOpenConfirmRowsRecordFromNode(ScreenNode *node)
{
    return (PanelRecord *)(node->payload_24 + 8);
}

static inline PanelRecord *CharacterScreenOpenConfirmRowsRecordFromFirstNode(
    ScreenNode *node)
{
    return (PanelRecord *)(node->payload_24 + 8);
}

void character_screen_open_confirm_rows(void)
{
    int i;
    int position;
    SkiesTask *owner = (*(SkiesTask * *)&field_menu_root);
    MenuPageRecord *record = *(MenuPageRecord **)owner->slots[0];

    for (i = 0; i < 4; i++) {
        if ((record->lists[0].enabled & (1u << i)) != 0) {
            if (i == record->lists[0].selected) {
                PanelRecord *entry =
                    CharacterScreenOpenConfirmRowsRecordFromFirstNode(CHARACTER_SCREEN_OPEN_CONFIRM_ROWS_NODE_WORD(0x23 + i));
                panel_record_start_two_axis(entry, 6, -1, -8.0f,
                            125.0f);
                panel_record_set_animation_state(entry, 0xF, i + 2);
            } else {
                PanelRecord *entry =
                    CharacterScreenOpenConfirmRowsRecordFromFirstNode(CHARACTER_SCREEN_OPEN_CONFIRM_ROWS_NODE_WORD(0x23 + i));
                position = (i + 1) * 0x40 + 0x3D;
                panel_record_start_two_axis(entry, 6, -1, -348.0f,
                            (f32)position);
                panel_record_set_animation_state(entry, 0xF, i + 2);
            }
        }
    }

    switch (record->lists[4].selected) {
    case 0:
        for (position = 0, i = 0x3D; position < 4;
             position++, i += 0x40) {
            PanelRecord *entry =
                CharacterScreenOpenConfirmRowsRecordFromNode(CHARACTER_SCREEN_OPEN_CONFIRM_ROWS_NODE_WORD(0x27 + position));

            if (position == 3) {
                panel_record_start_two_axis(entry, 6, 5, 668.0f, 381.0f);
                panel_record_set_animation_state(entry, 0xF, 6);
            } else {
                panel_record_start_two_axis(entry, 6, 5, 668.0f,
                            (f32)i);
                panel_record_set_animation_state(entry, 0xF, position + 1);
            }
        }

        if ((s8)((u8 *)&game_progress)[record->lists[2].selected + 0x328] == 0 &&
            field_menu_feature_always_on() != 0) {
            PanelRecord *entry =
                CharacterScreenOpenConfirmRowsRecordFromNode(CHARACTER_SCREEN_OPEN_CONFIRM_ROWS_NODE_WORD(0x36));
            panel_record_start_two_axis(entry, 6, 5, 668.0f, 317.0f);
            panel_record_set_animation_state(entry, 0xF, 5);
        }
        break;

    case 1:
        for (position = 0, i = 0x3D; position < 5;
             position++, i += 0x40) {
            PanelRecord *entry =
                CharacterScreenOpenConfirmRowsRecordFromNode(CHARACTER_SCREEN_OPEN_CONFIRM_ROWS_NODE_WORD(0x2B + position));

            if (position == 4) {
                panel_record_start_two_axis(entry, 6, 5, 668.0f, 381.0f);
                panel_record_set_animation_state(entry, 0xF, 6);
            } else {
                panel_record_start_two_axis(entry, 6, 5, 668.0f,
                            (f32)i);
                panel_record_set_animation_state(entry, 0xF, position + 1);
            }
        }
        break;

    case 2:
        for (position = 0, i = 0x3D; position < 6;
             position++, i += 0x40) {
            PanelRecord *entry =
                CharacterScreenOpenConfirmRowsRecordFromNode(CHARACTER_SCREEN_OPEN_CONFIRM_ROWS_NODE_WORD(0x30 + position));
            panel_record_start_two_axis(entry, 6, 5, 668.0f, (f32)i);
            panel_record_set_animation_state(entry, 0xF, position + 1);
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80171124: character screen: close the confirm rows --- */

#define CHARACTER_SCREEN_CLOSE_CONFIRM_ROWS_NODE_WORD(k) ((ScreenNode *)HOST(MENU_WORD(k)))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h), so the
 * decomp's pointer-array view (retail word k, nodes at k = id + 4) holds guest addresses,
 * read through HOST(). The node and menu root views already read slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Moves the selected slot's node (id = menu_page_records +0x7C) back to its panel position,
 * re-places the enabled party rows (nodes 0x1F..0x22, 64 apart), then slides the state's
 * category rows (nodes 0x23.., 0x27.. or 0x2C.., the last of categories 0 and 1 at the
 * footer, node 0x32 for category 0 when the character's member index is 0 and
 * field_menu_feature_always_on is set) out.
 */

void character_screen_close_confirm_rows(void)
{
    int i;
    int j;
    PanelRecord *entry;
    MenuPageRecord *owner;

    owner = MENU_PAGE();
    entry = (PanelRecord *)
        (CHARACTER_SCREEN_CLOSE_CONFIRM_ROWS_NODE_WORD(4 + *(u32 *)(menu_page_records + 0x7C))->payload_24 + 0x8);
    panel_record_start_two_axis(entry, 6, 4, -348.0f, 61.0f);
    ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, 0);

    for (i = 0; i < 4; i++) {
        if ((owner->lists[0].enabled & (1u << i)) != 0) {
            f32 value = (f32)(((i + 1) << 6) + 0x3D);

            entry = (PanelRecord *)
                (CHARACTER_SCREEN_CLOSE_CONFIRM_ROWS_NODE_WORD(35 + i)->payload_24 + 0x8);
            panel_record_start_two_axis(entry, 6, -1, -348.0f, value);
            ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, (u16)(i + 2));
        }
    }

    switch (owner->lists[4].selected) {
    case 0:
        for (j = 0; j < 4; j++) {
            entry = (PanelRecord *)
                (CHARACTER_SCREEN_CLOSE_CONFIRM_ROWS_NODE_WORD(39 + j)->payload_24 + 0x8);

            if (j == 3) {
                panel_record_start_two_axis(entry, 6, 5, 668.0f, 381.0f);
                ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, 6);
            } else {
                f32 value = (f32)(j * 0x40 + 0x3D);
                panel_record_start_two_axis(entry, 6, 5, 668.0f, value);
                ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, (u16)(j + 1));
            }
        }

        if (((s8 *)&game_progress)[(u32)owner->lists[2].selected + 0x328] == 0 &&
            field_menu_feature_always_on() != 0) {
            entry = (PanelRecord *)(CHARACTER_SCREEN_CLOSE_CONFIRM_ROWS_NODE_WORD(54)->payload_24 + 0x8);
            panel_record_start_two_axis(entry, 6, 5, 668.0f, 317.0f);
            ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, 5);
        }
        break;

    case 1:
        for (j = 0; j < 5; j++) {
            entry = (PanelRecord *)
                (CHARACTER_SCREEN_CLOSE_CONFIRM_ROWS_NODE_WORD(43 + j)->payload_24 + 0x8);

            if (j == 4) {
                panel_record_start_two_axis(entry, 6, 5, 668.0f, 381.0f);
                ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, 6);
            } else {
                f32 value = (f32)(j * 0x40 + 0x3D);
                panel_record_start_two_axis(entry, 6, 5, 668.0f, value);
                ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, (u16)(j + 1));
            }
        }
        break;

    case 2:
        for (j = 0; j < 6; j++) {
            f32 value = (f32)(j * 0x40 + 0x3D);

            entry = (PanelRecord *)
                (CHARACTER_SCREEN_CLOSE_CONFIRM_ROWS_NODE_WORD(48 + j)->payload_24 + 0x8);
            panel_record_start_two_axis(entry, 6, 5, 668.0f, value);
            ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, (u16)(j + 1));
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80171484: character screen: place the rows for the open screen --- */

#define CHARACTER_SCREEN_PLACE_ROWS_NODE_WORD(k) ((ScreenNode *)HOST(MENU_WORD(k)))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail 0x360-byte layout
 * (menu_payload.h), so the decomp's pointer-array view (retail word k, nodes at k = id + 4)
 * holds guest addresses, read through HOST(). The node and menu root views already read
 * slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Places the selected slot's node (id = menu_page_records +0x7C), the enabled party rows (nodes
 * 0x1F..0x22, the selected one highlighted) and the state's category rows (nodes 0x23..,
 * 0x27.. or 0x2C.., 64 apart, the last at the footer), plus node 0x32 for category 0 when
 * the character's member index is 0 and field_menu_feature_always_on is set. A category outside 0..2 leaves
 * the group unassigned, as the decomp has it.
 */

void character_screen_place_rows(void)
{
    int i;
    int j;
    int base;
    int count;
    int last;
    PanelRecord *entry;
    MenuPageRecord *owner;
    owner = MENU_PAGE();
    entry = (PanelRecord *)
        (CHARACTER_SCREEN_PLACE_ROWS_NODE_WORD(4 + *(u32 *)(menu_page_records + 0x7C))->payload_24 + 0x8);
    panel_record_start_two_axis(entry, 6, 4, -8.0f, 61.0f);
    ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, 0);
    for (i = 0; i < 4; i++) {
        if ((owner->lists[0].enabled & (1u << i)) != 0) {
            f32 value = (f32)(((i + 1) << 6) + 0x3D);
            entry = (PanelRecord *)
                (CHARACTER_SCREEN_PLACE_ROWS_NODE_WORD(35 + i)->payload_24 + 0x8);
            panel_record_start_two_axis(entry, 6, -1, -8.0f, value);
            if (owner->lists[0].selected == i) {
                ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xA, (u16)(i + 1));
            } else {
                ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, (u16)(i + 2));
            }
        }
    }
    switch (owner->lists[4].selected) {
    case 0:
        base = 35;
        count = 4;
        last = 3;
        break;
    case 1:
        base = 39;
        count = 5;
        last = 4;
        break;
    case 2:
        base = 44;
        count = 6;
        last = 5;
        break;
    }
    for (j = 0; j < count; j++) {
        entry = (PanelRecord *)
            (CHARACTER_SCREEN_PLACE_ROWS_NODE_WORD(base + j + 4)->payload_24 + 0x8);
        if (last == j) {
            panel_record_start_two_axis(entry, 6, 4, 328.0f, 381.0f);
            ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, 6);
        } else {
            f32 value = (f32)(j * 0x40 + 0x3D);
            panel_record_start_two_axis(entry, 6, 4, 328.0f, value);
            ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, (u16)(j + 1));
        }
    }
    if (((s8 *)&game_progress)[(u32)owner->lists[2].selected + 0x328] == 0 &&
        field_menu_feature_always_on() != 0 && owner->lists[4].selected == 0) {
        entry = (PanelRecord *)(CHARACTER_SCREEN_PLACE_ROWS_NODE_WORD(54)->payload_24 + 0x8);
        panel_record_start_two_axis(entry, 6, 4, 328.0f, 317.0f);
        ((void (*)(void *, u16, u16))panel_record_set_animation_state)(entry, 0xF, 5);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8017172C: character screen: place the nodes' boxes --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h), so the
 * decomp's pointer-array view (retail word k, nodes at k = id + 4) holds guest addresses,
 * read through HOST(); a node is a host task (SkiesTask, task.h) whose payload is slot 0
 * at host +0x28, not the raw +0x24 the decomp reads.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Sets the start and end positions (panel_record_set_target/panel_record_set_position) of the box records (+8) of
 * the selected slot's node, the party rows (nodes 0x1F..0x22), the three category row
 * groups (nodes 0x23.., 0x27.., 0x2C.., 64 apart, the last of the first two at the footer)
 * and, when field_menu_feature_always_on is set, node 0x32.
 */

void character_screen_place_node_boxes(void)
{
    int i;
    u32 index;
    PanelRecord *record;
    f32 value;
    f32 second_a;
    f32 first_a;
    f32 second_b;
    f32 first_b;

    index = *(u32 *)(menu_page_records + 0x7C);
    record = &MENU_PAYLOAD(HOST(MENU_WORD(index + 4)))->panel;
    panel_record_set_target(record, -8.0f, 61.0f);
    panel_record_set_position(record, -8.0f, 61.0f);
    for (i = 0; i < 4; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x23 + i)))->panel;
        value = (f32)((i + 1) * 0x40 + 0x3D);
        panel_record_set_target(record, -348.0f, value);
        panel_record_set_position(record, -348.0f, value);
    }
    for (i = 0; i < 4; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x27 + i)))->panel;
        if (i == 3) {
            first_a = 668.0f;
            second_a = 381.0f;
        } else {
            second_a = (f32)(i * 0x40 + 0x3D);
            first_a = 668.0f;
        }
        panel_record_set_target(record, first_a, second_a);
        panel_record_set_position(record, first_a, second_a);
    }
    for (i = 0; i < 5; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x2B + i)))->panel;
        if (i == 4) {
            first_b = 668.0f;
            second_b = 381.0f;
        } else {
            second_b = (f32)(i * 0x40 + 0x3D);
            first_b = 668.0f;
        }
        panel_record_set_target(record, first_b, second_b);
        panel_record_set_position(record, first_b, second_b);
    }
    for (i = 0; i < 6; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x30 + i)))->panel;
        value = (f32)(i * 0x40 + 0x3D);
        panel_record_set_target(record, 668.0f, value);
        panel_record_set_position(record, 668.0f, value);
    }
    if (field_menu_feature_always_on() != 0) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x36)))->panel;
        panel_record_set_target(record, 668.0f, 317.0f);
        panel_record_set_position(record, 668.0f, 317.0f);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801719D0: character screen: activate the nodes --- */

#define CHARACTER_SCREEN_ACTIVATE_NODES_NODE_WORD(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h), so the
 * decomp's pointer-array view (retail word k, nodes at k = id + 4) holds guest addresses,
 * read through HOST(); the party count (+0x0C) is read in place. The node view already
 * reads slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * After field_menu_release_node_boxes_and_modes, sets the payload mode word to 1 for the selected slot's node, the
 * party's nodes, the party rows (nodes 0x1F..0x22), the fifteen category rows (nodes
 * 0x23..0x31) and, when field_menu_feature_always_on is set, node 0x32.
 */

/*
 * Activates the selected entry node, every node in the active count (from element 4), then the
 * fixed node ranges 0x23..0x26 and 0x27..0x35, and 0x36 when field_menu_feature_always_on reports it.
 */
void character_screen_activate_nodes(void) {
    int i;

    field_menu_release_node_boxes_and_modes();
    ((CharacterScreenActivateNodesState *)TASK_SLOT0(CHARACTER_SCREEN_ACTIVATE_NODES_NODE_WORD((*(CharacterScreenActivateNodesSelection *)&menu_page_records).index_7C + 4)))->active = 1;
    for (i = 0; i < (s8)*(u8 *)(MENU_BYTES + 0x0C); i++) {
        ((CharacterScreenActivateNodesState *)TASK_SLOT0(CHARACTER_SCREEN_ACTIVATE_NODES_NODE_WORD(i + 4)))->active = 1;
    }
    for (i = 0; i < 4; i++) {
        ((CharacterScreenActivateNodesState *)TASK_SLOT0(CHARACTER_SCREEN_ACTIVATE_NODES_NODE_WORD(i + 0x23)))->active = 1;
    }
    for (i = 0; i < 15; i++) {
        ((CharacterScreenActivateNodesState *)TASK_SLOT0(CHARACTER_SCREEN_ACTIVATE_NODES_NODE_WORD(i + 0x27)))->active = 1;
    }
    if (field_menu_feature_always_on()) {
        ((CharacterScreenActivateNodesState *)TASK_SLOT0(CHARACTER_SCREEN_ACTIVATE_NODES_NODE_WORD(0x36)))->active = 1;
    }
}

/* --- 0x80171B64: character screen: set the member's icon --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h), so node
 * 0x27 (retail +0xAC) is a guest address, read through HOST(); a node is a host task
 * (SkiesTask, task.h) whose payload is slot 0 at host +0x28, not the raw +0x24 the decomp
 * reads; the payload's draw state keeps its retail layout, so its first layer's word array
 * (+0x94) is a guest address and its word 1 takes the guest address of the sprite group
 * sprite_file_find_group returns.
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle" (character_screen_controller: the caller's extra slot argument, which
 * this function ignores); Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Picks sprite group 0x2B..0x30 for members 0..5 (else 0x2B), tints it for the member
 * (field_menu_tint_icon_by_member) and stores it as the second sprite of node 0x27's first draw layer.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void character_screen_set_member_icon(int selector_wide)
{
    s8 selector = (s8)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    void *resource;
    u8 *node = MENU_AT(0xAC);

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
    *(GuestPtr *)((u8 *)HOST(*(GuestPtr *)(MENU_PAYLOAD_BYTES(node) + 0x94)) + 4) = GUEST(resource);
}
