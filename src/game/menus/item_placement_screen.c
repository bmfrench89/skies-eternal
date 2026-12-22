/*
 * item_placement_screen: the confirmation panel and the item-placement selection.
 */

#include "menu_payload.h"
#include "menu_page.h"
#include "sprite.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef signed char s8;
typedef signed int s32;
typedef float f32;

typedef struct ItemPlacementRunSelectionSearch {
    s32 row_00;
    s32 column_04;
    s32 direction_08;
    s32 mode_0C;
    s32 result_index_10;
    s32 found_14;
} ItemPlacementRunSelectionSearch;

typedef struct ItemPlacementRunSelectionRecord {
    u8 pad_00[0x24];
    f32 x_24;
    f32 y_28;
} ItemPlacementRunSelectionRecord;

typedef struct ItemPlacementRunSelectionPayload {
    u8 pad_00[0x08];
    ItemPlacementRunSelectionRecord record_08;
} ItemPlacementRunSelectionPayload;

typedef struct ItemPlacementRunSelectionNode {
    u8 pad_00[0x24];
    ItemPlacementRunSelectionPayload *payload_24;
} ItemPlacementRunSelectionNode;

typedef struct ItemPlacementRunSelectionSlot {
    u8 pad_00[4];
    s32 column_04;
    u8 pad_08[0x3C];
    s32 row_44;
    u8 pad_48[0x30];
} ItemPlacementRunSelectionSlot;

extern ItemPlacementRunSelectionSearch placement_search;
extern ItemPlacementRunSelectionSlot menu_page_records[];
extern void *field_menu_sprites2;
extern SkiesTask *field_menu_root;
extern int field_menu_screen;
extern void *menu_pad_index;

extern s32 named_route_load(s32 index);
extern void named_route_unload(s32 index);
extern s32 named_route_start_load(u8 *name, s8 index);
extern void field_sprite_group_queue(SpriteGroup *sprite, s32 value, f32 first, f32 second, f32 third);
extern void field_menu_resolve_resource_slot(s32 slot);
extern s32 field_menu_list_has_two_found(void);
extern void field_menu_list_step_to_found(ItemPlacementRunSelectionSearch *search);
extern void field_menu_grid_cell_count(ItemPlacementRunSelectionSearch *search);
extern s32 field_menu_list_mode_is_1(void);
extern s32 field_menu_list_mode_const_10(void);
extern s32 field_menu_list_node_8e_or_90(void);
extern int field_menu_list_node_87_or_88(void), field_menu_list_node_8e_or_90(void), field_menu_list_mode_const_10(void), field_menu_list_mode_is_1(void);
extern s32 field_menu_format_model_name(u8 *buffer, s32 value);
extern void field_menu_release_node_boxes_and_modes(void);
extern void field_menu_release_node_boxes(void), field_menu_select_screen_record(int), named_route_unload(int);
extern int field_menu_any_node_box_busy(void), menu_input_fires(void *, int), item_placement_run_selection(void);
extern void menu_record_set_five_flags(void *, int, int, int, int, int);
extern void panel_record_set_target(PanelRecord *record, float, float), panel_record_set_position(void *, float, float), panel_record_reset_to_lower(void *);
extern s32 menu_input_fires(void *manager, s32 slot);
extern void panel_record_set_animation_state(void * record, s32 field_42, s32 field_48);
extern void panel_record_start_two_axis(void * record, int, int, float, float), panel_record_set_animation_state(void *, int, int);
extern SpriteGroup *sprite_file_find_group(void *table, s32 index);

int confirmation_panel_run_phases(void);
s32 item_placement_run_selection(void);

/* --- 0x80179760: run the confirmation panel's phase machine --- */

#define TABLE_WORD(k) ((SkiesTask *)HOST(MENU_WORD(k)))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so word k is a
 * node's guest address, read through HOST() (the pointer-array view read 8-byte words),
 * and the phase word +0x338 and the result words from +0x2F4 are read in place.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Dispatches phases 0, 2, 3, 12, 18, 19 and 24 of table word +0x338: opens the panel
 * (marking and animating the nodes field_menu_list_node_87_or_88 and field_menu_list_node_8e_or_90 name, resetting the root
 * state and entering its mode 6), waits for field_menu_any_node_box_busy or inputs 1/2, maps
 * item_placement_run_selection's result to phases 24 and 12, closes the panel and finishes by setting the
 * result word +0x2F4 + 4 * field_menu_list_mode_const_10() and publishing that mode. Returns 0.
 */

/* Table word k (node k - 4). */
static inline void finish(void) {
    *(int *)(MENU_BYTES + 0x2F4 + field_menu_list_mode_const_10() * 4) = 1;
    field_menu_screen = field_menu_list_mode_const_10();
    field_menu_select_screen_record(field_menu_list_mode_const_10());
    named_route_unload(field_menu_list_mode_is_1());
}
static inline void close_panel(void) {
    u8 *p = ((u8 *)TASK_SLOT0(TABLE_WORD(field_menu_list_node_8e_or_90() + 4))) + 8;
    panel_record_start_two_axis(p, 6, 5, 656.0f, 123.0f);
    panel_record_set_animation_state(p, 15, 0);
}
int confirmation_panel_run_phases(void) {
    u8 *global = MENU_BYTES;
    u8 *p;
    switch (*(u32 *)(global + 0x338)) {
    case 0:
        field_menu_release_node_boxes_and_modes();
        *(int *)((u8 *)TASK_SLOT0(TABLE_WORD(field_menu_list_node_87_or_88() + 4))) = 1;
        *(float *)(((u8 *)TASK_SLOT0(TABLE_WORD(field_menu_list_node_87_or_88() + 4))) + 0x74) = -5290.0f;
        *(int *)((u8 *)TASK_SLOT0(TABLE_WORD(field_menu_list_node_8e_or_90() + 4))) = 1;
        p = ((u8 *)TASK_SLOT0(TABLE_WORD(field_menu_list_node_87_or_88() + 4))) + 8;
        panel_record_set_target(p, -8.0f, 61.0f);
        panel_record_set_position(p, -8.0f, 61.0f);
        p = ((u8 *)TASK_SLOT0(TABLE_WORD(field_menu_list_node_8e_or_90() + 4))) + 8;
        panel_record_reset_to_lower(p);
        panel_record_set_target(p, 656.0f, 123.0f);
        panel_record_set_position(p, 656.0f, 123.0f);
        p = ((u8 *)TASK_SLOT0(TABLE_WORD(field_menu_list_node_8e_or_90() + 4))) + 8;
        panel_record_start_two_axis(p, 6, 4, 16.0f, 123.0f);
        panel_record_set_animation_state(p, 15, 0);
        p = MENU_PAGE_BYTES();
        *(int *)(p + 0xC) = 0;
        *(int *)(p + 0x4C) = 0;
        menu_record_set_five_flags(p, 1, 0, 0, 0, 1);
        *(int *)(p + 0x6C) = 6;
        *(u32 *)(global + 0x338) = 2;
        break;
    case 2:
        if (!field_menu_any_node_box_busy())
            *(u32 *)(global + 0x338) = 3;
        else if (menu_input_fires(menu_pad_index, 2) || menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            *(u32 *)(global + 0x338) = 3;
        }
        break;
    case 3:
        switch (item_placement_run_selection()) {
        case -1:
            *(u32 *)(global + 0x338) = 24;
            break;
        case 0:
            break;
        case 1:
            *(u32 *)(global + 0x338) = 12;
            break;
        }
        break;
    case 12:
        close_panel();
        *(u32 *)(global + 0x338) = 18;
        break;
    case 18:
        if (!field_menu_any_node_box_busy())
            finish();
        else if (menu_input_fires(menu_pad_index, 2) || menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            finish();
        }
        break;
    case 24:
        close_panel();
        *(u32 *)(global + 0x338) = 19;
        break;
    case 19:
        if (!field_menu_any_node_box_busy())
            finish();
        else if (menu_input_fires(menu_pad_index, 2) || menu_input_fires(menu_pad_index, 1)) {
            field_menu_release_node_boxes();
            finish();
        }
        break;
    }
    return 0;
}

/* --- 0x80179BA4: run the item-placement selection --- */

#define NODE(id) ((ItemPlacementRunSelectionNode *)MENU_NODE(id))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so node `id`
 * is the guest address at retail +0x10 + 4 * id, read through HOST() (the decomp's view
 * read 8-byte pointers from +0x10), and the alpha word +0x350 is read in place. The name
 * buffer starts empty, the fallback for field_menu_format_model_name's unwritten modes.
 * Port rule: preserve retail ABI and data assumptions;
 * the field_menu_format_model_name entry of "Retail bugs the port must handle"; Decision 0008 and
 * Decision 0012.
 *
 * In root mode 6 queues markers 0x45/0x46 beside the record of the node field_menu_list_node_8e_or_90
 * names (when field_menu_list_has_two_found allows), searches the next or previous slot (inputs 0x10/0x11;
 * a hit animates the record, saves the search in placement_search and enters mode 3),
 * confirms (input 2, returning 1) or cancels (input 1, returning -1). Mode 3 waits and
 * commits the saved search into the configuration slot (named_route_unload, named_route_start_load); mode 4
 * animates the record back once named_route_load agrees; mode 5 waits and returns to mode 6.
 */

/* Commits the saved search into the current slot and names its item. field_menu_format_model_name
   writes no name for a mode other than 0/1; the name is then empty. */
static inline void item_placement_run_selection_commit(ItemPlacementRunSelectionSlot *slot)
{
    u8 name[0x20];

    name[0] = 0;
    named_route_unload(field_menu_list_mode_is_1());
    slot->row_44 = placement_search.row_00;
    slot->column_04 = placement_search.column_04;
    field_menu_format_model_name(name, placement_search.result_index_10);
    named_route_start_load(name, field_menu_list_mode_is_1());
}

static inline void item_placement_run_selection_search(ItemPlacementRunSelectionSearch *search, ItemPlacementRunSelectionSlot *slot, s32 direction)
{
    search->row_00 = slot->row_44;
    search->column_04 = slot->column_04;
    search->direction_08 = direction;
    search->result_index_10 = -1;
    search->mode_0C = field_menu_list_mode_is_1();
    search->found_14 = 0;
    switch (search->mode_0C) {
    case 0:
        field_menu_list_step_to_found(search);
        break;
    case 1:
        field_menu_grid_cell_count(search);
        break;
    }
}

s32 item_placement_run_selection(void)
{
    ItemPlacementRunSelectionSearch search;
    MenuPageRecord *state;
    ItemPlacementRunSelectionRecord *entry;
    u8 *global;
    ItemPlacementRunSelectionSlot *current;
    ItemPlacementRunSelectionSlot *slot;
    ItemPlacementRunSelectionRecord *record;
    SpriteGroup *sprite;

    state = MENU_PAGE();
    slot = &menu_page_records[field_menu_list_mode_const_10()];
    switch (state->mode) {
    case 6:
        if (field_menu_list_has_two_found() != 0) {
            global = MENU_BYTES;
            entry = &NODE(field_menu_list_node_8e_or_90())->payload_24->record_08;
            sprite = sprite_file_find_group(field_menu_sprites2, 0x45);
            sprite->origin_x_14 = 32.0f + entry->x_24;
            sprite->origin_y_18 = -16.0f + entry->y_28;
            field_sprite_group_queue(sprite, 0, -3850.0f, 1.0f, *(f32 *)(global + 0x350));
            sprite = sprite_file_find_group(field_menu_sprites2, 0x46);
            sprite->origin_x_14 = 568.0f + entry->x_24;
            sprite->origin_y_18 = -16.0f + entry->y_28;
            field_sprite_group_queue(sprite, 0, -3850.0f, 1.0f, *(f32 *)(global + 0x350));
        }
        if (menu_input_fires(menu_pad_index, 0x10) != 0) {
            item_placement_run_selection_search(&search, slot, 1);
        } else if (menu_input_fires(menu_pad_index, 0x11) != 0) {
            item_placement_run_selection_search(&search, slot, -1);
        } else if (menu_input_fires(menu_pad_index, 2) != 0) {
            field_menu_resolve_resource_slot(2);
            return 1;
        } else if (menu_input_fires(menu_pad_index, 1) != 0) {
            return -1;
        } else {
            goto done;
        }
        break;
    case 3:
        if (((s32 (*)(void))field_menu_any_node_box_busy)() == 0) {
            state->mode = 4;
            current = &menu_page_records[field_menu_list_mode_const_10()];
            item_placement_run_selection_commit(current);
        } else if (menu_input_fires(menu_pad_index, 0x11) != 0 || menu_input_fires(menu_pad_index, 0x10) != 0) {
            ((void (*)(void))field_menu_release_node_boxes)();
            current = &menu_page_records[field_menu_list_mode_const_10()];
            item_placement_run_selection_commit(current);
            state->mode = 4;
        }
        goto done;
    case 4:
        if (field_menu_list_mode_is_1() == named_route_load(field_menu_list_mode_is_1())) {
            record = &NODE(field_menu_list_node_8e_or_90())->payload_24->record_08;
            ((void (*)(void *, s32, s32, f32, f32))panel_record_start_two_axis)(record, 6, 4, 16.0f, 123.0f);
            panel_record_set_animation_state(record, 0xF, 0);
            state->mode = 5;
        }
        goto done;
    case 5:
        if (((s32 (*)(void))field_menu_any_node_box_busy)() == 0) {
            state->mode = 6;
        } else if (menu_input_fires(menu_pad_index, 0x11) != 0 || menu_input_fires(menu_pad_index, 0x10) != 0) {
            ((void (*)(void))field_menu_release_node_boxes)();
            state->mode = 6;
        }
        goto done;
    default:
        goto done;
    }
    if (search.found_14 == 1) {
        record = &NODE(field_menu_list_node_8e_or_90())->payload_24->record_08;
        ((void (*)(void *, s32, s32, f32, f32))panel_record_start_two_axis)(record, 6, 4, 656.0f, 123.0f);
        panel_record_set_animation_state(record, 0xF, 1);
        state->mode = 3;
        placement_search.row_00 = search.row_00;
        placement_search.column_04 = search.column_04;
        placement_search.direction_08 = search.direction_08;
        placement_search.result_index_10 = search.result_index_10;
        placement_search.mode_0C = search.mode_0C;
        placement_search.found_14 = search.found_14;
    }
done:
    return 0;
}
