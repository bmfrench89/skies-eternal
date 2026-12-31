/*
 * node_ship_status: the status and equipment panel nodes, the ship status panel and the crew stat panels.
 */

#include "menu_payload.h"
#include "guest.h"
#include "menu_page.h"

typedef unsigned int u32;

typedef unsigned char u8;
typedef float f32;
typedef signed short s16;
typedef signed int s32;
typedef signed char s8;

typedef struct PanelLabelDrawMode {
    s32 mode_00;
} PanelLabelDrawMode;

typedef struct PanelLabelDrawEntry12 {
    char pad_00[8];
    void *text_08;
} PanelLabelDrawEntry12;

typedef struct PanelLabelDrawText3 {
    void *text_00;
    void *text_04;
    void *text_08;
} PanelLabelDrawText3;

typedef struct PanelLabelDrawEntry40 {
    GuestPtr text_00; /* const char * */
    char pad_04[0x24];
} PanelLabelDrawEntry40;

typedef struct DiscoveryNamesPrintPageEntry {
    GuestPtr text_00; /* const char * */
    u8 pad_04[0x24];
} DiscoveryNamesPrintPageEntry;

typedef struct PanelLabelDrawListPageEntry {
    u32 field_00;
    u32 bitmap_04;
    const char *text_08;
} PanelLabelDrawListPageEntry;

typedef struct MenuNodeDrawObjectMarkerArgs {
    f32 depth_00;
    s16 x_04;
    s16 y_06;
    f32 alpha_08;
    f32 rgb_0C;
} MenuNodeDrawObjectMarkerArgs;

typedef struct {
    int value;
    u8 flag;
} StatusEquipmentNodeInitUnk;

typedef struct Choice {
    u32 type;
    s8 index;
} Choice;

typedef struct Data {
    int active;
    int kind;
    u8 animation[0xB4];
    GuestPtr choice;
} Data;

typedef struct State {
    u8 pad[0x18];
    s16 ids[8];
} State;

typedef struct ShipStatusDrawPanelText {
    u8 pad_00[0x14];
    f32 x_14;
    f32 y_18;
} ShipStatusDrawPanelText;

typedef struct ShipStatusDrawPanelMenu {
    u8 pad_00[0x2C];
    f32 x_2C;
    f32 y_30;
    u8 pad_34[0x3C - 0x34];
    f32 depth_3C;
    u8 pad_40[0x74 - 0x40];
    f32 base_74;
    f32 left_78;
    u32 flags_7C;
    u32 flags_80;
    u8 pad_84[0x8C - 0x84];
    f32 width_8C;
    f32 extra_90;
} ShipStatusDrawPanelMenu;

typedef struct ShipStatusDrawPanelRecord {
    u8 pad_00[0x20];
    s32 value_20;
} ShipStatusDrawPanelRecord;

typedef struct CrewStatPanelDrawOwner {
    u8 pad_00[0x8];
    s32 table_08;
} CrewStatPanelDrawOwner;

typedef struct CrewStatPanelDrawPartPreviewPanel {
    u8 pad_00[0x2C];
    f32 x_2C;
    f32 y_30;
    u8 pad_34[0x8];
    f32 scale_3C;
    u8 pad_40[0x34];
    f32 layer_74;
    f32 depth_78;
    u32 arg_7C;
    u32 arg_80;
    u8 pad_84[0x8];
    f32 offset_8C;
    f32 amount_90;
} CrewStatPanelDrawPartPreviewPanel;

typedef struct CrewStatPanelDrawPartPreviewValues {
    u8 pad_00[0x4];
    s16 first_04;
    s16 second_06;
    s16 fourth_08;
    u8 pad_0A[0x10];
    s16 third_1A;
} CrewStatPanelDrawPartPreviewValues;

typedef struct CrewStatPanelDrawPartPreviewSlots {
    s32 active;
    s32 preview;
} CrewStatPanelDrawPartPreviewSlots;

typedef struct CrewStatPanelDrawPartPreviewSnapshot {
    s16 first;
    s16 second;
    s16 fourth;
    s16 third;
} CrewStatPanelDrawPartPreviewSnapshot;

typedef struct CrewStatPanelDrawPartPreviewEntry {
    u8 pad_00[0x10];
    s32 slot_10;
} CrewStatPanelDrawPartPreviewEntry;

typedef struct CrewStatPanelDrawPartPreviewWindow {
    u8 pad_00[0x24];
    MenuPayload *data_24;
} CrewStatPanelDrawPartPreviewWindow;

typedef struct CrewStatPanelDrawPartPreviewConfig {
    u8 pad_000[0x61C];
    s32 member_61C;
    u8 pad_620[0x74];
    s32 window_694;
} CrewStatPanelDrawPartPreviewConfig;

typedef struct StatusDrawFourValueRowPanel {
    u8 pad_00[0x2C];
    f32 x_2C;
    f32 y_30;
    u8 pad_34[0x40];
    f32 depth_74;
} StatusDrawFourValueRowPanel;

typedef struct ShipAccessoryDrawRowPayload {
    u8 pad_00[0x2C];
    f32 x_2C;
    f32 y_30;
    u8 pad_34[8];
    f32 depth_3C;
    u8 pad_40[0x34];
    f32 scale_74;
    f32 z_78;
    u32 data_7C;
    u32 data_80;
    u8 pad_84[8];
    f32 width_8C;
    f32 height_90;
} ShipAccessoryDrawRowPayload;

typedef struct ShipPartDrawStatColumnsPanel {
    u8 pad_00[4];
    s32 kind_04;
    u8 pad_08[0x24];
    f32 x_2C;
    f32 y_30;
    u8 pad_34[0x40];
    f32 layer_74;
} ShipPartDrawStatColumnsPanel;

typedef struct ShipPartDrawStatColumnsEquipment {
    u8 pad_00[0x14];
    s16 stat_14;
    s16 stat_16;
    s8 stat_18;
    s8 stat_19;
    u8 pad_1A[0xA];
} ShipPartDrawStatColumnsEquipment;

typedef struct ShipPartDrawStatColumnsLoadout {
    u8 pad_00[0x18];
    s16 equipment_18[5];
} ShipPartDrawStatColumnsLoadout;

typedef struct ShipPartDrawStatColumnsConfig {
    u8 pad_000[0x52C];
    s32 slot_52C;
} ShipPartDrawStatColumnsConfig;

typedef struct ShipPartDrawRowObject {
    s32 field_00;
    s32 field_04;
    u8 pad_08[0x24];
    f32 field_2C;
    f32 field_30;
    u8 pad_34[8];
    f32 field_3C;
    u8 pad_40[0x34];
    f32 field_74;
    f32 field_78;
    u32 field_7C;
    u32 field_80;
    u8 pad_84[8];
    f32 field_8C;
    f32 field_90;
} ShipPartDrawRowObject;

typedef struct Equipment { char name[18]; s8 kind; u8 pad[17]; } Equipment;

typedef struct Sprite { u8 pad[0x14]; f32 x; f32 y; } Sprite;

typedef struct CrewStatPanelDrawShipPartPreviewSlots {
    u8 pad_00[0x22];
    s16 slots_22[1];
} CrewStatPanelDrawShipPartPreviewSlots;

typedef struct ShipStatusDrawLinePayload {
    char pad_00[0x2C];
    f32 x_2C;
    f32 y_30;
    char pad_34[0x40];
    f32 offset_74;
} ShipStatusDrawLinePayload;

_Static_assert(sizeof(PanelLabelDrawEntry40) == 0x28, "a discovery entry is 0x28 retail bytes");
_Static_assert(sizeof(DiscoveryNamesPrintPageEntry) == 0x28, "a discovery entry is 0x28 retail bytes");
_Static_assert(sizeof(Data) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");
_Static_assert(sizeof(CrewStatPanelDrawOwner) == 0x0C, "the choice record is 0x0C bytes");
_Static_assert(sizeof(CrewStatPanelDrawPartPreviewPanel) == 0x94, "the panel view keeps retail offsets");
_Static_assert(__builtin_offsetof(ShipPartDrawRowObject, field_80) == 0x80, "the render-state flags are retail +0x80");

extern char discovery_names_print_page_number_format1[];
extern ShipPartDrawStatColumnsEquipment ship_cannon_records[];
extern const char ship_accessory_records[];
extern void *panel_label_second_lines[];
extern PanelLabelDrawEntry12 panel_labels[];
extern char menu_empty_name[];
extern PanelLabelDrawEntry40 discovery_entries[];
extern PanelLabelDrawText3 item_texts[];
extern u8 menu_page_records[];
extern void* field_menu_sprites0;
extern void *field_menu_sprites2;
extern void* field_menu_sprites3;
extern SkiesTask *field_menu_root;
extern int reset_in_progress;
extern char crew_stat_panel_draw_ship_part_preview_text[2];

extern f32 marker_frame_draw_small(MenuNodeDrawObjectMarkerArgs *args);
extern f32 marker_frame_draw_small_twin(MenuNodeDrawObjectMarkerArgs *args);
extern f32 marker_frame_draw_large(MenuNodeDrawObjectMarkerArgs *args);
extern void screen_rectangle_draw_textured(s16 x0, s16 y0, s16 x1, s16 y1, void *texture, s32 frame, f32 opacity, f32 depth);
extern void *actor_find_by_id(u32 id);
extern s32 discovery_index_for_grid_position(s32 key);
extern s32 field_menu_ship_max_hp(void);
extern s32 field_menu_list_columns(void);
extern int field_menu_two_state_mode_word(void);
extern s32 field_menu_list_entry_found(s32 column, s32 row, s32 count);
extern s32 field_menu_selected_grid_row(void);
extern s32 field_menu_crew_member_value(s32 table, s32 index);
extern s32 crew_role_shown_member(s32 member);
extern s16 equipment_page_selected_id(void);
extern void field_menu_recompute_ship_stats(void);
extern u32 field_menu_stat_comparison_colour(int value, int base);
extern void field_menu_draw_selection_marker(Data *data);
extern s32 status_column_value_kind6(s32 index);
extern s32 status_column_value_kind4(s32 index);
extern s32 status_column_value_kind3(s32 index);
extern s32 status_column_value_kind2(s32 index);
extern void menu_node_draw_sprite_layers(MenuPayload *menu);
extern void node_panel_record_step(PanelRecord *record);
extern void menu_node_free_record(MenuPayload *payload);
extern void menu_draw_state_set_layer_entry(MenuDraw*, int, u32, int, int, int);
extern void menu_draw_state_allocate_layers(MenuDraw* state, int first, int second, int third);
extern void menu_draw_eight_digit_number(s32 value, u32 color, s32 mode, f32 x, f32 y, f32 depth);
extern void panel_record_update_corners(PanelRecord *record);
extern void sprite_group_draw_quads_state2_default(void *resource, u32 flags_a, u32 flags_b, s32 mode, f32 depth, f32 left, f32 scale, f32 amount);
extern void sprite_group_emit_menu_fourth(void *text, u32 flags_a, u32 flags_b, f32 depth, f32 left, f32 scale, f32 amount);
extern void *sprite_file_find_group(void *table, u32 index);
extern void *text_queue_at_position(s16 x, s16 y, const char *text);
extern void text_add_debug_line(s16 x, s16 y, const char *format, ...);
extern void text_style_set_depth(f32 scale);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);
extern void flag_425_clear(s32 slot);
extern void flag_425_set(s32 slot);
extern s32 ship_stats_active_selectors(s8 *output);
extern s32 ship_stats_value_1a_capped_99(void *party, s8 *selection);
extern s32 ship_stats_value_18_capped_99(void *party, s8 *selection);
extern void render_texture_select_list(void *resource);

void ship_status_setup_one_group_state(MenuDraw* state);
void panel_label_node_set_word2(int *record, int value);
void panel_label_node_set_index(int *record, int value);
void panel_label_node_set_word1(int *record, int value);
void panel_label_node_run(SkiesTask *task);
void panel_label_draw(MenuPayload *panel, f32 scale);
void discovery_names_print_page(int x_wide, int y_wide, f32 scale);
void panel_label_draw_list_page(int x_wide, int y_wide, f32 scale);
f32 menu_node_draw_object_marker(MenuPayload *object);
void menu_node_install_state_channels(void* object);
void status_equipment_node_init(StatusEquipmentNodeInitUnk *inner, int value, int flag);
void status_equipment_panel_run(SkiesTask *object);
void ship_status_draw_panel(ShipStatusDrawPanelMenu *menu);
void crew_stat_panel_draw(MenuPayload *panel);
void crew_stat_panel_draw_part_preview(CrewStatPanelDrawPartPreviewPanel *panel);
void status_draw_four_value_row(StatusDrawFourValueRowPanel *panel, s32 index);
void ship_accessory_draw_row(ShipAccessoryDrawRowPayload *self, s32 item_id);
void ship_part_draw_stat_columns(ShipPartDrawStatColumnsPanel *panel, s32 id);
void ship_part_draw_row(ShipPartDrawRowObject *self, s32 index);
void crew_stat_panel_draw_ship_part_preview(CrewStatPanelDrawPartPreviewPanel *panel);
void crew_stat_panel_draw_second(CrewStatPanelDrawPartPreviewPanel *panel);
void ship_status_draw_line(ShipStatusDrawLinePayload *payload);
void ship_status_setup_state_by_mode(MenuDraw* state, u32 mode);
void ship_status_setup_line_state(MenuDraw* state);

/* --- 0x8018DEFC: set up a menu node's draw state with one sprite group in its second layer --- */

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail
 * layout (MenuDraw, menu_payload.h), so the second layer's word and pair arrays
 * (+0x38/+0x3C, menu_draw_state_allocate_layers's heap blocks) are guest addresses read through HOST(),
 * where the decomp's 8-byte pointers put them at host +0x38/+0x40 and +0x44 at host
 * +0x4C. sprite_file_find_group returns a host pointer (src/engine/graphics/fn_801D68C4.c), which the decomp
 * truncated to u32: the layer word holds its guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Writes the leading floats and the mode/flags (1, 0), allocates one entry in the
 * second layer (menu_draw_state_allocate_layers(state, 0, 1, 0)), publishes sprite group 0x4A with its
 * pair defaults and clears +0x44.
 */

void ship_status_setup_one_group_state(MenuDraw* state) {
    u32 value;

    state->depth = -3940.0f;
    state->auxiliary_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = 1.0f;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 1;
    state->render_flags = 0;

    value = GUEST(sprite_file_find_group(field_menu_sprites3, 0x4A));
    menu_draw_state_allocate_layers(state, 0, 1, 0);
    *(u32 *)HOST(state->second.groups) = value;
    ((MenuPair *)HOST(state->second.offsets))->x = -24.0f;
    ((MenuPair *)HOST(state->second.offsets))->y = 0.0f;
    state->group = 0;
}

/* --- 0x8018DFAC: set word 2 of a label node's record --- */

/* Sets word 2 of an panel_label_node_run node's inner record. */
/*
 * panel_label_node_set_word2: set word 2 of a label node's record.
 *
 * Game: a field setter the node builders use on a panel label node.
 * In: record (the 12-byte inner record), value.
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void panel_label_node_set_word2(int *record, int value) {
    record[2] = value;
}

/* --- 0x8018DFB4: set word 0 (the node index) of a label node's record --- */

/* Sets word 0 (the node index) of an panel_label_node_run node's inner record. */
/*
 * panel_label_node_set_index: set word 0 (the node index) of a label node's record.
 *
 * Game: a field setter the node builders use on a panel label node.
 * In: record (the 12-byte inner record), value (the node index).
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void panel_label_node_set_index(int *record, int value) {
    record[0] = value;
}

/* --- 0x8018DFBC: set word 1 of a label node's record --- */

/* Sets word 1 of an panel_label_node_run node's inner record. */
/*
 * panel_label_node_set_word1: set word 1 of a label node's record.
 *
 * Game: a field setter the node builders use on a panel label node.
 * In: record (the 12-byte inner record), value.
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void panel_label_node_set_word1(int *record, int value) {
    record[1] = value;
}

/* --- 0x8018DFC4: run a panel-label menu node --- */

/*
 * Departure from the decomp: passes the text
 * scale to panel_label_draw, which is defined `(Panel *, f32 scale)` but which the decomp
 * declares with one argument, relying on f1 left by menu_node_draw_object_marker. The host takes
 * menu_node_draw_object_marker's f32 result (the depth after the marker draws) and passes it, as retail
 * does through f1. The node is a SkiesTask (task.h) whose view `pad[0x24]; void *`
 * already reads slot 0 at host +0x28.
 * porting rules: "Retail bugs the port must handle" (panel_label_draw and menu_node_draw_object_marker
 * entries); "ABI and data assumptions to preserve now";
 * Decision 0009 (task header).
 *
 * A nonzero reset_in_progress selects state 0xFF. States 0/0xFE move to 1 and fall
 * through: the box record (payload + 8) runs node_panel_record_step and panel_record_update_corners, and a
 * mode-1 payload draws its marker (menu_node_draw_object_marker) and label (panel_label_draw). State 0x64
 * selects 0xFF; state 0xFF frees the draw state (menu_node_free_record) and sets flag 0x40.
 */

void panel_label_node_run(SkiesTask *task) {
    SkiesTask *self = task;
    PanelRecord *panel = &MENU_PAYLOAD(self)->panel;

    if (reset_in_progress != 0) {
        self->state = 0xff;
    }

    switch (self->state) {
    case 0:
    case 0xfe:
        self->state = 1;
    case 1:
        node_panel_record_step(panel);
        panel_record_update_corners(panel);
        if (MENU_PAYLOAD(self)->shown == 1) {
            f32 scale = menu_node_draw_object_marker(MENU_PAYLOAD(self));

            panel_label_draw(self->slots[0], scale);
        }
        break;
    case 0x64:
        self->state = 0xff;
        break;
    case 0xff:
        menu_node_free_record(MENU_PAYLOAD(self));
        self->flags |= 0x40;
        break;
    }
}

/* --- 0x8018E0A8: draw a panel's labels --- */

#define ROW() field_menu_selected_grid_row()

/*
 * Departure from the decomp: the node payload
 * keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at +0xBC
 * (field_menu_create_nodes_87_88_8d_90's 0x0C-byte block, its mode word at +0x00) is a guest address read
 * through HOST(); the decomp's 8-byte pointer put it at host +0xC0, past the block. The
 * actor_find_by_id(0x752F) actor keeps its retail layout (decision 0009): its +0x1CC owner,
 * the owner's records (+0x04) and the first record's texture list (+0x20) are guest
 * addresses, read through HOST() as src/game/field/fn_800C8EC0.c does. field_menu_selected_grid_row returns
 * the selected row, which retail returns as a pointer-typed integer (the words at
 * menu_page_records + 0x784 and + 0x7C4 are s32 indices, status_panel_list_cursor_callback), as an int
 * (src/game/menus/fn_801949AC.c). The label tables panel_labels, panel_label_second_lines and
 * item_texts have host layouts with host pointers (config/retail_data.json) that these
 * views match; item_texts's 0x0C-byte records are three text pointers (curated in
 * config/data_layouts.json), so text_08 is at host +0x10; the discovery table discovery_entries keeps its retail layout
 * (config/data_layouts.json), so its 0x28-byte entries' name word +0x00 is a guest
 * address read through HOST().
 * porting rules: "Retail bugs the port must handle" (panel_label_draw entry: the caller
 * panel_label_node_run passes the scale; a table mode other than 0/1 prints unassigned label
 * strings, kept); "ABI and data assumptions to preserve now";
 * Decision 0008, Decision 0009 (actor layout) and Decision 0012.
 *
 * Converts the panel position (+0x2C/+0x30) to shorts, saves the text scale, applies
 * `scale` and colour 0xFF201008, then switches on the record's mode: 0 and 2 delegate
 * to panel_label_draw_list_page and discovery_names_print_page; 1 and 3 bind and draw resource 0x752F's texture
 * when it exists and print two label strings chosen by field_menu_two_state_mode_word at (x + 0x14A,
 * y + 0x10) and (x + 0x127, y + 0x31).
 */

/* The selected row (see the header). */

/* item_texts: three text pointers per record; shop_buy_menu_task reads the other two. */

void panel_label_draw(MenuPayload *panel, f32 scale)
{
    const char *first;
    const char *second;
    void *texture;
    s16 x;
    s16 y;
    PanelLabelDrawMode *mode;
    f32 previous;

    x = (s16)panel->panel.top_right_x;
    y = (s16)panel->panel.top_right_y;
    mode = (PanelLabelDrawMode *)HOST(panel->kind_data);
    previous = text_style_get_depth();
    text_style_set_depth(scale);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    switch (mode->mode_00) {
    case 0:
        ((void (*)(s16, s16, f32))panel_label_draw_list_page)(x, y, scale);
        break;
    case 1:
        texture = actor_find_by_id(0x752F);
        if (texture != 0) {
            texture = HOST(*(GuestPtr *)((char *)texture + 0x1CC));
            texture = HOST(*(GuestPtr *)((char *)texture + 0x4));
            texture = HOST(*(GuestPtr *)((char *)texture + 0x20));
            render_texture_select_list(texture);
            screen_rectangle_draw_textured(x + 0x14, y + 0x1C, x + 0x114, y + 0x11C, texture, 0, 1.0f, scale);
        }
        switch (field_menu_two_state_mode_word()) {
        case 0:
            first = panel_labels[ROW()].text_08;
            second = panel_label_second_lines[ROW()];
            break;
        case 1:
            first = HOST(discovery_entries[discovery_index_for_grid_position(ROW())].text_00);
            second = item_texts[discovery_index_for_grid_position(ROW())].text_08;
            break;
        }
        {
            s32 top;
            s32 left;

            left = x;
            top = y;
            text_queue_at_position(left + 0x14A, top + 0x10, first);
            text_queue_at_position(left + 0x127, top + 0x31, second);
        }
        break;
    case 2:
        ((void (*)(s16, s16, f32))discovery_names_print_page)(x, y, scale);
        break;
    case 3: {
        const char *first;
        const char *second;

        texture = actor_find_by_id(0x752F);
        if (texture != 0) {
            texture = HOST(*(GuestPtr *)((char *)texture + 0x1CC));
            texture = HOST(*(GuestPtr *)((char *)texture + 0x4));
            texture = HOST(*(GuestPtr *)((char *)texture + 0x20));
            render_texture_select_list(texture);
            screen_rectangle_draw_textured(x + 0x14, y + 0x1C, x + 0x114, y + 0x11C, texture, 0, 1.0f, scale);
        }
        switch (field_menu_two_state_mode_word()) {
        case 0:
            first = panel_labels[ROW()].text_08;
            second = panel_label_second_lines[ROW()];
            break;
        case 1:
            first = HOST(discovery_entries[discovery_index_for_grid_position(ROW())].text_00);
            second = item_texts[discovery_index_for_grid_position(ROW())].text_08;
            break;
        }
        {
            s32 top;
            s32 left;

            left = x;
            top = y;
            text_queue_at_position(left + 0x14A, top + 0x10, first);
            text_queue_at_position(left + 0x127, top + 0x31, second);
        }
        break;
    }
    }
    text_colour_stack_pop(1);
    text_style_set_depth(previous);
}

/* --- 0x8018E3D0: print a page of discovery names --- */

/*
 * Departure from the decomp: the
 * discovery table discovery_entries keeps its retail layout (config/data_layouts.json): 89
 * 0x28-byte entries whose text words +0x00/+0x04/+0x08 are guest addresses, read through
 * HOST(); the decomp's 8-byte pointer read the table at a 0x30 stride.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Prints two columns of field_menu_list_columns() rows for the page (the menu root record's +0x44 / 2):
 * a discovery's name when field_menu_list_entry_found reports it found, else the placeholder in
 * 0x40201008; then the page number and its two labels at (x + 0x1DC, y - 0x18), at the
 * given text scale, restoring the old one.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

__declspec(section ".sdata2") extern const char discovery_names_print_page_number_format2[];
__declspec(section ".sdata2") extern const char discovery_names_print_page_text[];
__declspec(section ".sdata2") extern const char discovery_names_print_page_number_format3[];

void discovery_names_print_page(int x_wide, int y_wide, f32 scale)
{
    s16 x = (s16)x_wide; s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 column_x;
    s32 index;
    s32 row_y;
    s32 start_x;
    s32 page;
    s32 left;
    s32 top;
    s32 row;
    s32 column;
    s16 px;
    s16 py;
    MenuPageRecord *inner;
    s32 half;
    s16 right;
    s16 bottom;
    f32 previous;

    inner = (MenuPageRecord *)MENU_PAGE();
    half = inner->lists[4].selected / 2;
    previous = text_style_get_depth();
    text_style_set_depth(scale);
    top = y;
    left = x;
    row_y = top + 0x8;
    page = half * 2;
    start_x = left + 0x20;
    for (row = 0; row < field_menu_list_columns(); row++) {
        column_x = start_x;
        index = page;
        py = row_y;
        for (column = 0; column < 2; column++, column_x += 0xF8, index++) {
            px = column_x;
            if (inner->lists[4].selected == 10 && column == 1) {
                continue;
            }
            if (field_menu_list_entry_found(index, row, field_menu_list_columns())) {
                text_add_debug_line(px, py, HOST(((DiscoveryNamesPrintPageEntry *)&discovery_entries)[discovery_index_for_grid_position(index * field_menu_list_columns() + row)].text_00));
            } else {
                text_style_set_colour(0x40201008);
                text_add_debug_line(px, py, discovery_names_print_page_number_format1);
                text_style_set_colour(0xFF201008);
            }
        }
        row_y += 0x18;
    }
    right = left + 0x1DC;
    bottom = top - 0x18;
    text_add_debug_line(right, bottom, discovery_names_print_page_number_format2, half + 1);
    text_queue_at_position(right + 0xC, bottom, discovery_names_print_page_text);
    text_add_debug_line(right + 0x18, bottom, discovery_names_print_page_number_format3);
    text_colour_stack_pop(1);
    text_style_set_depth(previous);
}

/* --- 0x8018E588: draw a two-column page of the 24-entry list --- */

__declspec(section ".sdata2") extern const char discovery_names_print_page_number_format2[];
__declspec(section ".sdata2") extern const char discovery_names_print_page_text[];
__declspec(section ".sdata2") extern const char panel_label_draw_list_page_number_format[];

/*
 * panel_label_draw_list_page: draw a two-column page of the 24-entry list.
 *
 * Game: a page of the list panel_labels in two columns: each entry's text where
 *   field_menu_list_entry_found says it is found, a dim placeholder (discovery_names_print_page_number_format1) where not, and
 *   a page number of two at the top right.
 * In: x, y (the top left), scale (the text depth). Reads the screen record's count (+0x44): from 2
 *   up the second pair of columns is shown.
 * Out: none.
 * Side effects: queues the text.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   list of the game this is has not been seen in a run
 */
void panel_label_draw_list_page(int x_wide, int y_wide, f32 scale)
{ s16 x = (s16)x_wide; s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 column_x;
    s32 row_y;
    s32 start_x;
    s32 left;
    s32 top;
    s32 row;
    s32 column;
    s16 py;
    s32 index;
    s16 px;
    s16 right;
    s16 bottom;
    s32 offset;
    f32 previous;

    offset = (2 <= MENU_PAGE()->lists[4].selected) ? 2 : 0;
    previous = text_style_get_depth();
    text_style_set_depth(scale);
    top = y;
    left = x;
    row_y = top + 0x20;
    start_x = left + 0x20;
    for (row = 0; row < field_menu_list_columns(); row++) {
        column_x = start_x;
        py = row_y;
        for (column = 0; column < 2; column++) {
            px = column_x;
            if (field_menu_list_entry_found(index = column + offset, row, field_menu_list_columns())) {
                ((void (*)(int, int, const char *, ...))text_add_debug_line)(px, py, ((PanelLabelDrawListPageEntry *)&panel_labels)[index * field_menu_list_columns() + row].text_08);
            } else {
                text_style_set_colour(0x40201008);
                ((void (*)(int, int, const char *, ...))text_add_debug_line)(px, py, discovery_names_print_page_number_format1);
                text_style_set_colour(0xFF201008);
            }
            column_x += 0xF8;
        }
        row_y += 0x18;
    }
    right = left + 0x1DC;
    bottom = top - 0x18;
    ((void (*)(int, int, const char *, ...))text_add_debug_line)(right, bottom, discovery_names_print_page_number_format2, offset / 2 + 1);
    text_queue_at_position(right + 0xC, bottom, discovery_names_print_page_text);
    ((void (*)(int, int, const char *, ...))text_add_debug_line)(right + 0x18, bottom, panel_label_draw_list_page_number_format);
    text_colour_stack_pop(1);
    text_style_set_depth(previous);
}

/* --- 0x8018E73C: draw a menu node's object marker --- */

/*
 * Departure from the decomp: the node
 * payload keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at
 * +0xBC (field_menu_create_nodes_87_88_8d_90's 0x0C-byte block, its mode word at +0x00) is a guest address
 * read through HOST(); the decomp's 8-byte pointer put it at host +0xC0, past the
 * block. Mode 2 and unknown modes fell off the end (retail returns whatever f1 holds):
 * mode 2 calls marker_frame_draw_large, which marker_draw_mode2 only forwards to while dropping its f32
 * result, and returns that result, which is what retail leaves in f1; an unknown mode
 * draws nothing and returns the draw record's starting depth. The caller panel_label_node_run
 * passes the result to panel_label_draw as its text scale.
 * porting rules: "Retail bugs the port must handle" (menu_node_draw_object_marker and panel_label_draw
 * entries); "ABI and data assumptions to preserve now";
 * Decision 0008 and Decision 0012.
 *
 * Truncates the object's x/y (+0x2C/+0x30) into the s16 fields of a stack draw record
 * with depth lbl_8034B420 and alpha/rgb lbl_8034B408, then dispatches on the record's
 * mode: 0 marker_frame_draw_large, 1 marker_frame_draw_small_twin, 2 marker_draw_mode2's draw, 3 marker_frame_draw_small.
 */

/*
 * Draws the object marker at its truncated screen position and returns the
 * draw routine's f32 result (see the header for modes 2 and unknown).
 */
f32 menu_node_draw_object_marker(MenuPayload *object)
{
    MenuNodeDrawObjectMarkerArgs args;
    s32 x;
    s32 y;
    s32 *state;

    x = (s32)object->panel.top_right_x;
    y = (s32)object->panel.top_right_y;
    state = (s32 *)HOST(object->kind_data);
    args.depth_00 = -4090.0f;
    args.x_04 = x;
    args.y_06 = y;
    args.rgb_0C = args.alpha_08 = 1.0f;
    switch (*state) {
    case 0:
        return marker_frame_draw_large(&args);
    case 1:
        return marker_frame_draw_small_twin(&args);
    case 2:
        /* marker_draw_mode2(&args): forwards to marker_frame_draw_large, its result left in f1. */
        return marker_frame_draw_large(&args);
    case 3:
        return marker_frame_draw_small(&args);
    }
    return args.depth_00;
}

/* --- 0x8018E7F0: installs a node's three state channels with zero counts --- */

/* Installs a node's three state channels with zero counts. */
void menu_node_install_state_channels(void* object) {
    menu_draw_state_allocate_layers(object, 0, 0, 0);
}

/* --- 0x8018E81C: initialise a status equipment node's record --- */

/*
 * Initialises an status_equipment_panel_run node record: sign-extended byte at +0 and
 * a byte at +4.
 */
/*
 * status_equipment_node_init: initialise a status equipment node's record.
 *
 * Game: gives a status equipment panel node its value (a sign-extended byte) and its flag byte.
 * In: inner (the record), value (the value), flag (the flag).
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void status_equipment_node_init(StatusEquipmentNodeInitUnk *inner, int value, int flag) {
    inner->value = (s8)value;
    inner->flag = flag;
}

/* --- 0x8018E82C: run a status/equipment panel node --- */

/*
 * Departure from the decomp: the node
 * payload keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at
 * +0xBC (the 0x0C-byte choice record of field_menu_create_node_4, field_menu_create_nodes_7a_81, field_menu_create_nodes_6c_77 and
 * field_menu_create_nodes_83_86, filled by status_equipment_node_init) is a guest address read through HOST(); the
 * decomp's 8-byte pointer put it at host +0xC0, past the block. The screen table
 * menu_screen_table keeps its retail layout (menu_payload.h), so its ship word +0x04 is a
 * guest address (MENU_AT). equipment_page_selected_id is declared with its defined s16 result.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * A nonzero reset_in_progress selects state 0xFF. States 0/0xFE move to 1 and fall
 * through: the box record (payload + 8) runs node_panel_record_step and panel_record_update_corners, and an
 * active payload refreshes its box (menu_node_draw_sprite_layers) and draws the panel the choice type
 * selects (status line, party/ship stat panels, the part rows of the ship's slots
 * +0x18, the current or alternate selection). State 100 selects 0xFF; state 0xFF frees
 * the draw state (menu_node_free_record) and sets flag 0x40.
 */

static inline void DrawIndexed(Data *data)
{
    Choice *current = (Choice *)HOST(data->choice);
    State *state = (State *)MENU_AT(4);

    if (current->index >= 0 && current->index <= 4) {
        ship_part_draw_row(data, state->ids[current->index]);
        ship_part_draw_stat_columns(data, state->ids[current->index]);
    } else if (current->index >= 5 && current->index <= 7) {
        ship_accessory_draw_row(data, state->ids[current->index]);
        status_draw_four_value_row(data, state->ids[current->index]);
    }
}

static inline void DrawCurrent(Data *data)
{
    int index = equipment_page_selected_id();

    ship_part_draw_row(data, index);
    ship_part_draw_stat_columns(data, index);
}

static inline void DrawSelected(Data *data)
{
    short index;

    if (data->kind == 0x70) {
        index = ((State *)MENU_AT(4))->ids[*(int *)(menu_page_records + 0x52C)];
        ship_part_draw_row(data, index);
        ship_part_draw_stat_columns(data, index);
    } else {
        DrawCurrent(data);
        field_menu_draw_selection_marker(data);
    }
}

static inline void DrawMode8(Data *data)
{
    equipment_page_selected_id();
    if (data->kind == 0x72) {
        crew_stat_panel_draw_second(data);
    } else {
        crew_stat_panel_draw_ship_part_preview(data);
        field_menu_draw_selection_marker(data);
    }
}

static inline void DrawAlternate(Data *data)
{
    int index = equipment_page_selected_id();

    ship_accessory_draw_row(data, index);
    status_draw_four_value_row(data, index);
}

static inline void DrawMode14(Data *data)
{
    if (data->kind == 0x76) {
        crew_stat_panel_draw_second(data);
    } else {
        crew_stat_panel_draw_part_preview(data);
        field_menu_draw_selection_marker(data);
    }
}

void status_equipment_panel_run(SkiesTask *object)
{
    void *animation = ((Data *)object->slots[0])->animation;
    Choice *choice = (Choice *)HOST(((Data *)object->slots[0])->choice);

    if (reset_in_progress != 0) {
        object->state = 0xFF;
    }
    switch (object->state) {
    case 0:
    case 0xFE:
        object->state = 1;
    case 1:
        node_panel_record_step(animation);
        panel_record_update_corners(animation);
        if (((Data *)object->slots[0])->active == 1) {
            menu_node_draw_sprite_layers((MenuPayload *)((Data *)object->slots[0]));
            switch (choice->type) {
            case 0:
                ship_status_draw_line(((Data *)object->slots[0]));
                break;
            case 1:
            case 3:
                ship_status_draw_panel(((Data *)object->slots[0]));
                break;
            case 2:
            case 4:
                crew_stat_panel_draw_second(((Data *)object->slots[0]));
                break;
            case 5:
            case 6:
                DrawIndexed(((Data *)object->slots[0]));
                break;
            case 7:
                DrawSelected(((Data *)object->slots[0]));
                break;
            case 8:
                DrawMode8(((Data *)object->slots[0]));
                break;
            case 9:
                DrawCurrent(((Data *)object->slots[0]));
                break;
            case 10:
                DrawAlternate(((Data *)object->slots[0]));
                break;
            case 13:
            case 14:
                DrawMode14(((Data *)object->slots[0]));
                break;
            case 15:
            case 16:
                crew_stat_panel_draw(((Data *)object->slots[0]));
                break;
            }
        }
        break;
    case 100:
        object->state = 0xFF;
        break;
    case 0xFF:
        menu_node_free_record(((Data *)object->slots[0]));
        object->flags |= 0x40;
        break;
    }
}

/* --- 0x8018EB3C: draw the ship status panel --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the ship word +0x04
 * and the party record word +0x08 (field_menu_fill_party_descriptor) are guest addresses read through
 * HOST(); the decomp's struct view put them at host +0x08/+0x10.
 * Port rule: preserve retail ABI and data assumptions (see the development notes;
 * its caller-side interleaving item keeps this unit's sprite_group_emit_menu_fourth and menu_draw_eight_digit_number
 * declarations); Decision 0008 and Decision 0012.
 *
 * Draws four labels (sprite groups 0x19, 0x55, 0x26, 0x56 of field_menu_sprites3) and three
 * numbers: ship_stats_value_1a_capped_99 and ship_stats_value_18_capped_99 of the ship for the active crew selection
 * (ship_stats_active_selectors), and the party record's +0x20, at depth lbl_8034B428 + payload +0x74.
 */

__declspec(section ".sdata2") extern const char ship_status_draw_panel_text[];
extern const char *skies_language_string(const char *us);

void ship_status_draw_panel(ShipStatusDrawPanelMenu *menu)
{
    s8 selection[0x18];
    ShipStatusDrawPanelText *text;
    s16 x;
    s16 y;
    s32 text_x;
    void *party;
    ShipStatusDrawPanelRecord *record;
    s32 text_y;
    f32 depth;
    f32 saved;
    f32 scale;
    f32 amount;

    ship_stats_active_selectors(selection);
    x = menu->x_2C;
    y = menu->y_30;
    depth = 30.0f + menu->base_74;
    party = HOST(menu_screen_table.ship_04);
    record = (ShipStatusDrawPanelRecord *)HOST(menu_screen_table.record_08);

    text = sprite_file_find_group(field_menu_sprites3, 0x19);
    text_x = x + 0x1C;
    text_y = y + 0x1E;
    text->x_14 = (f32)text_x;
    text->y_18 = (f32)text_y;
    scale = menu->depth_3C;
    amount = menu->width_8C + menu->extra_90;
    sprite_group_emit_menu_fourth(text, menu->flags_80, menu->flags_7C, depth, menu->left_78, scale, amount);

    text = sprite_file_find_group(field_menu_sprites3, 0x55);
    text->x_14 = (f32)(x + 0xA0);
    text->y_18 = (f32)text_y;
    scale = menu->depth_3C;
    amount = menu->width_8C + menu->extra_90;
    sprite_group_emit_menu_fourth(text, menu->flags_80, menu->flags_7C, depth, menu->left_78, scale, amount);

    text = sprite_file_find_group(field_menu_sprites3, 0x26);
    text_y = y + 0x22;
    text->x_14 = (f32)(x + 0x34);
    text->y_18 = (f32)text_y;
    scale = menu->depth_3C;
    amount = menu->width_8C + menu->extra_90;
    sprite_group_emit_menu_fourth(text, menu->flags_80, menu->flags_7C, depth, menu->left_78, scale, amount);

    menu_draw_eight_digit_number(ship_stats_value_1a_capped_99(party, selection), 0xFF201008, 0, (f32)(x + 0x8B), (f32)text_y, depth);
    menu_draw_eight_digit_number(ship_stats_value_18_capped_99(party, selection), 0xFF201008, 0, (f32)(x + 0x10D), (f32)text_y, depth);

    saved = text_style_get_depth();
    text_style_set_depth(depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    text_queue_at_position((s16)text_x, (s16)(y + 6), skies_language_string(ship_status_draw_panel_text)); /* skies: language */
    menu_draw_eight_digit_number(record->value_20, 0xFF201008, 0, (f32)(x + 0xE3), (f32)(y + 0xB), depth);

    text = sprite_file_find_group(field_menu_sprites3, 0x56);
    text->x_14 = (f32)(x + 0xFB);
    text->y_18 = (f32)(y + 0xA);
    scale = menu->depth_3C;
    amount = menu->width_8C + menu->extra_90;
    sprite_group_emit_menu_fourth(text, menu->flags_80, menu->flags_7C, depth, menu->left_78, scale, amount);

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8018EECC: draw a crew stat panel --- */

/*
 * Departure from the decomp: the node payload
 * keeps its retail 0xC0-byte layout (menu_payload.h): +0x7C and +0x80 are the draw
 * mode and render-state flags, 32-bit scalars passed to sprite_group_emit_menu_fourth as u32, and the
 * kind's record at +0xBC (the 0x0C-byte choice record, status_equipment_panel_run) is a guest address
 * read through HOST(); the decomp's 8-byte fields put +0xBC at host +0xC8, past the
 * block. The record's word +0x08 is the crew index that field_menu_crew_member_value hands to
 * ship_stats_option_value as an int (0..0x15), a scalar, not the pointer the decomp declares.
 * porting rules: "Additional numeric and dispatch contracts" (field_menu_crew_member_value returns the
 * looked-up value that this unit draws); "ABI and data assumptions to preserve now"
 * (see the development notes); Decision 0008 and Decision 0012.
 *
 * Draws eight labels (sprite groups 0x11 .. 0x23 of field_menu_sprites3) in two columns and
 * four rows at depth lbl_8034B440 + lbl_8034B444 + payload +0x74, then the values of
 * field_menu_crew_member_value(index, 2/3/6/4) with menu_draw_eight_digit_number in colour 0xFF201008.
 */

void crew_stat_panel_draw(MenuPayload *panel) {
    s32 table;
    ShipStatusDrawPanelText *resource;
    s16 x;
    s16 y;
    f32 depth;
    f32 amount;
    f32 scale;
    f32 saved;

    table = ((CrewStatPanelDrawOwner *)HOST(panel->kind_data))->table_08;
    x = (s16)panel->panel.top_right_x;
    y = (s16)panel->panel.top_right_y;
    depth = 20.0f + (10.0f + panel->draw.depth);

    resource = sprite_file_find_group(field_menu_sprites3, 0x11);
    resource->x_14 = x + 28;
    resource->y_18 = y + 6;
    scale = panel->panel.brightness;
    amount = panel->draw.alpha + panel->draw.alpha_offset;
    sprite_group_emit_menu_fourth(resource, panel->draw.render_flags, panel->draw.mode, depth, panel->draw.auxiliary_04, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x13);
    resource->x_14 = x + 160;
    resource->y_18 = y + 6;
    scale = panel->panel.brightness;
    amount = panel->draw.alpha + panel->draw.alpha_offset;
    sprite_group_emit_menu_fourth(resource, panel->draw.render_flags, panel->draw.mode, depth, panel->draw.auxiliary_04, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x15);
    resource->x_14 = x + 28;
    resource->y_18 = y + 30;
    scale = panel->panel.brightness;
    amount = panel->draw.alpha + panel->draw.alpha_offset;
    sprite_group_emit_menu_fourth(resource, panel->draw.render_flags, panel->draw.mode, depth, panel->draw.auxiliary_04, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x16);
    resource->x_14 = x + 160;
    resource->y_18 = y + 30;
    scale = panel->panel.brightness;
    amount = panel->draw.alpha + panel->draw.alpha_offset;
    sprite_group_emit_menu_fourth(resource, panel->draw.render_flags, panel->draw.mode, depth, panel->draw.auxiliary_04, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x1E);
    resource->x_14 = x + 52;
    resource->y_18 = y + 10;
    scale = panel->panel.brightness;
    amount = panel->draw.alpha + panel->draw.alpha_offset;
    sprite_group_emit_menu_fourth(resource, panel->draw.render_flags, panel->draw.mode, depth, panel->draw.auxiliary_04, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x20);
    resource->x_14 = x + 184;
    resource->y_18 = y + 10;
    scale = panel->panel.brightness;
    amount = panel->draw.alpha + panel->draw.alpha_offset;
    sprite_group_emit_menu_fourth(resource, panel->draw.render_flags, panel->draw.mode, depth, panel->draw.auxiliary_04, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x22);
    resource->x_14 = x + 52;
    resource->y_18 = y + 34;
    scale = panel->panel.brightness;
    amount = panel->draw.alpha + panel->draw.alpha_offset;
    sprite_group_emit_menu_fourth(resource, panel->draw.render_flags, panel->draw.mode, depth, panel->draw.auxiliary_04, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x23);
    resource->x_14 = x + 184;
    resource->y_18 = y + 34;
    scale = panel->panel.brightness;
    amount = panel->draw.alpha + panel->draw.alpha_offset;
    sprite_group_emit_menu_fourth(resource, panel->draw.render_flags, panel->draw.mode, depth, panel->draw.auxiliary_04, scale, amount);

    saved = text_style_get_depth();
    text_style_set_depth(depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    menu_draw_eight_digit_number(field_menu_crew_member_value(table, 2), 0xFF201008, 0, x + 139, y + 10, depth);
    menu_draw_eight_digit_number(field_menu_crew_member_value(table, 3), 0xFF201008, 0, x + 269, y + 10, depth);
    menu_draw_eight_digit_number(field_menu_crew_member_value(table, 6), 0xFF201008, 0, x + 139, y + 34, depth);
    menu_draw_eight_digit_number(field_menu_crew_member_value(table, 4), 0xFF201008, 0, x + 269, y + 34, depth);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8018F434: draw a crew stat panel with a part preview --- */

#define WINDOW(k) ((CrewStatPanelDrawPartPreviewWindow *)MENU_NODE(0x85 + (k)))

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so the party
 * record word +0x08 and the window node words +0x224 + 4k (nodes 0x85 + k, field_menu_create_nodes_83_86)
 * are guest addresses read through HOST(); the decomp's struct view read them as 8-byte
 * pointers, the windows from host +0x228. A window node is a SkiesTask (task.h), whose
 * view `pad[0x24]; T *` reads slot 0 at host +0x28. Its payload keeps the retail
 * 0xC0-byte layout, so the kind's record at +0xBC (field_menu_create_nodes_83_86's 0x1C-byte block, the
 * slot at +0x10) is a guest address read through HOST(); payload +0x7C and +0x80 are
 * the draw mode and render-state flags, 32-bit scalars passed to sprite_group_emit_menu_fourth as u32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Previews the selected window's slot: equips it over the member's active slot
 * (flag_425_clear/flag_425_set, field_menu_recompute_ship_stats), draws the eight labels and the four values of
 * the party record coloured against the old ones (field_menu_stat_comparison_colour; unchanged values draw
 * crew_stat_panel_draw_ship_part_preview_text), then restores the slots.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Window node k: table word +0x224 + 4k, node 0x85 + k. */

static inline s32 member_active_slot(void)
{
    return crew_role_shown_member((*(CrewStatPanelDrawPartPreviewConfig *)&menu_page_records).member_61C);
}

static inline void draw_value(s16 *value, int base_wide, f32 x, f32 y, f32 depth)
{
    s16 base = (s16)base_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 color = field_menu_stat_comparison_colour(*value, base);

    if (color != 0xFF201008) {
        menu_draw_eight_digit_number(*value, color, 0, x, y, depth);
    } else {
        ((void (*)(s32, s32, char *))text_queue_at_position)((s32)x, (s32)y, crew_stat_panel_draw_ship_part_preview_text);
    }
}

void crew_stat_panel_draw_part_preview(CrewStatPanelDrawPartPreviewPanel *panel)
{
    s16 x;
    s16 y;
    CrewStatPanelDrawPartPreviewValues *values;
    CrewStatPanelDrawPartPreviewSlots slots;
    CrewStatPanelDrawPartPreviewSnapshot old;
    f32 saved;
    ShipStatusDrawPanelText *resource;
    f32 depth;
    f32 amount;
    f32 scale;

    values = (CrewStatPanelDrawPartPreviewValues *)HOST(menu_screen_table.record_08);
    slots.preview = ((CrewStatPanelDrawPartPreviewEntry *)HOST(WINDOW((*(CrewStatPanelDrawPartPreviewConfig *)&menu_page_records).window_694)->data_24->kind_data))->slot_10;
    slots.active = member_active_slot();
    old.first = values->first_04;
    old.second = values->second_06;
    old.fourth = values->fourth_08;
    old.third = values->third_1A;
    flag_425_clear(slots.active);
    flag_425_set(slots.preview);
    field_menu_recompute_ship_stats();
    x = (s16)panel->x_2C;
    y = (s16)panel->y_30;
    depth = 20.0f + (10.0f + panel->layer_74);
    resource = sprite_file_find_group(field_menu_sprites3, 0x11);
    resource->x_14 = x + 28;
    resource->y_18 = y + 6;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x13);
    resource->x_14 = x + 160;
    resource->y_18 = y + 6;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x15);
    resource->x_14 = x + 28;
    resource->y_18 = y + 30;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x16);
    resource->x_14 = x + 160;
    resource->y_18 = y + 30;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x1E);
    resource->x_14 = x + 52;
    resource->y_18 = y + 10;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x20);
    resource->x_14 = x + 184;
    resource->y_18 = y + 10;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x22);
    resource->x_14 = x + 52;
    resource->y_18 = y + 34;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x23);
    resource->x_14 = x + 184;
    resource->y_18 = y + 34;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    saved = text_style_get_depth();
    text_style_set_depth(depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    draw_value(&values->first_04, old.first, x + 139, y + 10, depth);
    draw_value(&values->second_06, old.second, x + 269, y + 10, depth);
    draw_value(&values->third_1A, old.third, x + 139, y + 34, depth);
    draw_value(&values->fourth_08, old.fourth, x + 269, y + 34, depth);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
    flag_425_clear(slots.preview);
    flag_425_set(slots.active);
    field_menu_recompute_ship_stats();
}

/* --- 0x8018FB9C: draw a row of four equipment values --- */

/*
 * status_draw_four_value_row: draw a row of four equipment values.
 *
 * Game: the four numbers under a piece of equipment on the status screen: its values of kind 2, 3,
 *   6 and 4, or zeros for no item.
 * In: panel (position at +0x2C/+0x30, depth at +0x74), index (the item id, or -1).
 * Out: none.
 * Side effects: queues four numbers (menu_draw_eight_digit_number).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void status_draw_four_value_row(StatusDrawFourValueRowPanel *panel, s32 index)
{
    s16 y;
    s16 x;
    s32 value;

    x = (s16)panel->x_2C;
    y = (s16)panel->y_30;
    value = (index == -1) ? 0 : status_column_value_kind2(index);
    menu_draw_eight_digit_number(value, 0xFF201008, 0, (f32)(x + 0x33), (f32)(y + 0x22), 10.0f + panel->depth_74);
    value = (index == -1) ? 0 : status_column_value_kind3(index);
    menu_draw_eight_digit_number(value, 0xFF201008, 0, (f32)(x + 0x7B), (f32)(y + 0x22), 10.0f + panel->depth_74);
    value = (index == -1) ? 0 : status_column_value_kind6(index);
    menu_draw_eight_digit_number(value, 0xFF201008, 0, (f32)(x + 0xC3), (f32)(y + 0x22), 10.0f + panel->depth_74);
    value = (index == -1) ? 0 : status_column_value_kind4(index);
    menu_draw_eight_digit_number(value, 0xFF201008, 0, (f32)(x + 0x10B), (f32)(y + 0x22), 10.0f + panel->depth_74);
}

/* --- 0x8018FDAC: draw a ship accessory row --- */

/*
 * ship_accessory_draw_row: draw a ship accessory row.
 *
 * Game: one row for a ship accessory (ids 0x1B8 to 0x1DF): its icon, its name from ship_accessory_records
 *   and the four stat icons under it. Other ids draw only the icon.
 * In: self (the panel), item_id (the item id, or -1).
 * Out: none.
 * Side effects: queues sprite groups 0x42 of field_menu_sprites2 and 0x11, 0x13, 0x15, 0x16 of
 *   field_menu_sprites3, and the name.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_accessory_draw_row(ShipAccessoryDrawRowPayload *self, s32 item_id)
{
    s16 x = (s16)self->x_2C;
    s16 y = (s16)self->y_30;
    const char *text;
    f32 saved;
    s32 index;
    f32 scale;

    if (item_id != -1) {
        ShipStatusDrawPanelText *resource = sprite_file_find_group(field_menu_sprites2, 0x42);

        resource->x_14 = (f32)(x + 0x10);
        resource->y_18 = (f32)(y + 6);
        sprite_group_draw_quads_state2_default(resource, self->data_80, self->data_7C, 1, 10.0f + self->scale_74, self->z_78, self->depth_3C, self->width_8C + self->height_90);

        text = ship_accessory_records + (item_id - 0x1B8) * 0x28;
    } else {
        text = menu_empty_name;
    }

    index = item_id - 0x1B8;
    if (index < 0 || index >= 0x28) {
        return;
    }

    saved = text_style_get_depth();

    text_style_set_depth(10.0f + self->scale_74);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    text_queue_at_position((s16)(x + 0x32), (s16)(y + 6), text);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);

    {
        ShipStatusDrawPanelText *resource = sprite_file_find_group(field_menu_sprites3, 0x11);
        resource->x_14 = (f32)(x + 4);
        resource->y_18 = (f32)(y + 0x1E);
        scale = self->depth_3C;
        sprite_group_emit_menu_fourth(resource, self->data_80, self->data_7C, 10.0f + self->scale_74, self->z_78, scale, self->width_8C + self->height_90);
    }
    {
        ShipStatusDrawPanelText *resource = sprite_file_find_group(field_menu_sprites3, 0x13);
        resource->x_14 = (f32)(x + 0x4C);
        resource->y_18 = (f32)(y + 0x1E);
        scale = self->depth_3C;
        sprite_group_emit_menu_fourth(resource, self->data_80, self->data_7C, 10.0f + self->scale_74, self->z_78, scale, self->width_8C + self->height_90);
    }
    {
        ShipStatusDrawPanelText *resource = sprite_file_find_group(field_menu_sprites3, 0x15);
        resource->x_14 = (f32)(x + 0x94);
        resource->y_18 = (f32)(y + 0x1E);
        scale = self->depth_3C;
        sprite_group_emit_menu_fourth(resource, self->data_80, self->data_7C, 10.0f + self->scale_74, self->z_78, scale, self->width_8C + self->height_90);
    }
    {
        ShipStatusDrawPanelText *resource = sprite_file_find_group(field_menu_sprites3, 0x16);
        resource->x_14 = (f32)(x + 0xDC);
        resource->y_18 = (f32)(y + 0x1E);
        sprite_group_emit_menu_fourth(resource, self->data_80, self->data_7C, 10.0f + self->scale_74, self->z_78, self->depth_3C, self->width_8C + self->height_90);
    }
}

/* --- 0x801900F8: draw a ship part's four stat columns --- */

/*
 * Departure from the decomp: the
 * screen table menu_screen_table keeps its retail layout (menu_payload.h), so the ship word
 * +0x04 (field_menu_fill_party_descriptor, the ship record game_progress + 0x1568 with its fitted parts at
 * +0x18) is a guest address read through HOST(); the decomp's struct view read an
 * 8-byte pointer at host +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Panel kinds 0x70/0x71 shift x by 12 and 0x71 enables comparison colouring. For each
 * stat (+0x14, +0x16, +0x19 lower-is-better, +0x18) of part `id` (0 for -1) against the
 * part in the current slot (menu_page_records + 0x52C), draws a coloured number or a dash,
 * or without colouring a grey number (999 for a +0x16 of -1).
 */

/* Higher is better: equal grey, better green, worse red. */
static inline u32 ship_part_draw_stat_columns_color(s32 value, s32 other)
{
    u32 color;

    if (value == other) {
        color = 0xFF201008;
    } else if (value > other) {
        color = 0xFF2B5000;
    } else {
        color = 0xFF800000;
    }
    return color;
}

/* Lower is better (used for stat_19). */
static inline u32 ship_part_draw_stat_columns_color_low(s32 value, s32 other)
{
    u32 color;

    if (value == other) {
        color = 0xFF201008;
    } else if (value < other) {
        color = 0xFF2B5000;
    } else {
        color = 0xFF800000;
    }
    return color;
}

/* Unchanged values draw a dash, changed values a coloured number. */
static inline void ship_part_draw_stat_columns_number(ShipPartDrawStatColumnsPanel *panel, f32 x, f32 y, s32 value, u32 color)
{
    if (color == 0xFF201008) {
        ((void (*)(s32, s32, char *))text_queue_at_position)((s32)x, (s32)y, crew_stat_panel_draw_ship_part_preview_text);
    } else {
        menu_draw_eight_digit_number(value, color, 0, x, y, 10.0f + panel->layer_74);
    }
}

/* Draws the four stat columns of ship part `id` against the part in the current slot. */
void ship_part_draw_stat_columns(ShipPartDrawStatColumnsPanel *panel, s32 id)
{
    s16 x;
    s16 y;
    s32 highlight;
    s16 current;
    ShipPartDrawStatColumnsLoadout *loadout;
    ShipPartDrawStatColumnsConfig *config;
    f32 saved;
    s32 value;
    u32 color;

    x = panel->x_2C;
    y = panel->y_30;
    highlight = 0;
    loadout = (ShipPartDrawStatColumnsLoadout *)HOST(menu_screen_table.ship_04);
    config = &(*(ShipPartDrawStatColumnsConfig *)&menu_page_records);
    switch (panel->kind_04) {
    case 0x70:
        x += 12;
        break;
    case 0x71:
        highlight = 1;
        x += 12;
        break;
    case 0x74:
        break;
    }
    current = loadout->equipment_18[config->slot_52C];
    saved = text_style_get_depth();
    text_style_set_depth(10.0f + panel->layer_74);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    value = id == -1 ? 0 : ship_cannon_records[id - 0x190].stat_14;
    color = ship_part_draw_stat_columns_color(value, ship_cannon_records[current - 0x190].stat_14);
    if (highlight == 1) {
        ship_part_draw_stat_columns_number(panel, x + 0x33, y + 0x22, value, color);
    } else {
        menu_draw_eight_digit_number(value, 0xFF201008, 0, x + 0x33, y + 0x22, 10.0f + panel->layer_74);
    }

    value = id == -1 ? 0 : ship_cannon_records[id - 0x190].stat_16;
    color = ship_part_draw_stat_columns_color(value, ship_cannon_records[current - 0x190].stat_16);
    if (highlight == 1) {
        ship_part_draw_stat_columns_number(panel, x + 0x7B, y + 0x22, value, color);
    } else {
        if (value == -1) {
            value = 999;
        }
        menu_draw_eight_digit_number(value, 0xFF201008, 0, x + 0x7B, y + 0x22, 10.0f + panel->layer_74);
    }

    value = id == -1 ? 0 : ship_cannon_records[id - 0x190].stat_19;
    color = ship_part_draw_stat_columns_color_low(value, ship_cannon_records[current - 0x190].stat_19);
    if (highlight == 1) {
        ship_part_draw_stat_columns_number(panel, x + 0xC3, y + 0x22, value, color);
    } else {
        menu_draw_eight_digit_number(value, 0xFF201008, 0, x + 0xC3, y + 0x22, 10.0f + panel->layer_74);
    }

    value = id == -1 ? 0 : ship_cannon_records[id - 0x190].stat_18;
    color = ship_part_draw_stat_columns_color(value, ship_cannon_records[current - 0x190].stat_18);
    if (highlight == 1) {
        ship_part_draw_stat_columns_number(panel, x + 0x10B, y + 0x22, value, color);
    } else {
        menu_draw_eight_digit_number(value, 0xFF201008, 0, x + 0x10B, y + 0x22, 10.0f + panel->layer_74);
    }

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8019082C: draw a ship part row: icon, name and four stat labels --- */

/*
 * Departure from the decomp: payload +0x7C and +0x80 are the draw mode and render-state flags of the
 * retail 0xC0-byte payload (menu_payload.h), 32-bit scalars that the decomp passed to
 * sprite_group_draw_quads_state2_default/sprite_group_emit_menu_fourth cast to `void *`: they are passed as u32, the callees'
 * parameters declared u32 (src/game/menus/fn_80188A18.c).
 * porting rules: "Retail bugs the port must handle" (ship_accessory_draw_row entry: this unit
 * declares sprite_group_emit_menu_fourth and sprite_group_draw_quads_state2_default in sibling orders, ABI-equal); "ABI and data
 * assumptions to preserve now"; Decision 0012.
 *
 * Kinds 0x70/0x71 shift x by 12. A part `index` other than -1 draws its type icon (0x3D
 * .. 0x40, 0x64 for part 0x1AF, of field_menu_sprites2) at (x + 0x10, y + 6) and its name, and
 * returns early for an index outside 0x190 .. 0x1B7; an empty or untyped part prints
 * menu_empty_name. The four stat labels (0x10, 0x14, 0x19, 0x3C of field_menu_sprites3) follow.
 */

void ship_part_draw_row(ShipPartDrawRowObject *self, s32 index)
{
    f32 saved;
    s16 x = (s16)self->field_2C;
    s16 y = (s16)self->field_30;
    s8 state;
    Sprite *resource;
    void *text;
    s32 name_index;
    f32 scale;

    switch (self->field_04) {
    case 0x70:
        x += 12;
        break;
    case 0x71:
        x += 12;
        break;
    case 0x74:
    default:
        break;
    }

    if (index != -1) {
        state = ((Equipment *)&ship_cannon_records)[index - 400].kind;
        switch (state) {
        case 0:
            resource = sprite_file_find_group(field_menu_sprites2, 0x3D);
            break;
        case 1:
            resource = sprite_file_find_group(field_menu_sprites2, 0x3E);
            break;
        case 2:
            resource = sprite_file_find_group(field_menu_sprites2, 0x3F);
            break;
        case 3:
            if (index == 0x1AF) {
                resource = sprite_file_find_group(field_menu_sprites2, 0x64);
            } else {
                resource = sprite_file_find_group(field_menu_sprites2, 0x40);
            }
            break;
        case -1:
        default:
            resource = 0;
            text = menu_empty_name;
            break;
        }
    } else {
        resource = 0;
        text = menu_empty_name;
    }

    if (resource != 0) {
        resource->x = (f32)(x + 0x10);
        resource->y = (f32)(y + 6);
        scale = self->field_3C;
        ((void (*)(void *, u32, u32, s32, f32, f32, f32, f32))sprite_group_draw_quads_state2_default)(resource, self->field_80, self->field_7C, 1, 10.0f + self->field_74, self->field_78, scale, self->field_8C + self->field_90);

        name_index = index - 0x190;
        if (name_index < 0 || name_index >= 0x28) {
            return;
        }
        text = ((Equipment *)&ship_cannon_records)[index - 0x190].name;
    }

    saved = text_style_get_depth();
    text_style_set_depth(10.0f + self->field_74);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    text_queue_at_position((s16)(x + 0x32), (s16)(y + 6), text);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);

    resource = sprite_file_find_group(field_menu_sprites3, 0x10);
    resource->x = (f32)(x + 4);
    resource->y = (f32)(y + 0x1E);
    scale = self->field_3C;
    sprite_group_emit_menu_fourth(resource, self->field_80, self->field_7C, 10.0f + self->field_74, self->field_78, scale, self->field_8C + self->field_90);

    resource = sprite_file_find_group(field_menu_sprites3, 0x14);
    resource->x = (f32)(x + 0x4C);
    resource->y = (f32)(y + 0x1E);
    scale = self->field_3C;
    sprite_group_emit_menu_fourth(resource, self->field_80, self->field_7C, 10.0f + self->field_74, self->field_78, scale, self->field_8C + self->field_90);

    resource = sprite_file_find_group(field_menu_sprites3, 0x19);
    resource->x = (f32)(x + 0x94);
    resource->y = (f32)(y + 0x1E);
    scale = self->field_3C;
    sprite_group_emit_menu_fourth(resource, self->field_80, self->field_7C, 10.0f + self->field_74, self->field_78, scale, self->field_8C + self->field_90);

    resource = sprite_file_find_group(field_menu_sprites3, 0x3C);
    resource->x = (f32)(x + 0xDC);
    resource->y = (f32)(y + 0x1E);
    scale = self->field_3C;
    sprite_group_emit_menu_fourth(resource, self->field_80, self->field_7C, 10.0f + self->field_74, self->field_78, scale, self->field_8C + self->field_90);
}

/* --- 0x80190C58: draw a crew stat panel with a ship part preview --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * the ship word +0x04 (its slot array at +0x22) and the party record word +0x08
 * (field_menu_fill_party_descriptor) are guest addresses read through HOST(); the decomp's struct view read
 * 8-byte pointers at host +0x08/+0x10. Payload +0x7C and +0x80 are the draw mode and
 * render-state flags of the retail 0xC0-byte payload, 32-bit scalars passed to
 * sprite_group_emit_menu_fourth as u32. equipment_page_selected_id is declared with its defined s16 result.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Fits the selected part (equipment_page_selected_id) in the current slot (menu_page_records + 0x52C), or
 * empties it when it is already fitted, recomputes (field_menu_recompute_ship_stats), draws the eight labels
 * and the four party values coloured against the old ones (field_menu_stat_comparison_colour; unchanged
 * values draw crew_stat_panel_draw_ship_part_preview_text), then restores the slot and recomputes.
 */

void crew_stat_panel_draw_ship_part_preview(CrewStatPanelDrawPartPreviewPanel *panel)
{
    CrewStatPanelDrawShipPartPreviewSlots *slots;
    CrewStatPanelDrawPartPreviewValues *values;
    s16 previous;
    ShipPartDrawStatColumnsConfig *config;
    CrewStatPanelDrawPartPreviewSnapshot old;
    ShipStatusDrawPanelText *resource;
    s32 selected;
    s16 x;
    s16 y;
    f32 amount;
    f32 scale;
    f32 saved;
    f32 depth;
    u32 color;

    config = (ShipPartDrawStatColumnsConfig *)menu_page_records;
    slots = (CrewStatPanelDrawShipPartPreviewSlots *)HOST(menu_screen_table.ship_04);
    values = (CrewStatPanelDrawPartPreviewValues *)HOST(menu_screen_table.record_08);
    selected = equipment_page_selected_id();
    old.first = values->first_04;
    old.second = values->second_06;
    old.fourth = values->fourth_08;
    old.third = values->third_1A;
    previous = slots->slots_22[config->slot_52C];
    if (selected == previous) {
        slots->slots_22[config->slot_52C] = -1;
    } else {
        slots->slots_22[config->slot_52C] = selected;
    }
    field_menu_recompute_ship_stats();

    x = (s16)panel->x_2C;
    y = (s16)panel->y_30;
    depth = 20.0f + (10.0f + panel->layer_74);

    resource = sprite_file_find_group(field_menu_sprites3, 0x11);
    resource->x_14 = x + 28;
    resource->y_18 = y + 6;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x13);
    resource->x_14 = x + 160;
    resource->y_18 = y + 6;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x15);
    resource->x_14 = x + 28;
    resource->y_18 = y + 30;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x16);
    resource->x_14 = x + 160;
    resource->y_18 = y + 30;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x1E);
    resource->x_14 = x + 52;
    resource->y_18 = y + 10;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x20);
    resource->x_14 = x + 184;
    resource->y_18 = y + 10;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x22);
    resource->x_14 = x + 52;
    resource->y_18 = y + 34;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x23);
    resource->x_14 = x + 184;
    resource->y_18 = y + 34;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);

    saved = text_style_get_depth();
    text_style_set_depth(depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    color = ((u32 (*)(s32, s32))field_menu_stat_comparison_colour)(values->first_04, old.first);
    if (color != 0xFF201008) {
        menu_draw_eight_digit_number(values->first_04, color, 0, x + 139, y + 10, depth);
    } else {
        ((void (*)(s32, s32, void *))text_queue_at_position)((f32)(x + 139), (f32)(y + 10), crew_stat_panel_draw_ship_part_preview_text);
    }
    color = ((u32 (*)(s32, s32))field_menu_stat_comparison_colour)(values->second_06, old.second);
    if (color != 0xFF201008) {
        menu_draw_eight_digit_number(values->second_06, color, 0, x + 269, y + 10, depth);
    } else {
        ((void (*)(s32, s32, void *))text_queue_at_position)((f32)(x + 269), (f32)(y + 10), crew_stat_panel_draw_ship_part_preview_text);
    }
    color = ((u32 (*)(s32, s32))field_menu_stat_comparison_colour)(values->third_1A, old.third);
    if (color != 0xFF201008) {
        menu_draw_eight_digit_number(values->third_1A, color, 0, x + 139, y + 34, depth);
    } else {
        ((void (*)(s32, s32, void *))text_queue_at_position)((f32)(x + 139), (f32)(y + 34), crew_stat_panel_draw_ship_part_preview_text);
    }
    color = ((u32 (*)(s32, s32))field_menu_stat_comparison_colour)(values->fourth_08, old.fourth);
    if (color != 0xFF201008) {
        menu_draw_eight_digit_number(values->fourth_08, color, 0, x + 269, y + 34, depth);
    } else {
        ((void (*)(s32, s32, void *))text_queue_at_position)((f32)(x + 269), (f32)(y + 34), crew_stat_panel_draw_ship_part_preview_text);
    }
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
    slots->slots_22[config->slot_52C] = previous;
    field_menu_recompute_ship_stats();
}

/* --- 0x801913BC: draw a crew stat panel --- */

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail layout (menu_payload.h), so the party record word +0x08
 * (field_menu_fill_party_descriptor) is a guest address read through HOST(); the decomp's struct view read
 * an 8-byte pointer there. Payload +0x7C and +0x80 are the draw mode and render-state
 * flags of the retail 0xC0-byte payload, 32-bit scalars passed to sprite_group_emit_menu_fourth as u32.
 * Port rule: preserve retail ABI and data assumptions (see the development notes;
 * its caller-side interleaving item keeps this unit's sprite_group_emit_menu_fourth declaration);
 * Decision 0008 and Decision 0012.
 *
 * Draws eight labels (sprite groups 0x11 .. 0x23 of field_menu_sprites3) in two columns and
 * four rows at depth lbl_8034B440 + lbl_8034B444 + payload +0x74, then the party
 * record's +0x04, +0x06, +0x1A and +0x08 with menu_draw_eight_digit_number in colour 0xFF201008.
 */

void crew_stat_panel_draw_second(CrewStatPanelDrawPartPreviewPanel *panel) {
    CrewStatPanelDrawPartPreviewValues *values;
    ShipStatusDrawPanelText *resource;
    s16 x;
    s16 y;
    f32 depth;
    f32 amount;
    f32 scale;

    values = (CrewStatPanelDrawPartPreviewValues *)HOST(menu_screen_table.record_08);
    x = (s16)panel->x_2C;
    y = (s16)panel->y_30;
    depth = 20.0f + (10.0f + panel->layer_74);

    resource = sprite_file_find_group(field_menu_sprites3, 0x11);
    resource->x_14 = x + 28;
    resource->y_18 = y + 6;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x13);
    resource->x_14 = x + 160;
    resource->y_18 = y + 6;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x15);
    resource->x_14 = x + 28;
    resource->y_18 = y + 30;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x16);
    resource->x_14 = x + 160;
    resource->y_18 = y + 30;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x1E);
    resource->x_14 = x + 52;
    resource->y_18 = y + 10;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x20);
    resource->x_14 = x + 184;
    resource->y_18 = y + 10;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x22);
    resource->x_14 = x + 52;
    resource->y_18 = y + 34;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);
    resource = sprite_file_find_group(field_menu_sprites3, 0x23);
    resource->x_14 = x + 184;
    resource->y_18 = y + 34;
    scale = panel->scale_3C;
    amount = panel->offset_8C + panel->amount_90;
    sprite_group_emit_menu_fourth(resource, panel->arg_80, panel->arg_7C, depth, panel->depth_78, scale, amount);

    menu_draw_eight_digit_number(values->first_04, 0xFF201008, 0, x + 139, y + 10, depth);
    menu_draw_eight_digit_number(values->second_06, 0xFF201008, 0, x + 269, y + 10, depth);
    menu_draw_eight_digit_number(values->third_1A, 0xFF201008, 0, x + 139, y + 34, depth);
    menu_draw_eight_digit_number(values->fourth_08, 0xFF201008, 0, x + 269, y + 34, depth);
}

/* --- 0x801918C4: draw the ship status line --- */

/*
 * Departure from the decomp: the screen table
 * menu_screen_table keeps its retail layout (menu_payload.h), so the ship word +0x04
 * (field_menu_fill_party_descriptor) is a guest address (MENU_AT); the decomp read an 8-byte pointer there.
 * field_menu_ship_max_hp returns the ship's maximum HP as s32 (its override), which this unit
 * declared `void *` and passed to a "%d" format.
 * porting rules: "Recovered 2026-09-27 (batch 11)" (field_menu_ship_max_hp returns ship_stats_maximum_hp's
 * result; fix the caller prototypes); "ABI and data assumptions to preserve now" (see
 * the development notes); Decision 0008 and Decision 0012.
 *
 * Saves the text scale, applies lbl_8034B444 + payload +0x74 and colour 0xFF201008, and
 * prints the ship's name (+0x02) at (x + 0x56, y + 6), then "Hp", its HP (+0x14), "/"
 * and its maximum HP on the row y + 0x1E, and restores the scale.
 */

__declspec(section ".sdata2") extern const char ship_status_draw_line_number_format1[];
__declspec(section ".sdata2") extern const char ship_status_draw_line_number_format2[];
__declspec(section ".sdata2") extern const char ship_status_draw_line_number_format3[];

void ship_status_draw_line(ShipStatusDrawLinePayload *payload)
{
    s16 x = (s16)payload->x_2C;
    s16 y = (s16)payload->y_30;
    u8 *context = MENU_AT(4);
    f32 saved = text_style_get_depth();

    text_style_set_depth(10.0f + payload->offset_74);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    text_queue_at_position((s16)(x + 0x56), (s16)(y + 6), (const char *)(context + 2));
    text_add_debug_line((s16)(x + 0x56), (s16)(y + 0x1E), ship_status_draw_line_number_format1);
    text_add_debug_line((s16)(x + 0x6E), (s16)(y + 0x1E), ship_status_draw_line_number_format2,
                *(s32 *)(context + 0x14));
    text_add_debug_line((s16)(x + 0xB6), (s16)(y + 0x1E), ship_status_draw_line_number_format3);
    /* Ship maximum HP: ship_stats_maximum_hp's result. */
    text_add_debug_line((s16)(x + 0xC2), (s16)(y + 0x1E), ship_status_draw_line_number_format2, field_menu_ship_max_hp());

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x80191A04: set up a status panel node's draw state by mode --- */

#define WORDS(array) ((u32 *)HOST(array))

#define PAIRS(array) ((MenuPair *)HOST(array))

/*
 * Departure from the decomp: The draw state at payload +0x74 keeps its retail layout (MenuDraw, menu_payload.h),
 * so the first and third layers' word and pair arrays (+0x20/+0x24, +0x2C/+0x30,
 * menu_draw_state_allocate_layers's heap blocks) are guest addresses read through HOST(), where the
 * decomp's 8-byte pointers put +0x44 at host +0x58. sprite_file_find_group returns a host pointer
 * (src/engine/graphics/fn_801D68C4.c), which the decomp truncated to u32: the layer words, +0x44
 * and the value handed to menu_draw_state_set_layer_entry hold its guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Writes the leading floats and mode/flags (0, 0), allocates one entry in each layer
 * (menu_draw_state_allocate_layers(state, 1, 1, 1)); modes 1 .. 10 and 13 .. 16 configure the first layer's
 * entry (menu_draw_state_set_layer_entry) and set +0x44 to their sprite group. Every mode then publishes
 * group 2 of field_menu_sprites0 in the third layer and group 0x0A of field_menu_sprites2 in the
 * first, zeroing their pairs.
 */

/* A layer's word array (guest addresses of sprite groups) and pair array. */

void ship_status_setup_state_by_mode(MenuDraw* state, u32 mode)
{
    state->depth = -6190.0f;
    state->auxiliary_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = 0.0f;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 0;
    state->render_flags = 0;
    menu_draw_state_allocate_layers(state, 1, 1, 1);

    switch (mode) {
    case 1:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 0x58)), 6, 0x1E, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 4));
        break;
    case 2:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 4)), 8, 6, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 4));
        break;
    case 3:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 0x58)), 6, 0x1E, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 1));
        break;
    case 4:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 4)), 8, 6, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 1));
        break;
    case 15:
    case 16:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 4)), 8, 6, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 4));
        break;
    case 5:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 0x3B)), 6, 6, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 4));
        break;
    case 6:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 0x3B)), 6, 6, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 1));
        break;
    case 7:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 0x3B)), 0x12, 6, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 1));
        break;
    case 8:
    case 13:
    case 14:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 4)), 6, 6, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 1));
        break;
    case 9:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 0x3B)), 6, 6, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 4));
        break;
    case 10:
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 0x3B)), 6, 6, 2);
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 4));
        break;
    }

    *WORDS(state->third.groups) = GUEST(sprite_file_find_group(field_menu_sprites0, 2));
    PAIRS(state->third.offsets)->x = 0.0f;
    PAIRS(state->third.offsets)->y = 0.0f;
    WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 0x0A));
    PAIRS(state->first.offsets)[0].x = 0.0f;
    PAIRS(state->first.offsets)[0].y = 0.0f;
}

/* --- 0x80191D78: set up the status line node's draw state --- */

/*
 * Departure from the decomp: The draw state at payload +0x74 keeps its retail layout (MenuDraw, menu_payload.h),
 * so the first and third layers' word and pair arrays (+0x20/+0x24, +0x2C/+0x30,
 * menu_draw_state_allocate_layers's heap blocks) are guest addresses read through HOST(), where the
 * decomp's 8-byte pointers put +0x44 at host +0x58. sprite_file_find_group returns a host pointer
 * (src/engine/graphics/fn_801D68C4.c), which the decomp truncated to u32: the layer words, +0x44
 * and the value handed to menu_draw_state_set_layer_entry hold its guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Writes the leading floats and mode/flags (0, 0), allocates two first-layer entries
 * and one in each other layer (menu_draw_state_allocate_layers(state, 2, 1, 1)), configures entry 0 with
 * group 2 of field_menu_sprites3 (menu_draw_state_set_layer_entry), then publishes group 1 of field_menu_sprites0 in the
 * third layer, groups 8 and 0x1E of field_menu_sprites2 in the first and group 1 as +0x44,
 * with their pair defaults.
 */

/* A layer's word array (guest addresses of sprite groups) and pair array. */

void ship_status_setup_line_state(MenuDraw* state) {
    state->depth = -7390.0f;
    state->auxiliary_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = 0.0f;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 0;
    state->render_flags = 0;
    menu_draw_state_allocate_layers(state, 2, 1, 1);

    menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 2)), 0x55, 0x1E, 2);

    *WORDS(state->third.groups) = GUEST(sprite_file_find_group(field_menu_sprites0, 1));
    PAIRS(state->third.offsets)->x = 0.0f;
    PAIRS(state->third.offsets)->y = 0.0f;
    WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 8));
    PAIRS(state->first.offsets)[0].x = 0.0f;
    PAIRS(state->first.offsets)[0].y = 0.0f;
    WORDS(state->first.groups)[1] = GUEST(sprite_file_find_group(field_menu_sprites2, 0x1E));
    PAIRS(state->first.offsets)[1].x = 24.0f;
    PAIRS(state->first.offsets)[1].y = -2.0f;
    state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 1));
}
