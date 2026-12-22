/*
 * field_menu_nodes: the field menu's queries, screen handlers and the functions that create its nodes.
 */

#include "sprite.h"
#include "menu_payload.h"
#include "task.h"
#include "guest.h"
#include "menu_page.h"
#include "character_record.h"
#include "game_progress.h"
#include "field_menu_sprites2.h"
#include "inventory_query_entry.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef unsigned short u16;

typedef struct FieldMenuApplyQueryRowToStatsRow {
    s16 value_00;
    u8 pad_02[0x12];
} FieldMenuApplyQueryRowToStatsRow;

typedef struct FieldMenuApplyQueryRowToStatsRequest {
    s32 member_00;
    s32 level_04;
    u8 flag_08;
    u8 pad_09[0x0D];
    FieldMenuApplyQueryRowToStatsRow rows_16[5];
    u8 pad_7A[0x0E];
} FieldMenuApplyQueryRowToStatsRequest;

typedef struct {
    unsigned char pad[0x10];
    s8 field_10;
    unsigned char pad_11[3];
} FieldMenuRefreshQueryEntry;

typedef struct {
    s32 field_0;
    s32 field_4;
    u8 field_8;
} FieldMenuBuildCurrentQueryOut;

typedef struct {
    u8 pad_0[0x14];
    s32 field_14;
    u8 pad_18[0x2C];
    s32 field_44;
} FieldMenuBuildCurrentQueryEntry;

typedef struct FieldMenuReleaseNodeBoxesAndModesNode FieldMenuReleaseNodeBoxesAndModesNode;

typedef struct FieldMenuAnyNodeBoxBusyNode FieldMenuAnyNodeBoxBusyNode;

typedef struct {
    s8 field_0;
    s8 field_1;
    unsigned char pad_2[2];
    s32 field_4;
    GuestPtr field_8; /* the item record */
    u32 flags;
    s32 field_10;
    s32 field_14;
    s32 field_18;
    s32 field_1C;
    s32 field_20;
    s32 field_24;
    s32 field_28;
} FieldMenuFillStatRowEntry;

typedef struct {
    int field_0;
    int field_4;
    u8 field_8;
    s8 field_9;
    unsigned char pad_a[0x86];
} InventoryQueryPageCountEntry;

typedef struct {
    int field_0;
    int field_4;
    u32 field_8;
    unsigned char pad_c[8];
} InventoryQueryRowCountEntry;

typedef void (*Func)(void);

typedef struct FieldMenuDrawBackdropColors {
    u8 pad_00[0x14];
    u32 color_14;
    u8 pad_18[0x30];
    u32 color_48;
} FieldMenuDrawBackdropColors;

typedef struct FieldMenuDrawBackdropResource {
    u8 pad_00[0x4];
    GuestPtr colors_04;
    u8 pad_08[0xC];
    f32 x_14;
    f32 y_18;
} FieldMenuDrawBackdropResource;

typedef struct FieldMenuDrawBackdropState {
    u8 pad_00[0x34C];
    f32 fade_34C;
    f32 fade_350;
    f32 fade_354;
    f32 fade_358;
} FieldMenuDrawBackdropState;

typedef struct FieldMenuDrawBackdropParty {
    u8 pad_00[0x2D0];
    s16 value_2D0;
} FieldMenuDrawBackdropParty;

typedef struct FieldMenuCreateNodes5d5eDescriptor {
    s32 field_0;
    s32 field_4;
    u8 field_8;
    u8 pad_9[0x7F];
} FieldMenuCreateNodes5d5eDescriptor;

typedef struct FieldMenuCreateNode82Pair {
    s32 first;
    s32 second;
} FieldMenuCreateNode82Pair;

typedef struct FieldMenuCreateNode82Table {
    FieldMenuCreateNode82Pair entries[11];
    u32 mask_first;
    u32 mask_second;
} FieldMenuCreateNode82Table;

typedef struct MenuNodeDrawSpriteLayersContext {
    u32 words[10];
} MenuNodeDrawSpriteLayersContext;

typedef struct MenuNodeDrawSpriteLayersText {
    u8 pad_00[0x14];
    f32 x_14;
    f32 y_18;
} MenuNodeDrawSpriteLayersText;

typedef struct MenuDrawDigitGlyphMaterial {
    u8 pad_00[0x14];
    u32 color_14;
} MenuDrawDigitGlyphMaterial;

typedef struct MenuDrawDigitGlyphGlyph {
    u8 pad_00[4];
    GuestPtr material_04; /* MenuDrawDigitGlyphMaterial[] */
    u8 pad_08[0xC];
    f32 x_14;
    f32 y_18;
} MenuDrawDigitGlyphGlyph;

_Static_assert(sizeof(FieldMenuApplyQueryRowToStatsRequest) == 0x88, "the request holds six 0x14-byte rows after its header");
_Static_assert(sizeof(FieldMenuFillStatRowEntry) == 0x2C, "a descriptor row is 0x2C retail bytes");
_Static_assert(__builtin_offsetof(FieldMenuDrawBackdropResource, x_14) == 0x14, "a sprite group keeps its retail layout (sprite.h)");
_Static_assert(sizeof(FieldMenuDrawBackdropResource) == 0x1C, "a sprite group is 0x1C bytes (sprite.h)");
_Static_assert(sizeof(FieldMenuCreateNodes5d5eDescriptor) == 0x88, "the descriptor holds six 0x14-byte rows after its header");
_Static_assert(__builtin_offsetof(MenuDrawDigitGlyphGlyph, material_04) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(MenuDrawDigitGlyphGlyph, x_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");

extern s8 ship_cannon_records[];
extern Func field_menu_screen_handlers[];
extern FieldMenuFillStatRowEntry item_stat_rows[];
extern u8 menu_page_records[];
extern FieldMenuDrawBackdropParty party_derived_stats;
extern char script_byte_variables[];
extern s8 menu_page_pulse_direction;
extern s8 field_menu_pulse_direction;
extern void *field_menu_sprites0;
extern void *field_menu_sprites;
extern FieldMenuSprites2 *field_menu_sprites2;
extern void *field_menu_sprites3;
extern u8 *field_menu_root;
extern s32 field_menu_screen;
extern f32 field_menu_pulse;
extern s16 menu_marker_offset;
extern s16 menu_marker_tick;
extern char rumble_sample_packet;
extern s32 rumble_sample_frames;
extern s32 rumble_sample_pad;
extern s32 player_control_locked;

extern void field_sprite_group_queue(const void *source, s32 value, f32 first, f32 second, f32 third);
extern void label_node_callback(void);
extern void label_node_setup_style(void *draw, s32 mode);
extern void party_panel_setup_typed_state(void *state, u8 flag, f32 value, s8 index);
extern void party_panel_node_callback(void);
extern void party_panel_init_member_record(void *state, u8 flag, f32 value);
extern void mode_label_node_init(void *inner, s32 first, s32 variant, f32 value);
extern void mode_label_node_task(void);
extern void party_panel_setup_state_by_variant(void *draw, s8 variant_wide, f32 value);
extern void item_panel_run_type_66_node(void);
extern void item_panel_setup_one_group_state(void *state);
extern void skill_table_copy_pairs(void *state, FieldMenuCreateNode82Pair *source);
extern void item_panel_run_list_node(void);
extern void item_panel_setup_grouped_state(void *state);
extern void menu_output_record_init(void *output, s8 value, s8 index, s8 active, f32 amount);
extern void item_panel_run_node(void);
extern void command_row_setup_three_layer_state(void *state, f32 value);
extern void command_row_setup_two_layer_state(void *state);
extern void command_row_bind_selection_record(void *state, void *object);
extern void command_row_marker_node_task(void);
extern void command_row_setup_marker_state(void *state);
extern void command_row_list_cursor_callback(void);
extern void command_list_setup_one_layer_state(void *state);
extern void command_list_node_callback(void);
extern void command_list_setup_two_entry_state_by_kind(void *kind, void *state, s8 slot, f32 value);
extern void command_list_setup_two_entry_state(void *context, void *state, f32 value, s8 layout_variant);
extern void command_list_setup_two_entry_state_variant(void *context, void *state, f32 value, s8 source_variant, s8 layout_variant);
extern void command_list_setup_one_entry_state(void *unused, void *state, f32 value, s8 slot);
extern void command_list_setup_two_layer_state(void *state, f32 value);
extern void command_list_entry_init(void *descriptor, s32 byte02, s8 byte01, s8 byte00, s8 variant);
extern void help_text_node_callback(void);
extern void help_text_setup_two_layer_state(void *state);
extern void option_row_node_set_index(s32 *record, s8 node_index_wide);
extern void option_row_node_task(void);
extern void option_row_setup_two_layer_state(void *state, s8 variant_wide);
extern void status_panel_node_task(void);
extern void status_panel_setup_state_by_group(void *payload, s8 group, s8 slot, f32 value);
extern void status_panel_setup_state_by_mode(void *owner, int row, s8 column, f32 value);
extern void status_panel_setup_seven_slot_state(void *owner, f32 value);
extern void status_panel_fill_member_record(void *panel, s8 member, s8 flag_a_wide, s8 flag_b_wide, s8 kind_wide);
extern void status_panel_list_cursor_callback(void);
extern void ship_status_setup_one_group_state(void *state);
extern void panel_label_node_set_word2(s32 *record, s32 value);
extern void panel_label_node_set_index(s32 *record, s32 value);
extern void panel_label_node_set_word1(s32 *record, s32 value);
extern void panel_label_node_run(void);
extern void menu_node_install_state_channels(void *object);
extern void status_equipment_node_init(void *, int, int);
extern void status_equipment_panel_run(void);
extern void ship_status_setup_state_by_mode(void *, unsigned int);
extern void ship_status_setup_line_state(void *state);
extern MenuDrawDigitGlyphGlyph *sequence_panel_digit_group(s16 selection);
extern MenuDrawDigitGlyphGlyph *sequence_panel_digit_group_second(s16 selection);
extern void sequence_panel_node_set_words(void *record, s32 first_word, s32 second_word);
extern void sequence_panel_gauge_node_task(void);
extern void sequence_panel_setup_gauge_state(void *state);
extern void sequence_panel_init_header(void *object, s32 value);
extern void sequence_panel_run_node(void);
extern void sequence_panel_setup_state_by_mode(void *state, s32 mode);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_step(PanelRecord *record);
extern int panel_record_is_animating(PanelRecord *record);
extern void draw_context_reapply_full(void);
extern void draw_context_pop(int mode);
extern int draw_context_push(const MenuNodeDrawSpriteLayersContext *context);
extern void draw_context_init_default(MenuNodeDrawSpriteLayersContext *context);
extern void sprite_group_draw_quads_default(void *text, u32 render_flags, u32 mode, int flags, f32 y, f32 x, f32 depth, f32 width);
extern void sprite_group_draw_quads_state2_default(FieldMenuDrawBackdropResource *resource, u32 state_flags, u32 mode, s32 flag, f32 depth, f32 z, f32 scale_x, f32 scale_y);
extern void sprite_group_emit_menu(void *group, u32 state_flags, u32 state_mode, f32 depth, f32 angle, f32 rgb, f32 alpha);
extern void sprite_group_emit_menu_fourth(FieldMenuDrawBackdropResource *resource, void *scale, void *amount, f32 depth, f32 z, f32 scale_x, f32 scale_y);
extern void *sprite_file_find_group(FieldMenuSprites2 *table, u32 index);
extern void rumble_stop_and_clear(s32 channel);
extern void rumble_apply_packet(s32 channel, void *input);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(s32 size);
extern void text_queue_at_position(s32 x, s32 y, const char *text);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(u32 color);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);
extern short inventory_item_value_by_kind(int item_id, int kind);
extern void inventory_query_equipment(FieldMenuApplyQueryRowToStatsRequest *request);
extern void inventory_query_items(FieldMenuBuildCurrentQueryOut *);
extern void inventory_query_arts(FieldMenuBuildCurrentQueryOut *);
extern void inventory_query_special_arts(FieldMenuBuildCurrentQueryOut *);
extern int party_member_has_learned(void *, int);
extern s32 equipment_check_usable(s32 member, s16 id);
extern void *item_data_row(s16 value_wide);
extern s8 item_category(s16 value_wide);
extern SkiesTask *task_set_task(void *parent, void (*callback)(void));
extern s32 play_time_read(void);

void field_menu_draw_selection_marker(void *marker);
int status_column_value_kind6(int index_wide);
int status_column_value_kind4(int index_wide);
int status_column_value_kind3(int index_wide);
int status_column_value_kind2(int index_wide);
int field_menu_classify_ship_item(int item_id);
void field_menu_tint_icon_by_member(int member_wide, unsigned char *icon);
s8 field_menu_count_set_bits(int enabled);
int transition_screen_always_false(void);
int field_menu_ship_target_available(void);
void equipment_page_compare_hook_stub(void);
void field_menu_apply_query_row_to_stats(void);
void field_menu_set_help_text(void *value);
int field_menu_refresh_query(FieldMenuRefreshQueryEntry *entries);
void *field_menu_build_current_query(FieldMenuBuildCurrentQueryOut *out);
void field_menu_release_node_boxes_and_modes(void);
int character_screen_magic_row_state(int recordIndex);
int party_member_knows_any_spell(int recordIndex);
void field_menu_set_status_panel_selection(int value_wide);
void field_menu_set_party_panel_selection(int value_wide);
void field_menu_release_node_boxes(void);
int field_menu_any_node_box_busy(void);
void field_menu_select_screen_record(int index);
void field_menu_clear_page_records(void);
void menu_record_set_five_flags(u32 *flags, int first_wide, int second_wide, int third_wide, int fourth_wide, int fifth_wide);
void selection_screen_commit_stub(void);
void field_menu_fill_stat_row(int slot_wide, s32 item_id, int state_wide);
int inventory_query_page_count(int member_wide, int category_wide, int mode, int page_wide);
int inventory_query_row_count(int member_wide, int category_wide, int mode, int page_wide);
void inventory_query_run(InventoryQueryEntry *entry, int member_wide, int category, int selected, int mode);
void field_menu_active_state(void);
void field_menu_screen_handler0(void);
void field_menu_draw_backdrop(void);
void field_menu_request_close_nodes(void);
void field_menu_build_node_set(void);
void field_menu_create_node_32(void);
void field_menu_create_nodes_95_96(void);
void field_menu_create_nodes_6a_6b(void);
void field_menu_create_nodes_68_69(s32 member);
void field_menu_create_node_5f(void);
void field_menu_create_node_60(void);
void field_menu_build_party_panel_grid(s32 owner);
void field_menu_create_nodes_5d_5e(s32 member);
void field_menu_create_nodes_5a_5c(s32 member);
void field_menu_create_node_61_67(int kind_wide);
void field_menu_create_nodes_41_47(s32 member);
void field_menu_create_nodes_48_4e(s32 member);
void field_menu_create_nodes_3a_40(s32 member);
void field_menu_create_nodes_33_39(s32 member);
void field_menu_create_nodes_91_94(void);
void field_menu_create_nodes_89_8c_97_9a(void);
void field_menu_create_nodes_87_88_8d_90(void);
void field_menu_create_nodes_83_86(void);
void field_menu_create_node_82(void);
void field_menu_create_nodes_9b_9c(void);
void field_menu_create_counter_nodes(void);
void field_menu_create_nodes_1a_1d(void);
void field_menu_create_nodes_1f_22(void);
void field_menu_create_member_status_panels(void);
void field_menu_create_nodes_4f_55(s32 member);
void field_menu_create_nodes_78_79(void);
void field_menu_create_nodes_7a_81(void);
void field_menu_create_nodes_6c_77(void);
void field_menu_create_node_4(void);
void field_menu_create_member_nodes(void);
void field_menu_fill_party_descriptor(void);
void panel_record_set_brightness(PanelRecord *record, float scale);
void panel_record_set_dimming(PanelRecord *record, int enabled_wide);
void panel_record_set_position(PanelRecord *record, float x, float y);
void panel_record_set_target(PanelRecord *record, float x, float y);
void menu_node_draw_sprite_layers(MenuPayload *menu);
void node_panel_record_step(PanelRecord *record);
void menu_node_free_record(MenuPayload *state);
u32 menu_draw_state_set_layer_entry(MenuDraw* state, int index_wide, u32 value, int first_wide, int second_wide, int mode_wide);
void menu_draw_state_allocate_layers(MenuDraw* state, int first_wide, int second_wide, int third_wide);
u32 menu_mask_next_enabled(u32 mask, int direction, int current, int unused, int limit);
void menu_draw_eight_digit_number(s32 value, u32 color, int style_wide, f32 x, f32 y, f32 z);
void menu_draw_digit_glyph(MenuDrawDigitGlyphGlyph *glyph, s32 digit, int column_wide, u32 color, int style_wide, f32 x, f32 y, f32 depth);

/* --- 0x80194F88: draw the animated selection marker --- */

/*
 * field_menu_draw_selection_marker: draw the animated selection marker.
 *
 * Game: the three-part marker the status panels draw beside the selected row: sprite groups 0x5E
 *   and 0x60 fixed, and 0x5F sliding down over 13 steps of a 60-frame cycle.
 * In: marker (a record with its position at +0x2C/+0x30). Reads the sprite file field_menu_sprites2.
 * Out: none.
 * Side effects: advances the shared counters menu_marker_tick and menu_marker_offset and queues the three
 *   sprite groups (field_sprite_group_queue).
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void field_menu_draw_selection_marker(void *marker)
{
    void *effect;
    u8 *object;

    object = (u8 *)marker;

    effect = sprite_file_find_group(field_menu_sprites2, 0x5E);
    *(f32 *)((u8 *)effect + 0x14) =
        83.0f + *(f32 *)(object + 0x2C);
    *(f32 *)((u8 *)effect + 0x18) =
        *(f32 *)(object + 0x30) - 11.0f;
    field_sprite_group_queue(effect, 0, -4000.0f, 1.0f, 1.0f);

    menu_marker_tick++;
    if (menu_marker_tick >= 0x3C) {
        menu_marker_tick = 0;
    }

    menu_marker_offset = menu_marker_tick / 4;
    if (menu_marker_offset <= 0xC) {
        f32 y;

        effect = sprite_file_find_group(field_menu_sprites2, 0x5F);
        *(f32 *)((u8 *)effect + 0x14) =
            83.0f + *(f32 *)(object + 0x2C);
        y = *(f32 *)(object + 0x30) - 11.0f;
        *(f32 *)((u8 *)effect + 0x18) = y + menu_marker_offset;
        field_sprite_group_queue(effect, 0, -3990.0f, 1.0f, 1.0f);
    }

    effect = sprite_file_find_group(field_menu_sprites2, 0x60);
    *(f32 *)((u8 *)effect + 0x14) =
        83.0f + *(f32 *)(object + 0x2C);
    *(f32 *)((u8 *)effect + 0x18) =
        *(f32 *)(object + 0x30) - 11.0f;
    field_sprite_group_queue(effect, 0, -3980.0f, 1.0f, 1.0f);
}

/* --- 0x801950D0: status column value: equipment value kind 6 --- */

/* Status column value for id: attribute key 6 via inventory_item_value_by_kind, 0 for id -1. */
/*
 * status_column_value_kind6: status column value: equipment value kind 6.
 *
 * Game: one number of the status screen's equipment row: the value of kind 6 that
 *   inventory_item_value_by_kind gives for a piece.
 * In: index (the item id).
 * Out: the value, or 0 for id -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int status_column_value_kind6(int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index == -1) {
        return 0;
    }

    return (short)inventory_item_value_by_kind(index, 6);
}

/* --- 0x8019510C: status column value: equipment value kind 4 --- */

/* Status column value for id: attribute key 4 via inventory_item_value_by_kind, 0 for id -1. */
/*
 * status_column_value_kind4: status column value: equipment value kind 4.
 *
 * Game: one number of the status screen's equipment row: the value of kind 4 that
 *   inventory_item_value_by_kind gives for a piece.
 * In: index (the item id).
 * Out: the value, or 0 for id -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int status_column_value_kind4(int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index == -1) {
        return 0;
    }

    return (short)inventory_item_value_by_kind(index, 4);
}

/* --- 0x80195148: status column value: equipment value kind 3 --- */

/* Status column value for id: attribute key 3 via inventory_item_value_by_kind, 0 for id -1. */
/*
 * status_column_value_kind3: status column value: equipment value kind 3.
 *
 * Game: one number of the status screen's equipment row: the value of kind 3 that
 *   inventory_item_value_by_kind gives for a piece.
 * In: index (the item id).
 * Out: the value, or 0 for id -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int status_column_value_kind3(int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index == -1) {
        return 0;
    }

    return (short)inventory_item_value_by_kind(index, 3);
}

/* --- 0x80195184: status column value: equipment value kind 2 --- */

/* Status column value for id: attribute key 2 via inventory_item_value_by_kind, 0 for id -1. */
/*
 * status_column_value_kind2: status column value: equipment value kind 2.
 *
 * Game: one number of the status screen's equipment row: the value of kind 2 that
 *   inventory_item_value_by_kind gives for a piece.
 * In: index (the item id).
 * Out: the value, or 0 for id -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int status_column_value_kind2(int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index == -1) {
        return 0;
    }

    return (short)inventory_item_value_by_kind(index, 2);
}

/* --- 0x801951C0: classifies a ship item id --- */

/*
 * Classifies a ship item id: ship weapons 0x190..0x1B7 return their weapon type
 * (0 main cannon, 1 secondary cannon, 2 torpedo, 3 special); ids 0x1B8..0x1DF
 * return -1; anything else -2.
 */
int field_menu_classify_ship_item(int item_id) {
    if (item_id >= 0x190 && item_id <= 0x1B7) {
        /* Byte +0x12 of 0x24-byte record (item_id - 0x190): 0x190 * 0x24 - 0x12 = 0x382E. */
        return ship_cannon_records[(item_id * 0x24) - 0x382E];
    }

    if (item_id >= 0x1B8 && item_id <= 0x1DF) {
        return -1;
    }

    return -2;
}

/* --- 0x8019520C: tint an icon by a member's colour --- */

#define ENTRY(group) ((SpriteEntry *)HOST(((SpriteGroup *)(void *)(group))->entries_04))

/*
 * Departure from the decomp: the icon is
 * a sprite group, which keeps its retail layout (sprite.h), so its entry list at +0x04
 * is a guest address read through HOST() and the tint is entry 0's colour (+0x14); the
 * decomp read +0x04 as an 8-byte host pointer. Callers pass the group's host pointer
 * (sprite_file_find_group's result, or HOST() of a stored group word).
 * Port rule: preserve retail ABI and data assumptions and
 * "Recovered 2026-09-27 (batch 11)" (field_menu_tint_icon_by_member: the member index is unchecked, kept);
 * Decision 0008.
 *
 * Tints icon icon (colour word at icon->+4->+0x14) by party member member's
 * colour byte (+0xF): green, red, purple, blue, yellow, silver (0xAARRGGBB).
 * Other values leave the tint unchanged.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void field_menu_tint_icon_by_member(int member_wide, unsigned char *icon) {
    s8 member = (s8)member_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 state = *(s8 *)(((unsigned char *)&game_progress) + (member * 0x5C) + 0xF);

    switch (state) {
    case 0:
        ENTRY(icon)->color_14 = 0xFF20FF0A;
        return;
    case 1:
        ENTRY(icon)->color_14 = 0xFFFF4020;
        return;
    case 2:
        ENTRY(icon)->color_14 = 0xFFC800FF;
        return;
    case 3:
        ENTRY(icon)->color_14 = 0xFF0096FF;
        return;
    case 4:
        ENTRY(icon)->color_14 = 0xFFFFC800;
        return;
    case 5:
        ENTRY(icon)->color_14 = 0xFFDCDCDC;
        return;
    }
}

/* --- 0x801952D0: returns the number of set bits in enabled (popcount over bits 0..31) --- */

/* Returns the number of set bits in enabled (popcount over bits 0..31). */
s8 field_menu_count_set_bits(int enabled) {
    s8 count = 0;
    int i;

    for (i = 0; i < 32; i++) {
        if (enabled & (1 << i)) {
            count++;
        }
    }

    return count;
}

/* --- 0x801953B0: a transition check that never passes --- */

/* Constant-false predicate; caller transition_screen_init_state therefore always picks state 1. */
/*
 * transition_screen_always_false: a transition check that never passes.
 *
 * Game: a condition the transition screen tests when it starts; always false in this build, so it
 *   always takes state 1.
 * In: none.
 * Out: 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int transition_screen_always_false(void) {
    return 0;
}

/* --- 0x801953B8: whether the ship can be a target in the menu --- */

/*
 * Availability predicate: false when the ship slot byte is 0..4 or 12,
 * otherwise true exactly when party slot 0 holds member 0.
 */
/*
 * field_menu_ship_target_available: whether the ship can be a target in the menu.
 *
 * Game: the item-use and party status screens add the ship as a target only when this holds: the
 *   byte script_byte_variables +6 is not 0 to 4 or 12, and Vyse (member 0) leads the party.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run; that the byte is the current ship is the reading of the screens that call
 *   it, not seen in a run
 */
int field_menu_ship_target_available(void) {
    int state = *(signed char *)(script_byte_variables + 6);

    switch (state) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 12:
        return 0;
    }

    return !*(signed char *)(((char *)&game_progress) + 0x328);
}

/* --- 0x8019540C: an empty hook of the equipment compare page --- */

/* Empty notification hook called by equipment_page_compare_input before field_menu_resolve_resource_slot(0). */
/*
 * equipment_page_compare_hook_stub: an empty hook of the equipment compare page.
 *
 * Game: called twice by the equipment compare page before it changes screen; does nothing in this
 *   build.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void equipment_page_compare_hook_stub(void) {
}

/* --- 0x80195410: apply the selected type-3 query row to the stat rows --- */

/*
 * Departure from the decomp: the request is sized for the six 0x14-byte rows inventory_query_equipment clears and
 * fills (0x88 bytes); the decomp's 0x84-byte request, which declares five rows, let the
 * builder write 4 bytes past it, into retail's frame padding but past the host local.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0012.
 *
 * Fills the request with the current member ((s8)game_progress[0x328 + slot]), the level
 * (config +0x3C4 + 1) and the flag byte (the record's +0x44), runs inventory_query_equipment and passes
 * the row of the record's rank (+0x04) to field_menu_fill_stat_row in slots 3 and 4.
 */

void field_menu_apply_query_row_to_stats(void)
{
    s32 flag;
    FieldMenuApplyQueryRowToStatsRequest request;
    u8 *global = menu_page_records;
    MenuPageRecord *state = MENU_PAGE();
    s8 rank;
    s32 index;
    s32 value;
    s32 level;

    index = *(s32 *)(global + 0x7C);
    value = ((s8 *)&game_progress)[index + 0x328];
    level = *(s32 *)(global + 0x3C4) + 1;
    flag = state->lists[4].selected;
    rank = state->lists[0].selected;
    request.member_00 = value;
    request.level_04 = level;
    request.flag_08 = flag;
    inventory_query_equipment(&request);
    ((void (*)(s8, s32, s8))field_menu_fill_stat_row)(3, request.rows_16[rank].value_00, *(s32 *)(global + 0x3C4) + 1);
    ((void (*)(s8, s32, s8))field_menu_fill_stat_row)(4, request.rows_16[rank].value_00, *(s32 *)(global + 0x3C4) + 1);
}

/* --- 0x801954D0: set the help text of the description window --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * the node word +0x190 (node 0x60, field_menu_create_node_60) is a guest address (MENU_AT). The node
 * is a SkiesTask (task.h) whose payload is slot 0 at host +0x28, not the decomp's raw
 * +0x24. The payload keeps its retail 0xC0-byte layout, so the kind's record at +0xBC
 * (field_menu_create_node_60's 0x08-byte block, read by help_text_node_callback) is a guest address read through
 * HOST(), and its word +0x04, the text, holds the text's guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Stores `value` in word 1 of the node's record; callers pass 0 to clear it, or a
 * description string (a host pointer to retail data or the heap).
 */

void field_menu_set_help_text(void *value) {
    unsigned char *node = MENU_AT(0x190);
    MenuPayload *child = MENU_PAYLOAD(node);
    GuestPtr *slot = HOST(child->kind_data);

    slot[1] = GUEST(value);
}

/* --- 0x801954EC: refresh the query and read the selected entry's byte --- */

/*
 * Departure from the decomp: the menu root field_menu_root is a task (task.h), so its slot 0, the holder of the
 * current member record, is read at host +0x28 instead of raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)" (field_menu_refresh_query: the selected index is unchecked, kept);
 * Decision 0009 (task header) and Decision 0012.
 *
 * Rebuilds the query record (field_menu_build_current_query) and returns the signed status byte +0x10 of the
 * currently selected 0x14-byte entry, the selected index being word 1 of the current
 * record, read after the rebuild.
 */

/*
 * Rebuilds the query record (field_menu_build_current_query) and returns the signed status byte
 * +0x10 of the currently selected 0x14-byte entry.
 */
int field_menu_refresh_query(FieldMenuRefreshQueryEntry *entries) {
    MenuPageRecord **holder = (MenuPageRecord **)(*(SkiesTask * *)&field_menu_root)->slots[0];
    MenuPageRecord *page = *holder;

    field_menu_build_current_query(entries);

    /* The selected entry is read after the query rebuild. */
    return entries[page->lists[0].selected].field_10;
}

/* --- 0x80195540: build the query for the field menu's current list --- */

/*
 * field_menu_build_current_query: build the query for the field menu's current list.
 *
 * Game: fills a query for the list the menu is showing: by the mode word menu_page_records +0x16C,
 *   items (0), magic (1), S-moves (2) or equipment (3), for the selected party member.
 * In: out (the query). Reads the selected party slot (menu_page_records +0x7C) and the screen record of
 *   the mode (0x78 bytes each).
 * Out: the screen record.
 * Side effects: runs inventory_query_items, inventory_query_arts, inventory_query_special_arts or
 *   inventory_query_equipment.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void *field_menu_build_current_query(FieldMenuBuildCurrentQueryOut *out) {
    s32 index;
    s32 mode;
    s32 table_index;
    s8 call_index;
    FieldMenuBuildCurrentQueryEntry *entry;
    s32 value;

    index = *(s32 *)(menu_page_records + 0x7C);
    mode = *(s32 *)(menu_page_records + 0x16C);
    value = ((s8 *)&game_progress)[index + 0x328];

    switch (mode) {
    case 0:
        table_index = 7;
        call_index = 0;
        break;
    case 1:
        table_index = 5;
        call_index = 1;
        break;
    case 2:
        table_index = 10;
        call_index = 2;
        break;
    case 3:
        table_index = 8;
        call_index = 3;
        break;
    }

    entry = (FieldMenuBuildCurrentQueryEntry *)(menu_page_records + table_index * 0x78);
    {
        s32 field_14 = entry->field_14;
        s32 field_44 = entry->field_44;

        out->field_0 = value;
        out->field_4 = field_14;
        out->field_8 = field_44;
    }

    switch (call_index) {
    case 1:
        inventory_query_arts(out);
        break;
    case 0:
        inventory_query_items(out);
        break;
    case 3:
        inventory_query_equipment(out);
        break;
    case 2:
        inventory_query_special_arts(out);
        break;
    case 4:
        inventory_query_equipment(out);
        break;
    }

    return entry;
}

/* --- 0x80195658: release every field-menu node's box and clear its mode --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * nodes are its 32-bit words 4 .. 0xA0 (guest addresses of tasks), read through HOST(); a
 * node's payload is its task's slot 0 at host +0x28 (task.h), not raw +0x24; and the
 * payload keeps its retail layout, so clearing its mode word +0x00 is a 32-bit store (the
 * decomp's 8-byte `void *` store also cleared the node id at +0x04).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * First releases the box record (payload +0x08, panel_record_finish_animation) of each of the 157 registered
 * nodes, then sets each registered node's payload mode word to 0.
 */

static inline u8 *NodePayload(FieldMenuReleaseNodeBoxesAndModesNode *node)
{
    return MENU_PAYLOAD_BYTES(node);
}

static inline void ReleaseResources(void)
{
    int i;

    for (i = 0; i < 0x9D; i++) {
        FieldMenuReleaseNodeBoxesAndModesNode *node = (FieldMenuReleaseNodeBoxesAndModesNode *)HOST(MENU_WORD(i + 4));

        if (node != 0) {
            panel_record_finish_animation(NodePayload(node) + 8);
        }
    }
}

void field_menu_release_node_boxes_and_modes(void)
{
    int i;

    ReleaseResources();

    for (i = 0; i < 0x9D; i++) {
        FieldMenuReleaseNodeBoxesAndModesNode *node = (FieldMenuReleaseNodeBoxesAndModesNode *)HOST(MENU_WORD(i + 4));

        if (node != 0) {
            *(int *)NodePayload(node) = 0;
        }
    }
}

/* --- 0x801956EC: the character screen's magic row state --- */

static inline int RecordHasSelector(int recordIndex)
{
    int selector;
    u8 *record = ((unsigned char *)&game_progress) + recordIndex * 0x5C;

    for (selector = 0; selector < 36; selector++) {
        if (party_member_has_learned(record, (s8)selector) != 0) {
            return 1;
        }
    }
    return 0;
}

/*
 * character_screen_magic_row_state: the character screen's magic row state.
 *
 * Game: the state the character screen gives its magic row: 15 when the member knows at least one
 *   spell, 13 when none.
 * In: recordIndex (the member).
 * Out: 15 or 13.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int character_screen_magic_row_state(int recordIndex)
{
    if (RecordHasSelector(recordIndex) == 1) {
        return 15;
    }
    return 13;
}

/* --- 0x8019576C: whether a member knows any spell --- */

/*
 * party_member_knows_any_spell: whether a member knows any spell.
 *
 * Game: whether the magic entry is offered for a member: any of the 36 spell bits of the learned
 *   bitset.
 * In: recordIndex (the member).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int party_member_knows_any_spell(int recordIndex) {
    int selector;
    u8 *record = ((unsigned char *)&game_progress) + recordIndex * 0x5c;

    for (selector = 0; selector < 0x24; selector++) {
        if (party_member_has_learned(record, (s8)selector) != 0) {
            return 1;
        }
    }
    return 0;
}

/* --- 0x801957D8: set the selection byte of the two status panels --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * nodes at retail +0x1B0 and +0x1B4 (nodes 0x68 and 0x69) are guest addresses of tasks,
 * read through HOST(); a node's payload is its task's slot 0 at host +0x28 (task.h), not
 * raw +0x24; and the payload keeps its retail 0xC0 bytes, so the kind's record at +0xBC is
 * a guest address, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Writes value to byte +3 of the panel records of nodes 0x68 and 0x69.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * Writes value to byte +3 of the view blocks of nodes 0x68 and 0x69
 * (menu_screen_table + 0x1B0 / + 0x1B4 -> slot 0 -> +0xBC).
 */
void field_menu_set_status_panel_selection(int value_wide) {
    unsigned char value = (unsigned char)value_wide; /* skies: narrowed on entry, as on PowerPC */
    void* first = MENU_AT(0x1B0);
    MenuPayload *middle = MENU_PAYLOAD(first);
    unsigned char* target = (unsigned char *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0x1B4);
    middle = MENU_PAYLOAD(first);
    target = (unsigned char *)HOST(middle->kind_data);
    target[3] = value;
}

/* --- 0x80195804: set the selection byte of the fifteen party panels --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * nodes at retail +0x9C .. +0xD4 (nodes 0x23 .. 0x31) are guest addresses of tasks, read
 * through HOST(); a node's payload is its task's slot 0 at host +0x28 (task.h), not raw
 * +0x24; and the payload keeps its retail 0xC0 bytes, so the kind's record at +0xBC is a
 * guest address, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle" (character_screen_controller passes an int for the u8 value); Decision
 * 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Writes value to byte +3 of the panel records of nodes 0x23 .. 0x31, in order.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void field_menu_set_party_panel_selection(int value_wide)
{
    u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    void *first = MENU_AT(0x9C);
    MenuPayload *middle = MENU_PAYLOAD(first);
    u8 *target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xA0);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xA4);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xA8);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xAC);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xB0);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xB4);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xB8);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xBC);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xC0);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xC4);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xC8);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xCC);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xD0);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;

    first = MENU_AT(0xD4);
    middle = MENU_PAYLOAD(first);
    target = (u8 *)HOST(middle->kind_data);
    target[3] = value;
}

/* --- 0x80195900: release every field-menu node's box record --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the nodes at retail
 * +0x10 + 4 * id are guest addresses of tasks, read through HOST(); a node's payload is its
 * task's slot 0 at host +0x28 (task.h), not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Releases the box record (payload +0x08, panel_record_finish_animation) of each of the 157 registered nodes.
 */

void field_menu_release_node_boxes(void) {
    int i;

    for (i = 0; i < 0x9d; i++) {
        unsigned char *node =
            (unsigned char *)HOST(*(GuestPtr *)(MENU_BYTES + 0x10 + i * 4));

        if (node != 0) {
            MenuPayload *payload = MENU_PAYLOAD(node);
            panel_record_finish_animation(&payload->panel);
        }
    }
}

/* --- 0x80195960: report whether any field-menu node's box is busy --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * nodes are its 32-bit words 4 .. 0xA0 (guest addresses of tasks), read through HOST(); a
 * node's payload is its task's slot 0 at host +0x28 (task.h), not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Returns 1 as soon as panel_record_is_animating reports 1 for the box record (payload +0x08) of one of
 * the 157 registered nodes, else 0.
 */

static inline void *FieldMenuAnyNodeBoxBusyNodePayload(FieldMenuAnyNodeBoxBusyNode *node)
{
    return MENU_PAYLOAD_BYTES(node);
}

int field_menu_any_node_box_busy(void)
{
    int index;

    for (index = 0; index < 157; index++) {
        FieldMenuAnyNodeBoxBusyNode *node = (FieldMenuAnyNodeBoxBusyNode *)HOST(MENU_WORD(index + 4));

        if (node != 0 &&
            panel_record_is_animating((u8 *)FieldMenuAnyNodeBoxBusyNodePayload(node) + 8) == 1) {
            return 1;
        }
    }
    return 0;
}

/* --- 0x801959D4: make a screen record the field menu's current one --- */

/*
 * field_menu_select_screen_record: make a screen record the field menu's current one.
 *
 * Game: each screen of the field menu has a 0x78-byte record in menu_page_records; the screen task
 *   reads the current one through its first slot.
 * In: index (the screen).
 * Out: none.
 * Side effects: stores the record's address in the screen task's slot (field_menu_root +0x24).
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void field_menu_select_screen_record(int index) {
    MENU_PAGE() = &((MenuPageRecord *)menu_page_records)[index];
}

/* --- 0x801959F4: clears words 0..20 of each of the 22 0x78-byte menu page records in menu_page_records (0xA50 bytes total) --- */

/*
 * Clears words 0..20 of each of the 22 0x78-byte menu page records in
 * menu_page_records (0xA50 bytes total); words 21..29 are preserved.
 */
void field_menu_clear_page_records(void) {
    u32 *entry = ((u32 *)&menu_page_records);
    int i;

    for (i = 0; i < 0x16; i++) {
        /* Word order below is the retail store schedule; it has no semantic effect. */
        entry[0] = 0;
        entry[1] = 0;
        entry[2] = 0;
        entry[3] = 0;
        entry[4] = 0;
        entry[5] = 0;
        entry[6] = 0;
        entry[7] = 0;
        entry[8] = 0;
        entry[13] = 0;
        entry[14] = 0;
        entry[15] = 0;
        entry[16] = 0;
        entry[9] = 0;
        entry[10] = 0;
        entry[11] = 0;
        entry[12] = 0;
        entry[17] = 0;
        entry[18] = 0;
        entry[19] = 0;
        entry[20] = 0;
        entry += 0x1E;
    }
}

/* --- 0x80195A68: set a menu record's five option bits --- */

/* Sets bits 0x1/0x2/0x4/0x8/0x10 of *flags when the matching flag argument
 * is exactly 1 and clears them otherwise; higher bits are preserved.
 */
/*
 * menu_record_set_five_flags: set a menu record's five option bits.
 *
 * Game: the default flag state a screen gives a record: bits 1, 2, 4, 8 and 0x10 from five yes/no
 *   arguments.
 * In: flags (the flag word), five bytes (1 sets the bit, anything else clears it).
 * Out: none.
 * Side effects: writes the five bits; the others are kept.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void menu_record_set_five_flags(u32 *flags, int first_wide, int second_wide, int third_wide, int fourth_wide, int fifth_wide) { s8 first = (s8)first_wide; s8 second = (s8)second_wide; s8 third = (s8)third_wide; s8 fourth = (s8)fourth_wide; s8 fifth = (s8)fifth_wide; /* skies: narrowed on entry, as on PowerPC */
    if (first == 1) {
        flags[0] |= 0x1;
    } else {
        flags[0] &= ~0x1;
    }
    if (second == 1) {
        flags[0] |= 0x2;
    } else {
        flags[0] &= ~0x2;
    }
    if (third == 1) {
        flags[0] |= 0x4;
    } else {
        flags[0] &= ~0x4;
    }
    if (fourth == 1) {
        flags[0] |= 0x8;
    } else {
        flags[0] &= ~0x8;
    }
    if (fifth == 1) {
        flags[0] |= 0x10;
    } else {
        flags[0] &= ~0x10;
    }
}

/* --- 0x80195B34: an empty hook of the selection screen --- */

/* Empty stub. Its caller selection_screen_commit_row uses the untouched r3 as a u8
 * result, so retail effectively returns the caller's argument.
 */
/*
 * selection_screen_commit_stub: an empty hook of the selection screen.
 *
 * Game: called by the selection screen when a row is committed; the caller stores whatever is left
 *   in the first argument register, so in effect it returns its argument.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void selection_screen_commit_stub(void) {
}

/* --- 0x80195B38: fill a stat-row descriptor of item_stat_rows --- */

/*
 * Departure from the decomp: the rows (6 x 0x2C bytes of .bss) keep their retail layout, so the item word +0x08 holds
 * the guest address of item_data_row's item record (retail data); the decomp declared
 * item_data_row as returning s32, which cut the host pointer. src/game/menus/fn_80186F58.c reads
 * the word through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Fills row `slot`: the slot byte, the item's category (item_category), the item id, its
 * record, the bit mask of the six members who can use it (equipment_check_usable) and seven stat
 * values (inventory_item_value_by_kind).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void field_menu_fill_stat_row(int slot_wide, s32 item_id, int state_wide) {
    s8 slot = (s8)slot_wide; s8 state = (s8)state_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 *flags;
    FieldMenuFillStatRowEntry *entry = &item_stat_rows[slot];
    s32 i;
    s32 bit = 1;

    entry->field_0 = state;
    item_stat_rows[slot].field_1 = item_category((s16)item_id);
    item_stat_rows[slot].field_4 = item_id;
    item_stat_rows[slot].field_8 = GUEST(item_data_row((s16)item_id));
    item_stat_rows[slot].flags = 0;
    flags = &entry->flags;

    for (i = 0; i < 6; i++) {
        if (equipment_check_usable(i, (s16)item_id) != 0) {
            *flags |= bit << i;
        }
    }

    item_stat_rows[slot].field_10 = (s16)((s16 (*)(s16, s32))inventory_item_value_by_kind)((s16)item_id, 0x10);
    item_stat_rows[slot].field_14 = (s16)((s16 (*)(s16, s32))inventory_item_value_by_kind)((s16)item_id, 0x11);
    item_stat_rows[slot].field_18 = (s16)((s16 (*)(s16, s32))inventory_item_value_by_kind)((s16)item_id, 0x01);
    item_stat_rows[slot].field_1C = (s16)((s16 (*)(s16, s32))inventory_item_value_by_kind)((s16)item_id, 0x12);
    item_stat_rows[slot].field_20 = (s16)((s16 (*)(s16, s32))inventory_item_value_by_kind)((s16)item_id, 0x13);
    item_stat_rows[slot].field_24 = (s16)((s16 (*)(s16, s32))inventory_item_value_by_kind)((s16)item_id, 0x14);
    item_stat_rows[slot].field_28 = (s16)((s16 (*)(s16, s32))inventory_item_value_by_kind)((s16)item_id, 0x04);
}

/* --- 0x80195CD0: the page count of a menu list query --- */

/* Runs a menu list query (member, category, builder mode, page) and returns
 * its page count (query byte +0x09); returns 1 when the category is -1.
 */
/*
 * inventory_query_page_count: the page count of a menu list query.
 *
 * Game: how many pages a list has, for the page arrows.
 * In: member, category, mode (0 items, 1 magic, 2 S-moves, 3 or 4 equipment), page.
 * Out: the query's page count; 1 when the list is empty.
 * Side effects: runs the query on the stack.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int inventory_query_page_count(int member_wide, int category_wide, int mode, int page_wide) { s8 member = (s8)member_wide; s8 category = (s8)category_wide; u8 page = (u8)page_wide; /* skies: narrowed on entry, as on PowerPC */
    InventoryQueryPageCountEntry entry;
    int ret = 1;

    entry.field_0 = member;
    entry.field_4 = category;
    /* +0x08: requested page */
    entry.field_8 = page;
    mode = (s8)mode;

    if (mode == 2) {
        goto mode_2;
    }
    if (mode >= 2) {
        goto mode_ge_2;
    }
    if (mode == 0) {
        goto mode_0;
    }
    if (mode >= 0) {
        goto mode_1;
    }
    goto done;

mode_ge_2:
    if (mode == 4) {
        goto mode_4;
    }
    if (mode >= 4) {
        goto done;
    }
    goto mode_3;

mode_1:
    inventory_query_arts(&entry);
    goto done;
mode_0:
    inventory_query_items(&entry);
    goto done;
mode_3:
    inventory_query_equipment(&entry);
    goto done;
mode_2:
    inventory_query_special_arts(&entry);
    goto done;
mode_4:
    inventory_query_equipment(&entry);
done:
    /* the builders set category -1 when there is nothing to list */
    if (entry.field_4 != -1) {
        /* page count written by inventory_query_item_rows/inventory_query_equipment_rows; not set by modes 1/2 */
        ret = entry.field_9;
    }
    return ret;
}

/* --- 0x80195D8C: the row count of a menu list query page --- */

/* Runs the same menu list query as inventory_query_page_count and returns how many of
 * the six result rows on the page are filled (0 when the category is -1).
 */
/*
 * inventory_query_row_count: the row count of a menu list query page.
 *
 * Game: how many of the six rows of a list page are filled, for the cursor.
 * In: member, category, mode, page.
 * Out: 0 to 6.
 * Side effects: runs the query on the stack.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int inventory_query_row_count(int member_wide, int category_wide, int mode, int page_wide) { s8 member = (s8)member_wide; s8 category = (s8)category_wide; u8 page = (u8)page_wide; /* skies: narrowed on entry, as on PowerPC */
    /* entries[0] is the query header; entries[1..6] overlay the six
       0x14-byte result rows at +0x10 (field_8 = row +0x0C entry word) */
    InventoryQueryRowCountEntry entries[7];
    int ret = 0;

    entries[0].field_0 = member;
    entries[0].field_4 = category;
    *(u8 *)&entries[0].field_8 = page;
    mode = (s8)mode;

    if (mode == 2) {
        goto mode_2;
    }
    if (mode >= 2) {
        goto mode_ge_2;
    }
    if (mode == 0) {
        goto mode_0;
    }
    if (mode >= 0) {
        goto mode_1;
    }
    goto done;

mode_ge_2:
    if (mode == 4) {
        goto mode_4;
    }
    if (mode >= 4) {
        goto done;
    }
    goto mode_3;

mode_1:
    inventory_query_arts(entries);
    goto done;
mode_0:
    inventory_query_items(entries);
    goto done;
mode_3:
    inventory_query_equipment(entries);
    goto done;
mode_2:
    inventory_query_special_arts(entries);
    goto done;
mode_4:
    inventory_query_equipment(entries);
done:
    if (entries[0].field_4 != -1) {
        ret = 0;
        if (entries[1].field_8 != 0) {
            ret = 1;
            if (entries[2].field_8 != 0) {
                ret = 2;
                if (entries[3].field_8 != 0) {
                    ret = 3;
                    if (entries[4].field_8 != 0) {
                        ret = 4;
                        if (entries[5].field_8 != 0) {
                            ret = 5;
                            if (entries[6].field_8 != 0) {
                                ret = 6;
                            }
                        }
                    }
                }
            }
        }
    }
    return ret;
}

/* --- 0x80195EA4: run a menu list query --- */

/*
 * inventory_query_run: run a menu list query.
 *
 * Game: fills a query record and runs the builder for its mode: 0 items, 1 magic, 2 S-moves, 3 or
 *   4 equipment.
 * In: entry (the query), member, category, page, mode.
 * Out: none.
 * Side effects: writes the query.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void inventory_query_run(InventoryQueryEntry *entry, int member_wide, int category, int selected, int mode) { s8 member = (s8)member_wide; /* skies: narrowed on entry, as on PowerPC */
    entry->field_00 = member;
    entry->result = category;
    entry->field_08 = (u8)selected;
    mode = (s8)mode;

    if (mode == 2) {
        goto mode_2;
    }
    if (mode >= 2) {
        goto mode_ge_2;
    }
    if (mode == 0) {
        goto mode_0;
    }
    if (mode >= 0) {
        goto mode_1;
    }
    goto done;

mode_ge_2:
    if (mode == 4) {
        goto mode_4;
    }
    if (mode >= 4) {
        goto done;
    }
    goto mode_3;

mode_1:
    inventory_query_arts(entry);
    goto done;
mode_0:
    inventory_query_items(entry);
    goto done;
mode_3:
    inventory_query_equipment(entry);
    goto done;
mode_2:
    inventory_query_special_arts(entry);
    goto done;
mode_4:
    inventory_query_equipment(entry);
done:;
}

/* --- 0x80195F24: field-menu active state (field_menu_screen_task state 2) --- */

/* Field-menu active state (field_menu_screen_task state 2): draws the backdrop, runs
 * the current screen handler from field_menu_screen_handlers and counts down a pending
 * packet sent to handle rumble_sample_pad, closing it when the count expires.
 */
void field_menu_active_state(void) {
    field_menu_draw_backdrop();
    /* 20 screen handlers + null terminator; index unchecked */
    field_menu_screen_handlers[field_menu_screen]();

    if (rumble_sample_frames != 0) {
        rumble_apply_packet(rumble_sample_pad, &rumble_sample_packet);
        rumble_sample_frames--;
        if (rumble_sample_frames <= 0) {
            rumble_stop_and_clear(rumble_sample_pad);
        }
    }
}

/* --- 0x80195F90: field-menu screen handler 0 --- */

/* Field-menu screen handler 0 (field_menu_screen_handlers[0]): sets shared flag
 * player_control_locked.
 */
void field_menu_screen_handler0(void) {
    player_control_locked = 1;
}

/* --- 0x80195F9C: draw the field-menu backdrop, clock and pulses --- */

#define COLORS(resource) ((FieldMenuDrawBackdropColors *)HOST((resource)->colors_04))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the sprite groups that sprite_file_find_group returns keep their retail 0x1C-byte layout (sprite.h),
 * so the entry list word +0x04 is a guest address, read through HOST(); the decomp's 8-byte
 * pointer there moved the origin +0x14/+0x18 to host +0x1C/+0x20. sprite_group_draw_quads_state2_default's
 * render-state flags and mode are 32-bit scalars (menu_payload.h), passed as u32. The menu
 * root's view already reads its slot 0 at host +0x28, and the screen table is read only at
 * its retail scalar offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * "Field-menu clock and pulse semantics (field_menu_draw_backdrop)"; Decision 0008.
 *
 * Tiles sprite 0 of field_menu_sprites0 in a 10 x 8 grid, draws the backdrop and the fixed menu
 * groups, then groups 0x0E, 0x11, 0x10 (scaled vertically by the first pulse) and 0x0F in a
 * dark and a light pass, the light one offset by one pixel; draws game_progress +0x34C, the
 * play time (minutes and zero-padded seconds, capped at 3599999 frames) and party_derived_stats
 * +0x2D0 as numbers; advances the second pulse on the menu root record's +0x74 and sets the
 * four fades +0x34C .. +0x358 of the screen table to 1.
 *
 * field_menu_draw_backdrop: draw the field menu's backdrop, clock and pulses.
 * Game: the field menu's (the Start-button menu's) parchment, gold, play time and count.
 * In: none. Reads the menu's sprite resources (field_menu_sprites0 the tile, field_menu_sprites2 the
 *   backdrop, field_menu_sprites and field_menu_sprites3 the fixed groups), the gold
 *   (game_progress +0x34C), the play time (play_time_read) and party_derived_stats +0x2D0.
 * Out: nothing.
 * Side effects: as above; advances the pulse (field_menu_pulse, field_menu_pulse_direction) and the menu
 *   root record's +0x74, sets the screen table's fades. The backdrop is the tiles,
 *   field_menu_sprites2's group 0 (a full-screen quad), field_menu_sprites's groups 0 to 3 (border
 *   rows and corners, ruled lines, the 256x256 compass, the side borders and corners)
 *   and field_menu_sprites3's group 0xF (24x480 side borders); the labels and numbers follow.
 *   With --widescreen the tiles and the backdrop's border rows stretch across the wide
 *   frame and its side borders move to its sides (skies_widescreen_backdrop; port
 *   only, off by default).
 * Confirmed: the groups' quads from a --widescreen run's draw log of the field menu
 *   (the shop session's save, X at frame 2300); docs/widescreen.md.
 */
extern void skies_widescreen_backdrop(int mode);

void field_menu_draw_backdrop(void)
{
    struct ClockDisplay {
        s8 seconds;
        s16 minutes;
    } clock;
    GameProgress *game = &game_progress;
    FieldMenuDrawBackdropParty *party = &party_derived_stats;
    s32 value;
    s32 time;
    s32 total;
    s32 i;
    s32 j;

    /* --widescreen: the tiles stretch across the wide frame, the backdrop follows it
     * (skies_widescreen_backdrop, docs/widescreen.md); port only, off by default. */
    skies_widescreen_backdrop(1);
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 8; j++) {
            ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites0, 0)->x_14 = (f32)(i * 64);
            ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites0, 0)->y_18 = (f32)(j * 64);
            sprite_group_draw_quads_state2_default(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites0, 0), 0, 0, 0, -10500.0f, 0.0f, 1.0f, 1.0f);
        }
    }
    skies_widescreen_backdrop(2);
    sprite_group_draw_quads_state2_default(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)((*(void * *)&field_menu_sprites2), 0), 0, 1, 1, -10399.95f, 0.0f, 1.0f, 1.0f);
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0), 0, 0, -10399.9f, 0.0f, 1.0f, 1.0f);
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 1), 0, 0, -10399.9f, 0.0f, 1.0f, 1.0f);
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 2), 0, 0, -10399.9f, 0.0f, 1.0f, 1.0f);
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 3), 0, 0, -10300.0f, 0.0f, 1.0f, 1.0f);
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites3, 0xF), 0, 0, -10199.9f, 0.0f, 1.0f, 1.0f);
    skies_widescreen_backdrop(0);

    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xE))->color_14 = 0xFF201008;
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xE), 0, 0, -10199.85f, 0.0f, 1.0f, 1.0f);
    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xE))->color_14 = 0xFFC8C8C8;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xE)->x_14 += 1.0f;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xE)->y_18 += 1.0f;
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xE), 0, 0, -10199.8f, 0.0f, 1.0f, 1.0f);
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xE)->x_14 -= 1.0f;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xE)->y_18 -= 1.0f;

    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x11))->color_14 = 0xFF201008;
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x11), 0, 0, -10199.85f, 0.0f, 1.0f, 1.0f);
    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x11))->color_14 = 0xFFC8C8C8;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x11)->x_14 += 1.0f;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x11)->y_18 += 1.0f;
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x11), 0, 0, -10199.8f, 0.0f, 1.0f, 1.0f);
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x11)->x_14 -= 1.0f;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x11)->y_18 -= 1.0f;

    field_menu_pulse += 0.06666667f * (f32)field_menu_pulse_direction;
    if (field_menu_pulse < 0.0f || 1.0f < field_menu_pulse) {
        field_menu_pulse_direction *= -1;
        field_menu_pulse += 0.06666667f * (f32)field_menu_pulse_direction;
    }

    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x10))->color_14 = 0xFF201008;
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x10), 0, 0, -10199.85f, 0.0f, 1.0f, field_menu_pulse);
    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x10))->color_14 = 0xFFC8C8C8;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x10)->x_14 += 1.0f;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x10)->y_18 += 1.0f;
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x10), 0, 0, -10199.8f, 0.0f, 1.0f, field_menu_pulse);
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x10)->x_14 -= 1.0f;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0x10)->y_18 -= 1.0f;

    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF))->color_14 = 0xFF201008;
    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF))->color_48 = 0xFF201008;
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF), 0, 0, -10199.85f, 0.0f, 1.0f, 1.0f);
    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF))->color_14 = 0xFFC8C8C8;
    COLORS(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF))->color_48 = 0xFFC8C8C8;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF)->x_14 += 1.0f;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF)->y_18 += 1.0f;
    sprite_group_emit_menu_fourth(((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF), 0, 0, -10199.8f, 0.0f, 1.0f, 1.0f);
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF)->x_14 -= 1.0f;
    ((FieldMenuDrawBackdropResource * (*)(void *, u32))sprite_file_find_group)(field_menu_sprites, 0xF)->y_18 -= 1.0f;

    value = game->gold;
    time = play_time_read();
    if (3599999 < time) {
        time = 3599999;
    }
    total = time / 60;
    clock.minutes = total / 60;
    clock.seconds = total % 60;
    ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)(value, 0xFF201008, 1, 531.0f, 386.0f, -10199.85f);
    ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)(value, 0xFFC8C8C8, 1, 530.0f, 385.0f, -10199.8f);
    ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)(clock.seconds, 0xFF201008, 1, 439.0f, 411.0f, -10199.85f);
    ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)(clock.seconds, 0xFFC8C8C8, 1, 438.0f, 410.0f, -10199.8f);
    if (clock.seconds < 10) {
        ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)(0, 0xFF201008, 1, 425.0f, 411.0f, -10199.85f);
        ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)(0, 0xFFC8C8C8, 1, 424.0f, 410.0f, -10199.8f);
    }
    ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)(clock.minutes, 0xFF201008, 1, 404.0f, 411.0f, -10199.85f);
    ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)(clock.minutes, 0xFFC8C8C8, 1, 403.0f, 410.0f, -10199.8f);
    ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)((s32)(s16)party->value_2D0, 0xFF201008, 1, 589.0f, 411.0f, -10199.85f);
    ((void (*)(s32, u32, s8, f32, f32, f32))menu_draw_eight_digit_number)((s32)(s16)party->value_2D0, 0xFFC8C8C8, 1, 588.0f, 410.0f, -10199.8f);

    MENU_PAGE()->pulse += (f32)menu_page_pulse_direction / 15.0f;
    if (MENU_PAGE()->pulse < 0.0f ||
        1.0f < MENU_PAGE()->pulse) {
        menu_page_pulse_direction *= -1;
        MENU_PAGE()->pulse += (f32)menu_page_pulse_direction / 15.0f;
    }

    (*(FieldMenuDrawBackdropState *)&menu_screen_table).fade_34C = (*(FieldMenuDrawBackdropState *)&menu_screen_table).fade_350 = (*(FieldMenuDrawBackdropState *)&menu_screen_table).fade_354 =
        (*(FieldMenuDrawBackdropState *)&menu_screen_table).fade_358 = 1.0f;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801968B8: request close of every registered field-menu node --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * nodes at retail +0x10 + 4 * id are guest addresses of tasks, read through HOST(); the
 * state byte stays at +0x19 of the host task header (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Sets the task state of each of the 157 registered nodes to 0x64, which the node turns
 * into 0xFF on its next update.
 */

/* Asks every registered field-menu node (157 slots at menu_screen_table + 0x10)
 * to close by setting its task state to 0x64.
 */
void field_menu_request_close_nodes(void) {
    u32 i;

    for (i = 0; i < 0x9d; i++) {
        char *ptr = (char *)HOST(*(GuestPtr *)(MENU_BYTES + 0x10 + i * 4));
        if (ptr != 0) {
            /* node state 0x64 -> 0xFF on its next update */
            *(u8 *)(ptr + 0x19) = 0x64;
        }
    }
}

/* --- 0x801968E8: builds the field-menu node set --- */

/* Builds the field-menu node set: clears the 157 node slots, then runs the
 * node builders in a fixed order, some only outside ship-index states
 * 0-4/12 when party slot 0 holds member 0.
 */
void field_menu_build_node_set(void) {
    s32 i;
    s32 state;
    s32 enabled;

    for (i = 0; i < 0x9D; i++) {
        *(u32 *)(((char *)&menu_screen_table) + 0x10 + i * 4) = 0;
    }

    field_menu_create_member_nodes();
    field_menu_create_member_status_panels();
    field_menu_create_nodes_1a_1d();
    field_menu_create_counter_nodes();
    field_menu_create_nodes_1f_22();
    field_menu_create_nodes_9b_9c();
    field_menu_create_nodes_68_69(0);
    field_menu_create_nodes_6a_6b();
    field_menu_create_nodes_95_96();
    field_menu_build_party_panel_grid(0);
    field_menu_create_node_32();
    field_menu_create_nodes_5a_5c(0);
    field_menu_create_nodes_5d_5e(0);
    field_menu_create_node_5f();

    /* index into the 17-entry ship table bridge_ship_records */
    state = *(s8 *)(script_byte_variables + 6);
    switch (state) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 12:
        enabled = 0;
        break;
    default:
        /* first party slot's member byte */
        if (*(s8 *)(((char *)&game_progress) + 0x328) != 0) {
            enabled = 0;
        } else {
            enabled = 1;
        }
        break;
    }

    if (enabled != 0) {
        field_menu_create_node_4();
        field_menu_create_nodes_78_79();
        field_menu_create_nodes_6c_77();
        field_menu_create_nodes_7a_81();
    }

    field_menu_create_nodes_33_39(0);
    field_menu_create_nodes_3a_40(0);
    field_menu_create_nodes_48_4e(0);
    field_menu_create_nodes_41_47(0);

    state = *(s8 *)(script_byte_variables + 6);
    switch (state) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 12:
        enabled = 0;
        break;
    default:
        if (*(s8 *)(((char *)&game_progress) + 0x328) != 0) {
            enabled = 0;
        } else {
            enabled = 1;
        }
        break;
    }

    if (enabled != 0) {
        field_menu_create_nodes_4f_55(0);
    }

    field_menu_create_node_61_67(0x61);
    field_menu_create_node_61_67(0x62);
    field_menu_create_node_61_67(0x64);
    field_menu_create_node_61_67(0x63);
    field_menu_create_node_61_67(0x65);
    field_menu_create_node_61_67(0x66);
    field_menu_create_node_61_67(0x67);
    field_menu_create_nodes_83_86();
    field_menu_create_node_82();
    field_menu_create_nodes_87_88_8d_90();
    field_menu_create_nodes_89_8c_97_9a();
    field_menu_create_nodes_91_94();
    field_menu_create_node_60();
}

/* --- 0x80196B08: create field-menu node 0x32, a label_node_callback label node --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * node is published at retail +0xD8 (node 0x32) as its task's guest address; the node
 * payload keeps its retail 0xC0 bytes, so the kind's 0x1C-byte label record at payload
 * +0xBC is a guest address (the decomp's 8-byte pointer store there ran past the block); a
 * kind's record keeps its retail size and offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates the node under the menu root (task_set_task) with a 0xC0-byte payload (mode 0) and
 * a 0x1C-byte label record (words 0, cursor -1, slot byte 0, mode 3 at +0x18: draw the
 * selected label), sets up the draw state with label_node_setup_style(+0x74, 3), then fills the
 * payload's box defaults (the floats +0x0C .. +0x38, +0x3C/+0x40, the halfwords +0x4A ..
 * +0x4E, +0x44 and the bytes +0x48/+0x49), publishes the node in the screen table and
 * records its id at payload +0x04.
 */

/* Creates field-menu node slot 0x32: a label_node_callback label node (inner mode 3)
 * with the common payload defaults.
 */
void field_menu_create_node_32(void) {
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;

    node = task_set_task(field_menu_root, label_node_callback);
    TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
    payload = MENU_PAYLOAD(node);
    payload->shown = 0;
    inner = arena_allocate_tracked(0x1C);
    payload->kind_data = GUEST(inner);
    *(s32 *)(inner + 0x00) = 0;
    *(s32 *)(inner + 0x08) = 0;
    *(s32 *)(inner + 0x04) = 0;
    *(s32 *)(inner + 0x0C) = -1;
    *(u8 *)(inner + 0x14) = 0;
    /* mode 3: label_node_callback draws the selected label */
    *(s32 *)(inner + 0x18) = 3;

    label_node_setup_style(&payload->draw, 3);

    payload->panel.target_x = 0.0f;
    payload->panel.target_y = 0.0f;
    payload->panel.x = 0.0f;
    payload->panel.y = 0.0f;
    payload->panel.top_right_x = 0.0f;
    payload->panel.top_right_y = 0.0f;
    payload->panel.bottom_right_x = 0.0f;
    payload->panel.bottom_right_y = 0.0f;
    payload->panel.step_x = 0.0f;
    payload->panel.step_y = 0.0f;
    payload->panel.half_width = 0.0f;
    payload->panel.half_height = 0.0f;
    payload->panel.slide_frames = 0;
    payload->panel.state = 0;
    payload->panel.delay = 0;
    payload->panel.dims = 0;
    payload->panel.brightness = 1.0f;
    payload->panel.unknown_38 = 1.0f;
    payload->panel.unknown_3C = 0;
    payload->panel.visible = 0;

    /* slot (0xD8 - 0x10) / 4 = 0x32, recorded as the payload id */
    *(GuestPtr *)(MENU_BYTES + 0xD8) = GUEST(node);
    MENU_PAYLOAD(node)->id = 0x32;
}

/* --- 0x80196C10: create field-menu nodes 0x95 and 0x96 --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so each node is
 * published at retail +0x10 + 4 * id (table words 0x99 and 0x9A, retail +0x264 and +0x268)
 * as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the kinds'
 * records at payload +0xBC (0x1C bytes for label_node_callback, 0x0C for item_panel_run_node) are guest
 * addresses (the decomp's 8-byte pointer store there ran past the block); a kind's record
 * keeps its retail size and offsets. The decomp's pointer-array view of the table (8 host
 * bytes per word) becomes the table's 32-bit words (MENU_WORD).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates a label_node_callback label node 0x95 (a 0x1C-byte label record, mode 2, draw state
 * label_node_setup_style(+0x74, 2)) and a item_panel_run_node value row 0x96 (a 0x0C-byte output record from
 * menu_output_record_init(inner, 0, 5, 1), draw state command_row_setup_three_layer_state, row value field_menu_fill_stat_row(5, party
 * +0x10, 1)); for each it then fills the payload's box defaults (the floats +0x0C .. +0x38,
 * +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49), publishes
 * the node in the screen table and records its id at payload +0x04.
 */

/* Creates two task nodes (callbacks label_node_callback / item_panel_run_node, ids 0x95 / 0x96) and publishes them in the
 * menu_screen_table node table slots 0x99/0x9A. Retail loads the table base in the
 * prologue (kept by -opt nopropagation) but uses it only for the second slot. */
void field_menu_create_nodes_95_96(void) {
    GuestPtr *table = &MENU_WORD(0);

    {
        SkiesTask *node;
        MenuPayload *payload;
        u8 *inner;

        node = task_set_task(field_menu_root, label_node_callback);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x1C);
        payload->kind_data = GUEST(inner);
        *(s32 *)(inner + 0x00) = 0;
        *(s32 *)(inner + 0x08) = 0;
        *(s32 *)(inner + 0x04) = 0;
        *(s32 *)(inner + 0x0C) = -1;
        *(u8 *)(inner + 0x14) = 0;
        *(s32 *)(inner + 0x18) = 2;

        label_node_setup_style(&payload->draw, 2);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 0.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 0.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        MENU_WORD(0x99) = GUEST(node);
        MENU_PAYLOAD(node)->id = 0x95;
    }

    {
        SkiesTask *node;
        MenuPayload *payload;
        u8 *inner;

        node = task_set_task(field_menu_root, item_panel_run_node);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x0C);
        payload->kind_data = GUEST(inner);

        command_row_setup_three_layer_state(&payload->draw, 1.0f);
        ((void (*)(s8, s32, s8))field_menu_fill_stat_row)(5, *(s16 *)(((unsigned char *)&game_progress) + 0x10), 1);
        menu_output_record_init(inner, 0, 5, 1, 0.8f);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 128.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 128.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        table[0x9A] = GUEST(node);
        MENU_PAYLOAD(node)->id = 0x96;
    }
}

/* --- 0x80196E20: create field-menu nodes 0x6A and 0x6B, label_node_callback label nodes --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0x1B8 and
 * +0x1BC) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 0x1C-byte label record at payload +0xBC is a guest address (the decomp's 8-byte
 * pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates two nodes under the menu root, each with a 0xC0-byte payload and a 0x1C-byte
 * label record (slot byte i, mode 0), draw state label_node_setup_style(+0x74, 0), then fills the
 * payload's box defaults (the floats +0x0C .. +0x38, +0x3C/+0x40, the halfwords +0x4A ..
 * +0x4E, +0x44 and the bytes +0x48/+0x49), publishes the node in the screen table and
 * records its id at payload +0x04.
 */

void field_menu_create_nodes_6a_6b(void) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;

    for (i = 0; i < 2; i++) {
        node = task_set_task(field_menu_root, label_node_callback);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x1C);
        payload->kind_data = GUEST(inner);
        *(s32 *)(inner + 0x00) = 0;
        *(s32 *)(inner + 0x08) = 0;
        *(s32 *)(inner + 0x04) = 0;
        *(s32 *)(inner + 0x0C) = -1;
        *(u8 *)(inner + 0x14) = i;
        *(s32 *)(inner + 0x18) = 0;

        label_node_setup_style(&payload->draw, 0);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 0.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 0.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x1B8 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x6A;
    }
}

/* --- 0x80196F58: create field-menu nodes 0x68 and 0x69, status_panel_node_task status panels --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0x1B0 and
 * +0x1B4) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 0xB4-byte panel record at payload +0xBC is a guest address (the decomp's 8-byte
 * pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates two nodes under the menu root, each with a 0xC0-byte payload and a 0xB4-byte
 * panel record filled by status_panel_fill_member_record(inner, member, 0, 0, i + 2), lays the payload out with
 * status_panel_setup_seven_slot_state, then fills the payload's box defaults (the floats +0x0C .. +0x38,
 * +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49), publishes
 * the node in the screen table and records its id at payload +0x04.
 */

void field_menu_create_nodes_68_69(s32 member) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;

    for (i = 0; i < 2; i++) {
        node = task_set_task(field_menu_root, status_panel_node_task);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0xB4);
        payload->kind_data = GUEST(inner);
        status_panel_fill_member_record(inner, member, 0, 0, (s8)(i + 2));
        status_panel_setup_seven_slot_state(payload, 0.0f);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 0.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 0.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 0;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x1B0 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x68;
    }
}

/* --- 0x80197088: create field-menu node 0x5F, a command_row_marker_node_task node --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * node is published at retail +0x18C (node 0x5F) as its task's guest address; the node
 * payload keeps its retail 0xC0 bytes, so the kind's 8-byte record at payload +0xBC is a
 * guest address (the decomp's 8-byte pointer store there ran past the block); a kind's
 * record keeps its retail size and offsets. The menu root field_menu_root is a task (task.h),
 * so its slot 0, the holder of the current member record, is read at host +0x28 instead of
 * raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Creates the node under the menu root with a 0xC0-byte payload and an 8-byte record that
 * command_row_bind_selection_record points at the menu root's current member record, sets up the draw state with
 * command_row_setup_marker_state, then fills the payload's box defaults (the floats +0x0C .. +0x38,
 * +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49), publishes
 * the node in the screen table and records its id at payload +0x04.
 */

void field_menu_create_node_5f(void) {
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;

    node = task_set_task(field_menu_root, command_row_marker_node_task);
    TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
    payload = MENU_PAYLOAD(node);
    payload->shown = 0;
    inner = arena_allocate_tracked(0x08);
    payload->kind_data = GUEST(inner);
    command_row_bind_selection_record(inner, ((void *)MENU_PAGE()));
    command_row_setup_marker_state(&payload->draw);

    payload->panel.target_x = 0.0f;
    payload->panel.target_y = 400.0f;
    payload->panel.x = 0.0f;
    payload->panel.y = 400.0f;
    payload->panel.top_right_x = 0.0f;
    payload->panel.top_right_y = 0.0f;
    payload->panel.bottom_right_x = 0.0f;
    payload->panel.bottom_right_y = 0.0f;
    payload->panel.step_x = 0.0f;
    payload->panel.step_y = 0.0f;
    payload->panel.half_width = 0.0f;
    payload->panel.half_height = 0.0f;
    payload->panel.slide_frames = 0;
    payload->panel.state = 0;
    payload->panel.delay = 0;
    payload->panel.dims = 0;
    payload->panel.brightness = 1.0f;
    payload->panel.unknown_38 = 1.0f;
    payload->panel.unknown_3C = 0;
    payload->panel.visible = 0;

    *(GuestPtr *)(MENU_BYTES + 0x18C) = GUEST(node);
    MENU_PAYLOAD(node)->id = 0x5F;
}

/* --- 0x8019717C: create field-menu node 0x60, a help_text_node_callback node --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * node is published at retail +0x190 (node 0x60) as its task's guest address; the node
 * payload keeps its retail 0xC0 bytes, so the kind's 8-byte record at payload +0xBC is a
 * guest address (the decomp's 8-byte pointer store there ran past the block); a kind's
 * record keeps its retail size and offsets. The closing read-back takes the node from the
 * table word, its payload from task slot 0 (host +0x28, task.h) and the record from the
 * payload's guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Creates the node under the menu root with a 0xC0-byte payload and an 8-byte record, sets
 * up the draw state with help_text_setup_two_layer_state, then fills the payload's box defaults (the floats
 * +0x0C .. +0x38, +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes
 * +0x48/+0x49), publishes the node in the screen table and records its id at payload +0x04.
 * Last it clears the record's word +0x04 through the table.
 */

void field_menu_create_node_60(void) {
    SkiesTask *node;
    MenuPayload *payload;

    node = task_set_task(field_menu_root, help_text_node_callback);
    TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
    payload = MENU_PAYLOAD(node);
    payload->shown = 0;
    payload->kind_data = GUEST(arena_allocate_tracked(0x08));
    help_text_setup_two_layer_state(&payload->draw);

    payload->panel.target_x = 0.0f;
    payload->panel.target_y = 256.0f;
    payload->panel.x = 0.0f;
    payload->panel.y = 256.0f;
    payload->panel.top_right_x = 0.0f;
    payload->panel.top_right_y = 0.0f;
    payload->panel.bottom_right_x = 0.0f;
    payload->panel.bottom_right_y = 0.0f;
    payload->panel.step_x = 0.0f;
    payload->panel.step_y = 0.0f;
    payload->panel.half_width = 0.0f;
    payload->panel.half_height = 0.0f;
    payload->panel.slide_frames = 0;
    payload->panel.state = 0;
    payload->panel.delay = 0;
    payload->panel.dims = 0;
    payload->panel.brightness = 1.0f;
    payload->panel.unknown_38 = 1.0f;
    payload->panel.unknown_3C = 0;
    payload->panel.visible = 0;

    *(GuestPtr *)(MENU_BYTES + 0x190) = GUEST(node);
    MENU_PAYLOAD(node)->id = 0x60;
    *(s32 *)((u8 *)HOST(*(GuestPtr *)(MENU_PAYLOAD_BYTES(MENU_AT(0x190)) + 0xBC)) + 0x04) = 0;
}

/* --- 0x80197270: build the party status panel grid, field-menu nodes 0x23 .. 0x31 --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (+0x9C .. +0xD4) as
 * its task's guest address; the node payload keeps its retail 0xC0 bytes, so the kind's
 * 0xB4-byte panel record at payload +0xBC is a guest address (the decomp's 8-byte pointer
 * store there ran past the block); a kind's record keeps its retail size and offsets. The
 * decomp's pointer-array view of the table (8 host bytes per word) becomes the table's
 * 32-bit words. status_panel_fill_member_record takes its second argument as an s8 member index and the one
 * caller, field_menu_build_node_set, passes an s32 0, so `owner` (declared a pointer) is an s32 as that
 * caller declares it, narrowed to s8 at the call.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Builds three columns of status_panel_node_task panel nodes (4, 5 and 6 rows), each with a 0xC0-byte
 * payload and a 0xB4-byte panel record filled by status_panel_fill_member_record(inner, owner, row, column, 1)
 * and laid out by status_panel_setup_state_by_group; row r sits at y + 0x40 r (the last row of columns 0 and 1
 * one step lower). For each it fills the box defaults and publishes the node as id 0x23 +
 * r, 0x27 + r or 0x2C + r with that id at payload +0x04.
 */

void field_menu_build_party_panel_grid(s32 owner)
{
    SkiesTask *node;
    s32 offset;
    GuestPtr *slot;
    s32 column;
    s32 row;
    GuestPtr *base;
    MenuPayload *payload;
    u8 *inner;
    f32 y;

    base = &MENU_WORD(0);
    for (column = 0; column < 3; column++) {
        slot = base;
        row = 0;
        offset = 0;
        for (; row < 6; row++, offset += 0x40, slot++) {
            switch (column) {
            case 0:
                if (row >= 4) {
                    continue;
                }
                break;
            case 1:
                if (row >= 5) {
                    continue;
                }
                break;
            case 2:
                break;
            }
            node = task_set_task(field_menu_root, status_panel_node_task);
            TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
            payload = MENU_PAYLOAD(node);
            payload->shown = 0;
            inner = arena_allocate_tracked(0xB4);
            payload->kind_data = GUEST(inner);
            status_panel_fill_member_record(inner, (s8)owner, (s8)row, (s8)column, 1);
            status_panel_setup_state_by_group(payload, (s8)column, (s8)row, 1.0f);

            payload->panel.target_x = 320.0f;
            y = 120.0f + (f32)offset;
            payload->panel.target_y = y;
            payload->panel.x = 320.0f;
            payload->panel.y = y;
            payload->panel.top_right_x = 0.0f;
            payload->panel.top_right_y = 0.0f;
            payload->panel.bottom_right_x = 0.0f;
            payload->panel.bottom_right_y = 0.0f;
            payload->panel.step_x = 0.0f;
            payload->panel.step_y = 0.0f;
            payload->panel.half_width = 0.0f;
            payload->panel.half_height = 0.0f;
            payload->panel.slide_frames = 0;
            payload->panel.state = 0;
            payload->panel.delay = 0;
            payload->panel.dims = 0;
            payload->panel.brightness = 1.0f;
            payload->panel.unknown_38 = 1.0f;
            payload->panel.unknown_3C = 0;
            payload->panel.visible = 0;

            switch (column) {
            case 0:
                if (row == 3) {
                    payload->panel.target_x = 320.0f;
                    y = 120.0f + (f32)((row + 2) << 6);
                    payload->panel.target_y = y;
                    payload->panel.x = 320.0f;
                    payload->panel.y = y;
                }
                slot[0x9C / 4] = GUEST(node);
                MENU_PAYLOAD(node)->id = row + 0x23;
                break;
            case 1:
                if (row == 4) {
                    payload->panel.target_x = 320.0f;
                    y = 120.0f + (f32)((row + 1) << 6);
                    payload->panel.target_y = y;
                    payload->panel.x = 320.0f;
                    payload->panel.y = y;
                }
                slot[0xAC / 4] = GUEST(node);
                MENU_PAYLOAD(node)->id = row + 0x27;
                break;
            case 2:
                slot[0xC0 / 4] = GUEST(node);
                MENU_PAYLOAD(node)->id = row + 0x2C;
                break;
            }
        }
    }
}

/* --- 0x801974B4: create field-menu nodes 0x5D and 0x5E, item_panel_run_node value rows --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0x184 and
 * +0x188) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 0x0C-byte output record at payload +0xBC is a guest address (the decomp's 8-byte
 * pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets. The member descriptor is sized for the six 0x14-byte rows inventory_query_equipment fills
 * (0x88 bytes); the decomp's 0x80 bytes let the builder write past the host local.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates two nodes under the menu root, each with a 0xC0-byte payload and a 0x0C-byte
 * output record; reads the member descriptor (inventory_query_equipment) and, for rows 3 and 4, sets up
 * the draw state (command_row_setup_three_layer_state / command_row_setup_two_layer_state), the row value (field_menu_fill_stat_row) and the output
 * record (menu_output_record_init), then fills the payload's box defaults (the floats +0x0C .. +0x38,
 * +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49), publishes
 * the node in the screen table and records its id at payload +0x04.
 */

void field_menu_create_nodes_5d_5e(s32 member) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    MenuDraw *state;
    u8 *inner;
    FieldMenuCreateNodes5d5eDescriptor descriptor;

    for (i = 0; i < 2; i++) {
        node = task_set_task(field_menu_root, item_panel_run_node);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x0C);
        payload->kind_data = GUEST(inner);
        state = &payload->draw;

        descriptor.field_0 = (s8)member;
        descriptor.field_4 = 1;
        descriptor.field_8 = 0;
        inventory_query_equipment(&descriptor);

        if (i == 0) {
            command_row_setup_three_layer_state(state, 1.0f);
            ((void (*)(s8, s32, s8))field_menu_fill_stat_row)(3, *(s16 *)((u8 *)&descriptor + 0x16), 1);
            ((void (*)(void *, u8, s8, u8, f32))menu_output_record_init)(inner, 0, 3, 1, 1.0f);
        } else {
            command_row_setup_two_layer_state(state);
            ((void (*)(s8, s32, s8))field_menu_fill_stat_row)(4, *(s16 *)((u8 *)&descriptor + 0x16), 1);
            ((void (*)(void *, u8, s8, u8, f32))menu_output_record_init)(inner, 0, 4, 1, 1.0f);
        }

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 0.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 0.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 0;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x184 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x5D;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80197654: create field-menu nodes 0x5A .. 0x5C, a character's item_panel_run_node stat rows --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0x178 ..
 * +0x180) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 0x0C-byte output record at payload +0xBC is a guest address (the decomp's 8-byte
 * pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates three nodes under the menu root, each with a 0xC0-byte payload and a 0x0C-byte
 * output record, sets up the draw state (command_row_setup_three_layer_state), the row value from the character's
 * s16 stats +0x10/+0x12/+0x14 (field_menu_fill_stat_row) and the output record (menu_output_record_init), places row
 * i at y + 88 i, then fills the payload's box defaults (the floats +0x0C .. +0x38,
 * +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49), publishes
 * the node in the screen table and records its id at payload +0x04.
 */

void field_menu_create_nodes_5a_5c(s32 member) {
    CharacterRecord *stats;
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    MenuDraw *state;
    u8 *inner;
    s32 value;
    f32 y;

    for (i = 0; i < 3; i++) {
        stats = &((CharacterRecord *)&game_progress)[(s8)member];
        node = task_set_task(field_menu_root, item_panel_run_node);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x0C);
        payload->kind_data = GUEST(inner);
        state = &payload->draw;

        command_row_setup_three_layer_state(state, 1.0f);
        switch (i) {
        case 0: value = stats->weapon; break;
        case 1: value = stats->armor; break;
        case 2: value = stats->accessory; break;
        }
        ((void (*)(s8, s32, s8))field_menu_fill_stat_row)(3, value, i + 1);
        menu_output_record_init(inner, i, 3, i + 1, 0.8f);

        payload->panel.target_x = 0.0f;
        y = 128.0f + (f32)(i * 88);
        payload->panel.target_y = y;
        payload->panel.x = 0.0f;
        payload->panel.y = y;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x178 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x5A;
    }
}

/* --- 0x80197838: create the kind-selected field-menu node 0x61 .. 0x67 --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * node is published at retail +0x10 + 4 * kind as its task's guest address; the node
 * payload keeps its retail 0xC0 bytes, so its +0xBC word (no record for these kinds) is the
 * 32-bit 0 it stores (the decomp's 8-byte pointer store there ran past the block); a kind's
 * record keeps its retail size and offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates the node under the menu root with callback item_panel_run_type_66_node (kind 0x66), status_panel_list_cursor_callback
 * (0x67) or command_row_list_cursor_callback (the others), a 0xC0-byte payload with mode 0 and no record, sets
 * up the draw state with item_panel_setup_one_group_state, ship_status_setup_one_group_state or command_list_setup_one_layer_state, then fills the payload's
 * box defaults (the floats +0x0C .. +0x38, +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44
 * and the bytes +0x48/+0x49), publishes the node in the screen table and records its id at
 * payload +0x04.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void field_menu_create_node_61_67(int kind_wide) {
    s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *node;
    MenuPayload *payload;
    u8 *global;
    MenuDraw *inner;

    global = MENU_BYTES;
    if (kind == 0x66) {
        node = task_set_task(field_menu_root, item_panel_run_type_66_node);
    } else if (kind == 0x67) {
        node = task_set_task(field_menu_root, status_panel_list_cursor_callback);
    } else {
        node = task_set_task(field_menu_root, command_row_list_cursor_callback);
    }
    TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
    payload = MENU_PAYLOAD(node);
    payload->shown = 0;
    payload->kind_data = 0;

    inner = &MENU_PAYLOAD(node)->draw;
    if (kind == 0x66) {
        item_panel_setup_one_group_state(inner);
    } else if (kind == 0x67) {
        ship_status_setup_one_group_state(inner);
    } else {
        command_list_setup_one_layer_state(inner);
    }

    payload->panel.target_x = 0.0f;
    payload->panel.target_y = 0.0f;
    payload->panel.x = 0.0f;
    payload->panel.y = 0.0f;
    payload->panel.top_right_x = 0.0f;
    payload->panel.top_right_y = 0.0f;
    payload->panel.bottom_right_x = 0.0f;
    payload->panel.bottom_right_y = 0.0f;
    payload->panel.step_x = 0.0f;
    payload->panel.step_y = 0.0f;
    payload->panel.half_width = 0.0f;
    payload->panel.half_height = 0.0f;
    payload->panel.slide_frames = 0;
    payload->panel.state = 0;
    payload->panel.delay = 0;
    payload->panel.dims = 0;
    payload->panel.brightness = 1.0f;
    payload->panel.unknown_38 = 1.0f;
    payload->panel.unknown_3C = 0;
    payload->panel.visible = 0;

    ((GuestPtr *)(global + 0x10))[kind] = GUEST(node);
    MENU_PAYLOAD(node)->id = kind;
}

/* --- 0x80197998: create field-menu nodes 0x41 .. 0x47, command_list_node_callback item lists --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0x114 ..
 * +0x12C) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 0x64-byte list state record at payload +0xBC is a guest address (the decomp's
 * 8-byte pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates seven nodes under the menu root, each with a 0xC0-byte payload and a 0x64-byte
 * list state initialised by command_list_entry_init(inner, arg, i - 1, mode 3); row 0 gets the header
 * draw state (command_list_setup_two_layer_state), command_list_setup_one_entry_state sets up rows 1 .. 6. It then fills the payload's
 * box defaults (the floats +0x0C .. +0x38, +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44
 * and the bytes +0x48/+0x49), publishes the node in the screen table and records its id at
 * payload +0x04.
 */

void field_menu_create_nodes_41_47(s32 member) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    MenuDraw *state;

    for (i = 0; i < 7; i++) {
        node = task_set_task(field_menu_root, command_list_node_callback);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x64);
        payload->kind_data = GUEST(inner);
        command_list_entry_init(inner, member, (s8)(i - 1), 3, 0);
        state = &MENU_PAYLOAD(node)->draw;
        if (i == 0) {
            command_list_setup_two_layer_state(state, 0.0f);
        } else {
            command_list_setup_one_entry_state(inner, state, -0.5f, (s8)(i - 1));
        }

        payload->panel.target_x = 320.0f;
        payload->panel.target_y = 200.0f;
        payload->panel.x = 320.0f;
        payload->panel.y = 200.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 0;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x114 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x41;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80197B1C: create field-menu nodes 0x48 .. 0x4E, command_list_node_callback item lists --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0x130 ..
 * +0x148) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 0x64-byte list state record at payload +0xBC is a guest address (the decomp's
 * 8-byte pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates seven nodes under the menu root, each with a 0xC0-byte payload and a 0x64-byte
 * list state initialised by command_list_entry_init(inner, arg, i - 1, mode 2); row 0 gets the header
 * draw state (command_list_setup_two_layer_state), command_list_setup_two_entry_state_variant sets up row 1 and command_list_setup_two_entry_state rows 2 .. 6. It then
 * fills the payload's box defaults (the floats +0x0C .. +0x38, +0x3C/+0x40, the halfwords
 * +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49), publishes the node in the screen table
 * and records its id at payload +0x04.
 */

void field_menu_create_nodes_48_4e(s32 member) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    MenuDraw *state;

    for (i = 0; i < 7; i++) {
        node = task_set_task(field_menu_root, command_list_node_callback);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x64);
        payload->kind_data = GUEST(inner);
        ((void (*)(void *, s8, s8, s8, s8))command_list_entry_init)(inner, member, (s8)(i - 1), 2, 0);
        state = &MENU_PAYLOAD(node)->draw;
        if (i == 0) {
            command_list_setup_two_layer_state(state, 0.0f);
        } else if (i == 1) {
            command_list_setup_two_entry_state_variant(inner, state, -0.5f, member,
                        (s8)(i - 1));
        } else {
            command_list_setup_two_entry_state(inner, state, -0.5f, (s8)(i - 1));
        }

        payload->panel.target_x = 320.0f;
        payload->panel.target_y = 200.0f;
        payload->panel.x = 320.0f;
        payload->panel.y = 200.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 0;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x130 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x48;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80197CC4: create field-menu nodes 0x3A .. 0x40, command_list_node_callback item lists --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0xF8 ..
 * +0x110) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 0x64-byte list state record at payload +0xBC is a guest address (the decomp's
 * 8-byte pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates seven nodes under the menu root, each with a 0xC0-byte payload and a 0x64-byte
 * list state initialised by command_list_entry_init(inner, arg, i - 1, mode 1); row 0 gets the header
 * draw state (command_list_setup_two_layer_state), command_list_setup_two_entry_state_by_kind sets up rows 1 .. 6. It then fills the payload's
 * box defaults (the floats +0x0C .. +0x38, +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44
 * and the bytes +0x48/+0x49), publishes the node in the screen table and records its id at
 * payload +0x04.
 */

void field_menu_create_nodes_3a_40(s32 member) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    MenuDraw *state;

    for (i = 0; i < 7; i++) {
        node = task_set_task(field_menu_root, command_list_node_callback);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x64);
        payload->kind_data = GUEST(inner);
        command_list_entry_init(inner, member, (s8)(i - 1), 1, 0);
        state = &MENU_PAYLOAD(node)->draw;
        if (i == 0) {
            command_list_setup_two_layer_state(state, 0.0f);
        } else {
            command_list_setup_two_entry_state_by_kind(inner, state, (s8)(i - 1), -0.5f);
        }

        payload->panel.target_x = 320.0f;
        payload->panel.target_y = 200.0f;
        payload->panel.x = 320.0f;
        payload->panel.y = 200.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 0;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0xF8 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x3A;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80197E48: create field-menu nodes 0x33 .. 0x39, command_list_node_callback item lists --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0xDC ..
 * +0xF4) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 0x64-byte list state record at payload +0xBC is a guest address (the decomp's
 * 8-byte pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates seven nodes under the menu root, each with a 0xC0-byte payload and a 0x64-byte
 * list state initialised by command_list_entry_init(inner, arg, i - 1, mode 0); row 0 gets the header
 * draw state (command_list_setup_two_layer_state), command_list_setup_two_entry_state_by_kind sets up rows 1 .. 6. It then fills the payload's
 * box defaults (the floats +0x0C .. +0x38, +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44
 * and the bytes +0x48/+0x49), publishes the node in the screen table and records its id at
 * payload +0x04.
 */

void field_menu_create_nodes_33_39(s32 member) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    MenuDraw *state;

    for (i = 0; i < 7; i++) {
        node = task_set_task(field_menu_root, command_list_node_callback);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x64);
        payload->kind_data = GUEST(inner);
        command_list_entry_init(inner, member, (s8)(i - 1), 0, 0);
        state = &MENU_PAYLOAD(node)->draw;
        if (i == 0) {
            command_list_setup_two_layer_state(state, 0.0f);
        } else {
            command_list_setup_two_entry_state_by_kind(inner, state, (s8)(i - 1), -0.5f);
        }

        payload->panel.target_x = 320.0f;
        payload->panel.target_y = 200.0f;
        payload->panel.x = 320.0f;
        payload->panel.y = 200.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 0;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0xDC + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x33;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80197FCC: create field-menu nodes 0x91 .. 0x94, option_row_node_task nodes --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0x254 ..
 * +0x260) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 4-byte index record at payload +0xBC is a guest address (the decomp's 8-byte
 * pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates four nodes under the menu root, each with a 0xC0-byte payload and a 4-byte record
 * holding the node index (option_row_node_set_index), sets up the draw state with option_row_setup_two_layer_state(+0x74, i),
 * then fills the payload's box defaults (the floats +0x0C .. +0x38, +0x3C/+0x40, the
 * halfwords +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49), publishes the node in the
 * screen table and records its id at payload +0x04.
 */

void field_menu_create_nodes_91_94(void) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;

    for (i = 0; i < 4; i++) {
        node = task_set_task(field_menu_root, option_row_node_task);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x04);
        payload->kind_data = GUEST(inner);
        option_row_node_set_index((s32 *)inner, (s8)i);
        option_row_setup_two_layer_state(&MENU_PAYLOAD(node)->draw, (s8)i);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 264.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 264.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x254 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x91;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80198118: create field-menu nodes 0x89 .. 0x8C and 0x97 .. 0x9A --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so each
 * node is published at retail +0x10 + 4 * id (retail +0x234 .. +0x278) as its task's guest
 * address; the node payload keeps its retail 0xC0 bytes, so the kinds' records at payload
 * +0xBC (8 bytes for mode_label_node_task and sequence_panel_gauge_node_task, 0x0C for sequence_panel_run_node) are guest addresses
 * (the decomp's 8-byte pointer store there ran past the block); a kind's record keeps its
 * retail size and offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates four mode_label_node_task nodes (variants 0x0E .. 0x11 as ids 0x89 .. 0x8C, record
 * mode_label_node_init, draw state party_panel_setup_state_by_variant), one sequence_panel_gauge_node_task node 0x97 (record
 * sequence_panel_node_set_words(inner, 0, 0), draw state sequence_panel_setup_gauge_state) and three sequence_panel_run_node nodes 0x98 ..
 * 0x9A (record sequence_panel_init_header(inner, i), draw state sequence_panel_setup_state_by_mode); for each it then fills the
 * payload's box defaults (the floats +0x0C .. +0x38, +0x3C/+0x40, the halfwords +0x4A ..
 * +0x4E, +0x44 and the bytes +0x48/+0x49), publishes the node in the screen table and
 * records its id at payload +0x04.
 */

void field_menu_create_nodes_89_8c_97_9a(void) {
    s32 i;
    s32 variant;
    s32 type;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    u8 *base;

    base = MENU_BYTES;
    for (i = 0; i < 4; i++) {
        switch (i) {
        case 0:
            variant = 0x0E;
            type = 0x89;
            break;
        case 1:
            variant = 0x0F;
            type = 0x8A;
            break;
        case 2:
            variant = 0x10;
            type = 0x8B;
            break;
        case 3:
        default:
            variant = 0x11;
            type = 0x8C;
            break;
        }

        node = task_set_task(field_menu_root, mode_label_node_task);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x08);
        payload->kind_data = GUEST(inner);
        mode_label_node_init(inner, 1, (s8)variant, 1.0f);
        party_panel_setup_state_by_variant(&MENU_PAYLOAD(node)->draw, (s8)variant, 1.0f);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 264.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 264.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(base + (type << 2) + 0x10) = GUEST(node);
        MENU_PAYLOAD(node)->id = type;
    }

    node = task_set_task(field_menu_root, sequence_panel_gauge_node_task);
    TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
    payload = MENU_PAYLOAD(node);
    payload->shown = 0;
    inner = arena_allocate_tracked(0x08);
    payload->kind_data = GUEST(inner);
    sequence_panel_node_set_words(inner, 0, 0);
    sequence_panel_setup_gauge_state(&MENU_PAYLOAD(node)->draw);

    payload->panel.target_x = 0.0f;
    payload->panel.target_y = 264.0f;
    payload->panel.x = 0.0f;
    payload->panel.y = 264.0f;
    payload->panel.top_right_x = 0.0f;
    payload->panel.top_right_y = 0.0f;
    payload->panel.bottom_right_x = 0.0f;
    payload->panel.bottom_right_y = 0.0f;
    payload->panel.step_x = 0.0f;
    payload->panel.step_y = 0.0f;
    payload->panel.half_width = 0.0f;
    payload->panel.half_height = 0.0f;
    payload->panel.slide_frames = 0;
    payload->panel.state = 0;
    payload->panel.delay = 0;
    payload->panel.dims = 0;
    payload->panel.brightness = 1.0f;
    payload->panel.unknown_38 = 1.0f;
    payload->panel.unknown_3C = 0;
    payload->panel.visible = 0;

    *(GuestPtr *)(base + 0x26C) = GUEST(node);
    MENU_PAYLOAD(node)->id = 0x97;

    for (i = 0; i < 3; i++) {
        node = task_set_task(field_menu_root, sequence_panel_run_node);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x0C);
        payload->kind_data = GUEST(inner);
        sequence_panel_init_header(inner, i);
        sequence_panel_setup_state_by_mode(&MENU_PAYLOAD(node)->draw, i);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 264.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 264.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 0;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(base + 0x270 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x98;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8019844C: create field-menu nodes 0x87/0x88 and 0x8D .. 0x90 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so each
 * node is published at retail +0x10 + 4 * id (retail +0x22C/+0x230 and +0x244 .. +0x250) as
 * its task's guest address; the node payload keeps its retail 0xC0 bytes, so the kinds'
 * records at payload +0xBC (8 bytes for mode_label_node_task, 0x0C for panel_label_node_run) are guest
 * addresses (the decomp's 8-byte pointer store there ran past the block); a kind's record
 * keeps its retail size and offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates two mode_label_node_task nodes (an 8-byte record from mode_label_node_init(inner, 1, variant
 * 0x0C/0x0D), draw state party_panel_setup_state_by_variant) and four panel_label_node_run nodes (a 0x0C-byte record of
 * words 0, i, 0 set by panel_label_node_set_word1, panel_label_node_set_index and panel_label_node_set_word2, draw state menu_node_install_state_channels);
 * for each it then fills the payload's box defaults (the floats +0x0C .. +0x38,
 * +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49), publishes
 * the node in the screen table and records its id at payload +0x04.
 */

void field_menu_create_nodes_87_88_8d_90(void) {
    s32 *inner;
    s32 i;
    s32 variant;
    s32 type;
    u8 *base;
    MenuPayload *payload;
    SkiesTask *node;

    base = MENU_BYTES;
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            variant = 0x0C;
            type = 0x87;
        } else {
            variant = 0x0D;
            type = 0x88;
        }

        node = task_set_task(field_menu_root, mode_label_node_task);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x08);
        payload->kind_data = GUEST(inner);
        mode_label_node_init(inner, 1, (s8)variant, 1.0f);
        party_panel_setup_state_by_variant(&MENU_PAYLOAD(node)->draw, (s8)variant, 1.0f);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 264.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 264.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(base + (type << 2) + 0x10) = GUEST(node);
        MENU_PAYLOAD(node)->id = type;
    }

    for (i = 0; i < 4; i++) {
        s32 *second_inner;

        node = task_set_task(field_menu_root, panel_label_node_run);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        second_inner = arena_allocate_tracked(0x0C);
        payload->kind_data = GUEST(second_inner);
        panel_label_node_set_word1(second_inner, 0);
        panel_label_node_set_index(second_inner, i);
        panel_label_node_set_word2(second_inner, 0);
        menu_node_install_state_channels(&MENU_PAYLOAD(node)->draw);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 264.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 264.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(base + 0x244 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x8D;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801986BC: create field-menu nodes 0x83 .. 0x86 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so each node is
 * published at retail +0x10 + 4 * id (retail +0x21C .. +0x228) as its task's guest address;
 * the node payload keeps its retail 0xC0 bytes, so the kinds' records at payload +0xBC
 * (0x0C bytes for status_equipment_panel_run, 0x1C for label_node_callback) are guest addresses (the decomp's
 * 8-byte pointer store there ran past the block); a kind's record keeps its retail size and
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates two status_equipment_panel_run nodes (0x83/0x84: a 0x0C-byte record from status_equipment_node_init(inner, i +
 * 15, -1), draw state ship_status_setup_state_by_mode(+0x74, i + 15)) and two label_node_callback label nodes
 * (0x85/0x86: a 0x1C-byte label record with slot byte and +0x10 i, mode 1, draw state
 * label_node_setup_style(+0x74, 1)); for each it then fills the payload's box defaults (the floats
 * +0x0C .. +0x38, +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes
 * +0x48/+0x49), publishes the node in the screen table and records its id at payload +0x04.
 */

void field_menu_create_nodes_83_86(void) {
    s32 *inner;
    s32 i;
    u8 *base;
    MenuPayload *payload;
    SkiesTask *node;

    base = MENU_BYTES;
    for (i = 0; i < 2; i++) {
        node = task_set_task(field_menu_root, status_equipment_panel_run);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x0C);
        payload->kind_data = GUEST(inner);
        status_equipment_node_init(inner, (s8)(i + 15), -1);
        ship_status_setup_state_by_mode(&MENU_PAYLOAD(node)->draw, i + 15);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 0.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 0.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(base + 0x21C + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x83;
    }

    for (i = 0; i < 2; i++) {
        s32 *second_inner;

        node = task_set_task(field_menu_root, label_node_callback);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        second_inner = arena_allocate_tracked(0x1C);
        payload->kind_data = GUEST(second_inner);
        second_inner[0] = 0;
        second_inner[2] = 0;
        second_inner[1] = 0;
        second_inner[3] = -1;
        *((u8 *)second_inner + 0x14) = i;
        second_inner[6] = 1;
        second_inner[4] = i;
        label_node_setup_style(&payload->draw, 1);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 0.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 0.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(base + 0x224 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x85;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801988F8: create field-menu node 0x82, a item_panel_run_list_node list --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the
 * node is published at retail +0x218 (node 0x82) as its task's guest address; the node
 * payload keeps its retail 0xC0 bytes, so the kind's 0x64-byte list state record at payload
 * +0xBC is a guest address (the decomp's 8-byte pointer store there ran past the block); a
 * kind's record keeps its retail size and offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates the node under the menu root with a 0xC0-byte payload and a 0x64-byte list state,
 * which skill_table_copy_pairs fills from eleven empty (-1, -1) entries, sets up the draw state with
 * item_panel_setup_grouped_state, then fills the payload's box defaults (the floats +0x0C .. +0x38,
 * +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49), publishes
 * the node in the screen table and records its id at payload +0x04.
 */

void field_menu_create_node_82(void) {
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    u8 *base;
    FieldMenuCreateNode82Table table;
    FieldMenuCreateNode82Pair *entry;
    s32 i;

    base = MENU_BYTES;
    node = task_set_task(field_menu_root, item_panel_run_list_node);
    TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
    payload = MENU_PAYLOAD(node);
    payload->shown = 0;
    inner = arena_allocate_tracked(0x64);
    payload->kind_data = GUEST(inner);
    entry = table.entries;
    for (i = 0; i != 11; i++) {
        entry->first = -1;
        entry->second = -1;
        entry++;
    }
    skill_table_copy_pairs(inner, table.entries);
    item_panel_setup_grouped_state(&MENU_PAYLOAD(node)->draw);

    payload->panel.target_x = 0.0f;
    payload->panel.target_y = 0.0f;
    payload->panel.x = 0.0f;
    payload->panel.y = 0.0f;
    payload->panel.top_right_x = 0.0f;
    payload->panel.top_right_y = 0.0f;
    payload->panel.bottom_right_x = 0.0f;
    payload->panel.bottom_right_y = 0.0f;
    payload->panel.step_x = 0.0f;
    payload->panel.step_y = 0.0f;
    payload->panel.half_width = 0.0f;
    payload->panel.half_height = 0.0f;
    payload->panel.slide_frames = 0;
    payload->panel.state = 0;
    payload->panel.delay = 0;
    payload->panel.dims = 0;
    payload->panel.brightness = 1.0f;
    payload->panel.unknown_38 = 1.0f;
    payload->panel.unknown_3C = 0;
    payload->panel.visible = 0;

    *(GuestPtr *)(base + 0x218) = GUEST(node);
    MENU_PAYLOAD(node)->id = 0x82;
}

/* --- 0x80198A0C: create field-menu nodes 0x9B and 0x9C, mode_label_node_task nodes --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout
 * (menu_payload.h), so each node is published at retail +0x10 + 4 * id (retail +0x27C and
 * +0x280) as its task's guest address; the node payload keeps its retail 0xC0 bytes, so the
 * kind's 8-byte record at payload +0xBC is a guest address (the decomp's 8-byte pointer
 * store there ran past the block); a kind's record keeps its retail size and offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Creates two nodes under the menu root, each with a 0xC0-byte payload and an 8-byte record
 * set by mode_label_node_init(inner, 1, variant 0x12/0x13), sets up the draw state with
 * party_panel_setup_state_by_variant(+0x74, variant), then fills the payload's box defaults (the floats +0x0C ..
 * +0x38, +0x3C/+0x40, the halfwords +0x4A .. +0x4E, +0x44 and the bytes +0x48/+0x49),
 * publishes the node in the screen table and records its id at payload +0x04.
 */

void field_menu_create_nodes_9b_9c(void) {
    s32 i;
    s32 variant;
    s32 type;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    u8 *base;

    base = MENU_BYTES;
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            variant = 0x12;
            type = 0x9B;
        } else {
            variant = 0x13;
            type = 0x9C;
        }

        node = task_set_task(field_menu_root, mode_label_node_task);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x08);
        payload->kind_data = GUEST(inner);
        mode_label_node_init(inner, 1, (s8)variant, 1.0f);
        party_panel_setup_state_by_variant(&MENU_PAYLOAD(node)->draw, (s8)variant, 1.0f);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 264.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 264.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(base + (type << 2) + 0x10) = GUEST(node);
        MENU_PAYLOAD(node)->id = type;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80198B80: create the two mode_label_node_task counter nodes, ids 0x05 and 0x1E --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the screen
 * table menu_screen_table its retail 0x360 bytes (menu_payload.h), so the kind's record at
 * payload +0xBC is stored as a guest address and the node word at retail +0x10 + 4 * id as
 * the node task's guest address (tasks live in MEM1); the table is addressed by its retail
 * byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Allocates two 0xC0 payloads, each with an 8-byte record at +0xBC set up by mode_label_node_init
 * and a draw state by party_panel_setup_state_by_variant (variants 0x0A/0x0B), fills the shared box defaults,
 * publishes the nodes as ids 0x05 and 0x1E and stores the id at payload +0x04.
 */

void field_menu_create_counter_nodes(void) {
    s32 i;
    s32 variant;
    s32 type;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    u8 *base;

    base = MENU_BYTES;
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            variant = 0x0A;
            type = 0x05;
        } else {
            variant = 0x0B;
            type = 0x1E;
        }

        node = task_set_task(field_menu_root, mode_label_node_task);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x08);
        payload->kind_data = GUEST(inner);
        mode_label_node_init(inner, 1, (s8)variant, 1.0f);
        party_panel_setup_state_by_variant(&MENU_PAYLOAD(node)->draw, (s8)variant, 1.0f);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 264.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 264.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(base + (type << 2) + 0x10) = GUEST(node);
        MENU_PAYLOAD(node)->id = type;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80198CF4: create the four mode_label_node_task nodes, ids 0x1A..0x1D --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the screen table
 * menu_screen_table its retail 0x360 bytes (menu_payload.h), so the kind's record at payload
 * +0xBC is stored as a guest address and the node word at retail +0x10 + 4 * id as the
 * node task's guest address (tasks live in MEM1); the table is addressed by its retail
 * byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Builds four nodes with an 8-byte record at +0xBC (mode_label_node_init(inner, i + 1, i + 6)) and
 * a draw state (party_panel_setup_state_by_variant, variant i + 6), stacks them 0x40 apart from lbl_8034B498 and
 * publishes them as ids 0x1A + i.
 */

void field_menu_create_nodes_1a_1d(void) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    f32 offset;

    for (i = 0; i < 4; i++) {
        node = task_set_task(field_menu_root, mode_label_node_task);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x08);
        payload->kind_data = GUEST(inner);
        ((void (*)(s32 *, s8, s8, f32))mode_label_node_init)((s32 *)inner, (s8)(i + 1), (s8)(i + 6), 1.0f);
        party_panel_setup_state_by_variant(&MENU_PAYLOAD(node)->draw, (s8)(i + 6), 1.0f);

        payload->panel.target_x = 0.0f;
        offset = 200.0f + (f32)(i * 0x40);
        payload->panel.target_y = offset;
        payload->panel.x = 0.0f;
        payload->panel.y = offset;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x78 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x1A;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80198E90: create the four mode_label_node_task nodes, ids 0x1F..0x22 --- */

/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the screen table
 * menu_screen_table its retail 0x360 bytes (menu_payload.h), so the kind's record at payload
 * +0xBC is stored as a guest address and the node word at retail +0x10 + 4 * id as the
 * node task's guest address (tasks live in MEM1); the table is addressed by its retail
 * byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Builds four nodes with an 8-byte record at +0xBC (mode_label_node_init(inner, i + 1, i)) and a
 * draw state (party_panel_setup_state_by_variant, variant i), stacks them 0x40 apart from lbl_8034B498 and
 * publishes them as ids 0x1F + i.
 */

void field_menu_create_nodes_1f_22(void) {
    s32 i;
    f32 y;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;

    for (i = 0; i < 4; i++) {
        node = task_set_task(field_menu_root, mode_label_node_task);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x08);
        payload->kind_data = GUEST(inner);
        ((void (*)(void *, s8, s8, f32))mode_label_node_init)(inner, i + 1, i, 1.0f);
        party_panel_setup_state_by_variant(&MENU_PAYLOAD(node)->draw, (s8)i, 1.0f);

        payload->panel.target_x = 0.0f;
        y = 200.0f + (f32)(i * 64);
        payload->panel.target_y = y;
        payload->panel.x = 0.0f;
        payload->panel.y = y;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x8C + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x1F;
    }
}

/* --- 0x80199024: create the five status_panel_node_task status-panel nodes per party member --- */

/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the screen
 * table menu_screen_table its retail 0x360 bytes (menu_payload.h), so the kind's record at
 * payload +0xBC is stored as a guest address and the node word at retail +0x10 + 4 * id as
 * the node task's guest address (tasks live in MEM1); the table is addressed by its retail
 * byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * For each of the (s8) party count (table +0x0C) rows, reads the member's flag from
 * game_progress + 0x328 and builds five nodes with a 0xB4-byte panel record at +0xBC
 * (status_panel_fill_member_record) and a draw state (status_panel_setup_state_by_mode), published as ids 6 + 5 * i + j.
 */

void field_menu_create_member_status_panels(void) {
    s32 i;
    s32 j;
    u8 *global;
    global = MENU_BYTES;
    for (i = 0; i < (s8)global[0xC]; i++) {
        u8 flag;
        flag = ((unsigned char *)&game_progress)[0x328 + i];
        for (j = 0; j < 5; j++) {
            SkiesTask *node;
            MenuPayload *payload;
            u8 *inner;
            node = task_set_task(field_menu_root, status_panel_node_task);
            TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
            payload = MENU_PAYLOAD(node);
            payload->shown = 0;
            inner = arena_allocate_tracked(0xB4);
            payload->kind_data = GUEST(inner);
            ((void (*)(void *, u8, s8, s8, s32))status_panel_fill_member_record)(inner, flag, (s8)i, (s8)j, 0);
            status_panel_setup_state_by_mode(payload, (s8)i, (s8)j, 1.0f);
            payload->panel.target_x = 320.0f;
            payload->panel.target_y = (f32)(i * 0x40);
            payload->panel.x = 320.0f;
            payload->panel.y = (f32)(i * 0x40);
            payload->panel.top_right_x = 0.0f;
            payload->panel.top_right_y = 0.0f;
            payload->panel.bottom_right_x = 0.0f;
            payload->panel.bottom_right_y = 0.0f;
            payload->panel.step_x = 0.0f;
            payload->panel.step_y = 0.0f;
            payload->panel.half_width = 0.0f;
            payload->panel.half_height = 0.0f;
            payload->panel.slide_frames = 0;
            payload->panel.state = 0;
            payload->panel.delay = 0;
            payload->panel.dims = 0;
            payload->panel.brightness = 1.0f;
            payload->panel.unknown_38 = 1.0f;
            payload->panel.unknown_3C = 0;
            payload->panel.visible = 0;
            *(GuestPtr *)(global + 0x10 + (6 + i * 5 + j) * 4) = GUEST(node);
            MENU_PAYLOAD(node)->id = 6 + i * 5 + j;
        }
    }
}

/* --- 0x801991EC: create the seven command_list_node_callback list nodes, ids 0x4F..0x55 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the screen table
 * menu_screen_table its retail 0x360 bytes (menu_payload.h), so the kind's record at payload
 * +0xBC is stored as a guest address and the node word at retail +0x10 + 4 * id as the
 * node task's guest address (tasks live in MEM1); the table is addressed by its retail
 * byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Builds seven nodes with a 0x64-byte list state at +0xBC (command_list_entry_init(inner, i, i - 1, 4,
 * 0)); node 0's draw state comes from command_list_setup_two_layer_state, the others' from command_list_setup_one_entry_state with the
 * preceding index. Published as ids 0x4F + i.
 */

void field_menu_create_nodes_4f_55(s32 member) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    MenuDraw *state;

    for (i = 0; i < 7; i++) {
        node = task_set_task(field_menu_root, command_list_node_callback);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x64);
        payload->kind_data = GUEST(inner);
        ((void (*)(void *, s8, s8, s8, s8))command_list_entry_init)(inner, (s8)i, (s8)(i - 1), 4, 0);
        state = &MENU_PAYLOAD(node)->draw;
        if (i == 0) {
            command_list_setup_two_layer_state(state, 0.0f);
        } else {
            command_list_setup_one_entry_state(inner, state, -0.5f, (s8)(i - 1));
        }

        payload->panel.target_x = 320.0f;
        payload->panel.target_y = 200.0f;
        payload->panel.x = 320.0f;
        payload->panel.y = 200.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 0;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x14C + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x4F;
    }
    (void)member;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8019936C: create the two mode_label_node_task nodes, ids 0x78..0x79 --- */

/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the screen table
 * menu_screen_table its retail 0x360 bytes (menu_payload.h), so the kind's record at payload
 * +0xBC is stored as a guest address and the node word at retail +0x10 + 4 * id as the
 * node task's guest address (tasks live in MEM1); the table is addressed by its retail
 * byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Builds two nodes with an 8-byte record at +0xBC (mode_label_node_init(inner, i + 1, i + 4)) and a
 * draw state (party_panel_setup_state_by_variant, variant i + 4), stacks them 0x40 apart from lbl_8034B498 and
 * publishes them as ids 0x78 + i.
 */

void field_menu_create_nodes_78_79(void) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    f32 y;

    for (i = 0; i < 2; i++) {
        node = task_set_task(field_menu_root, mode_label_node_task);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        payload = MENU_PAYLOAD(node);
        payload->shown = 0;
        inner = arena_allocate_tracked(0x08);
        payload->kind_data = GUEST(inner);
        ((void (*)(void *, s8, s8, f32))mode_label_node_init)(inner, i + 1, i + 4, 1.0f);
        party_panel_setup_state_by_variant(&MENU_PAYLOAD(node)->draw, (s8)(i + 4), 1.0f);

        payload->panel.target_x = 0.0f;
        y = 200.0f + (f32)(i * 64);
        payload->panel.target_y = y;
        payload->panel.x = 0.0f;
        payload->panel.y = y;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x1F0 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x78;
    }
}

/* --- 0x80199508: create the eight status_equipment_panel_run choice-panel nodes, ids 0x7A..0x81 --- */

/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the
 * screen table menu_screen_table its retail 0x360 bytes (menu_payload.h), so the kind's record
 * at payload +0xBC is stored as a guest address and the node word at retail +0x10 + 4 * id
 * as the node task's guest address (tasks live in MEM1); the table is addressed by its
 * retail byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Builds eight nodes with a 0x0C-byte record at +0xBC (status_equipment_node_init(inner, 5, i)) and a
 * draw state from ship_status_setup_state_by_mode(state, 5), and publishes them as ids 0x7A + i.
 */

void field_menu_create_nodes_7a_81(void) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;

    for (i = 0; i < 8; i++) {
        node = task_set_task(field_menu_root, status_equipment_panel_run);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        MENU_PAYLOAD(node)->shown = 0;
        inner = arena_allocate_tracked(0x0C);
        MENU_PAYLOAD(node)->kind_data = GUEST(inner);
        status_equipment_node_init(inner, 5, (s8)i);
        ship_status_setup_state_by_mode(&MENU_PAYLOAD(node)->draw, 5);
        payload = MENU_PAYLOAD(node);

        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 256.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 256.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;

        *(GuestPtr *)(MENU_BYTES + 0x1F8 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x7A;
    }
}

/* --- 0x80199678: create the twelve status_equipment_panel_run choice-panel nodes, ids 0x6C..0x77 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the
 * screen table menu_screen_table its retail 0x360 bytes (menu_payload.h), so the kind's record
 * at payload +0xBC is stored as a guest address and the node word at retail +0x10 + 4 * id
 * as the node task's guest address (tasks live in MEM1); the table is addressed by its
 * retail byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Builds twelve nodes with a 0x0C-byte record at +0xBC (status_equipment_node_init) and a draw state
 * (ship_status_setup_state_by_mode), one panel kind per index, and publishes them as ids 0x6C + i.
 */

/* Creates the twelve choice-panel nodes (callback status_equipment_panel_run) in slots
 * 0x6C..0x77, one panel kind per index.
 */
void field_menu_create_nodes_6c_77(void) {
    SkiesTask *node;
    MenuPayload *payload;
    MenuDraw *state;
    u8 *inner;
    s32 i;
    for (i = 0; i < 12; i++) {
        node = task_set_task(field_menu_root, status_equipment_panel_run);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        MENU_PAYLOAD(node)->shown = 0;
        inner = arena_allocate_tracked(0x0C);
        MENU_PAYLOAD(node)->kind_data = GUEST(inner);
        state = &MENU_PAYLOAD(node)->draw;
        switch (i) {
        case 0:
        case 2:
            status_equipment_node_init(inner, 1, -1);
            ship_status_setup_state_by_mode(state, 3);
            break;
        case 1:
        case 3:
            status_equipment_node_init(inner, 2, -1);
            ship_status_setup_state_by_mode(state, 4);
            break;
        case 4:
        case 5:
            status_equipment_node_init(inner, 7, -1);
            ship_status_setup_state_by_mode(state, 7);
            break;
        case 6:
        case 7:
            status_equipment_node_init(inner, 8, -1);
            ship_status_setup_state_by_mode(state, 8);
            break;
        case 8:
            status_equipment_node_init(inner, 9, -1);
            ship_status_setup_state_by_mode(state, 9);
            break;
        case 9:
            status_equipment_node_init(inner, 10, -1);
            ship_status_setup_state_by_mode(state, 10);
            break;
        case 10:
            status_equipment_node_init(inner, 13, -1);
            ship_status_setup_state_by_mode(state, 13);
            break;
        case 11:
            status_equipment_node_init(inner, 14, -1);
            ship_status_setup_state_by_mode(state, 14);
            break;
        }
        payload = MENU_PAYLOAD(node);
        payload->panel.target_x = 0.0f;
        payload->panel.target_y = 256.0f;
        payload->panel.x = 0.0f;
        payload->panel.y = 256.0f;
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 0;
        payload->panel.brightness = 1.0f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;
        /* slot 0x6C + i, recorded as the payload id */
        *(GuestPtr *)(MENU_BYTES + 0x1C0 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i + 0x6C;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801998B8: create the status_equipment_panel_run mode-four node, id 4 --- */

/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the screen table menu_screen_table
 * its retail 0x360 bytes (menu_payload.h), so the kind's record at payload +0xBC is stored
 * as a guest address and the node word at retail +0x10 + 4 * id as the node task's guest
 * address (tasks live in MEM1); the table is addressed by its retail byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Builds one node with a 0x0C-byte record at +0xBC (status_equipment_node_init(inner, 0, -1)) and the
 * ship_status_setup_line_state draw state, and publishes it as id 4.
 */

void field_menu_create_node_4(void) {
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;

    node = task_set_task(field_menu_root, status_equipment_panel_run);
    TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
    MENU_PAYLOAD(node)->shown = 0;
    inner = arena_allocate_tracked(0x0C);
    MENU_PAYLOAD(node)->kind_data = GUEST(inner);
    status_equipment_node_init(inner, 0, -1);
    ship_status_setup_line_state(&MENU_PAYLOAD(node)->draw);
    payload = MENU_PAYLOAD(node);

    payload->panel.target_x = 0.0f;
    payload->panel.target_y = 256.0f;
    payload->panel.x = 0.0f;
    payload->panel.y = 256.0f;
    payload->panel.top_right_x = 0.0f;
    payload->panel.top_right_y = 0.0f;
    payload->panel.bottom_right_x = 0.0f;
    payload->panel.bottom_right_y = 0.0f;
    payload->panel.step_x = 0.0f;
    payload->panel.step_y = 0.0f;
    payload->panel.half_width = 0.0f;
    payload->panel.half_height = 0.0f;
    payload->panel.slide_frames = 0;
    payload->panel.state = 0;
    payload->panel.delay = 0;
    payload->panel.dims = 1;
    payload->panel.brightness = 0.7f;
    payload->panel.unknown_38 = 1.0f;
    payload->panel.unknown_3C = 0;
    payload->panel.visible = 0;

    *(GuestPtr *)(MENU_BYTES + 0x20) = GUEST(node);
    MENU_PAYLOAD(node)->id = 4;
}

/* --- 0x801999B4: create one party_panel_node_callback member node per party slot --- */

/*
 * Departure from the decomp: the node's payload keeps its retail 0xC0-byte layout and the screen table
 * menu_screen_table its retail 0x360 bytes (menu_payload.h), so the kind's record at payload
 * +0xBC is stored as a guest address and the node word at retail +0x10 + 4 * id as the
 * node task's guest address (tasks live in MEM1); the table is addressed by its retail
 * byte offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * For each of the (s8) party count (table +0x0C) slots, builds a node with a 0x20-byte
 * member record at +0xBC (party_panel_init_member_record) and a draw state (party_panel_setup_typed_state), stacked 0x40 apart,
 * and publishes it as id i.
 */

/* Creates one member node (callback party_panel_node_callback) per party slot, stacked
 * 64 units apart, in node slots 0..count-1.
 */
void field_menu_create_member_nodes(void) {
    s32 i;
    SkiesTask *node;
    MenuPayload *payload;
    u8 *inner;
    u8 flag;
    u8 *global;
    global = MENU_BYTES;
    /* menu_screen_table[0x0C]: party-slot count */
    for (i = 0; i < (s8)global[0xC]; i++) {
        /* member id in party slot i */
        flag = ((unsigned char *)&game_progress)[0x328 + i];
        node = task_set_task(field_menu_root, party_panel_node_callback);
        TASK_SLOT0(node) = arena_allocate_tracked(0xC0);
        MENU_PAYLOAD(node)->shown = 0;
        inner = arena_allocate_tracked(0x20);
        MENU_PAYLOAD(node)->kind_data = GUEST(inner);
        party_panel_init_member_record(inner, flag, 1.0f);
        party_panel_setup_typed_state(&MENU_PAYLOAD(node)->draw, flag, 1.0f, (s8)i);
        payload = MENU_PAYLOAD(node);
        payload->panel.target_x = 0.0f;
        payload->panel.target_y = (f32)(i * 0x40);
        payload->panel.x = 0.0f;
        payload->panel.y = (f32)(i * 0x40);
        payload->panel.top_right_x = 0.0f;
        payload->panel.top_right_y = 0.0f;
        payload->panel.bottom_right_x = 0.0f;
        payload->panel.bottom_right_y = 0.0f;
        payload->panel.step_x = 0.0f;
        payload->panel.step_y = 0.0f;
        payload->panel.half_width = 0.0f;
        payload->panel.half_height = 0.0f;
        payload->panel.slide_frames = 0;
        payload->panel.state = 0;
        payload->panel.delay = 0;
        payload->panel.dims = 1;
        payload->panel.brightness = 0.7f;
        payload->panel.unknown_38 = 1.0f;
        payload->panel.unknown_3C = 0;
        payload->panel.visible = 0;
        *(GuestPtr *)(global + 0x10 + i * 4) = GUEST(node);
        MENU_PAYLOAD(node)->id = i;
    }
}

/* --- 0x80199B60: fill the screen table's party descriptor --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail 0x360-byte layout (menu_payload.h), so the
 * descriptor words +0x00/+0x04/+0x08 hold the guest addresses of the party's member indices
 * (game_progress + 0x328), ship record (game_progress + 0x1568) and party record
 * (party_derived_stats + 0x2DC), which keep their retail layouts; the decomp's 8-byte pointers put
 * the count at host +0x18, where the node words are.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Copies the party count byte party_derived_stats[0x2D4] to +0x0C and stores the three addresses
 * at +0x00, +0x04 and +0x08.
 */

void field_menu_fill_party_descriptor(void) {
    menu_screen_table.count_0C = ((u8 *)&party_derived_stats)[0x2d4];
    menu_screen_table.members_00 = GUEST(&((unsigned char *)&game_progress)[0x328]);
    menu_screen_table.ship_04 = GUEST(&((unsigned char *)&game_progress)[0x1568]);
    menu_screen_table.record_08 = GUEST(&((u8 *)&party_derived_stats)[0x2dc]);
}

/* --- 0x80199B9C: set a panel record's brightness --- */

/*
 * panel_record_set_brightness: set a panel record's brightness.
 *
 * Game: sets the colour scale a window's sprites are drawn with (PanelRecord, panel_record.h).
 * In: the panel record and the value(s).
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void panel_record_set_brightness(PanelRecord *record, float scale) {
    record->brightness = scale;
}

/* --- 0x80199BA4: set whether a panel record dims --- */

/*
 * panel_record_set_dimming: set whether a panel record dims.
 *
 * Game: says whether opening and closing the window also brighten and dim it.
 * In: the panel record and the value(s).
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void panel_record_set_dimming(PanelRecord *record, int enabled_wide) { unsigned char enabled = (unsigned char)enabled_wide; /* skies: narrowed on entry, as on PowerPC */
    record->dims = enabled;
}

/* --- 0x80199BAC: set a panel record's position --- */

/* Stores a float pair at record +0x04/+0x08 (node payload +0x0C/+0x10
 * when the record is payload + 8).
 */
/*
 * panel_record_set_position: set a panel record's position.
 *
 * Game: stores the x and y at +0x04/+0x08 of a panel record.
 * In: the panel record and the value(s).
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void panel_record_set_position(PanelRecord *record, float x, float y) {
    record->x = x;
    record->y = y;
}

/* --- 0x80199BB8: set a panel record's target position --- */

/* Stores a float pair at record +0x0C/+0x10 (node payload +0x14/+0x18
 * when the record is payload + 8).
 */
/*
 * panel_record_set_target: set a panel record's target position.
 *
 * Game: stores the target x and y at +0x0C/+0x10 of a panel record.
 * In: the panel record and the value(s).
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void panel_record_set_target(PanelRecord *record, float x, float y) {
    record->target_x = x;
    record->target_y = y;
}

/* --- 0x80199BC4: draw a menu node's sprite layers --- */

#define GROUP(words, i) ((MenuNodeDrawSpriteLayersText *)HOST(((GuestPtr *)HOST(words))[i]))

#define OFFSETS(pairs) ((f32 *)HOST(pairs))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the node
 * payload keeps its retail 0xC0-byte layout and its draw state at +0x74 the retail MenuDraw
 * layout (menu_payload.h), so the three layers' word and pair arrays (+0x94/+0x98,
 * +0xA0/+0xA4, +0xAC/+0xB0) are guest addresses read through HOST(), each word is a sprite
 * group's guest address (sprite.h), and so is the title group at +0xB8; the decomp's 8-byte
 * pointers put the layers from host +0x98 and the title at host +0xE0, past the block. The
 * draw mode (+0x7C) and render-state flags (+0x80) are 32-bit scalars.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Sets up the render context with the flags (mode 1 also sets words 7/8 to 8/10), draws the
 * title group at (+0x34, +0x38) with sprite_group_draw_quads_default, then the third layer (labels), the first
 * (items) and the second (values, sprite_group_emit_menu), each group placed at (+0x2C, +0x30) plus
 * its pair and drawn 10 depth units apart, and restores the render context.
 */

/* Entry i of a layer's word array: a sprite group. */
/* A layer's pair array. */

void menu_node_draw_sprite_layers(MenuPayload *menu)
{
    MenuNodeDrawSpriteLayersContext context;
    f32 depth = menu->panel.brightness;
    s32 i;

    draw_context_init_default(&context);
    context.words[2] |= menu->draw.render_flags;
    if (menu->draw.mode == 1) {
        context.words[7] = 8;
        context.words[8] = 10;
    }
    draw_context_push(&context);
    if (menu->draw.group != 0) {
        ((MenuNodeDrawSpriteLayersText *)HOST(menu->draw.group))->x_14 = menu->panel.bottom_right_x;
        ((MenuNodeDrawSpriteLayersText *)HOST(menu->draw.group))->y_18 = menu->panel.bottom_right_y;
        sprite_group_draw_quads_default(HOST(menu->draw.group), menu->draw.render_flags, menu->draw.mode, 1, menu->draw.depth - 0.05f, menu->draw.auxiliary_04, depth, menu->draw.alpha + menu->draw.alpha_offset);
    }
    for (i = 0; i < menu->draw.third.count; i++) {
        GROUP(menu->draw.third.groups, i)->x_14 = menu->panel.top_right_x + OFFSETS(menu->draw.third.offsets)[i * 2];
        GROUP(menu->draw.third.groups, i)->y_18 = menu->panel.top_right_y + OFFSETS(menu->draw.third.offsets)[i * 2 + 1];
        sprite_group_draw_quads_default(GROUP(menu->draw.third.groups, i), menu->draw.render_flags, menu->draw.mode, 0, 10.0f * (f32)i + menu->draw.depth, menu->draw.auxiliary_04, depth, menu->draw.alpha + menu->draw.alpha_offset);
    }
    for (i = 0; i < menu->draw.first.count; i++) {
        GROUP(menu->draw.first.groups, i)->x_14 = menu->panel.top_right_x + OFFSETS(menu->draw.first.offsets)[i * 2];
        GROUP(menu->draw.first.groups, i)->y_18 = menu->panel.top_right_y + OFFSETS(menu->draw.first.offsets)[i * 2 + 1];
        sprite_group_draw_quads_default(GROUP(menu->draw.first.groups, i), menu->draw.render_flags, menu->draw.mode, 1, 10.0f * (f32)i + (10.0f * (f32)menu->draw.third.count + menu->draw.depth), menu->draw.auxiliary_04, depth, menu->draw.alpha + menu->draw.alpha_offset);
    }
    for (i = 0; i < menu->draw.second.count; i++) {
        GROUP(menu->draw.second.groups, i)->x_14 = menu->panel.top_right_x + OFFSETS(menu->draw.second.offsets)[i * 2];
        GROUP(menu->draw.second.groups, i)->y_18 = menu->panel.top_right_y + OFFSETS(menu->draw.second.offsets)[i * 2 + 1];
        sprite_group_emit_menu(GROUP(menu->draw.second.groups, i), menu->draw.render_flags, menu->draw.mode, 10.0f * (f32)i + (10.0f * (f32)(menu->draw.third.count + menu->draw.first.count) + menu->draw.depth), menu->draw.auxiliary_04, depth, menu->draw.alpha + menu->draw.alpha_offset);
    }
    draw_context_pop(0);
    draw_context_reapply_full();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80199F38: step a node's panel record --- */

/*
 * node_panel_record_step: step a node's panel record.
 *
 * Game: the menu nodes advance their window animation once a frame through this.
 * In: payload (the panel record).
 * Out: none.
 * Side effects: panel_record_step.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void node_panel_record_step(PanelRecord *record) {
    panel_record_step(record);
}

/* --- 0x80199F58: free a menu node's record and draw layers --- */

/*
 * Departure from the decomp: the
 * node payload keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at
 * +0xBC and the three layers' word and pair arrays (+0x94/+0x98, +0xA0/+0xA4, +0xAC/+0xB0,
 * draw state +0x20/+0x2C/+0x38) are guest addresses, freed through HOST(); the decomp's
 * 8-byte pointers put the record at host +0xC0, past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Frees the record at +0xBC when it is non-null, then for each layer whose signed count
 * (+0x9C, +0xA8, +0xB4) is positive clears the count and frees its two arrays.
 */

void menu_node_free_record(MenuPayload *state) {
    if (state->kind_data != 0) {
        arena_free_list0_clone(HOST(state->kind_data));
    }
    if (state->draw.first.count > 0) {
        state->draw.first.count = 0;
        arena_free_list0_clone(HOST(state->draw.first.groups));
        arena_free_list0_clone(HOST(state->draw.first.offsets));
    }
    if (state->draw.third.count > 0) {
        state->draw.third.count = 0;
        arena_free_list0_clone(HOST(state->draw.third.groups));
        arena_free_list0_clone(HOST(state->draw.third.offsets));
    }
    if (state->draw.second.count > 0) {
        state->draw.second.count = 0;
        arena_free_list0_clone(HOST(state->draw.second.groups));
        arena_free_list0_clone(HOST(state->draw.second.offsets));
    }
}

/* --- 0x80199FFC: set one entry of a draw-state layer --- */

#define WORDS(address) ((u32 *)HOST(address))

#define PAIRS(address) ((MenuPair *)HOST(address))

/*
 * Departure from the decomp: the draw
 * state at payload +0x74 keeps its retail 0x48-byte layout (MenuDraw, menu_payload.h), so
 * each layer's word and pair arrays (+0x20/+0x24, +0x2C/+0x30, +0x38/+0x3C) are guest
 * addresses of heap blocks (menu_draw_state_allocate_layers), read through HOST(); the decomp's 8-byte pointers
 * put the third and second layers at host +0x38 and +0x50. The stored value is a sprite
 * group's guest address (callers pass GUEST(sprite_file_find_group(...))), kept as a u32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Mode 0 stores the value and the (first, second) pair at entry `index` of the first layer
 * (+0x20/+0x24), mode 1 of the third (+0x2C/+0x30), mode 2 of the second (+0x38/+0x3C);
 * other modes change nothing. Returns the value.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

u32 menu_draw_state_set_layer_entry(MenuDraw* state, int index_wide, u32 value, int first_wide, int second_wide, int mode_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s8 index = (s8)index_wide;
    s16 first = (s16)first_wide;
    s16 second = (s16)second_wide;
    s8 mode = (s8)mode_wide;
    switch (mode) {
    case 0:
        WORDS(state->first.groups)[index] = value;
        PAIRS(state->first.offsets)[index].x = first;
        PAIRS(state->first.offsets)[index].y = second;
        break;
    case 1:
        WORDS(state->third.groups)[index] = value;
        PAIRS(state->third.offsets)[index].x = first;
        PAIRS(state->third.offsets)[index].y = second;
        break;
    case 2:
        WORDS(state->second.groups)[index] = value;
        PAIRS(state->second.offsets)[index].x = first;
        PAIRS(state->second.offsets)[index].y = second;
        break;
    }
    return value;
}

/* --- 0x8019A15C: allocate a draw state's three layers --- */

/*
 * Departure from the decomp: the draw
 * state at payload +0x74 keeps its retail 0x48-byte layout (MenuDraw, menu_payload.h), so
 * each layer's word and pair arrays are stored as the guest addresses of their heap blocks
 * (+0x20/+0x24, +0x2C/+0x30, +0x38/+0x3C) and the counts stay at +0x28/+0x34/+0x40; the
 * decomp's 8-byte pointers moved the counts to host +0x30/+0x48/+0x60, past the payload.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Stores the first, third and second counts at +0x28, +0x34 and +0x40; for each positive
 * count allocates a word array (4 bytes per entry) and a pair array (8 bytes per entry).
 * Non-positive counts allocate nothing.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void menu_draw_state_allocate_layers(MenuDraw* state, int first_wide, int second_wide, int third_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s8 first = (s8)first_wide;
    s8 second = (s8)second_wide;
    s8 third = (s8)third_wide;
    state->first.count = first;
    if (first > 0) {
        state->first.groups = GUEST(((void* (*)(u32))arena_allocate_tracked)(first * 4));
        state->first.offsets = GUEST(((void* (*)(u32))arena_allocate_tracked)(first * 8));
    }

    state->third.count = third;
    if (third > 0) {
        state->third.groups = GUEST(((void* (*)(u32))arena_allocate_tracked)(third * 4));
        state->third.offsets = GUEST(((void* (*)(u32))arena_allocate_tracked)(third * 8));
    }

    state->second.count = second;
    if (second > 0) {
        state->second.groups = GUEST(((void* (*)(u32))arena_allocate_tracked)(second * 4));
        state->second.offsets = GUEST(((void* (*)(u32))arena_allocate_tracked)(second * 8));
    }
}

/* --- 0x8019A21C: the next enabled entry of a menu mask --- */

/*
 * menu_mask_next_enabled: the next enabled entry of a menu mask.
 *
 * Game: moves a cursor to the next choice that is enabled, forward or back, wrapping round; stays
 *   put when no other is enabled.
 * In: mask (one bit per entry), direction (1 or -1), current, an unused argument, limit (the last
 *   index).
 * Out: the new index.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
u32 menu_mask_next_enabled(u32 mask, int direction, int current, int unused, int limit)
{
    u32 initial_active;
    int initial_candidate;

    initial_candidate = current + direction;
    initial_active = mask & (1U << initial_candidate);

    initial_active = (u32)(-initial_active | initial_active) >> 31;
    if (initial_active != 0) {
        return initial_candidate;
    }

    if (direction > 0) {
        u32 active;
        int candidate;
        int index;

        index = current;
        while (index < limit) {
            candidate = current + direction * ((index - current) + 1);
            active = mask & (1U << candidate);
            active = (u32)(-active | active) >> 31;
            if (active != 0) {
                return candidate;
            }
            index++;
        }
        if (index < limit) {
            return mask;
        }
        index = 0;
        while (index < current) {
            if (mask & (1U << (index * direction))) {
                return index;
            }
            index++;
        }
        if (index >= current) {
            return current;
        }
        return mask;
    }

    {
        u32 active;
        int candidate;
        int index;

        index = current;
        while (index > 0) {
            candidate = current + direction * ((current - index) + 1);
            active = mask & (1U << candidate);
            active = (u32)(-active | active) >> 31;
            if (active != 0) {
                return candidate;
            }
            index--;
        }
        if (index > 0) {
            return mask;
        }
        index = limit;
        while (index > current) {
            if (mask & (1U << index)) {
                return index;
            }
            index--;
        }
        if (index <= current) {
            return current;
        }
        return mask;
    }
}

/* --- 0x8019A374: draws a signed eight-digit number right-aligned at (x, y) with leading-zero suppression --- */

/* Draws a signed eight-digit number right-aligned at (x, y) with leading-zero suppression. */
void menu_draw_eight_digit_number(s32 value, u32 color, int style_wide, f32 x, f32 y, f32 z)
{ s8 style = (s8)style_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 d6;
    s32 d5;
    s32 d4;
    s32 d3;
    s32 d2;
    s32 d1;
    s32 d0;
    s32 unused; /* never assigned; menu_draw_digit_glyph ignores its first argument */
    s8 first;
    s32 suppress;
    s32 n;
    s32 d7;
    f32 saved;
    MenuNodeDrawSpriteLayersContext context;

    draw_context_init_default(&context);
    draw_context_push(&context);
    suppress = 1;
    first = -1;
    n = value;
    if (value < 0) {
        n = -value;
    }
    /* Eight decimal places; the billions and hundred-millions are dropped. */
    d7 = n % 1000000000 % 100000000 / 10000000;
    d6 = n % 1000000000 % 100000000 % 10000000 / 1000000;
    d5 = n % 1000000000 % 100000000 % 10000000 % 1000000 / 100000;
    d4 = n % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 / 10000;
    d3 = n % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 % 10000 / 1000;
    d2 = n % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 % 10000 % 1000 / 100;
    d1 = n % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 % 10000 % 1000 % 100 / 10;
    d0 = n % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 % 10000 % 1000 % 100 % 10;
    if (d7 > 0) {
        suppress = 0;
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d7, 7, color, style, x, y, z);
        if (first == -1) {
            first = 7;
        }
    } else if (suppress != 1) {
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d7, 7, color, style, x, y, z);
        if (first == -1) {
            first = 7;
        }
    }
    if (d6 > 0) {
        suppress = 0;
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d6, 6, color, style, x, y, z);
        if (first == -1) {
            first = 6;
        }
    } else if (suppress != 1) {
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d6, 6, color, style, x, y, z);
        if (first == -1) {
            first = 6;
        }
    }
    if (d5 > 0) {
        suppress = 0;
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d5, 5, color, style, x, y, z);
        if (first == -1) {
            first = 5;
        }
    } else if (suppress != 1) {
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d5, 5, color, style, x, y, z);
        if (first == -1) {
            first = 5;
        }
    }
    if (d4 > 0) {
        suppress = 0;
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d4, 4, color, style, x, y, z);
        if (first == -1) {
            first = 4;
        }
    } else if (suppress != 1) {
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d4, 4, color, style, x, y, z);
        if (first == -1) {
            first = 4;
        }
    }
    if (d3 > 0) {
        suppress = 0;
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d3, 3, color, style, x, y, z);
        if (first == -1) {
            first = 3;
        }
    } else if (suppress != 1) {
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d3, 3, color, style, x, y, z);
        if (first == -1) {
            first = 3;
        }
    }
    if (d2 > 0) {
        suppress = 0;
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d2, 2, color, style, x, y, z);
        if (first == -1) {
            first = 2;
        }
    } else if (suppress != 1) {
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d2, 2, color, style, x, y, z);
        if (first == -1) {
            first = 2;
        }
    }
    if (d1 > 0) {
        suppress = 0;
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d1, 1, color, style, x, y, z);
        if (first == -1) {
            first = 1;
        }
    } else if (suppress != 1) {
        ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d1, 1, color, style, x, y, z);
        if (first == -1) {
            first = 1;
        }
    }
    ((void (*)(s32, s32, int, u32, int, f32, f32, f32))menu_draw_digit_glyph)(unused, d0, 0, color, style, x, y, z);
    if (first == -1) {
        first = 0;
    }
    if (value < 0) {
        saved = text_style_get_depth();
        text_style_set_depth(z);
        text_colour_stack_push();
        text_style_set_colour(color);
        switch (style) {
        case 0:
            text_queue_at_position((s32)(x + (f32)((s8)(first + 1) * -12)), (s32)(y - 4.0f), "-");
            break;
        case 1:
            text_queue_at_position((s32)(2.0f + (x + (f32)((s8)(first + 1) * -14))), (s32)(y - 4.0f), "-");
            break;
        }
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
    }
    draw_context_pop(0);
    draw_context_reapply_full();
}

/* --- 0x8019AA18: draw one digit glyph --- */

#define MATERIAL(glyph) ((MenuDrawDigitGlyphMaterial *)HOST((glyph)->material_04))

/*
 * Departure from the decomp: the glyph is a sprite
 * group (sequence_panel_digit_group, sequence_panel_digit_group_second) at retail layout (src/game/include/sprite.h), so its entries
 * word (+0x04) is a guest address, read through HOST(); the decomp's view declared it a
 * pointer, which put the origin at host +0x1C/+0x20. The two lookups return the group as a
 * pointer, which the decomp declared u32 and truncated.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * Draws one digit glyph at column `column` to the left of x. The first
 * parameter is never read: it is overwritten with the fetched glyph (callers
 * pass an unassigned value). Retail colours the glyph as that parameter's web
 * (a judgment call).
 */
void menu_draw_digit_glyph(MenuDrawDigitGlyphGlyph *glyph, s32 digit, int column_wide, u32 color, int style_wide,
                 f32 x, f32 y, f32 depth)
{
    s8 column = (s8)column_wide; s8 style = (s8)style_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 previous;

    switch (style) {
    case 0:
        glyph = sequence_panel_digit_group_second(digit);
        glyph->x_14 = x + (f32)(column * -12);
        break;
    case 1:
        glyph = sequence_panel_digit_group(digit);
        glyph->x_14 = x + (f32)(column * -14);
        break;
    default:
        glyph = sequence_panel_digit_group_second(digit);
        glyph->x_14 = x + (f32)(column * -12);
        break;
    }
    glyph->y_18 = y;
    previous = MATERIAL(glyph)->color_14;
    MATERIAL(glyph)->color_14 = color;
    sprite_group_emit_menu(glyph, 0, 0, depth, 0.0f, 1.0f, 1.0f);
    MATERIAL(glyph)->color_14 = previous;
}
