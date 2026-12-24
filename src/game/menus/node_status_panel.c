/*
 * node_status_panel: the status panel node and the status detail panel.
 */

#include "guest.h"
#include "task.h"
#include "menu_payload.h"
#include "menu_page.h"
#include "character_record.h"
#include "game_progress.h"
#include "sprite.h"

extern const char *skies_language_string(const char *us);

typedef signed char s8;

typedef signed int s32;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned int u32;
typedef float f32;

typedef struct StatusPanelNodeTaskSub {
    s8 mode;
} StatusPanelNodeTaskSub;

typedef struct Pair {
    float first_00;
    float second_04;
} Pair;

typedef struct Config {
    s8 field_00;
    s8 field_01;
    s8 field_02;
    s8 field_03;
} Config;

typedef struct Owner {
    char pad_00[0x74];
    MenuDraw state_74;
    GuestPtr config_BC; /* Config * */
} Owner;

typedef struct StatusPanelSetupSevenSlotStateOwner {
    char pad_00[0x74];
    MenuDraw state_74;
} StatusPanelSetupSevenSlotStateOwner;

typedef struct StatusPanelSevenSlotValuesSlot {
    s32 text_00; /* the number menu_draw_eight_digit_number draws (status_panel_fill_member_record/status_panel_preview_equipment), not a pointer */
    s32 state_04;
} StatusPanelSevenSlotValuesSlot;

typedef struct StatusPanelSevenSlotValuesRecord {
    u8 kind_00;
    s8 level_01;
    s8 mode_02;
    u8 flag_03;
    u8 pad_04[4];
    StatusPanelSevenSlotValuesSlot slots_08[7];
} StatusPanelSevenSlotValuesRecord;

typedef struct StatusPanelTextPageRecord {
    u8 kind_00;
    s8 level_01;
    s8 mode_02;
    u8 flag_03;
    u8 rank_04;
    u8 pad_05[3];
    s32 text_08; /* the numbers menu_draw_eight_digit_number draws are s32, not pointers */
    u8 pad_0C[4];
    s32 text_10;
    u8 pad_14[4];
    s32 text_18;
    u8 pad_1C[4];
    s32 text_20;
    u8 pad_24[4];
    s32 text_28;
    u8 pad_2C[4];
    s32 text_30;
    u8 pad_34[4];
    s32 text_38;
    u8 pad_3C[0x10];
    GuestPtr name_4C; /* char * */
    GuestPtr name_50; /* char * */
    GuestPtr name_54; /* char * */
    s32 text_58;
    s32 text_5C;
} StatusPanelTextPageRecord;

typedef struct StatusPanelPreviewEquipmentStats {
    u8 pad_00[0x4A];
    s16 stat_4A;
    u8 pad_4C[4];
    s16 stat_50;
    s16 stat_52;
    s16 stat_54;
    s16 stat_56;
    s16 stat_58;
    s16 stat_5A;
    u8 pad_5C[0x78 - 0x5C];
} StatusPanelPreviewEquipmentStats;

typedef struct StatusPanelPreviewEquipmentCompare {
    s32 current;
    s32 change;
} StatusPanelPreviewEquipmentCompare;

typedef struct StatusPanelPreviewEquipmentState {
    u8 pad_00[3];
    s8 member_03;
    u8 pad_04[4];
    StatusPanelPreviewEquipmentCompare stats_08[7];
    s32 weapon_40;
    s32 armor_44;
    s32 accessory_48;
} StatusPanelPreviewEquipmentState;

typedef struct StatusPanelFillMemberRecordParty {
    CharacterRecord members_00[9];
    u8 pad_33C[0x0C];
    s16 title_counter_348;
} StatusPanelFillMemberRecordParty;

typedef struct StatusPanelFillMemberRecordCharacter {
    u8 pad_00[0x48];
    s16 value_48;
    s16 value_4A;
    s16 value_4C;
    s16 value_4E;
    s16 value_50;
    s16 value_52;
    s16 value_54;
    s16 value_56;
    s16 value_58;
    s16 value_5A;
    u8 pad_5C[0x1C];
} StatusPanelFillMemberRecordCharacter;

typedef struct StatusPanelFillMemberRecordPanel {
    u8 kind_00;
    u8 flag_01;
    u8 flag_02;
    s8 index_03;
    u8 level_04;
    u8 pad_05[0x03];
    s32 stat_08;
    s32 zero_0C;
    s32 stat_10;
    s32 zero_14;
    s32 stat_18;
    s32 zero_1C;
    s32 stat_20;
    s32 zero_24;
    s32 stat_28;
    s32 zero_2C;
    s32 stat_30;
    s32 zero_34;
    s32 stat_38;
    s32 zero_3C;
    s32 weapon_40;
    s32 armor_44;
    s32 accessory_48;
    GuestPtr weapon_name_4C; /* item record */
    GuestPtr armor_name_50; /* u8 * */
    GuestPtr accessory_name_54; /* u8 * */
    u32 experience_58;
    s32 next_level_5C;
    s32 value_60;
    s32 rank_64;
    s32 value_68;
    s32 value_6C;
    s32 value_70;
    s32 value_74;
    s32 value_78;
    GuestPtr title_name_7C; /* char * */
    s32 stats_80[6];
    s32 magic_98[6];
} StatusPanelFillMemberRecordPanel;

_Static_assert(__builtin_offsetof(Owner, config_BC) == 0xBC, "the kind's record is payload +0xBC");
_Static_assert(sizeof(Owner) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");
_Static_assert(__builtin_offsetof(StatusPanelSetupSevenSlotStateOwner, state_74) == 0x74, "the draw state is payload +0x74");
_Static_assert(sizeof(StatusPanelSevenSlotValuesRecord) == 0x40, "the status record's slots are retail +0x08 .. +0x3F");
_Static_assert(__builtin_offsetof(StatusPanelTextPageRecord, name_4C) == 0x4C, "the status record keeps its retail offsets");
_Static_assert(sizeof(StatusPanelTextPageRecord) == 0x60, "the status record's page is retail +0x00 .. +0x5F");
_Static_assert(__builtin_offsetof(StatusPanelFillMemberRecordPanel, weapon_name_4C) == 0x4C, "the weapon name is retail +0x4C");
_Static_assert(__builtin_offsetof(StatusPanelFillMemberRecordPanel, title_name_7C) == 0x7C, "the title name is retail +0x7C");
_Static_assert(sizeof(StatusPanelFillMemberRecordPanel) == 0xB0, "the panel's fields end at retail +0xB0 of its 0xB4-byte block");

extern const char level_max_next_text[];
extern u8 armor_records[];
extern u8 accessory_records[];
extern char menu_empty_name[];
extern u8 item_stat_rows[];
extern u8 menu_page_records[];
extern StatusPanelPreviewEquipmentStats party_derived_stats[];
extern char *status_detail_labels[2];
extern void* field_menu_sprites0;
extern void* field_menu_sprites2;
extern void* field_menu_sprites3;
extern u8 *field_menu_root;
extern s32 equipment_changes_shown;
extern s32 reset_in_progress;
extern const char status_detail_blank_text[4];
extern char status_panel_seven_slot_values_text[2];

extern void field_menu_node_queue(const void *payload);
extern void field_menu_draw_selection_marker(MenuPayload *marker);
extern void field_menu_tint_icon_by_member(u8, void *);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern void menu_node_draw_sprite_layers(MenuPayload *menu);
extern void node_panel_record_step(PanelRecord *panel);
extern void menu_node_free_record(MenuPayload *payload);
extern void menu_draw_state_set_layer_entry(MenuDraw*, int, u32, int, int, int);
extern void menu_draw_state_allocate_layers(MenuDraw*, int, int, int);
extern void menu_draw_eight_digit_number(int value, u32 color, int mode, f32 x, f32 y, f32 depth);
extern void panel_record_update_corners(PanelRecord *record);
extern void sprite_group_emit_menu_fourth(SpriteGroup *sprite, u32 flags_a, u32 flags_b, f32 depth, f32 left, f32 scale, f32 amount);
extern void *sprite_file_find_group(void*, int);
extern void *text_queue_at_position(s16, s16, const char *);
extern void text_style_set_depth(f32);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(u32);
extern void text_colour_stack_pop(int);
extern void text_colour_stack_push(void);
extern void party_member_derive_numbers(s32 member);
extern char *party_title_name_record(s32 id);
extern s32 party_member_magic_exp_to_next(s32 index, s32 kind);
extern s32 party_member_exp_to_next_level(s32 index);
extern void *item_data_row(s32 weapon);
extern s32 item_category(int id);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);

void status_panel_node_task(SkiesTask *task);
void status_panel_detail(u8 *payload);
void status_panel_setup_state_by_group(Owner *owner, int group_wide, int slot_wide, float value);
void status_panel_setup_state_by_mode(Owner* owner, int unused, int mode_wide, float value);
void status_panel_setup_seven_slot_state(StatusPanelSetupSevenSlotStateOwner* owner, float value);
void status_panel_seven_slot_values(MenuPayload *panel);
void status_panel_text_page(MenuPayload *panel);
void status_panel_preview_equipment(StatusPanelPreviewEquipmentState *state);
void status_panel_fill_member_record(StatusPanelFillMemberRecordPanel *panel, int index_wide, int flag_a_wide, int flag_b_wide, int kind_wide);
void status_panel_list_cursor_callback(SkiesTask *task);

/* --- 0x8018A16C: status panel node task --- */

/*
 * Departure from the decomp: the menu payload
 * keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at +0xBC,
 * the 0xB4-byte status record its creators field_menu_create_nodes_68_69, field_menu_build_party_panel_grid and field_menu_create_member_status_panels
 * allocate, is a guest address read through HOST(); the decomp's 8-byte pointer put it
 * at host +0xC0, past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * States zero and 0xFE enter one; state one closes on the global leave flag, updates
 * the payload body and, for payload mode one, draws the box (menu_node_draw_sprite_layers) between the
 * render_set_depth_test toggles, then the panel of the record's kind (+0x00): 1 the detail panel
 * (status_panel_detail), 0 the text page (status_panel_text_page), 2 the seven-slot values (status_panel_seven_slot_values),
 * 3 the values and their effect (field_menu_draw_selection_marker). State 0x64 becomes 0xFF; 0xFF frees the
 * payload and sets flag 0x40.
 */

/*
 * Task callback of the status-screen panel nodes: steps the payload,
 * draws the menu text page and the kind-specific panel while visible, and
 * releases the payload in state 0xFF.
 */
void status_panel_node_task(SkiesTask *task) {
    SkiesTask *self = task;
    MenuPayload *payload = MENU_PAYLOAD(self);
    void *panel = (void *)((char *)payload + 8);
    StatusPanelNodeTaskSub *sub = (StatusPanelNodeTaskSub *)HOST(payload->kind_data);

    switch (self->state) {
    case 0:
    case 0xfe:
        self->state = 1;
    case 1:
        /* Global leave flag: close after this frame. */
        if (reset_in_progress != 0) {
            self->state = 0xff;
        }
        node_panel_record_step(panel);
        panel_record_update_corners(panel);
        /* Payload word 0 is the visible flag. */
        if (MENU_PAYLOAD(self)->shown == 1) {
            render_set_depth_test(0, 3, 0);
            menu_node_draw_sprite_layers(MENU_PAYLOAD(self));
            render_set_depth_test(1, 3, 1);
            /* Record kind: 1 detail, 0 status text, 2 seven-slot values, 3 values + effect. */
            switch (sub->mode) {
            case 1:
                status_panel_detail(MENU_PAYLOAD(self));
                break;
            case 0:
                status_panel_text_page(MENU_PAYLOAD(self));
                break;
            case 2:
                status_panel_seven_slot_values(MENU_PAYLOAD(self));
                break;
            case 3:
                status_panel_seven_slot_values(MENU_PAYLOAD(self));
                field_menu_draw_selection_marker(MENU_PAYLOAD(self));
                break;
            }
        }
        break;
    case 0x64:
        self->state = 0xff;
        break;
    case 0xff:
        menu_node_free_record(payload);
        /* Flag 0x40: delete the task. */
        self->flags |= 0x40;
        break;
    }
}

/* --- 0x8018A2D8: status detail panel --- */

#define VALUE(offset) (*(int *)(detail + (offset)))

#define NUMBER(offset, dx, dy) menu_draw_eight_digit_number(VALUE(offset), 0xFF201008U, 0, (f32)(x + (dx)), (f32)(y + (dy)), 100.0f + *(f32 *)(payload + 0x74))

#define NAME(offset) ((char *)HOST(*(GuestPtr *)(detail + (offset))))

#define TEXT(text, dx, dy) text_queue_at_position((s16)(x + (dx)), (s16)(y + (dy)), (text))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the menu payload
 * keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at +0xBC is
 * a guest address read through HOST() rather than an 8-byte pointer, which reached
 * past the block. The record is the 0xB4-byte status record status_panel_fill_member_record fills
 * (retail layout), whose equipment name words +0x4C/+0x50/+0x54 (rows of the retail
 * name tables) are guest addresses too.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Sets the depth +0x74 from the record's level byte (one step further when +0x28
 * exceeds lbl_8034B3C0), refreshes the record (status_panel_fill_member_record), then draws by the record's
 * page (+0x02) and line (+0x01) the stat numbers (menu_draw_eight_digit_number), the equipment names (a
 * placeholder for none) or the level and experience lines, and restores the depth.
 */

void status_panel_detail(u8 *payload)
{
    s16 x, y;
    u8 *detail = HOST(*(GuestPtr *)(payload + 0xBC));
    f32 saved;
    if (*(f32 *)(payload + 0x28) > 0.0f) {
        *(f32 *)(payload + 0x74) = 600.0f + (150.0f * (f32)(s8)detail[1] + (-6940.0f));
    } else {
        *(f32 *)(payload + 0x74) = 150.0f * (f32)(s8)detail[1] + (-6940.0f);
    }
    ((void (*)(void *, u8, u8, u8, u8))status_panel_fill_member_record)(detail, detail[3], detail[1], detail[2], detail[0]);
    x = (s16)*(f32 *)(payload + 0x2C);
    y = (s16)*(f32 *)(payload + 0x30);
    saved = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF201008U);
    text_style_set_depth(50.0f + (100.0f + *(f32 *)(payload + 0x74)));
    switch ((s8)detail[2]) {
    case 0:
        switch ((s8)detail[1]) {
        case 0:
            NUMBER(0x60, 0x8B, 0xA);
            NUMBER(0x64, 0x10D, 0xA);
            NUMBER(0x68, 0x8B, 0x22);
            NUMBER(0x6C, 0x10D, 0x22);
            break;
        case 1:
            NUMBER(0x70, 0x8B, 0xA);
            NUMBER(0x74, 0x10D, 0xA);
            NUMBER(0x18, 0x8B, 0x22);
            break;
        case 2:
            NUMBER(0x78, 0x8B, 0xA);
            NUMBER(0x38, 0x8B, 0x22);
            break;
        case 3:
            TEXT(status_detail_labels[0], 0x1C, 6);
            TEXT(status_detail_labels[1], 0x1C, 0x1E);
            NUMBER(0x58, 0x110, 10);
            if ((s8)detail[4] != 99) {
                NUMBER(0x5C, 0x110, 0x22);
            } else {
                TEXT(level_max_next_text, 0xBC, 0x22);
            }
            break;
        }
        break;
    case 1:
        switch ((s8)detail[1]) {
        case 0:
            if (NAME(0x4C) != 0) {
                TEXT(NAME(0x4C), 0x32, 6);
            } else {
                TEXT(menu_empty_name, 0x32, 6);
            }
            if (NAME(0x50) != 0) {
                TEXT(NAME(0x50), 0x32, 30);
            } else {
                TEXT(menu_empty_name, 0x32, 30);
            }
            break;
        case 1:
            if (NAME(0x54) != 0) {
                TEXT(NAME(0x54), 0x32, 6);
            } else {
                TEXT(menu_empty_name, 0x32, 6);
            }
            break;
        case 2:
            NUMBER(0x8, 0x8B, 0xA);
            NUMBER(0x10, 0x10D, 0xA);
            NUMBER(0x18, 0x8B, 0x22);
            NUMBER(0x20, 0x10D, 0x22);
            break;
        case 3:
            NUMBER(0x28, 0x8B, 0xA);
            NUMBER(0x30, 0x10D, 0xA);
            NUMBER(0x38, 0x8B, 0x22);
            break;
        case 4:
            TEXT(status_detail_labels[0], 0x1C, 6);
            TEXT(status_detail_labels[1], 0x1C, 0x1E);
            NUMBER(0x58, 0x110, 10);
            if ((s8)detail[4] != 99) {
                NUMBER(0x5C, 0x110, 0x22);
            } else {
                TEXT(level_max_next_text, 0xBC, 0x22);
            }
            break;
        }
        break;
    case 2:
        switch ((s8)detail[1]) {
        case 0:
            NUMBER(0x80, 0x104, 10);
            if (VALUE(0x98) > 0) {
                NUMBER(0x98, 0x104, 0x22);
            } else {
                TEXT(status_detail_blank_text, 0xE0, 0x22);
            }
            break;
        case 1:
            NUMBER(0x84, 0x104, 10);
            if (VALUE(0x9C) > 0) {
                NUMBER(0x9C, 0x104, 0x22);
            } else {
                TEXT(status_detail_blank_text, 0xE0, 0x22);
            }
            break;
        case 2:
            NUMBER(0x88, 0x104, 10);
            if (VALUE(0xA0) > 0) {
                NUMBER(0xA0, 0x104, 0x22);
            } else {
                TEXT(status_detail_blank_text, 0xE0, 0x22);
            }
            break;
        case 3:
            NUMBER(0x8C, 0x104, 10);
            if (VALUE(0xA4) > 0) {
                NUMBER(0xA4, 0x104, 0x22);
            } else {
                TEXT(status_detail_blank_text, 0xE0, 0x22);
            }
            break;
        case 4:
            NUMBER(0x90, 0x104, 10);
            if (VALUE(0xA8) > 0) {
                NUMBER(0xA8, 0x104, 0x22);
            } else {
                TEXT(status_detail_blank_text, 0xE0, 0x22);
            }
            break;
        case 5:
            NUMBER(0x94, 0x104, 10);
            if (VALUE(0xAC) > 0) {
                NUMBER(0xAC, 0x104, 0x22);
            } else {
                TEXT(status_detail_blank_text, 0xE0, 0x22);
            }
            break;
        }
        break;
    }
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8018B278: set up a status panel's draw state by group and slot --- */

#define WORDS(address) ((u32 *)HOST(address))

#define PAIRS(address) ((Pair *)HOST(address))

#define GROUP(table, index) GUEST(sprite_file_find_group(table, index))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the menu payload keeps its retail 0xC0-byte layout (menu_payload.h), so
 * the draw state at +0x74 is 0x48 bytes with its layer arrays (allocated by
 * menu_draw_state_allocate_layers) as guest addresses read through HOST(), and the kind's record at +0xBC
 * (the 0xB4-byte status record of status_panel_node_task) is a guest address. The layer words
 * and +0x44 hold the guest address of the sprite group sprite_file_find_group returns, which
 * menu_draw_state_set_layer_entry stores (the decomp truncated the host pointer to u32); field_menu_tint_icon_by_member tints
 * the group itself and takes the host pointer. The decomp's 8-byte pointers had put
 * the record word at host +0xD8, past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Derives the leading scalar from the record's level byte, installs the defaults and
 * the input scalar at +0x14, then lays out the panel for group 0 (slots 0..3), group 1
 * (slots 0..4), group 2 (the member pair for slots 0..5) or the default: the layer
 * counts through menu_draw_state_allocate_layers and each entry through menu_draw_state_set_layer_entry; group 1 slot 0 tints
 * the member icon by its colour (field_menu_tint_icon_by_member). Finally it publishes sprite group 2 in
 * the third layer, records the group in the record's +0x02 and sets group 4 at +0x44.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void status_panel_setup_state_by_group(Owner *owner, int group_wide, int slot_wide, float value)
{
    s8 group = (s8)group_wide; s8 slot = (s8)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    MenuDraw* state = &owner->state_74;
    Config* config = (Config *)HOST(owner->config_BC);

    state->depth = 150.0f * config->field_01 + (-6940.0f);
    state->auxiliary_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = value;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 0;
    state->render_flags = 0;

    switch (group) {
    case 0:
        switch (slot) {
        case 0:
            menu_draw_state_allocate_layers(state, 1, 8, 1);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x1B), 0x1C, 6, 2);
            menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites3, 0x28), 0x34, 0x0A, 2);
            menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites3, 0x1C), 0xA0, 6, 2);
            menu_draw_state_set_layer_entry(state, 3, GROUP(field_menu_sprites3, 0x29), 0xB8, 0x0A, 2);
            menu_draw_state_set_layer_entry(state, 4, GROUP(field_menu_sprites3, 0x19), 0x1C, 0x1E, 2);
            menu_draw_state_set_layer_entry(state, 5, GROUP(field_menu_sprites3, 0x26), 0x34, 0x22, 2);
            menu_draw_state_set_layer_entry(state, 6, GROUP(field_menu_sprites3, 0x55), 0xA0, 0x1E, 2);
            menu_draw_state_set_layer_entry(state, 7, GROUP(field_menu_sprites3, 4), 8, 6, 2);
            break;
        case 1:
            menu_draw_state_allocate_layers(state, 1, 7, 1);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x17), 0x1C, 6, 2);
            menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites3, 0x24), 0x34, 0x0A, 2);
            menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites3, 0x18), 0xA0, 6, 2);
            menu_draw_state_set_layer_entry(state, 3, GROUP(field_menu_sprites3, 0x25), 0xB8, 0x0A, 2);
            menu_draw_state_set_layer_entry(state, 4, GROUP(field_menu_sprites3, 0x12), 0x1C, 0x1E, 2);
            menu_draw_state_set_layer_entry(state, 5, GROUP(field_menu_sprites3, 0x1F), 0x34, 0x22, 2);
            menu_draw_state_set_layer_entry(state, 6, GROUP(field_menu_sprites3, 4), 8, 6, 2);
            break;
        case 2:
            menu_draw_state_allocate_layers(state, 1, 5, 1);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x1A), 0x1C, 6, 2);
            menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites3, 0x27), 0x34, 0x0A, 2);
            menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites3, 0x16), 0x1C, 0x1E, 2);
            menu_draw_state_set_layer_entry(state, 3, GROUP(field_menu_sprites3, 0x23), 0x34, 0x22, 2);
            menu_draw_state_set_layer_entry(state, 4, GROUP(field_menu_sprites3, 4), 8, 6, 2);
            break;
        case 3:
            menu_draw_state_allocate_layers(state, 1, 1, 1);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x36), 0x0C, 0x1F, 2);
            break;
        }
        break;
    case 1:
        switch (slot) {
        case 0: {
            u32 payload;

            menu_draw_state_allocate_layers(state, 3, 1, 1);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
            switch (config->field_03) {
            case 0: payload = GROUP(field_menu_sprites2, 0x2B); break;
            case 1: payload = GROUP(field_menu_sprites2, 0x2C); break;
            case 2: payload = GROUP(field_menu_sprites2, 0x2D); break;
            case 3: payload = GROUP(field_menu_sprites2, 0x2E); break;
            case 4: payload = GROUP(field_menu_sprites2, 0x2F); break;
            case 5: payload = GROUP(field_menu_sprites2, 0x30); break;
            }
            field_menu_tint_icon_by_member(config->field_03, HOST(payload));
            menu_draw_state_set_layer_entry(state, 1, payload, 0x1C, 6, 0);
            menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites2, 0x31), 0x1C, 0x1E, 0);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x38), 0x12, 6, 2);
            break;
        }
        case 1:
            menu_draw_state_allocate_layers(state, 2, 1, 1);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
            menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites2, 0x33), 0x1C, 6, 0);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x38), 0x12, 6, 2);
            break;
        case 2:
            menu_draw_state_allocate_layers(state, 1, 9, 1);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x10), 0x1C, 6, 2);
            menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites3, 0x1D), 0x34, 0x0A, 2);
            menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites3, 0x11), 0xA0, 6, 2);
            menu_draw_state_set_layer_entry(state, 3, GROUP(field_menu_sprites3, 0x1E), 0xB8, 0x0A, 2);
            menu_draw_state_set_layer_entry(state, 4, GROUP(field_menu_sprites3, 0x12), 0x1C, 0x1E, 2);
            menu_draw_state_set_layer_entry(state, 5, GROUP(field_menu_sprites3, 0x1F), 0x34, 0x22, 2);
            menu_draw_state_set_layer_entry(state, 6, GROUP(field_menu_sprites3, 0x13), 0xA0, 0x1E, 2);
            menu_draw_state_set_layer_entry(state, 7, GROUP(field_menu_sprites3, 0x20), 0xB8, 0x22, 2);
            menu_draw_state_set_layer_entry(state, 8, GROUP(field_menu_sprites3, 4), 8, 6, 2);
            break;
        case 3:
            menu_draw_state_allocate_layers(state, 1, 7, 1);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x14), 0x1C, 6, 2);
            menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites3, 0x21), 0x34, 0x0A, 2);
            menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites3, 0x15), 0xA0, 6, 2);
            menu_draw_state_set_layer_entry(state, 3, GROUP(field_menu_sprites3, 0x22), 0xB8, 0x0A, 2);
            menu_draw_state_set_layer_entry(state, 4, GROUP(field_menu_sprites3, 0x16), 0x1C, 0x1E, 2);
            menu_draw_state_set_layer_entry(state, 5, GROUP(field_menu_sprites3, 0x23), 0x34, 0x22, 2);
            menu_draw_state_set_layer_entry(state, 6, GROUP(field_menu_sprites3, 4), 8, 6, 2);
            break;
        case 4:
            menu_draw_state_allocate_layers(state, 1, 1, 1);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
            menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x36), 0x0C, 0x1F, 2);
            break;
        }
        break;
    case 2: {
        u32 first_payload;
        u32 second_payload;

        switch (slot) {
        case 0:
            first_payload = GROUP(field_menu_sprites2, 0x34);
            second_payload = GROUP(field_menu_sprites3, 0x2B);
            break;
        case 1:
            first_payload = GROUP(field_menu_sprites2, 0x35);
            second_payload = GROUP(field_menu_sprites3, 0x2C);
            break;
        case 2:
            first_payload = GROUP(field_menu_sprites2, 0x37);
            second_payload = GROUP(field_menu_sprites3, 0x2E);
            break;
        case 3:
            first_payload = GROUP(field_menu_sprites2, 0x36);
            second_payload = GROUP(field_menu_sprites3, 0x2D);
            break;
        case 4:
            first_payload = GROUP(field_menu_sprites2, 0x38);
            second_payload = GROUP(field_menu_sprites3, 0x2F);
            break;
        case 5:
            first_payload = GROUP(field_menu_sprites2, 0x39);
            second_payload = GROUP(field_menu_sprites3, 0x30);
            break;
        }
        menu_draw_state_allocate_layers(state, 2, 5, 1);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
        menu_draw_state_set_layer_entry(state, 1, first_payload, 0x0C, 6, 0);
        menu_draw_state_set_layer_entry(state, 0, second_payload, 0x24, 0x0A, 2);
        menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites3, 0x31), 0x38, 0x0A, 2);
        menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites3, 0x32), 0x71, 0x0A, 2);
        menu_draw_state_set_layer_entry(state, 3, GROUP(field_menu_sprites3, 0x33), 0x71, 0x22, 2);
        menu_draw_state_set_layer_entry(state, 4, GROUP(field_menu_sprites3, 0x2A), 7, 6, 2);
        break;
    }
    default:
        menu_draw_state_allocate_layers(state, 1, 1, 1);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x10), 0x1C, 6, 2);
        break;
    }

    *WORDS(state->third.groups) = GROUP(field_menu_sprites0, 2);
    PAIRS(state->third.offsets)->first_00 = 0.0f;
    PAIRS(state->third.offsets)->second_04 = 0.0f;
    config->field_02 = group;
    state->group = GROUP(field_menu_sprites2, 4);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8018C00C: set up a status panel's draw state by mode --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the menu payload keeps its retail 0xC0-byte layout (menu_payload.h), so the
 * draw state at +0x74 is 0x48 bytes with its layer arrays (allocated by menu_draw_state_allocate_layers)
 * as guest addresses read through HOST(), and the kind's record at +0xBC (the
 * 0xB4-byte status record of status_panel_node_task) is a guest address. The layer words and
 * +0x44 hold the guest address of the sprite group sprite_file_find_group returns, which
 * menu_draw_state_set_layer_entry stores (the decomp truncated the host pointer to u32); field_menu_tint_icon_by_member tints
 * the group itself and takes the host pointer. The decomp's 8-byte pointers had put
 * the record word at host +0xD8, past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Derives the leading scalar from the record's level byte, installs the defaults and
 * the input scalar at +0x14, then lays out modes 0..4 (or the default) with their
 * layer counts (menu_draw_state_allocate_layers) and entries (menu_draw_state_set_layer_entry); mode 2 picks and tints the
 * member icon by the record's +0x03 (field_menu_tint_icon_by_member). Finally it publishes sprite group 2
 * in the third layer and group 4 at +0x44.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void status_panel_setup_state_by_mode(Owner* owner, int unused, int mode_wide, float value)
{
    s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    MenuDraw* state = &owner->state_74;
    Config* config = (Config *)HOST(owner->config_BC);

    state->depth = 150.0f * config->field_01 + (-6940.0f);
    state->auxiliary_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = value;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 0;
    state->render_flags = 0;

    switch (mode) {
    case 0:
        menu_draw_state_allocate_layers(state, 1, 9, 1);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x10), 0x1C, 6, 2);
        menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites3, 0x1D), 0x34, 0x0A, 2);
        menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites3, 0x11), 0xA0, 6, 2);
        menu_draw_state_set_layer_entry(state, 3, GROUP(field_menu_sprites3, 0x1E), 0xB8, 0x0A, 2);
        menu_draw_state_set_layer_entry(state, 4, GROUP(field_menu_sprites3, 0x12), 0x1C, 0x1E, 2);
        menu_draw_state_set_layer_entry(state, 5, GROUP(field_menu_sprites3, 0x1F), 0x34, 0x22, 2);
        menu_draw_state_set_layer_entry(state, 6, GROUP(field_menu_sprites3, 0x13), 0xA0, 0x1E, 2);
        menu_draw_state_set_layer_entry(state, 7, GROUP(field_menu_sprites3, 0x20), 0xB8, 0x22, 2);
        menu_draw_state_set_layer_entry(state, 8, GROUP(field_menu_sprites3, 4), 8, 6, 2);
        break;
    case 1:
        menu_draw_state_allocate_layers(state, 1, 7, 1);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x14), 0x1C, 6, 2);
        menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites3, 0x21), 0x34, 0x0A, 2);
        menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites3, 0x15), 0xA0, 6, 2);
        menu_draw_state_set_layer_entry(state, 3, GROUP(field_menu_sprites3, 0x22), 0xB8, 0x0A, 2);
        menu_draw_state_set_layer_entry(state, 4, GROUP(field_menu_sprites3, 0x16), 0x1C, 0x1E, 2);
        menu_draw_state_set_layer_entry(state, 5, GROUP(field_menu_sprites3, 0x23), 0x34, 0x22, 2);
        menu_draw_state_set_layer_entry(state, 6, GROUP(field_menu_sprites3, 4), 8, 6, 2);
        break;
    case 2: {
        u32 payload;

        menu_draw_state_allocate_layers(state, 3, 1, 1);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
        switch (config->field_03) {
        case 0: payload = GROUP(field_menu_sprites2, 0x2B); break;
        case 1: payload = GROUP(field_menu_sprites2, 0x2C); break;
        case 2: payload = GROUP(field_menu_sprites2, 0x2D); break;
        case 3: payload = GROUP(field_menu_sprites2, 0x2E); break;
        case 4: payload = GROUP(field_menu_sprites2, 0x2F); break;
        case 5: payload = GROUP(field_menu_sprites2, 0x30); break;
        }
        field_menu_tint_icon_by_member(config->field_03, HOST(payload));
        menu_draw_state_set_layer_entry(state, 1, payload, 0x1C, 6, 0);
        menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites2, 0x31), 0x1C, 0x1E, 0);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x38), 0x12, 6, 2);
        break;
    }
    case 3:
        menu_draw_state_allocate_layers(state, 2, 1, 1);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
        menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites2, 0x33), 0x1C, 6, 0);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x38), 0x12, 6, 2);
        break;
    case 4:
        menu_draw_state_allocate_layers(state, 1, 1, 1);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x36), 0x0C, 0x1F, 2);
        break;
    default:
        menu_draw_state_allocate_layers(state, 1, 0, 1);
        menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
        break;
    }

    *WORDS(state->third.groups) = GROUP(field_menu_sprites0, 2);
    PAIRS(state->third.offsets)->first_00 = 0.0f;
    PAIRS(state->third.offsets)->second_04 = 0.0f;
    state->group = GROUP(field_menu_sprites2, 4);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8018C6A8: set up the seven-slot panel's draw state --- */

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), so its layer arrays (allocated by menu_draw_state_allocate_layers) are guest addresses read
 * through HOST(), and the layer words and +0x44 hold the guest address of the sprite
 * group sprite_file_find_group returns, which menu_draw_state_set_layer_entry stores (the decomp truncated the host
 * pointer to u32). The decomp's 8-byte pointers had moved +0x44 to host +0x58.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the defaults and the input scalar at +0x14, allocates one first-layer,
 * eight second-layer and one third-layer entry (menu_draw_state_allocate_layers(1, 8, 1)), publishes the
 * frame group 0x0A, groups 0x10..0x16 and 0x35 at their retail positions, group 2 in
 * the third layer and group 1 at +0x44.
 */

void status_panel_setup_seven_slot_state(StatusPanelSetupSevenSlotStateOwner* owner, float value) {
    MenuDraw* state = &owner->state_74;

    state->depth = -6790.0f;
    state->auxiliary_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = value;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 0;
    state->render_flags = 0;
    menu_draw_state_allocate_layers(state, 1, 8, 1);

    menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites2, 0x0A), 0, 0, 0);
    menu_draw_state_set_layer_entry(state, 0, GROUP(field_menu_sprites3, 0x10), 0x10, 6, 2);
    menu_draw_state_set_layer_entry(state, 1, GROUP(field_menu_sprites3, 0x11), 0x58, 6, 2);
    menu_draw_state_set_layer_entry(state, 2, GROUP(field_menu_sprites3, 0x12), 0xA0, 6, 2);
    menu_draw_state_set_layer_entry(state, 3, GROUP(field_menu_sprites3, 0x13), 0xE8, 6, 2);
    menu_draw_state_set_layer_entry(state, 4, GROUP(field_menu_sprites3, 0x14), 0x10, 0x1E, 2);
    menu_draw_state_set_layer_entry(state, 5, GROUP(field_menu_sprites3, 0x15), 0x58, 0x1E, 2);
    menu_draw_state_set_layer_entry(state, 6, GROUP(field_menu_sprites3, 0x16), 0xA0, 0x1E, 2);
    menu_draw_state_set_layer_entry(state, 7, GROUP(field_menu_sprites3, 0x35), 6, 6, 2);

    *WORDS(state->third.groups) = GROUP(field_menu_sprites0, 2);
    PAIRS(state->third.offsets)->first_00 = 0.0f;
    PAIRS(state->third.offsets)->second_04 = 0.0f;
    state->group = GROUP(field_menu_sprites2, 1);
}

/* --- 0x8018C8B4: seven-slot record value panel --- */

/*
 * Departure from the decomp: the menu
 * payload keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at
 * +0xBC, the 0xB4-byte status record, is a guest address read through HOST(); the
 * decomp's 8-byte pointer put it at host +0xC0, past the block. The record keeps its
 * retail layout: its slots are pairs of s32 (the number and its change state, as
 * status_panel_fill_member_record and status_panel_preview_equipment write them, and menu_draw_eight_digit_number takes the number as s32), so
 * the decomp's `char *` number widened each slot to 0x10 host bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Refreshes the record (status_panel_fill_member_record); kind 3 recomputes the changes (status_panel_preview_equipment), as
 * does kind 2 when equipment_changes_shown is one, also clearing the pending (1) states. Then for
 * each slot it draws sprite 0x10 + i of field_menu_sprites3 (sprite_group_emit_menu_fourth) and beside it a dash
 * for state 1, or else the number coloured by the state (the colour carries over for
 * other states), and restores the text depth.
 */

/* Draws the seven value slots of a record panel (status_panel_text_page record format): each slot is sprite 0x10 + i
 * with its text beside it, a dash for state 1, otherwise the text coloured by state (the colour carries over
 * for unknown states). Kind 2/3 records refresh their text first; kind 2 also clears pending (1) states. */
void status_panel_seven_slot_values(MenuPayload *panel)
{
    s16 x;
    s16 y;
    f32 depth;
    u32 color;
    StatusPanelSevenSlotValuesRecord *record;
    SpriteGroup *sprite;

    record = (StatusPanelSevenSlotValuesRecord *)HOST(panel->kind_data);
    ((void (*)(StatusPanelSevenSlotValuesRecord *, u8, s8, s8, u8))status_panel_fill_member_record)(record, record->flag_03, 0, 0, record->kind_00);
    switch ((s8)record->kind_00) {
    case 2:
        if (equipment_changes_shown == 1) {
            status_panel_preview_equipment(record);
            if (record->slots_08[0].state_04 == 1) {
                record->slots_08[0].state_04 = 0;
            }
            if (record->slots_08[1].state_04 == 1) {
                record->slots_08[1].state_04 = 0;
            }
            if (record->slots_08[2].state_04 == 1) {
                record->slots_08[2].state_04 = 0;
            }
            if (record->slots_08[3].state_04 == 1) {
                record->slots_08[3].state_04 = 0;
            }
            if (record->slots_08[4].state_04 == 1) {
                record->slots_08[4].state_04 = 0;
            }
            if (record->slots_08[5].state_04 == 1) {
                record->slots_08[5].state_04 = 0;
            }
            if (record->slots_08[6].state_04 == 1) {
                record->slots_08[6].state_04 = 0;
            }
        }
        break;
    case 3:
        status_panel_preview_equipment(record);
        break;
    }
    x = (s16)panel->panel.top_right_x;
    y = (s16)panel->panel.top_right_y;
    depth = text_style_get_depth();
    text_style_set_depth(10.0f + panel->draw.depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    color = 0xFF201008;
    sprite = sprite_file_find_group(field_menu_sprites3, 0x10);
    sprite->origin_x_14 = x + 0x10;
    sprite->origin_y_18 = y + 6;
    sprite_group_emit_menu_fourth(sprite, panel->draw.render_flags, panel->draw.mode, 10.0f + panel->draw.depth, panel->draw.auxiliary_04,
                1.0f, 1.0f);
    if (record->slots_08[0].state_04 == 1) {
        text_queue_at_position(x + 0x3F, y + 10, status_panel_seven_slot_values_text);
    } else {
        switch (record->slots_08[0].state_04) {
        case 2:
            color = 0xFF2B5000;
            break;
        case 3:
            color = 0xFF800000;
            break;
        case 0:
            color = 0xFF201008;
            break;
        }
        menu_draw_eight_digit_number(record->slots_08[0].text_00, color, 0, x + 0x3F, y + 10, 10.0f + panel->draw.depth);
    }
    sprite = sprite_file_find_group(field_menu_sprites3, 0x11);
    sprite->origin_x_14 = x + 0x58;
    sprite->origin_y_18 = y + 6;
    sprite_group_emit_menu_fourth(sprite, panel->draw.render_flags, panel->draw.mode, 10.0f + panel->draw.depth, panel->draw.auxiliary_04,
                1.0f, 1.0f);
    if (record->slots_08[1].state_04 == 1) {
        text_queue_at_position(x + 0x87, y + 10, status_panel_seven_slot_values_text);
    } else {
        switch (record->slots_08[1].state_04) {
        case 2:
            color = 0xFF2B5000;
            break;
        case 3:
            color = 0xFF800000;
            break;
        case 0:
            color = 0xFF201008;
            break;
        }
        menu_draw_eight_digit_number(record->slots_08[1].text_00, color, 0, x + 0x87, y + 10, 10.0f + panel->draw.depth);
    }
    sprite = sprite_file_find_group(field_menu_sprites3, 0x12);
    sprite->origin_x_14 = x + 0xA0;
    sprite->origin_y_18 = y + 6;
    sprite_group_emit_menu_fourth(sprite, panel->draw.render_flags, panel->draw.mode, 10.0f + panel->draw.depth, panel->draw.auxiliary_04,
                1.0f, 1.0f);
    if (record->slots_08[2].state_04 == 1) {
        text_queue_at_position(x + 0xCF, y + 10, status_panel_seven_slot_values_text);
    } else {
        switch (record->slots_08[2].state_04) {
        case 2:
            color = 0xFF2B5000;
            break;
        case 3:
            color = 0xFF800000;
            break;
        case 0:
            color = 0xFF201008;
            break;
        }
        menu_draw_eight_digit_number(record->slots_08[2].text_00, color, 0, x + 0xCF, y + 10, 10.0f + panel->draw.depth);
    }
    sprite = sprite_file_find_group(field_menu_sprites3, 0x13);
    sprite->origin_x_14 = x + 0xE8;
    sprite->origin_y_18 = y + 6;
    sprite_group_emit_menu_fourth(sprite, panel->draw.render_flags, panel->draw.mode, 10.0f + panel->draw.depth, panel->draw.auxiliary_04,
                1.0f, 1.0f);
    if (record->slots_08[3].state_04 == 1) {
        text_queue_at_position(x + 0x117, y + 10, status_panel_seven_slot_values_text);
    } else {
        switch (record->slots_08[3].state_04) {
        case 2:
            color = 0xFF2B5000;
            break;
        case 3:
            color = 0xFF800000;
            break;
        case 0:
            color = 0xFF201008;
            break;
        }
        menu_draw_eight_digit_number(record->slots_08[3].text_00, color, 0, x + 0x117, y + 10, 10.0f + panel->draw.depth);
    }
    sprite = sprite_file_find_group(field_menu_sprites3, 0x14);
    sprite->origin_x_14 = x + 0x10;
    sprite->origin_y_18 = y + 0x1E;
    sprite_group_emit_menu_fourth(sprite, panel->draw.render_flags, panel->draw.mode, 10.0f + panel->draw.depth, panel->draw.auxiliary_04,
                1.0f, 1.0f);
    if (record->slots_08[4].state_04 == 1) {
        text_queue_at_position(x + 0x3F, y + 0x22, status_panel_seven_slot_values_text);
    } else {
        switch (record->slots_08[4].state_04) {
        case 2:
            color = 0xFF2B5000;
            break;
        case 3:
            color = 0xFF800000;
            break;
        case 0:
            color = 0xFF201008;
            break;
        }
        menu_draw_eight_digit_number(record->slots_08[4].text_00, color, 0, x + 0x3F, y + 0x22, 10.0f + panel->draw.depth);
    }
    sprite = sprite_file_find_group(field_menu_sprites3, 0x15);
    sprite->origin_x_14 = x + 0x58;
    sprite->origin_y_18 = y + 0x1E;
    sprite_group_emit_menu_fourth(sprite, panel->draw.render_flags, panel->draw.mode, 10.0f + panel->draw.depth, panel->draw.auxiliary_04,
                1.0f, 1.0f);
    if (record->slots_08[5].state_04 == 1) {
        text_queue_at_position(x + 0x87, y + 0x22, status_panel_seven_slot_values_text);
    } else {
        switch (record->slots_08[5].state_04) {
        case 2:
            color = 0xFF2B5000;
            break;
        case 3:
            color = 0xFF800000;
            break;
        case 0:
            color = 0xFF201008;
            break;
        }
        menu_draw_eight_digit_number(record->slots_08[5].text_00, color, 0, x + 0x87, y + 0x22, 10.0f + panel->draw.depth);
    }
    sprite = sprite_file_find_group(field_menu_sprites3, 0x16);
    sprite->origin_x_14 = x + 0xA0;
    sprite->origin_y_18 = y + 0x1E;
    sprite_group_emit_menu_fourth(sprite, panel->draw.render_flags, panel->draw.mode, 10.0f + panel->draw.depth, panel->draw.auxiliary_04,
                1.0f, 1.0f);
    if (record->slots_08[6].state_04 == 1) {
        text_queue_at_position(x + 0xCF, y + 0x22, status_panel_seven_slot_values_text);
    } else {
        switch (record->slots_08[6].state_04) {
        case 2:
            color = 0xFF2B5000;
            break;
        case 3:
            color = 0xFF800000;
            break;
        case 0:
            color = 0xFF201008;
            break;
        }
        menu_draw_eight_digit_number(record->slots_08[6].text_00, color, 0, x + 0xCF, y + 0x22, 10.0f + panel->draw.depth);
    }
    text_colour_stack_pop(1);
    text_style_set_depth(depth);
}

/* --- 0x8018D250: status panel text page --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the menu payload
 * keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at +0xBC,
 * the 0xB4-byte status record, is a guest address read through HOST(); the decomp's
 * 8-byte pointer put it at host +0xC0, past the block. The record keeps its retail
 * layout, as status_panel_fill_member_record fills it: the stat, experience and next-level words are s32
 * numbers (menu_draw_eight_digit_number takes its number as s32), and only the equipment name words
 * +0x4C/+0x50/+0x54 are addresses, guest addresses read through HOST(). The decomp's
 * `char *` numbers had grown the record's page from 0x60 to 0xA8 host bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Refreshes the record (status_panel_fill_member_record), sets the depth +0x74 from its level byte (one
 * step further when +0x28 exceeds lbl_8034B3C0), then draws by the record's mode
 * (+0x02) the stat numbers of page 0 or 1, the weapon and armour or the accessory names
 * (a placeholder for none), or the level and experience lines (the next-level number,
 * or "--------" at rank 99), and restores the text depth.
 */

void status_panel_text_page(MenuPayload *panel) {
    s16 x;
    s16 y;
    StatusPanelTextPageRecord *record;
    f32 depth;
    s32 rank;

    record = (StatusPanelTextPageRecord *)HOST(panel->kind_data);
    ((void (*)(StatusPanelTextPageRecord *, u8, s8, s8, u8))status_panel_fill_member_record)(record, record->flag_03, record->level_01, record->mode_02, record->kind_00);
    if (panel->panel.half_height > 0.0f) {
        panel->draw.depth = 150.0f + (150.0f * (f32)record->level_01 + (-6940.0f));
    } else {
        panel->draw.depth = 150.0f * (f32)record->level_01 + (-6940.0f);
    }
    x = (s16)panel->panel.top_right_x;
    y = (s16)panel->panel.top_right_y;
    depth = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    text_style_set_depth(100.0f + panel->draw.depth);
    switch (record->mode_02) {
    case 0:
        menu_draw_eight_digit_number(record->text_08, 0xFF201008, 0, x + 139, y + 10, 10.0f + panel->draw.depth);
        menu_draw_eight_digit_number(record->text_10, 0xFF201008, 0, x + 269, y + 10, 10.0f + panel->draw.depth);
        menu_draw_eight_digit_number(record->text_18, 0xFF201008, 0, x + 139, y + 34, 10.0f + panel->draw.depth);
        menu_draw_eight_digit_number(record->text_20, 0xFF201008, 0, x + 269, y + 34, 10.0f + panel->draw.depth);
        break;
    case 1:
        menu_draw_eight_digit_number(record->text_28, 0xFF201008, 0, x + 139, y + 10, 10.0f + panel->draw.depth);
        menu_draw_eight_digit_number(record->text_30, 0xFF201008, 0, x + 269, y + 10, 10.0f + panel->draw.depth);
        menu_draw_eight_digit_number(record->text_38, 0xFF201008, 0, x + 139, y + 34, 10.0f + panel->draw.depth);
        break;
    case 2:
        if (record->name_4C != 0) {
            text_queue_at_position(x + 50, y + 6, HOST(record->name_4C));
        } else {
            text_queue_at_position(x + 50, y + 6, menu_empty_name);
        }
        if (record->name_50 != 0) {
            text_queue_at_position(x + 50, y + 30, HOST(record->name_50));
        } else {
            text_queue_at_position(x + 50, y + 30, menu_empty_name);
        }
        break;
    case 3:
        if (record->name_54 != 0) {
            text_queue_at_position(x + 50, y + 6, HOST(record->name_54));
        } else {
            text_queue_at_position(x + 50, y + 6, menu_empty_name);
        }
        break;
    case 4:
        text_queue_at_position(x + 28, y + 6, status_detail_labels[0]);
        text_queue_at_position(x + 28, y + 30, status_detail_labels[1]);
        menu_draw_eight_digit_number(record->text_58, 0xFF201008, 0, x + 272, y + 10, 10.0f + panel->draw.depth);
        rank = record->rank_04;
        if (rank != 99) {
            menu_draw_eight_digit_number(record->text_5C, 0xFF201008, 0, x + 272, y + 34, 10.0f + panel->draw.depth);
        } else {
            text_queue_at_position(x + 188, y + 34, "--------");
        }
        break;
    }
    text_colour_stack_pop(1);
    text_style_set_depth(depth);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8018D7F0: preview an equipment change on the status panel --- */

static inline void compare_stat(StatusPanelPreviewEquipmentCompare *entry, s32 value)
{
    if (value == entry->current) {
        entry->change = 1;
    } else if (value < entry->current) {
        entry->change = 3;
    } else {
        entry->change = 2;
    }
    entry->current = value;
}

static inline void compare_stat_block(StatusPanelPreviewEquipmentState *state, StatusPanelPreviewEquipmentStats *stats)
{
    s32 value_50;
    s32 value_5A;
    s32 value_58;
    s32 value_56;
    s32 value_4A;
    s32 value_54;
    s32 value_52;

    value_52 = stats->stat_52;
    value_54 = stats->stat_54;
    value_4A = stats->stat_4A;
    value_56 = stats->stat_56;
    value_58 = stats->stat_58;
    value_5A = stats->stat_5A;
    value_50 = stats->stat_50;
    compare_stat(&state->stats_08[0], value_52);
    compare_stat(&state->stats_08[1], value_54);
    compare_stat(&state->stats_08[2], value_4A);
    compare_stat(&state->stats_08[3], value_56);
    compare_stat(&state->stats_08[4], value_58);
    compare_stat(&state->stats_08[5], value_5A);
    compare_stat(&state->stats_08[6], value_50);
}

/*
 * status_panel_preview_equipment: preview an equipment change on the status panel.
 *
 * Game: works out the arrows of the equipment screen: puts the item under the cursor (item_stat_rows
 *   +0xB4) on the member in place of the weapon, armour or accessory (the same armour or
 *   accessory again means taking it off), recomputes the member's numbers, records each of seven
 *   stats with whether it stays (1), rises (2) or falls (3), then puts the old piece back.
 * In: state (the panel state: member at +3, seven stat entries from +8).
 * Out: none.
 * Side effects: writes the state's stats and its copies of the three equipped ids
 *   (+0x40/+0x44/+0x48); the member record is changed and restored, with
 *   party_member_derive_numbers run both times.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void status_panel_preview_equipment(StatusPanelPreviewEquipmentState *state) {
    s16 previous;
    CharacterRecord *equipment = &((CharacterRecord *)&game_progress)[state->member_03];
    s32 item;
    s32 category;
    StatusPanelPreviewEquipmentStats *stats = &party_derived_stats[state->member_03];

    state->weapon_40 = equipment->weapon;
    state->armor_44 = equipment->armor;
    state->accessory_48 = equipment->accessory;
    item = *(s32 *)(item_stat_rows + 0xB4);
    category = item_category((s16)item);
    switch (category) {
    case 0:
        previous = equipment->weapon;
        equipment->weapon = item;
        break;
    case 1:
        previous = equipment->armor;
        if (item == equipment->armor) {
            equipment->armor = -1;
        } else {
            equipment->armor = item;
        }
        break;
    case 2:
        previous = equipment->accessory;
        if (item == equipment->accessory) {
            equipment->accessory = -1;
        } else {
            equipment->accessory = item;
        }
        break;
    }
    party_member_derive_numbers(state->member_03);

    compare_stat_block(state, stats);

    switch (category) {
    case 0:
        equipment->weapon = previous;
        break;
    case 1:
        equipment->armor = previous;
        break;
    case 2:
        equipment->accessory = previous;
        break;
    }
    party_member_derive_numbers(state->member_03);
}

/* --- 0x8018DABC: fill a member status panel record --- */

/*
 * Departure from the decomp: the
 * record is the 0xB4-byte block field_menu_create_nodes_68_69, field_menu_build_party_panel_grid and field_menu_create_member_status_panels allocate at the
 * payload's +0xBC (Decision 0012), which keeps its retail layout, so the equipment name
 * words +0x4C/+0x50/+0x54 (item records from item_data_row and the tables armor_records /
 * accessory_records, retail data) and the title name +0x7C (party_title_name_record's record in
 * vyse_titles, which the decomp kept in an s32) are guest addresses. The decomp's 8-byte
 * pointers moved every field from +0x50 by up to 12 bytes; src/game/menus/fn_8018A2D8.c,
 * fn_8018D250.c and fn_8018C8B4.c read the record at retail layout.
 * Port rule: preserve retail ABI and data assumptions and
 * "Retail bugs the port must handle" (status_panel_fill_member_record's prototype, kept as defined here);
 * Decision 0008 and Decision 0012.
 *
 * Fills the panel for party member `index`: the kind and flag bytes, the level, seven
 * character stats (each followed by a zero word), the three equipment ids and their item
 * records (0 for an empty slot, id -1), the experience and next-level threshold
 * (party_member_exp_to_next_level), five member and three character values, the title name, the six stat
 * bytes and the six magic levels (party_member_magic_exp_to_next).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* party_title_name_record ignores its argument and returns the `char *` title-name
   record for the current title rank (party_work_out_vyse_title thresholds the counter);
   declared as its definition returns it. */

void status_panel_fill_member_record(StatusPanelFillMemberRecordPanel *panel, int index_wide, int flag_a_wide, int flag_b_wide, int kind_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    s8 index = (s8)index_wide;
    u8 flag_a = (u8)flag_a_wide;
    u8 flag_b = (u8)flag_b_wide;
    u8 kind = (u8)kind_wide;
    StatusPanelFillMemberRecordParty *party = &(*(StatusPanelFillMemberRecordParty *)&game_progress);
    CharacterRecord *member = &party->members_00[index];
    StatusPanelFillMemberRecordCharacter *character = &((StatusPanelFillMemberRecordCharacter *)&party_derived_stats)[index];

    panel->kind_00 = kind;
    panel->flag_01 = flag_a;
    panel->flag_02 = flag_b;
    panel->index_03 = index;
    panel->level_04 = party->members_00[index].level;
    panel->stat_08 = character->value_52;
    panel->zero_0C = 0;
    panel->stat_10 = character->value_54;
    panel->zero_14 = 0;
    panel->stat_18 = character->value_4A;
    panel->zero_1C = 0;
    panel->stat_20 = character->value_56;
    panel->zero_24 = 0;
    panel->stat_28 = character->value_58;
    panel->zero_2C = 0;
    panel->stat_30 = character->value_5A;
    panel->zero_34 = 0;
    panel->stat_38 = character->value_50;
    panel->zero_3C = 0;

    panel->weapon_40 = member->weapon;
    if (panel->weapon_40 == -1) {
        panel->weapon_name_4C = 0;
    } else {
        panel->weapon_name_4C = GUEST(item_data_row(member->weapon));
    }
    panel->armor_44 = member->armor;
    if (panel->armor_44 == -1) {
        panel->armor_name_50 = 0;
    } else {
        panel->armor_name_50 = GUEST(skies_language_string((char *)armor_records + (member->armor - 0x50) * 0x28)); /* skies: language */
    }
    panel->accessory_48 = member->accessory;
    if (panel->accessory_48 == -1) {
        panel->accessory_name_54 = 0;
    } else {
        panel->accessory_name_54 = GUEST(skies_language_string((char *)accessory_records + (member->accessory - 0xA0) * 0x28)); /* skies: language */
    }

    panel->experience_58 = member->exp;
    panel->next_level_5C = party_member_exp_to_next_level(index);
    panel->value_60 = member->max_hp;
    panel->rank_64 = member->max_mp;
    panel->value_68 = member->spirit;
    panel->value_6C = member->max_spirit;
    panel->value_70 = character->value_48;
    panel->value_74 = character->value_4C;
    panel->value_78 = character->value_4E;
    panel->title_name_7C = GUEST(party_title_name_record(party->title_counter_348));
    panel->stats_80[0] = member->grades[0];
    panel->stats_80[1] = member->grades[1];
    panel->stats_80[2] = member->grades[2];
    panel->stats_80[3] = member->grades[3];
    panel->stats_80[4] = member->grades[4];
    panel->stats_80[5] = member->grades[5];
    panel->magic_98[0] = party_member_magic_exp_to_next(index, 0);
    panel->magic_98[1] = party_member_magic_exp_to_next(index, 1);
    panel->magic_98[2] = party_member_magic_exp_to_next(index, 2);
    panel->magic_98[3] = party_member_magic_exp_to_next(index, 3);
    panel->magic_98[4] = party_member_magic_exp_to_next(index, 4);
    panel->magic_98[5] = party_member_magic_exp_to_next(index, 5);
}

/* --- 0x8018DD24: list row cursor sprite callback of node 0x67 --- */

/*
 * Departure from the decomp: the menu root field_menu_root is a host task (task.h, SkiesTask), so its slot 0,
 * the holder of the current 0x78-byte menu_page_records record, is read at host +0x28
 * rather than retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * For payload type 0x67 places the box record at the row and column the settings words
 * +0x784/+0x7C4 select (one row lower when +0x70C is zero), then runs the node states:
 * zero/0xFE enter one; one updates the box and, for payload mode one, copies the row's
 * +0x74 into payload +0x8C and draws it (field_menu_node_queue); 0x64 becomes 0xFF; 0xFF frees
 * the payload and sets flag 0x40.
 */

void status_panel_list_cursor_callback(SkiesTask *task) {
    PanelRecord *record = &MENU_PAYLOAD(task)->panel;
    s32 index;
    signed short row_offset, column_x;
    float x, y;

    /* Registration selects this callback only for payload type 0x67. */
    switch (MENU_PAYLOAD(task)->id) {
    case 0x67:
        if (*(s32 *)(menu_page_records + 0x70C) == 0) {
            row_offset = 0x18;
            index = *(s32 *)(menu_page_records + 0x784);
            column_x = (signed short)((*(s32 *)(menu_page_records + 0x7C4) % 2) * 0xF8);
        } else {
            row_offset = 0;
            index = *(s32 *)(menu_page_records + 0x784);
            column_x = (signed short)((*(s32 *)(menu_page_records + 0x7C4) % 2) * 0xF8);
        }
    }
    x = (float)(column_x + 0x30);
    y = (float)(index * 0x18 + 0x83 + row_offset);
    panel_record_set_target(record, x, y);
    panel_record_set_position(record, x, y);

    switch (task->state) {
    case 0:
    case 0xFE:
        task->state = 1;
    case 1:
        node_panel_record_step(record);
        panel_record_update_corners(record);
        if (MENU_PAYLOAD(task)->shown == 1) {
            MenuPageRecord **holder = (MenuPageRecord **)((SkiesTask *)field_menu_root)->slots[0];
            float pulse = (*holder)->pulse;

            MENU_PAYLOAD(task)->draw.alpha = pulse;
            field_menu_node_queue(MENU_PAYLOAD(task));
        }
        break;
    case 0x64:
        task->state = 0xFF;
        break;
    case 0xFF:
        menu_node_free_record(MENU_PAYLOAD(task));
        task->flags |= 0x40;
        break;
    }
}
