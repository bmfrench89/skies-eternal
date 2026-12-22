/*
 * moonberry_screen: the Moonberry exchange screen.
 */

#include "menu_payload.h"
#include "task.h"
#include "menu_page.h"
#include "character_record.h"
#include "game_progress.h"
#include "field_menu_sprites2.h"

extern const char *skies_language_string(const char *us);

typedef signed char s8;

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;
typedef unsigned short u16;
typedef float f32;

typedef enum MoonberryScreenRunResult {
    MOONBERRY_SCREEN_RUN_RESULT_DONE = -1,
    MOONBERRY_SCREEN_RUN_RESULT_INVALID = 0x7FFFFFFF
} MoonberryScreenRunResult;

typedef struct MoonberryScreenInputPayload {
    s32 flag_00;
    u8 pad_04[4];
    u8 record_08[0xB4];
    GuestPtr text_BC;
} MoonberryScreenInputPayload;

typedef struct MoonberryScreenInputNode {
    u8 pad_00[0x24];
    MoonberryScreenInputPayload *payload_24;
} MoonberryScreenInputNode;

typedef struct MoonberryScreenInputConfig {
    u8 pad_00[0x7C];
    s32 index_7C;
} MoonberryScreenInputConfig;

typedef struct MoonberryScreenInputRow {
    s8 present_00;
    u8 pad_01[0x0F];
    s32 value_10;
} MoonberryScreenInputRow;

typedef struct MoonberryScreenInputEntry {
    u8 pad_00[0x0B];
    s8 field_0B;
    s32 field_0C;
    MoonberryScreenInputRow rows_10[6];
} MoonberryScreenInputEntry;

typedef struct MoonberryScreenInputText {
    GuestPtr label_00;
    s32 value_04;
    GuestPtr caption_08;
    s32 field_0C;
    u8 pad_10[4];
    u8 flag_14;
} MoonberryScreenInputText;

typedef struct MoonberryScreenRefreshForMemberNode {
    u8 pad_00[0x24];
    u8 *payload_24;
} MoonberryScreenRefreshForMemberNode;

typedef struct MoonberryScreenRefreshForMemberRow {
    s32 value_00;
    u8 pad_04[0x10];
} MoonberryScreenRefreshForMemberRow;

typedef struct MoonberryScreenRefreshForMemberEntry {
    u8 pad_00[0x0B];
    s8 field_0B;
    u8 pad_0C[0x14];
    MoonberryScreenRefreshForMemberRow rows_20[5];
    u8 pad_84[4];
} MoonberryScreenRefreshForMemberEntry;

typedef struct MoonberryScreenShowNodesConfig {
    u8 pad_00[0x7C];
    u32 index_7C;
} MoonberryScreenShowNodesConfig;

typedef struct MoonberryScreenFillListLabel {
    GuestPtr text_00;
    s32 value_04;
    GuestPtr text_08;
    s32 value_0C;
    u8 pad_10[4];
    u8 flag_14;
} MoonberryScreenFillListLabel;

typedef struct MoonberryScreenFillListPayload {
    u8 pad_00[8];
    u8 record_08[0x6C];
    f32 value_74;
    u8 pad_78[0x44];
    GuestPtr descriptor_BC;
} MoonberryScreenFillListPayload;

typedef struct MoonberryScreenFillListHolder {
    u8 pad_00[0x24];
    MoonberryScreenFillListPayload *payload_24;
} MoonberryScreenFillListHolder;

typedef struct MoonberryScreenFillListRow {
    u8 pad_00[4];
    s32 value_04;
    u8 pad_08[0x70];
} MoonberryScreenFillListRow;

typedef struct MoonberryScreenFillListQuery {
    u8 pad_00[4];
    s32 status_04;
    u8 pad_08[2];
    s8 byte_0A;
    s8 byte_0B;
    u8 pad_0C[0x7C];
} MoonberryScreenFillListQuery;

typedef struct MoonberryScreenFillListStrings {
    char total[12];
    char left[20];
    char needed[16];
} MoonberryScreenFillListStrings;

typedef struct MoonberryScreenNextSpecialArtEntry {
    int field00;
    int field04;
    u8 field08;
    unsigned char pad09[3];
    int field0C;
    unsigned char pad10[0x78];
} MoonberryScreenNextSpecialArtEntry;

typedef struct MoonberryScreenNextSpecialArtIndexState {
    unsigned char pad000[0x7C];
    int offset07C;
} MoonberryScreenNextSpecialArtIndexState;

typedef struct QueryEntry {
    int field_00;
    int field_04;
    u8 field_08;
    u8 pad_09[2];
    s8 result_0B;
    void* result_0C;
    u8 pad_10[0x70];
} QueryEntry;

typedef struct QueryIndexState {
    u8 pad_000[0x7C];
    int offset_07C;
} QueryIndexState;

_Static_assert(sizeof(MoonberryScreenInputPayload) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");
_Static_assert(__builtin_offsetof(MoonberryScreenInputText, flag_14) == 0x14, "the label record keeps its retail offsets");
_Static_assert(sizeof(MoonberryScreenInputText) <= 0x1C, "the label record is 0x1C bytes (field_menu_create_nodes_6a_6b)");
_Static_assert(__builtin_offsetof(MoonberryScreenFillListLabel, flag_14) == 0x14, "the label record keeps its retail offsets");
_Static_assert(sizeof(MoonberryScreenFillListLabel) <= 0x1C, "the label record is 0x1C bytes (field_menu_create_nodes_6a_6b)");
_Static_assert(sizeof(MoonberryScreenFillListPayload) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");
_Static_assert(sizeof(MoonberryScreenNextSpecialArtEntry) == 0x88, "the query holds six 0x14-byte rows after its header");

extern char lbl_802E9640[];
extern u8 menu_page_records[];
extern FieldMenuSprites2 *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void field_sprite_group_queue(const void *source, int value, float first, float second, float third);
extern void command_list_entry_init(void *descriptor, s8 kind, s8 column, s8 mode, s8 flag);
extern void *field_menu_resolve_resource_slot(s32 slot);
extern s8 field_menu_count_set_bits(u32 value);
extern void field_menu_set_help_text(void *value);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void);
extern int field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(int value);
extern void menu_record_set_five_flags(u32 *flags, int first, int second, int third, int fourth, int fifth);
extern void inventory_query_run(MoonberryScreenInputEntry *entry, int kind, s32 category, s32 selected, s32 mode);
extern void panel_record_set_position(PanelRecord *record, f32 x, f32 y);
extern void panel_record_set_target(PanelRecord *record, f32 x, f32 y);
extern s32 menu_mask_next_enabled(u32 mask, s32 step, s32 value, s32 minimum, s32 maximum);
extern int menu_input_fires(void *manager, int value);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_set_animation_state(PanelRecord *record, int state, int delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern void panel_record_reset_to_lower(PanelRecord *record);
extern void panel_record_reset_to_upper(PanelRecord *record);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, u32 index);
extern void party_member_learn_super_moves(int value);
extern void moonberry_remove(s32 value);
extern s8 moonberry_owned_count(void);

int moonberry_screen_run(void);
void moonberry_screen_place_markers(void);
s32 moonberry_screen_input(void);
void moonberry_screen_step_count_slide(int mode_wide);
void moonberry_screen_slide_count_records(int unused_wide, int selector_wide);
void moonberry_screen_run_exchange_slide(void);
void moonberry_screen_refresh_for_member(void);
void moonberry_screen_slide_list(void *unused, int mode_wide);
void moonberry_screen_slide_records_out(void);
void moonberry_screen_slide_records_in(void);
void moonberry_screen_place_records(void);
void moonberry_screen_show_nodes(void);
void moonberry_screen_fill_list(void);
int moonberry_screen_next_special_art(void);
int field_menu_selected_member_query_byte(void);

/* --- 0x8017F644: run the Moonberry exchange screen's state machine --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * the node word +0x1A0 its byte view reads is a guest address, read through MENU_AT(); a
 * node's payload is its task's slot 0, at host +0x28 (SkiesTask, task.h), where the
 * decomp read raw +0x24. The menu root field_menu_root is a SkiesTask too: its slot 0 holds
 * the holder of the screen state (a menu_page_records record, field_menu_select_screen_record), read there. The
 * state words +0x31C and +0x300 are scalars at their retail offsets. field_menu_set_help_text takes a
 * pointer (its override stores GUEST(value)), so the clearing call passes a null pointer
 * where the decomp passed an int.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Calls party_member_learn_super_moves with the selected member (game_progress +0x328). State word +0x31C: 0
 * fills the list (moonberry_screen_fill_list), sets the state's mode +0x6C to 2, its flags
 * (menu_record_set_five_flags), +0x14 to 0, +0x18 to 1 and phase +0x70 to 0, clears the help text and
 * sets the screen up (moonberry_screen_show_nodes, moonberry_screen_place_records, moonberry_screen_slide_records_in), going to 2; 2 waits for the
 * slide (field_menu_any_node_box_busy, or skips it on input 2 or 1 with field_menu_release_node_boxes) and goes to 3; 3 runs
 * the input (moonberry_screen_input) and the markers (moonberry_screen_place_markers), going to 24 on -1; 24 hides node
 * 0x64 (mode word 0), slides out (moonberry_screen_slide_records_out) and goes to 19, which returns to screen 3
 * (field_menu_screen, state word +0x300 cleared, field_menu_select_screen_record) once the slide ends.
 */

int moonberry_screen_run(void)
{
    u8 *global;
    MoonberryScreenRunResult result;

    party_member_learn_super_moves(((s8 *)&game_progress)[*(u32 *)(menu_page_records + 0x7C) + 0x328]);
    global = MENU_BYTES;

    switch (*(u32 *)(global + 0x31C)) {
    case 0: {
        MenuPageRecord *state = MENU_PAGE();

        moonberry_screen_fill_list();
        state->mode = 2;
        menu_record_set_five_flags(&state->lists[0].flags, 1, 1, 0, 0, 0);
        state->lists[1].selected = 0;
        state->lists[1].previous = 1;
        state->step = 0;
        field_menu_set_help_text(0);
        moonberry_screen_show_nodes();
        moonberry_screen_place_records();
        moonberry_screen_slide_records_in();
        *(u32 *)(global + 0x31C) = 2;
        break;
    }
    case 2:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(global + 0x31C) = 3;
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x31C) = 3;
        }
        break;
    case 3:
        result = ((MoonberryScreenRunResult (*)(void))moonberry_screen_input)();
        moonberry_screen_place_markers();
        switch (result) {
        case MOONBERRY_SCREEN_RUN_RESULT_DONE:
            *(u32 *)(global + 0x31C) = 0x18;
            break;
        case MOONBERRY_SCREEN_RUN_RESULT_INVALID:
        default:
            break;
        }
        break;
    case 24:
        MENU_PAYLOAD(MENU_AT(0x1A0))->shown = 0;
        moonberry_screen_slide_records_out();
        *(u32 *)(global + 0x31C) = 0x13;
        break;
    case 19:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x300) = 0;
            field_menu_screen = 3;
            field_menu_select_screen_record(3);
        } else if (menu_input_fires(menu_pad_index, 2) ||
                   menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x300) = 0;
            field_menu_screen = 3;
            field_menu_select_screen_record(3);
        }
        break;
    }

    return 0;
}

/* --- 0x8017F840: place the Moonberry screen's markers --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k (node k -
 * 4) of its pointer-array view is the node's guest address, read through HOST() where the
 * decomp read an 8-byte pointer at host +8k; a node's payload is its task's slot 0, at
 * host +0x28 (SkiesTask, task.h), where the decomp read raw +0x24. The menu root
 * field_menu_root is a SkiesTask too: its slot 0 holds the holder of the screen state (a
 * menu_page_records record, field_menu_select_screen_record), read there. The table's count +0x0C and alpha words
 * +0x34C/+0x354 are scalars at their retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * With more than one party member, places sprite groups 0x45 and 0x46 of field_menu_sprites2
 * beside the selected member's record (word menu_page_records +0x7C + 4) and draws them with
 * field_sprite_group_queue at alpha +0x34C; when field_menu_count_set_bits of the state's mask +0x1C exceeds 1,
 * places groups 0x44 and 0x43 beside word 0x4C's record at alpha +0x354.
 */

/* Places markers 0x45/0x46 beside the selected slot's entry and 0x44/0x43
   beside slot 0x4C's entry. The entry data block starts 8 bytes into the
   payload, as in the equipment_page_draw_arrows/transition_screen_place_page_markers/selection_editor_place_markers family. */
void moonberry_screen_place_markers(void)
{
    u8 *node;
    PanelRecord *payload;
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
        node = HOST(MENU_WORD(*(u32 *)(settings + 0x7C) + 4));
        payload = &MENU_PAYLOAD(node)->panel;

        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x45);
        *(float *)(resource + 0x14) = 24.0f + payload->top_right_x;
        *(float *)(resource + 0x18) = -16.0f + payload->top_right_y;
        field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                    *(float *)(global + 0x34C));

        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x46);
        *(float *)(resource + 0x14) = 272.0f + payload->top_right_x;
        *(float *)(resource + 0x18) = -16.0f + payload->top_right_y;
        field_sprite_group_queue(resource, 0, -5850.0f, 1.0f,
                    *(float *)(global + 0x34C));
    }

    if (field_menu_count_set_bits(state->lists[1].enabled) > 1) {
        float value;

        payload = &MENU_PAYLOAD(HOST(MENU_WORD(0x4C)))->panel;
        value = (5.0f + payload->top_right_x);
        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x44);
        *(float *)(resource + 0x14) = value;
        *(float *)(resource + 0x18) = 179.0f;
        field_sprite_group_queue(resource, 0, -4000.0f, 1.0f,
                    *(float *)(global + 0x354));

        value = (47.0f + payload->top_right_x);
        resource = (u8 *)sprite_file_find_group(field_menu_sprites2, 0x43);
        *(float *)(resource + 0x14) = value;
        *(float *)(resource + 0x18) = 179.0f;
        field_sprite_group_queue(resource, 0, -4000.0f, 1.0f,
                    *(float *)(global + 0x354));
    }
}

/* --- 0x8017F9D8: run the Moonberry exchange screen's input --- */

#define MOONBERRY_SCREEN_INPUT_NODE(address) ((MoonberryScreenInputNode *)HOST(address))

#define MOONBERRY_SCREEN_INPUT_TEXT(id) ((MoonberryScreenInputText *)HOST(MOONBERRY_SCREEN_INPUT_NODE(menu_screen_table.nodes_10[id])->payload_24->text_BC))

#define MOONBERRIES GUEST(skies_language_string(lbl_802E9640)) /* skies: language */

#define MOONBERRIES_LEFT GUEST(skies_language_string(lbl_802E9640 + 0xC)) /* skies: language */

#define BERRIES_NEEDED GUEST(skies_language_string(lbl_802E9640 + 0x20)) /* skies: language */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so its node
 * words are guest addresses (GuestPtr, read through HOST()) where the decomp's table view
 * declared 8-byte pointers; the node and root views already put slot 0 at host +0x28. The
 * node payload keeps its retail 0xC0 bytes, so the kind's record word +0xBC is a guest
 * address, read through HOST() (the decomp's 8-byte pointer put it at host +0xC0, past
 * the block). The count labels at nodes 0x6A/0x6B are label_node_callback's 0x1C-byte records
 * (field_menu_create_nodes_6a_6b), at their retail layout: their text words +0x00/+0x08 are guest
 * addresses, and the texts are the unit's retail .data pool lbl_802E9640 (offsets
 * 0/0xC/0x20), stored through GUEST() where the decomp stored host
 * literals. The help text is the query row's word +0x10, a retail text address, passed to
 * field_menu_set_help_text as a host pointer through HOST() where the decomp passed the word as an
 * int.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Counts the selected member's Moonberry rows (inventory_query_run), shows node 0x64 and the help
 * text of the row at the cursor +0x04, then on the state's mode +0x6C: 6 hides node 0x64
 * and runs the exchange slide (moonberry_screen_run_exchange_slide); 3/4 step the count slide (moonberry_screen_step_count_slide with 0
 * or 1); 5 confirms the exchange (input 2: buys the row's stock when +0x14 is 0, else
 * sound 5; mode 4), cancels (input 1, mode 4) or toggles +0x14/+0x18 between the two
 * buttons 0x9B/0x9C (inputs 4/5). Otherwise inputs 5/4 move the cursor over the counted
 * rows (sound 0), 0x10/0x11 step the member +0x24 within mask +0x2C and set mode 6, input
 * 2 on the exchange row with enough Moonberries fills the two count labels, resets the
 * buttons and sets mode 3 (sound 2; else sound 3), and input 1 returns -1. Returns 0
 * otherwise.
 */

/* The node whose guest address a screen table word holds, and a label node's record. */

/* The unit's .data string pool: "Moonberries", "Moonberries Left", "Berries Needed". */

static inline void add_stock(CharacterRecord *item, s32 count)
{
    item->moonberries += count;
}

static inline MenuPageRecord *menu_state(void)
{
    return MENU_PAGE();
}

s32 moonberry_screen_input(void)
{
    MoonberryScreenInputEntry entry;
    MoonberryScreenInputEntry current;
    MoonberryScreenInputEntry check;
    MoonberryScreenInputEntry price;
    MoonberryScreenInputEntry sold;
    MoonberryScreenInputEntry bought;
    MenuScreen *table;
    s32 count;
    u8 *selectors;
    s32 kind;
    MenuPageRecord *state;
    s32 index;
    MenuPageRecord *current_state;

    state = MENU_PAGE();
    selectors = (u8 *)((CharacterRecord *)&game_progress) + 0x328;
    kind = *(s8 *)&selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C];
    inventory_query_run(&entry, kind, 0, 0, 2);
    for (count = 0; count < 6; count++) {
        if (entry.rows_10[count].present_00 == 0) {
            break;
        }
    }

    table = &menu_screen_table;
    MOONBERRY_SCREEN_INPUT_NODE(table->nodes_10[0x64])->payload_24->flag_00 = 1;
    current_state = menu_state();
    inventory_query_run(&current, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
    field_menu_set_help_text(HOST((u32)current.rows_10[current_state->lists[0].selected].value_10));

    switch (state->mode) {
    case 6:
        MOONBERRY_SCREEN_INPUT_NODE(table->nodes_10[0x64])->payload_24->flag_00 = 0;
        moonberry_screen_run_exchange_slide();
        goto done;
    case 3:
        moonberry_screen_step_count_slide(0);
        goto done;
    case 4:
        moonberry_screen_step_count_slide(1);
        goto done;
    case 5:
        if (menu_input_fires(menu_pad_index, 2) != 0) {
            state->mode = 4;
            if (state->lists[1].selected != 0) {
                field_menu_resolve_resource_slot(5);
                goto done;
            }
            goto buy;
        }
        if (menu_input_fires(menu_pad_index, 1) != 0) {
            state->mode = 4;
            goto done;
        }
        if (menu_input_fires(menu_pad_index, 4) != 0) {
            if (state->lists[1].selected == 0) {
                goto done;
            }
            state->lists[1].selected = 0;
            state->lists[1].previous = 1;
            goto toggle;
        }
        if (menu_input_fires(menu_pad_index, 5) != 0) {
            if (state->lists[1].selected == 1) {
                goto done;
            }
            state->lists[1].selected = 1;
            state->lists[1].previous = 0;
            goto toggle;
        }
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
            if (state->lists[0].selected < 0) {
                state->lists[0].selected = 0;
            }
        }
        goto update_first;
    }

    if (menu_input_fires(menu_pad_index, 0x10) != 0) {
        state->lists[2].previous = state->lists[2].selected;
        state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, 1, state->lists[2].selected, 0, 7);
        goto complete;
    }

    if (menu_input_fires(menu_pad_index, 0x11) != 0) {
        state->lists[2].previous = state->lists[2].selected;
        state->lists[2].selected = menu_mask_next_enabled(state->lists[2].enabled, -1, state->lists[2].selected, 0, 7);
        goto complete;
    }

    if (menu_input_fires(menu_pad_index, 2) != 0) {
        inventory_query_run(&check, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
        if (state->lists[0].selected == check.field_0C) {
            s32 have;

            inventory_query_run(&price, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
            have = price.field_0B;
            if (have <= moonberry_owned_count()) {
                state->mode = 3;
                {
                    MoonberryScreenInputEntry needed;
                    MoonberryScreenInputText *text;

                    text = MOONBERRY_SCREEN_INPUT_TEXT(0x6A);
                    text->label_00 = MOONBERRIES;
                    text->caption_08 = BERRIES_NEEDED;
                    text->value_04 = moonberry_owned_count();
                    inventory_query_run(&needed, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
                    text->field_0C = needed.field_0B;
                    text->flag_14 = 0;
                }
                {
                    MoonberryScreenInputEntry left;
                    MoonberryScreenInputText *text;
                    s32 left_count;

                    text = MOONBERRY_SCREEN_INPUT_TEXT(0x6B);
                    text->label_00 = MOONBERRIES_LEFT;
                    text->caption_08 = 0;
                    inventory_query_run(&left, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
                    left_count = left.field_0B;
                    text->value_04 = moonberry_owned_count() - left_count;
                    text->field_0C = -1;
                    text->flag_14 = 1;
                }

                state = menu_state();
                state->lists[1].selected = 0;
                state->lists[1].previous = 1;
                panel_record_reset_to_lower(MOONBERRY_SCREEN_INPUT_NODE(menu_screen_table.nodes_10[0x9B])->payload_24->record_08);
                panel_record_reset_to_lower(MOONBERRY_SCREEN_INPUT_NODE(menu_screen_table.nodes_10[0x9C])->payload_24->record_08);
                field_menu_resolve_resource_slot(2);
            } else {
                field_menu_resolve_resource_slot(3);
            }
        } else {
            field_menu_resolve_resource_slot(3);
        }
        goto done;
    }

    if (menu_input_fires(menu_pad_index, 1) != 0) {
        return -1;
    }
    goto done;

update_first:
    if (state->lists[0].previous == state->lists[0].selected) {
        goto done;
    }
    field_menu_resolve_resource_slot(0);
    goto done;

buy:
    {
        MoonberryScreenInputEntry needed;
        MoonberryScreenInputText *text;

        inventory_query_run(&sold, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
        moonberry_remove((s8)sold.field_0B);
        inventory_query_run(&bought, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
        add_stock(&((CharacterRecord *)&game_progress)[kind], bought.field_0B);
        text = MOONBERRY_SCREEN_INPUT_TEXT(0x6A);
        text->label_00 = MOONBERRIES;
        text->caption_08 = BERRIES_NEEDED;
        text->value_04 = moonberry_owned_count();
        inventory_query_run(&needed, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
        text->field_0C = needed.field_0B;
        text->flag_14 = 0;
        party_member_learn_super_moves(kind);
        field_menu_resolve_resource_slot(0x17);
    }
    goto done;

toggle:
    {
        s16 *ui_record;

        index = state->lists[1].selected + 0x9B;
        ui_record = (s16 *)MOONBERRY_SCREEN_INPUT_NODE(menu_screen_table.nodes_10[index])->payload_24->record_08;
        ((void (*)(s16 *, s16, s16))panel_record_set_animation_state)(ui_record, 0x15, 0);
        field_menu_resolve_resource_slot(4);
        index = state->lists[1].previous + 0x9B;
        ui_record = (s16 *)MOONBERRY_SCREEN_INPUT_NODE(menu_screen_table.nodes_10[index])->payload_24->record_08;
        ((void (*)(s16 *, s16, s16))panel_record_set_animation_state)(ui_record, 0x14, 0);
    }
    goto done;

complete:
    state->mode = 6;

done:
    return 0;
}

/* --- 0x8018006C: step the Moonberry count slide --- */

/*
 * Departure from the decomp: the menu root
 * field_menu_root is a host task (SkiesTask, task.h) whose slot 0, the holder of the screen
 * state (a menu_page_records record, field_menu_select_screen_record), is at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * On the state's phase +0x70: 0 starts the count slide (moonberry_screen_slide_count_records with the selector
 * +0x44 and the mode) and advances; 1 advances once the slide ends (field_menu_any_node_box_busy, or on
 * input 17 or 16 after field_menu_release_node_boxes); 2 clears the phase and sets the state's mode +0x6C
 * to 5 for mode 0 or 2 for mode 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void moonberry_screen_step_count_slide(int mode_wide)
{
    s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    MenuPageRecord *state = MENU_PAGE();
    switch (state->step) {
    case 0:
        ((void (*)(s8, s8))moonberry_screen_slide_count_records)((s8)state->lists[4].selected, mode);
        (state->step)++;
        break;
    case 1:
        if (field_menu_any_node_box_busy() == 0) {
            (state->step)++;
        } else if (menu_input_fires(menu_pad_index, 17) || menu_input_fires(menu_pad_index, 16)) {
            field_menu_release_node_boxes();
            (state->step)++;
        }
        break;
    case 2:
        state->step = 0;
        switch ((s8)mode) {
        case 0: state->mode = 5; break;
        case 1: state->mode = 2; break;
        }
        break;
    }
}

/* --- 0x80180174: slide the Moonberry count records --- */

#define PAYLOAD(k) MENU_PAYLOAD_BYTES(HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k (node k
 * - 4) is the node's guest address, read through HOST() where the decomp read an 8-byte
 * pointer at host +8k; a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h), where the decomp read raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * For selector 0 or 1 picks the start position, the panel_record_set_animation_state fields and the slide
 * mode (4 or 5), then restarts and slides (panel_record_finish_animation, panel_record_start_two_axis, panel_record_set_animation_state) the
 * records of words 0x9F and 0xA0, the second one lbl_8034B184 lower. Another selector
 * leaves them unassigned, as retail does.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The payload of the node at retail word k of the screen table. */

void moonberry_screen_slide_count_records(int unused_wide, int selector_wide)
{
    s8 unused = (s8)unused_wide; s8 selector = (s8)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    int mode;
    void *record;
    int first_field_42;
    int second_field_42;
    float first;
    float second;

    switch (selector) {
    case 0:
        first = -8.0f;
        first_field_42 = 10;
        second = 253.0f;
        second_field_42 = 15;
        mode = 4;
        break;
    case 1:
        first = -348.0f;
        first_field_42 = 15;
        second = 253.0f;
        second_field_42 = 15;
        mode = 5;
        break;
    }

    record = PAYLOAD(0x9F) + 8;
    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, mode, first - 60.0f, second);
    ((void (*)(void *, u16, u16))panel_record_set_animation_state)(record, first_field_42, 2);

    record = PAYLOAD(0xA0) + 8;
    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, -1, first - 60.0f,
                64.0f + second);
    ((void (*)(void *, u16, u16))panel_record_set_animation_state)(record, second_field_42, 2);
}

/* --- 0x801802AC: run the Moonberry exchange slide --- */

/*
 * Departure from the decomp: the menu
 * root field_menu_root is a host task (SkiesTask, task.h) whose slot 0, the holder of the
 * screen state (a menu_page_records record, field_menu_select_screen_record), is at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * On the state's phase +0x70: 0 slides the list in (moonberry_screen_slide_list with the selector +0x44,
 * mode 1); 1 refreshes the screen (moonberry_screen_refresh_for_member) once the slide ends (field_menu_any_node_box_busy, or on
 * input 17 or 16 after field_menu_release_node_boxes); 2 slides it back (mode 0); 3 waits the same way; 4
 * clears the phase and sets the state's mode +0x6C to 2. Each step advances the phase.
 */

static inline MenuPageRecord *MoonberryScreenRunExchangeSlideState(void) {
    MenuPageRecord **holder = (MenuPageRecord **)field_menu_root->slots[0];
    return *holder;
}

static inline int MoonberryScreenRunExchangeSlidePhase(MenuPageRecord *state) {
    return state->step;
}

static inline s8 MoonberryScreenRunExchangeSlideSelector(MenuPageRecord *state) {
    return (s8)state->lists[4].selected;
}

static inline void MoonberryScreenRunExchangeSlideSetPhase(MenuPageRecord *state, int value) {
    state->step = value;
}

static inline void MoonberryScreenRunExchangeSlideSetCompanion(MenuPageRecord *state, int value) {
    state->mode = value;
}

void moonberry_screen_run_exchange_slide(void) {
    MenuPageRecord *state = MoonberryScreenRunExchangeSlideState();

    switch (MoonberryScreenRunExchangeSlidePhase(state)) {
    case 0:
        ((void (*)(s8, int))moonberry_screen_slide_list)(MoonberryScreenRunExchangeSlideSelector(state), 1);
        MoonberryScreenRunExchangeSlideSetPhase(state, MoonberryScreenRunExchangeSlidePhase(state) + 1);
        break;
    case 1:
        if (field_menu_any_node_box_busy() == 0) {
            moonberry_screen_refresh_for_member();
            MoonberryScreenRunExchangeSlideSetPhase(state, MoonberryScreenRunExchangeSlidePhase(state) + 1);
        } else if (menu_input_fires(menu_pad_index, 17) ||
                   menu_input_fires(menu_pad_index, 16)) {
            field_menu_release_node_boxes();
            moonberry_screen_refresh_for_member();
            MoonberryScreenRunExchangeSlideSetPhase(state, MoonberryScreenRunExchangeSlidePhase(state) + 1);
        }
        break;
    case 2:
        ((void (*)(s8, int))moonberry_screen_slide_list)(MoonberryScreenRunExchangeSlideSelector(state), 0);
        MoonberryScreenRunExchangeSlideSetPhase(state, MoonberryScreenRunExchangeSlidePhase(state) + 1);
        break;
    case 3:
        if (field_menu_any_node_box_busy() == 0) {
            MoonberryScreenRunExchangeSlideSetPhase(state, MoonberryScreenRunExchangeSlidePhase(state) + 1);
        } else if (menu_input_fires(menu_pad_index, 17) ||
                   menu_input_fires(menu_pad_index, 16)) {
            field_menu_release_node_boxes();
            MoonberryScreenRunExchangeSlideSetPhase(state, MoonberryScreenRunExchangeSlidePhase(state) + 1);
        }
        break;
    case 4:
        MoonberryScreenRunExchangeSlideSetPhase(state, 0);
        MoonberryScreenRunExchangeSlideSetCompanion(state, 2);
        break;
    }
}

/* --- 0x80180414: refresh the Moonberry exchange screen for the selected member --- */

#define MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_NODE(id) ((MoonberryScreenRefreshForMemberNode *)HOST(menu_screen_table.nodes_10[id]))

#define MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_INNER(id) HOST(*(GuestPtr *)(MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_NODE(id)->payload_24 + 0xBC))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so its node words are guest addresses (GuestPtr, read through HOST())
 * where the decomp's table view declared 8-byte pointers; the node and root views already
 * put slot 0 at host +0x28. The node payload keeps its retail 0xC0 bytes, so the kind's
 * record word +0xBC is a guest address, read through HOST() where the decomp read an
 * 8-byte pointer: the rows' list records (passed to command_list_entry_init) and the count labels at
 * nodes 0x6A/0x6B, label_node_callback's 0x1C-byte records (field_menu_create_nodes_6a_6b) at their retail layout,
 * whose text words +0x00/+0x08 are guest addresses. The texts are the unit's retail .data
 * pool lbl_802E9640 (offsets 0/0xC/0x20), stored through GUEST()
 * where the decomp stored host literals. The help text is the query row's word +0x10, a
 * retail text address, passed to field_menu_set_help_text as a host pointer through HOST() where the
 * decomp passed the word as an int.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Makes the state's member +0x24 the selected one (menu_page_records +0x7C), places its record
 * and the seven rows at nodes 0x48..0x4E, fills the list (moonberry_screen_fill_list) and shows the
 * screen (moonberry_screen_show_nodes), refreshes the rows' list records with the member's kind
 * (command_list_entry_init), publishes the help text of the row at the cursor +0x04, fills the two
 * count labels (Moonberries owned and needed; Moonberries left), resets the state's
 * buttons (+0x14 0, +0x18 1) and the records of nodes 0x9B/0x9C.
 */

/* The node at id `id` of the screen table, and the kind's record word of its payload. */

/* The unit's .data string pool: "Moonberries", "Moonberries Left", "Berries Needed". */

static inline void *node_record(s32 index)
{
    return MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_NODE(index)->payload_24 + 8;
}

static inline void moonberry_screen_refresh_for_member_fill_needed(MoonberryScreenInputText *text, u8 *selectors)
{
    MoonberryScreenRefreshForMemberEntry record;

    text->label_00 = MOONBERRIES;
    text->caption_08 = BERRIES_NEEDED;
    text->value_04 = moonberry_owned_count();
    inventory_query_run(&record, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
    text->field_0C = record.field_0B;
    text->flag_14 = 0;
}

static inline void moonberry_screen_refresh_for_member_fill_left(GuestPtr *slot, u8 *selectors)
{
    MoonberryScreenRefreshForMemberEntry record;
    s32 have;
    MoonberryScreenInputText *text = HOST(*slot);

    text->label_00 = MOONBERRIES_LEFT;
    text->caption_08 = 0;
    inventory_query_run(&record, (s8)selectors[(*(MoonberryScreenInputConfig *)&menu_page_records).index_7C], 0, 0, 2);
    have = record.field_0B;
    text->value_04 = moonberry_owned_count() - have;
    text->field_0C = -1;
    text->flag_14 = 1;
}

void moonberry_screen_refresh_for_member(void)
{
    MoonberryScreenInputConfig *config = &(*(MoonberryScreenInputConfig *)&menu_page_records);
    MoonberryScreenRefreshForMemberEntry entry;
    u8 *selectors;
    s32 kind;
    MenuPageRecord *state;
    s32 i;
    void *record;
    s32 slot;

    state = MENU_PAGE();
    config->index_7C = state->lists[2].selected;
    selectors = ((u8 *)&game_progress) + 0x328;
    kind = *(s8 *)&selectors[state->lists[2].selected];
    record = MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_NODE(state->lists[2].selected)->payload_24 + 8;
    panel_record_set_target(record, -348.0f, 61.0f);
    panel_record_set_position(record, -348.0f, 61.0f);
    panel_record_reset_to_upper(record);
    for (i = 0; i < 7; i++) {
        slot = i + 0x48;
        record = MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_NODE(slot)->payload_24 + 8;
        panel_record_set_target(record, 668.0f, 204.0f);
        panel_record_set_position(record, 668.0f, 204.0f);
    }
    moonberry_screen_fill_list();
    moonberry_screen_show_nodes();
    for (i = 0; i < 7; i++) {
        command_list_entry_init(MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_INNER(i + 0x48), kind, (s8)(i - 1), 2, 0);
    }
    inventory_query_run(&entry, (s8)selectors[config->index_7C], 0, state->lists[4].selected, 2);
    field_menu_set_help_text(HOST((u32)entry.rows_20[state->lists[0].selected].value_00));

    moonberry_screen_refresh_for_member_fill_needed(MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_INNER(0x6A), selectors);
    moonberry_screen_refresh_for_member_fill_left((GuestPtr *)(MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_NODE(0x6B)->payload_24 + 0xBC), selectors);

    state = MENU_PAGE();
    state->lists[1].selected = 0;
    state->lists[1].previous = 1;
    panel_record_reset_to_lower(MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_NODE(0x9B)->payload_24 + 8);
    panel_record_reset_to_lower(MOONBERRY_SCREEN_REFRESH_FOR_MEMBER_NODE(0x9C)->payload_24 + 8);
}

/* --- 0x80180694: slide the Moonberry screen's list in or out --- */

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
 * Mode 0 slides out from the member at the state's +0x24, mode 1 in from the one at
 * +0x28 (word + 4): the member's record is restarted and slid, then words 0x4C..0x52 and
 * 0x64 slide with the mode's positions and panel_record_set_animation_state fields. Another mode leaves the
 * record unassigned, as retail does.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The payload of the node at retail word k of the screen table. */

void moonberry_screen_slide_list(void *unused, int mode_wide)
{
    s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    int i;
    int field_48;
    float first;
    float second;
    float first_record;
    float second_record;
    float final_first;
    float final_second;
    void *record;
    MenuPageRecord *state;

    state = MENU_PAGE();

    switch (mode) {
    case 0:
        record = PAYLOAD(state->lists[2].selected + 4) + 8;
        first = 328.0f;
        second = 204.0f;
        first_record = -8.0f;
        second_record = 61.0f;
        final_first = 24.0f;
        final_second = 384.0f;
        field_48 = 4;
        break;
    case 1:
        record = PAYLOAD(state->lists[2].previous + 4) + 8;
        first = 668.0f;
        second = 204.0f;
        first_record = -348.0f;
        second_record = 61.0f;
        final_first = 632.0f;
        final_second = 480.0f;
        field_48 = 5;
    }

    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, field_48, first_record, second_record);
    panel_record_set_animation_state(record, 0xF, 2);

    record = PAYLOAD(0x4C) + 8;
    panel_record_start_two_axis(record, 6, field_48, first, second);
    panel_record_set_animation_state(record, 0xF, 0);

    for (i = 0; i < 6; i++) {
        record = PAYLOAD(0x4D + i) + 8;
        panel_record_start_two_axis(record, 6, -1, first, second);
        panel_record_set_animation_state(record, 0xF, 0);
    }

    record = PAYLOAD(0x64) + 8;
    panel_record_finish_animation(record);
    panel_record_start_two_axis(record, 6, field_48, final_first, final_second);
    panel_record_set_animation_state(record, 0xF, 3);
}

/* --- 0x801808D4: slide the Moonberry screen's records out --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k
 * (node k - 4) is the node's guest address, read through HOST() where the decomp read an
 * 8-byte pointer at host +8k; a node's payload is its task's slot 0, at host +0x28
 * (SkiesTask, task.h), where the decomp read raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Starts the slide (panel_record_start_two_axis, then panel_record_set_animation_state with 0xF) of words 0x25, 0x6E, 0x9F
 * and 0xA0, of the seven rows at words 0x4C..0x52 and of word 0x64.
 */

/* The payload of the node at retail word k of the screen table. */

void moonberry_screen_slide_records_out(void)
{
    int i;
    void *record;

    record = PAYLOAD(0x25) + 8;
    panel_record_start_two_axis(record, 6, 5, -348.0f, 125.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    record = PAYLOAD(0x6E) + 8;
    panel_record_start_two_axis(record, 6, 5, -348.0f, 189.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    record = PAYLOAD(0x9F) + 8;
    panel_record_start_two_axis(record, 6, -1, -408.0f, 253.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    record = PAYLOAD(0xA0) + 8;
    panel_record_start_two_axis(record, 6, -1, -408.0f, 317.0f);
    panel_record_set_animation_state(record, 0xF, 1);

    for (i = 0; i < 7; i++) {
        record = PAYLOAD(0x4C + i) + 8;
        panel_record_start_two_axis(record, 6, -1, 668.0f, 204.0f);
        panel_record_set_animation_state(record, 0xF, 0);
    }

    record = PAYLOAD(0x64) + 8;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x80180A84: slide the Moonberry screen's records in --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k (node k
 * - 4) is the node's guest address, read through HOST() where the decomp read an 8-byte
 * pointer at host +8k; a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h), where the decomp read raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Starts the slide (panel_record_start_two_axis, then panel_record_set_animation_state) of word 0x6E (field 0xA), of the
 * seven rows at words 0x4C..0x52 and of word 0x64.
 */

/* The payload of the node at retail word k of the screen table. */

void moonberry_screen_slide_records_in(void)
{
    int i;
    void *record;

    record = PAYLOAD(0x6E) + 8;
    panel_record_start_two_axis(record, 6, 4, -8.0f, 189.0f);
    panel_record_set_animation_state(record, 0xA, 0);

    for (i = 0; i < 7; i++) {
        record = PAYLOAD(0x4C + i) + 8;
        panel_record_start_two_axis(record, 6, -1, 328.0f, 204.0f);
        panel_record_set_animation_state(record, 0xF, 0);
    }

    record = PAYLOAD(0x64) + 8;
    panel_record_start_two_axis(record, 6, -1, 24.0f, 384.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x80180B80: place the Moonberry screen's records --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k (node k
 * - 4) is the node's guest address, read through HOST() where the decomp read an 8-byte
 * pointer at host +8k; a node's payload is its task's slot 0, at host +0x28 (SkiesTask,
 * task.h), where the decomp read raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Moves and anchors (panel_record_set_target then panel_record_set_position) the records of words 0x6E, 0x9F and
 * 0xA0, the seven rows at words 0x4C..0x52 and word 0x64.
 */

/* The payload of the node at retail word k of the screen table. */

void moonberry_screen_place_records(void)
{
    int i;
    float *record;

    record = (float *)(PAYLOAD(0x6E) + 8);
    panel_record_set_target(record, -348.0f, 189.0f);
    panel_record_set_position(record, -348.0f, 189.0f);

    record = (float *)(PAYLOAD(0x9F) + 8);
    panel_record_set_target(record, -408.0f, 253.0f);
    panel_record_set_position(record, -408.0f, 253.0f);

    record = (float *)(PAYLOAD(0xA0) + 8);
    panel_record_set_target(record, -408.0f, 317.0f);
    panel_record_set_position(record, -408.0f, 317.0f);

    for (i = 0; i < 7; i++) {
        record = (float *)(PAYLOAD(0x4C + i) + 8);
        panel_record_set_target(record, 668.0f, 204.0f);
        panel_record_set_position(record, 668.0f, 204.0f);
    }

    record = (float *)(PAYLOAD(0x64) + 8);
    panel_record_set_target(record, 632.0f, 480.0f);
    panel_record_set_position(record, 632.0f, 480.0f);
}

/* --- 0x80180CCC: show the Moonberry exchange screen's nodes --- */

#define MOONBERRY_SCREEN_SHOW_NODES_NODE(k) ((MoonberryScreenRefreshForMemberNode *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k (node
 * k - 4) of its pointer-array view is the node's guest address, read through HOST() where
 * the decomp read an 8-byte pointer at host +8k; the party count +0x0C is read as the
 * table's s8 count. The node and root views already put slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * After field_menu_release_node_boxes_and_modes, sets the mode word +0x00 of the payloads of the selected member
 * (word menu_page_records +0x7C + 4), of every party member, of words 0x25, 0x6E, 0x9F, 0xA0
 * and 0x4C, of the rows at words 0x4D..0x52 present in the state's mask +0x1C, and of
 * word 0x64 to 1, and that of word 0x68 to 0.
 */

/* The node at retail word k of the screen table. */

void moonberry_screen_show_nodes(void)
{
    int i;
    MenuPageRecord *state;

    state = MENU_PAGE();
    field_menu_release_node_boxes_and_modes();

    *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE((*(MoonberryScreenShowNodesConfig *)&menu_page_records).index_7C + 4)->payload_24 = 1;
    for (i = 0; i < menu_screen_table.count_0C; i++) {
        *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE(i + 4)->payload_24 = 1;
    }

    *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE(0x25)->payload_24 = 1;
    *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE(0x6E)->payload_24 = 1;
    *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE(0x9F)->payload_24 = 1;
    *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE(0xA0)->payload_24 = 1;
    *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE(0x4C)->payload_24 = 1;

    for (i = 0; i < 6; i++) {
        if ((state->lists[1].enabled & (1u << i)) != 0) {
            *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE(0x4D + i)->payload_24 = 1;
        }
    }

    *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE(0x64)->payload_24 = 1;
    *(u32 *)MOONBERRY_SCREEN_SHOW_NODES_NODE(0x68)->payload_24 = 0;
}

/* --- 0x80180EA0: fill the Moonberry exchange list --- */

#define ENTRY(id) ((MoonberryScreenFillListHolder *)HOST(menu_screen_table.nodes_10[id]))

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so its node words are
 * guest addresses (GuestPtr, read through HOST()) where the decomp's table view declared
 * 8-byte pointers; the node and root views already put slot 0 at host +0x28. The node
 * payload keeps its retail 0xC0 bytes, so the kind's record word +0xBC is a guest
 * address, read through HOST() (the decomp's 8-byte pointer put it at host +0xC0, past
 * the block): the rows' list records (passed to command_list_entry_init) and the count labels at
 * nodes 0x6A/0x6B, label_node_callback's 0x1C-byte records (field_menu_create_nodes_6a_6b) at their retail layout,
 * whose text words +0x00/+0x08 are guest addresses. The texts are the unit's retail .data
 * pool lbl_802E9640 (offsets 0/0xC/0x20), stored through GUEST()
 * where the decomp stored private host copies.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Refreshes the six rows' list records (nodes 0x49..0x4E, command_list_entry_init) with the selected
 * member's kind, fills the two count labels (Moonberries owned and needed; Moonberries
 * left), resets the state's buttons (+0x14 0, +0x18 1) and the records of nodes
 * 0x9B/0x9C, then resets the cursor (+0x04, +0x44), lowers the six rows' float +0x74 to
 * -4000 and raises row 0x49 by 300, and stores the query's byte +0x0A at +0x4C, the mask
 * of present rows at +0x1C, the member at +0x24/+0x28 and the party mask at +0x2C.
 */

/* The node at id `id` of the screen table. */

/* The unit's .data string pool: "Moonberries", "Moonberries Left", "Berries Needed". */

static inline void moonberry_screen_fill_list_rows(s32 selector)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        command_list_entry_init(HOST(ENTRY(0x49 + i)->payload_24->descriptor_BC), selector, i, 2, 0);
    }
}

static inline void moonberry_screen_fill_list_labels(s8 *table, MoonberryScreenFillListRow *config)
{
    MoonberryScreenFillListQuery query2;
    MoonberryScreenFillListQuery query1;
    MoonberryScreenFillListLabel *label;
    s32 needed;
    MoonberryScreenFillListLabel *other;

    label = HOST(ENTRY(0x6A)->payload_24->descriptor_BC);
    label->text_00 = MOONBERRIES;
    label->text_08 = BERRIES_NEEDED;
    label->value_04 = (s8)((s32 (*)(void))moonberry_owned_count)();
    inventory_query_run(&query1, (s8)table[config[1].value_04], 0, 0, 2);
    label->value_0C = query1.byte_0B;
    label->flag_14 = 0;

    other = HOST(ENTRY(0x6B)->payload_24->descriptor_BC);
    other->text_00 = MOONBERRIES_LEFT;
    other->text_08 = 0;
    inventory_query_run(&query2, (s8)table[config[1].value_04], 0, 0, 2);
    needed = query2.byte_0B;
    other->value_04 = (s8)((s32 (*)(void))moonberry_owned_count)() - needed;
    other->value_0C = -1;
    other->flag_14 = 1;
}

void moonberry_screen_fill_list(void)
{
    MoonberryScreenFillListQuery query0;
    MoonberryScreenFillListRow *config;
    s8 *table;
    s32 j;
    s32 active;
    MenuPageRecord *state;
    s32 k;
    s32 d;
    u32 mask;
    s8 count;

    state = MENU_PAGE();
    config = ((MoonberryScreenFillListRow *)&menu_page_records);
    table = &((s8 *)&game_progress)[0x328];
    moonberry_screen_fill_list_rows(table[config[1].value_04]);

    moonberry_screen_fill_list_labels(table, config);

    {
        MenuPageRecord *current = MENU_PAGE();
        current->lists[1].selected = 0;
        current->lists[1].previous = 1;
    }
    panel_record_reset_to_lower(ENTRY(0x9B)->payload_24->record_08);
    panel_record_reset_to_lower(ENTRY(0x9C)->payload_24->record_08);

    state->lists[4].selected = 0;
    state->lists[0].selected = 0;
    active = table[config[1].value_04];
    inventory_query_run(&query0, active, 0, state->lists[4].selected, 2);
    ENTRY(0x49)->payload_24->value_74 = -4000.0f;
    ENTRY(0x4A)->payload_24->value_74 = -4000.0f;
    ENTRY(0x4B)->payload_24->value_74 = -4000.0f;
    ENTRY(0x4C)->payload_24->value_74 = -4000.0f;
    ENTRY(0x4D)->payload_24->value_74 = -4000.0f;
    ENTRY(0x4E)->payload_24->value_74 = -4000.0f;
    for (j = 0; j < 6; j++) {
        inventory_query_run(&query0, active, j, 0, 2);
        if (query0.status_04 != -1) {
            state->lists[4].selected = 0;
            break;
        }
    }
    ENTRY(0x49)->payload_24->value_74 += 150.0f;
    ENTRY(0x49)->payload_24->value_74 += 150.0f;
    state->lists[4].enabled = query0.byte_0A;

    mask = 0;
    for (k = 0; k < 6; k++) {
        inventory_query_run(&query0, active, k, 0, 2);
        if (query0.status_04 != -1) {
            mask |= 1 << k;
        }
    }
    state->lists[1].enabled = mask;
    state->lists[2].selected = config[1].value_04;
    state->lists[2].previous = config[1].value_04;
    state->lists[2].enabled = d = 0;
    count = menu_screen_table.count_0C;
    mask = 0;
    for (; d < count; d++) {
        mask |= 1 << d;
    }
    state->lists[2].enabled = mask;
}

/* --- 0x8018126C: query the member's next special art --- */

/*
 * Departure from the decomp: the
 * query keeps its retail layout, and in mode 2 (inventory_query_special_arts) its word +0x0C is the s32
 * index of the unlearned art closest to the member's rank (-1 for none), which the
 * caller label_node_draw_two_line_entry compares as an s32; the decomp's `void *` read 8 bytes at host
 * +0x10 instead, the start of the first row. The entry is sized for the six 0x14-byte
 * rows inventory_query_special_arts clears (0x88 bytes), which ran past retail's 0x80-byte local.
 * Port rule: preserve retail ABI and data assumptions
 * and "Menu-query selector width (inventory_query_run)" (the fourth argument is a full word;
 * this caller passes 0); Decision 0012.
 *
 * Builds a mode-2 query for the current member (the signed selector byte
 * game_progress[menu_page_records +0x7C + 0x328]) and returns its +0x0C word.
 */

int moonberry_screen_next_special_art(void) {
    MoonberryScreenNextSpecialArtEntry entry;
    s8 value = (s8)((u8 *)&game_progress)[(*(MoonberryScreenNextSpecialArtIndexState *)&menu_page_records).offset07C + 0x328];

    ((void (*)(MoonberryScreenNextSpecialArtEntry *, s8, int, int, int))inventory_query_run)(&entry, value, 0, 0, 2);
    return entry.field0C;
}

/* --- 0x801812C0: the selected member's query result byte --- */

/*
 * field_menu_selected_member_query_byte: the selected member's query result byte.
 *
 * Game: runs inventory query kind 2 for the selected party member and returns the entry's byte
 *   +0x0B, which the two-line label uses.
 * In: none. Reads the selected party slot (menu_page_records +0x7C).
 * Out: the byte.
 * Side effects: runs inventory_query_run.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_menu_selected_member_query_byte(void)
{
    QueryEntry entry;
    s8 selector = (s8)((u8 *)&game_progress)[(*(QueryIndexState *)&menu_page_records).offset_07C + 0x328];

    inventory_query_run(&entry, selector, 0, 0, 2);
    return entry.result_0B;
}
