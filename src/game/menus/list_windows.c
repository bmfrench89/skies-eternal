/*
 * list_windows: list children with quantity labels and the lists built for them.
 */

#include "widescreen_pin.h"
#include "guest.h"
#include "task.h"
#include "shop_state.h"
#include "pad_record.h"
#include "game_progress.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef unsigned char u8;

typedef struct {
    f32 x;
    f32 y;
    f32 z;
    char pad_0C[0x10];
    f32 add_y;
    f32 sub_z;
} ListWindowDrawQuantityLabelCoords;

typedef struct {
    char pad_00[0x30];
    ListWindowDrawQuantityLabelCoords *coords;
} ListWindowDrawQuantityLabelNode;

typedef struct {
    char pad_000[4];
    s16 field_004;
    char pad_006[0x1F2];
    GuestPtr nodes[]; /* ListWindowDrawQuantityLabelNode */
} ListWindowDrawQuantityLabelState;

typedef struct {
    char pad_00[0x24];
    ListWindowDrawQuantityLabelState *state;
} ListWindowDrawQuantityLabelObj;

typedef struct ShopFrame {
    f32 scale_00;
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x10];
    f32 width_1C;
    f32 height_20;
    u8 pad_24[0x32];
    s16 highlight_56;
} ShopFrame;

typedef struct ShopCursor {
    u8 pad_00[8];
    f32 x_08;
    f32 y_0C;
    u8 pad_10[4];
    s16 blink_14;
    u8 pad_16[2];
    u16 page_18;
    u16 row_1A;
    u8 pad_1C[2];
    u8 visible_1E;
} ShopCursor;

typedef struct ShopScroll {
    u8 pad_00[0xA];
    u16 arrows_0A;
    s16 offset_0C;
} ShopScroll;

typedef struct ShopWidget {
    u8 pad_00[0x24];
    u8 *visible_24;
    ShopFrame *frame_28;
    ShopFrame *frame_2C;
    ShopCursor *cursor_30;
    u8 pad_34[4];
    ShopScroll *scroll_38;
} ShopWidget;

typedef struct ShopData {
    u8 pad_00[3];
    u8 state_03;
    s16 quantity_04;
    u16 item_06;
    u8 pad_08;
    u8 usable_09;
    u8 member_0A;
    u8 member_count_0B;
    u8 changed_0C[4];
    s8 members_10[4];
    s16 stats_14[4][4];
    u8 accessory_34;
    u8 pad_35[2];
    u8 ship_37;
    u8 pad_38[0xE4];
    u32 price_11C;
    u32 balance_120;
    u32 step_124;
    u8 pad_128[0xD0];
    GuestPtr widgets_1F8[19]; /* ShopWidget */
} ShopData;

typedef struct ShopListEntry {
    s8 sold_out_00;
    s8 kind_01;
    s16 item_02;
    u8 pad_04[2];
} ShopListEntry;

typedef struct ShopList {
    u8 pad_00[4];
    u16 page_count_04;
    u16 count_06;
    ShopListEntry entries_08[48];
} ShopList;

typedef struct ShopTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    ShopData *data_24;
    u8 pad_28[4];
    ShopList *list_2C;
} ShopTask;

typedef struct PartyStatus {
    u8 pad_00[0x6C];
    s16 accessory_6C;
    u8 pad_6E[0x2E];
} PartyStatus;

typedef struct ShopSlot {
    u16 widget_00;
    f32 open_x_04;
    f32 close_x_08;
} ShopSlot;

typedef struct ShopConfig {
    u8 pad_00[6];
    s8 mode_06;
    u8 pad_07[0x119];
} ShopConfig;

typedef struct ShopSave {
    u8 unknown_0000[0x34C];
    u32 gold_34C;
    u8 unknown_0350[0x1218];
    s8 ship_1568;
    u8 unknown_1569[0x17];
    s16 ship_parts_1580[5];
    s16 ship_items_158A[4];
    u8 unknown_1592[0x10E];
} ShopSave;

typedef struct ShopCheckFourMembersTarget {
    char pad_00[0x34];
    f32 scale_34;
} ShopCheckFourMembersTarget;

typedef struct ShopCheckFourMembersMember {
    char pad_00[0x30];
    ShopCheckFourMembersTarget *target_28;
} ShopCheckFourMembersMember;

typedef struct ShopCheckFourMembersParty {
    char pad_00[0x06];
    u16 id_06;
    char pad_08[0x01];
    u8 forced_09;
    char pad_0A[0x226];
    GuestPtr members_230[4]; /* ShopCheckFourMembersMember */
} ShopCheckFourMembersParty;

typedef struct ShopCheckFourMembersObject {
    char pad_00[0x24];
    ShopCheckFourMembersParty *party_24;
} ShopCheckFourMembersObject;

typedef struct ShopCheckPartyMembersParty {
    char pad_00[0x06];
    u16 id_06;
    char pad_08[0x01];
    u8 forced_09;
    char pad_0A[0x01];
    u8 count_0B;
    char pad_0C[0x04];
    u8 flags_10[0x220];
    GuestPtr members_230[1]; /* ShopCheckFourMembersMember */
} ShopCheckPartyMembersParty;

typedef struct ShopCheckPartyMembersObject {
    char pad_00[0x24];
    ShopCheckPartyMembersParty *party_24;
} ShopCheckPartyMembersObject;

typedef struct ShopMoveFiveWaySelectorRecord {
    char pad_00[0x30];
    void *value_28;
} ShopMoveFiveWaySelectorRecord;

typedef struct ShopMoveFiveWaySelectorPayload {
    char pad_00[0x0A];
    u8 index_0A;
    char pad_0B[0x225];
    GuestPtr records[6]; /* ShopMoveFiveWaySelectorRecord */
} ShopMoveFiveWaySelectorPayload;

typedef struct ShopMoveFiveWaySelectorObject {
    char pad_00[0x24];
    ShopMoveFiveWaySelectorPayload *payload_24;
} ShopMoveFiveWaySelectorObject;

typedef struct ShopResetPartySelectChildrenState {
    unsigned char value_00;
    char pad_01[0x7];
    int value_08;
} ShopResetPartySelectChildrenState;

typedef struct ShopResetPartySelectChildrenData {
    char pad_00[0x1E];
    unsigned char value_1E;
} ShopResetPartySelectChildrenData;

typedef struct ShopResetPartySelectChildrenComponent {
    char pad_00[0x24];
    ShopResetPartySelectChildrenState *state_24;
    void *record_28;
    char pad_2C[0x4];
    ShopResetPartySelectChildrenData *data_30;
} ShopResetPartySelectChildrenComponent;

typedef struct ShopResetPartySelectChildrenContext {
    char pad_00[0x1F8];
    GuestPtr component_1F8; /* ShopResetPartySelectChildrenComponent */
    GuestPtr component_1FC; /* ShopResetPartySelectChildrenComponent */
    GuestPtr component_200; /* ShopResetPartySelectChildrenComponent */
    GuestPtr component_204; /* ShopResetPartySelectChildrenComponent */
    char pad_208[0xC];
    GuestPtr component_214; /* ShopResetPartySelectChildrenComponent */
    GuestPtr component_218; /* ShopResetPartySelectChildrenComponent */
    GuestPtr component_21C; /* ShopResetPartySelectChildrenComponent */
} ShopResetPartySelectChildrenContext;

typedef struct ShopResetPartySelectChildrenObject {
    char pad_00[0x24];
    ShopResetPartySelectChildrenContext *context_24;
} ShopResetPartySelectChildrenObject;

typedef struct ShopBuildBuyListTableEntry {
    u8 head_00[0x4];
    void *resource_04;
    s16 items_08[0x30];
} ShopBuildBuyListTableEntry;

typedef struct ListCursorResetDisplayPositionChild {
  char pad_00[0x08];
  float field_08;
  float field_0C;
  char pad_10[0x0A];
  u16 field_1A;
} ListCursorResetDisplayPositionChild;

_Static_assert(__builtin_offsetof(ListWindowDrawQuantityLabelNode, coords) == __builtin_offsetof(SkiesTask, slots[1]), "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ListWindowDrawQuantityLabelState, nodes) == 0x1F8, "the state's task words start at +0x1F8");
_Static_assert(__builtin_offsetof(ShopData, widgets_1F8) == 0x1F8, "the state's task words start at +0x1F8");
_Static_assert(__builtin_offsetof(ShopData, step_124) == 0x124, "the state keeps retail layout (shop_screen_create_task)");
_Static_assert(__builtin_offsetof(ShopWidget, frame_28) == 0x30, "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopWidget, scroll_38) == 0x50, "a child's +0x38 is task slot 5 (task.h)");
_Static_assert(__builtin_offsetof(ShopTask, list_2C) == 0x38, "the shop list is task slot 2 (task.h)");
_Static_assert(__builtin_offsetof(ShopCheckFourMembersMember, target_28) == __builtin_offsetof(SkiesTask, slots[1]), "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopCheckFourMembersParty, members_230) == 0x230, "task words 14.. are +0x230");
_Static_assert(__builtin_offsetof(ShopCheckPartyMembersParty, members_230) == 0x230, "task words 14.. are +0x230");
_Static_assert(__builtin_offsetof(ShopMoveFiveWaySelectorRecord, value_28) == __builtin_offsetof(SkiesTask, slots[1]), "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopMoveFiveWaySelectorPayload, records) == 0x230, "task words 14.. are +0x230");
_Static_assert(__builtin_offsetof(ShopResetPartySelectChildrenContext, component_1F8) == 0x1F8, "the state's task words start at +0x1F8");
_Static_assert(__builtin_offsetof(ShopResetPartySelectChildrenContext, component_21C) == 0x21C, "task word 9 is +0x21C");
_Static_assert(__builtin_offsetof(ShopResetPartySelectChildrenComponent, record_28) == 0x30, "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopResetPartySelectChildrenComponent, data_30) == 0x40, "a child's +0x30 is task slot 3 (task.h)");
_Static_assert(sizeof(ShopBuildBuyListTableEntry) == 0x70, "shop_records's host records are 0x70 bytes");
_Static_assert(__builtin_offsetof(ShopBuildBuyListTableEntry, items_08) == 0x10, "the items follow the host pointer");
_Static_assert(__builtin_offsetof(ListCursorResetDisplayPositionChild, field_1A) == 0x1A, "the cursor's row is +0x1A");

extern const ShopSlot shop_member_panel_slots[];
extern ShopBuildBuyListTableEntry shop_records[];
extern u8 party_derived_stats[];
extern ShopConfig script_byte_variables;
extern SkiesTask *shop_screen_task;
extern u16 shop_number;
extern char shop_quantity_label_text[];
extern int skies_rule_shop_hold_limit(void); /* src/features/scripting/mod_rules.c */

extern ShopWidget *shop_equipment_comparison_create(ShopTask *task, u8 mode, u16 selector);
extern ShopWidget *shop_titled_mode_box_create(ShopTask *task, u16 index, u16 flag, f32 value);
extern ShopWidget *shop_selection_panel_create(ShopTask *task);
extern ShopWidget *shop_create_member_status_panel(ShopTask *task, u16 kind, u16 member);
extern ShopWidget *shop_create_member_status_panel_alpha(ShopTask *task, u16 index, u16 member, f32 value);
extern ShopWidget *shop_option_list_panel_create(ShopTask *task);
extern ShopWidget *shop_item_count_line_create(ShopTask *task);
extern ShopWidget *shop_price_panel_create(ShopTask *task, u16 selector);
extern ShopWidget *shop_stat_comparison_create(ShopTask *task);
extern void shop_point_detail_window_at_item(ShopWidget *widget, u16 item);
extern void shop_stat_comparison_set_item(ShopWidget *widget, u16 item);
extern ShopWidget *shop_create_selection_panel(ShopTask *task);
extern ShopWidget *shop_text_window_create(ShopTask *task, f32 value);
extern void shop_set_description_text(void *value);
extern void shop_counter_set_step(ShopTask *task);
extern void menu_sound_play_replacing(s16 index);
extern void *menu_sound_play(s16 index);
extern int menu_input_fires(int controller, int input);
extern void shop_row_equip_item(u16 item, u8 member);
extern s32 shop_row_has_equipped(s16 id, s32 flag);
extern u8 shop_first_row_able_to_equip(s16 item);
extern u8 shop_count_rows_able_to_equip(s16 item);
extern void shop_store_item_free_count(int item);
extern void inventory_add_count(s16 item, s32 quantity);
extern void shop_init_entry_table(void);
extern int ship_cannon_slot_kind(int item);
extern void shop_preview_ship_part(s32 item, s32 slot);
extern void shop_copy_ship(void);
extern void shop_preview_member_equipment(s32 item, s32 member);
extern void shop_row_set_weapon_element(u8 member, s8 accessory);
extern u8 shop_row_weapon_element(u8 member);
extern void shop_release_child_visuals(ShopTask *task);
extern void panel_record_set_animation_state(ShopFrame *frame, u16 command, u16 subcode);
extern s32 panel_record_is_animating(ShopFrame *frame);
extern void panel_record_start_two_axis(ShopFrame *frame, s32 duration, s32 mode, f32 x, f32 y);
extern void panel_record_start_transition(ShopFrame *frame, s32 duration, s32 mode, f32 value);
extern void shop_release_child_task_slot(ShopTask *task, u16 index);
extern void text_queue_number(s32 x, s32 y, s32 value, s32 packed);
extern void text_queue_at_position(s32 x, s32 y, void *text);
extern void text_style_set_depth(f32 saved);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);
extern s32 equipment_check_usable(s32 member, s32 item);
extern s32 inventory_owned_count(s32 value);
extern s32 item_base_price(s32 item);
extern u32 item_description_text(s32 item);
extern s32 item_category(s16 item);
extern s8 moon_stones_owned_mask(void);
extern void party_member_set_accessory(s32 member, s16 item);
extern void party_member_set_armor(s32 member, s16 item);
extern void ship_stats_selectors_apply_to(void *configuration, void *state);

void list_window_draw_quantity_label(ListWindowDrawQuantityLabelObj *root, u32 mode, f32 y_offset);
void shop_buy_and_equip_menu(ShopTask *task);
s32 shop_check_four_members(ShopCheckFourMembersObject *object);
s32 shop_check_party_members(ShopCheckPartyMembersObject *object);
int shop_move_five_way_selector(ShopMoveFiveWaySelectorObject *self);
void shop_reset_party_select_children(ShopResetPartySelectChildrenObject *self);
void shop_build_buy_list(SkiesTask *self);
u8 shop_moon_stone_step(int step_wide, int current_stone_wide);
u8 shop_buy_count_step(s32 mode, int current_wide, int key_wide);
void list_cursor_reset_display_position(SkiesTask *obj);

/* --- 0x801A6A88: draw the quantity label beside a list child --- */

#define NODE(word) ((ListWindowDrawQuantityLabelNode *)HOST(word))

/*
 * Departure from the decomp: the shop screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0
 * bytes) keeps its retail layout, so its child task words (+0x1F8 + 4 * i) hold guest
 * addresses (guest.h; tasks live in MEM1), read through HOST(); the decomp's view
 * indexed 8-byte pointers. A child is a task with the host header (task.h), whose
 * visual is slot 1 (retail +0x28, host +0x30); the decomp's view read host +0x28, slot
 * 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Draws the Shift-JIS multiplication sign and the state's two-digit quantity (+0x04) in
 * red beside child mode's panel, at the panel's x and y and the caller's z, keeping the
 * text depth.
 */

/* A child task (task.h): its visual is slot 1, retail +0x28, host +0x30. */

/* A child task named by a state word. */

/* Draws the "x quantity" label (Shift-JIS multiplication sign plus a
 * 2-wide number) beside list node mode of the item transaction menu.
 */
void list_window_draw_quantity_label(ListWindowDrawQuantityLabelObj *root, u32 mode, f32 y_offset) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin, with its list */
    f32 saved = text_style_get_depth();
    ListWindowDrawQuantityLabelCoords *coords;

    text_colour_stack_push();
    /* text colour */
    text_style_set_colour(0xFF2222F0);

    mode = (u16)mode;
    /* panel record: +0 depth, +4 x, +8 y, +0x1C/+0x20 half extents
       (the x/y/z member names are historical) */
    coords = NODE(root->state->nodes[mode])->coords;
    text_style_set_depth(-27.5f + coords->x);

    coords = NODE(root->state->nodes[mode])->coords;
    text_queue_at_position(
        (s32)(336.0f + (coords->y + coords->add_y)),
        (s32)(y_offset + (coords->z - coords->sub_z)),
        shop_quantity_label_text);

    coords = NODE(root->state->nodes[mode])->coords;
    text_queue_number(
        (s32)(360.0f + (coords->y + coords->add_y)),
        (s32)(y_offset + (coords->z - coords->sub_z)),
        root->state->field_004,
        0xC002);

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801A6BDC: the shop's buy and equip menu --- */

#define WIDGET(word) ((ShopWidget *)HOST(word))

#define SHOP_HIGHLIGHT(task)                                                  \
    do {                                                                      \
        ShopWidget *button;                                                   \
        ShopFrame *frame;                                                     \
        s32 command;                                                          \
                                                                              \
        command = 0x14;                                                       \
        if ((task)->data_24->member_0A == 0) {                                \
            command = 0x15;                                                   \
        }                                                                     \
        panel_record_set_animation_state(WIDGET((task)->data_24->widgets_1F8[14])->frame_28, command, 0);  \
        button = WIDGET((task)->data_24->widgets_1F8[15]);                            \
        if (button != 0) {                                                    \
            frame = button->frame_28;                                         \
            command = 0x14;                                                   \
            if ((task)->data_24->member_0A == 1) {                            \
                command = 0x15;                                               \
            }                                                                 \
            panel_record_set_animation_state(frame, command, 0);                                   \
        }                                                                     \
        button = WIDGET((task)->data_24->widgets_1F8[16]);                            \
        if (button != 0) {                                                    \
            frame = button->frame_28;                                         \
            command = 0x14;                                                   \
            if ((task)->data_24->member_0A == 2) {                            \
                command = 0x15;                                               \
            }                                                                 \
            panel_record_set_animation_state(frame, command, 0);                                   \
        }                                                                     \
        button = WIDGET((task)->data_24->widgets_1F8[17]);                            \
        if (button != 0) {                                                    \
            frame = button->frame_28;                                         \
            command = 0x14;                                                   \
            if ((task)->data_24->member_0A == 3) {                            \
                command = 0x15;                                               \
            }                                                                 \
            panel_record_set_animation_state(frame, command, 0);                                   \
        }                                                                     \
        command = 0x14;                                                       \
        if ((task)->data_24->member_0A == 4) {                                \
            command = 0x15;                                                   \
        }                                                                     \
        panel_record_set_animation_state(WIDGET((task)->data_24->widgets_1F8[18])->frame_28, command, 0);  \
    } while (0)

/*
 * Departure from the decomp: the screen
 * state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its retail
 * layout, so its 19 child task words (+0x1F8 + 4 * i) hold guest addresses (guest.h;
 * tasks live in MEM1), stored with GUEST() and read through HOST(); the decomp's view
 * indexed 8-byte pointers. The children are tasks with the host header (task.h), whose
 * slots the decomp's child view already reads. The description text item_description_text returns
 * is a guest address (its override); it goes to the description window (shop_set_description_text) as
 * a host pointer, through HOST(), where the decomp passed the word as a u32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * The per-frame driver of a shop screen: a switch of about 25 states on the state's
 * +0x03. It creates and opens the list, description, detail and party children, moves
 * the cursor over the shop list's pages, shows the selected item's text and the members
 * who can equip it, runs the purchase (price, quantity, gold) and the equip choice, and
 * closes and tears the menu down.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A child task named by a state word. */

static inline ShopListEntry *shop_entry(ShopTask *task, ShopCursor *cursor)
{
    return &task->list_2C->entries_08[(u8)cursor->row_1A + (u8)cursor->page_18 * 6];
}

static inline void shop_update_price(ShopTask *task)
{
    u16 unit;
    s32 balance;

    unit = item_base_price((s16)task->data_24->item_06);
    task->data_24->price_11C = unit * task->data_24->quantity_04;
    balance = (*(ShopSave *)&game_progress).gold_34C - task->data_24->price_11C;
    task->data_24->balance_120 = balance <= 0 ? 0 : balance;
}

static inline void shop_open_members(ShopTask *task)
{
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[0])->frame_28, 6, 5, -260.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[0])->frame_28, 15, 0);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[3])->frame_28, 6, 5, -260.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[3])->frame_28, 15, 2);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[1])->frame_28, 6, 5, -260.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[1])->frame_28, 15, 4);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[2])->frame_28, 6, 5, -240.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[2])->frame_28, 15, 6);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[8])->frame_28, 6, -1, 648.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[8])->frame_28, 15, 0);
    panel_record_start_two_axis(WIDGET(task->data_24->widgets_1F8[7])->frame_28, 6, -1, 640.0f, 480.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[7])->frame_28, 15, 2);
    *WIDGET(task->data_24->widgets_1F8[9])->visible_24 = 1;
    task->data_24->state_03 = 8;
}

static inline void shop_show_windows(ShopTask *task)
{
    *WIDGET(task->data_24->widgets_1F8[0])->visible_24 = 1;
    *WIDGET(task->data_24->widgets_1F8[3])->visible_24 = 1;
    *WIDGET(task->data_24->widgets_1F8[1])->visible_24 = 1;
    *WIDGET(task->data_24->widgets_1F8[2])->visible_24 = 1;
    *WIDGET(task->data_24->widgets_1F8[8])->visible_24 = 1;
    *WIDGET(task->data_24->widgets_1F8[7])->visible_24 = 1;
}

static inline void shop_open_compare(ShopTask *task)
{
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[10])->frame_28, 6, -1, 328.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[10])->frame_28, 15, 0);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[10])->frame_2C, 6, -1, 328.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[10])->frame_2C, 15, 2);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[11])->frame_28, 6, -1, 328.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[11])->frame_28, 15, 4);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[11])->frame_2C, 6, -1, 328.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[11])->frame_2C, 15, 6);
}

static inline void shop_close_compare(ShopTask *task)
{
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[10])->frame_28, 6, -1, 648.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[10])->frame_28, 15, 6);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[10])->frame_2C, 6, -1, 648.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[10])->frame_2C, 15, 4);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[11])->frame_28, 6, -1, 648.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[11])->frame_28, 15, 2);
    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[11])->frame_2C, 6, -1, 648.0f);
    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[11])->frame_2C, 15, 0);
}

static inline void shop_place_cursor(ShopWidget *widget)
{
    widget->cursor_30->y_0C = widget->cursor_30->row_1A * 24;
    widget->cursor_30->x_08 = 0.0f;
}

/* Block-scoped expansion: the button/frame/command locals belong to the
   caller scope, not to an inlined helper (inline-helper locals colour
   differently). */

static inline void shop_return_to_list(ShopTask *task)
{
    task->data_24->state_03 = 3;
    WIDGET(task->data_24->widgets_1F8[8])->scroll_38->arrows_0A = task->list_2C->page_count_04 > 1;
}

static inline void shop_mark_changed(const ShopTask *task, int changed_wide)
{
    u8 changed = (u8)changed_wide; /* skies: narrowed on entry, as on PowerPC */
    task->data_24->changed_0C[task->data_24->member_0A] = changed;
}

static inline u8 shop_selected_member(ShopTask *task)
{
    u8 member;

    member = task->data_24->member_0A;
    return member;
}

void shop_buy_and_equip_menu(ShopTask *task)
{
    int skies_pin;
    s32 count;
    ShopWidget *list;
    s32 page;
    s32 row;
    s32 i;
    u32 usable;
    s32 subcode;
    f32 value;
    f32 scale;
    f32 y;
    s32 before;
    u8 member;
    s8 selected;
    u32 index;
    s32 k;

    switch (task->data_24->state_03) {
    case 0:
        shop_init_entry_table();
        shop_build_buy_list(task);
        *WIDGET(task->data_24->widgets_1F8[4])->visible_24 = 1;
        *WIDGET(task->data_24->widgets_1F8[5])->visible_24 = 1;
        task->data_24->widgets_1F8[7] = GUEST(shop_text_window_create(task, -4450.0f));
        task->data_24->widgets_1F8[8] = GUEST(shop_create_selection_panel(task));
        task->data_24->widgets_1F8[9] = GUEST(shop_stat_comparison_create(task));
        task->data_24->widgets_1F8[2] = GUEST(shop_price_panel_create(task, 0));
        *WIDGET(task->data_24->widgets_1F8[2])->visible_24 = 1;
        WIDGET(task->data_24->widgets_1F8[8])->cursor_30->page_18 = 0;
        WIDGET(task->data_24->widgets_1F8[8])->cursor_30->row_1A = 0;
        task->data_24->quantity_04 = 1;
        task->data_24->state_03 = 1;
        shop_place_cursor(WIDGET(task->data_24->widgets_1F8[8]));
    case 1:
        panel_record_start_two_axis(WIDGET(task->data_24->widgets_1F8[7])->frame_28, 6, -1, 24.0f, 384.0f);
        panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[7])->frame_28, 15, 0);
        shop_set_description_text(HOST(item_description_text(shop_entry(task, WIDGET(task->data_24->widgets_1F8[8])->cursor_30)->item_02)));
        panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[8])->frame_28, 6, -1, 240.0f);
        panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[8])->frame_28, 15, 0);
        shop_point_detail_window_at_item(WIDGET(task->data_24->widgets_1F8[9]),
                    shop_entry(task, WIDGET(task->data_24->widgets_1F8[8])->cursor_30)->item_02);
        task->data_24->state_03 = 2;
        break;

    case 2:
        if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[7])->frame_28) == 0 ||
            (pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(task);
            WIDGET(task->data_24->widgets_1F8[8])->scroll_38->arrows_0A = task->list_2C->page_count_04 > 1;
            task->data_24->state_03 = 3;
        }
        break;

    case 3:
        list = WIDGET(task->data_24->widgets_1F8[8]);
        page = list->cursor_30->page_18;
        row = list->cursor_30->row_1A;
        if (menu_input_fires(0, 1) != 0) {
            task->data_24->state_03 = 0x18;
            WIDGET(task->data_24->widgets_1F8[8])->scroll_38->arrows_0A = 0;
            menu_sound_play(5);
            goto move_cursor;
        } else if (menu_input_fires(0, 4) != 0) {
            if (list->cursor_30->row_1A == 0) {
                list->cursor_30->row_1A = 5;
                for (i = 0; i < 6 - list->cursor_30->row_1A; i++) {
                    if (task->list_2C->entries_08[(u8)list->cursor_30->row_1A +
                                                  (u8)list->cursor_30->page_18 * 6].item_02 != -1) {
                        break;
                    }
                    list->cursor_30->row_1A--;
                }
            } else {
                list->cursor_30->row_1A--;
            }
        } else if (menu_input_fires(0, 5) != 0) {
            list->cursor_30->row_1A++;
            if (list->cursor_30->row_1A == 6) {
                list->cursor_30->row_1A = 0;
            }
            if (shop_entry(task, list->cursor_30)->item_02 == -1) {
                list->cursor_30->row_1A = 0;
            }
        } else if (menu_input_fires(0, 6) != 0) {
            if (list->cursor_30->page_18 == 0) {
                list->cursor_30->page_18 = task->list_2C->page_count_04;
            }
            list->cursor_30->page_18--;
            if (page != list->cursor_30->page_18) {
                WIDGET(task->data_24->widgets_1F8[8])->scroll_38->offset_0C = 0;
            }
            goto snap_row;
        } else if (menu_input_fires(0, 7) != 0) {
            list->cursor_30->page_18++;
            if (list->cursor_30->page_18 == task->list_2C->page_count_04) {
                list->cursor_30->page_18 = 0;
            }
            if (page != list->cursor_30->page_18) {
                WIDGET(task->data_24->widgets_1F8[8])->scroll_38->offset_0C = 0;
            }
        snap_row:
            if (shop_entry(task, list->cursor_30)->item_02 == -1) {
                for (i = 0; i < 6 - list->cursor_30->row_1A; i++) {
                    if (task->list_2C->entries_08[(u8)list->cursor_30->row_1A +
                                                  (u8)list->cursor_30->page_18 * 6].item_02 != -1) {
                        break;
                    }
                    list->cursor_30->row_1A--;
                }
            }
        } else {
            goto no_move;
        }
        if (page != list->cursor_30->page_18 || row != list->cursor_30->row_1A) {
            menu_sound_play(4);
        }
        list = WIDGET(task->data_24->widgets_1F8[8]);
        shop_stat_comparison_set_item(WIDGET(task->data_24->widgets_1F8[9]), shop_entry(task, list->cursor_30)->item_02);
        list->cursor_30->blink_14 = 0;
        goto move_cursor;
    no_move:
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            ShopListEntry *entry = shop_entry(task, WIDGET(task->data_24->widgets_1F8[8])->cursor_30);

            if (entry->sold_out_00 == 0) {
                task->data_24->item_06 = entry->item_02;
                shop_store_item_free_count((s16)task->data_24->item_06);
                task->data_24->quantity_04 = 1;
                shop_update_price(task);
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[9])->frame_28, 6, -1, -624.0f);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[9])->frame_28, 15, 0);
                *WIDGET(task->data_24->widgets_1F8[2])->visible_24 = 0;
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[2])->frame_28, 6, -1, -8.0f);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[2])->frame_28, 15, 1);
                WIDGET(task->data_24->widgets_1F8[8])->scroll_38->arrows_0A = 0;
                menu_sound_play_replacing(2);
                task->data_24->state_03 = 4;
            } else {
                menu_sound_play_replacing(3);
            }
        }
    move_cursor:
        shop_place_cursor(WIDGET(task->data_24->widgets_1F8[8]));
        shop_set_description_text(HOST(item_description_text(shop_entry(task, WIDGET(task->data_24->widgets_1F8[8])->cursor_30)->item_02)));
        break;

    case 4:
        if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[2])->frame_28) == 0 &&
            panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[9])->frame_28) == 0) {
            task->data_24->state_03 = 5;
            *WIDGET(task->data_24->widgets_1F8[9])->visible_24 = 1;
            WIDGET(task->data_24->widgets_1F8[8])->cursor_30->visible_1E = 1;
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(task);
        }
        break;

    case 5:
        if (menu_input_fires(0, 1) != 0) {
            task->data_24->state_03 = 9;
            menu_sound_play(5);
        close_quantity:
            WIDGET(task->data_24->widgets_1F8[8])->cursor_30->visible_1E = 0;
            *WIDGET(task->data_24->widgets_1F8[9])->visible_24 = 0;
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[9])->frame_28, 6, -1, -8.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[9])->frame_28, 15, 2);
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[2])->frame_28, 6, -1, -240.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[2])->frame_28, 15, 0);
            break;
        }
        if (menu_input_fires(0, 4) != 0) {
            task->data_24->quantity_04 =
                ((u8 (*)(s32, u8, u16))shop_buy_count_step)(8, task->data_24->quantity_04, task->data_24->item_06);
        } else if (menu_input_fires(0, 5) != 0) {
            task->data_24->quantity_04 =
                ((u8 (*)(s32, u8, u16))shop_buy_count_step)(4, task->data_24->quantity_04, task->data_24->item_06);
        } else if (menu_input_fires(0, 6) != 0) {
            task->data_24->quantity_04 =
                ((u8 (*)(s32, u8, u16))shop_buy_count_step)(1, task->data_24->quantity_04, task->data_24->item_06);
        } else if (menu_input_fires(0, 7) != 0) {
            task->data_24->quantity_04 =
                ((u8 (*)(s32, u8, u16))shop_buy_count_step)(2, task->data_24->quantity_04, task->data_24->item_06);
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            task->data_24->state_03 = 6;
            WIDGET(task->data_24->widgets_1F8[8])->cursor_30->visible_1E = 0xFF;
            menu_sound_play(2);
            menu_sound_play_replacing(0x19);
        }
        y = WIDGET(task->data_24->widgets_1F8[8])->cursor_30->row_1A * 24 + 12;
        scale = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xFF2222F0);
        text_style_set_depth(-27.5f + WIDGET(task->data_24->widgets_1F8[8])->frame_28->scale_00);
        {
            ShopFrame *frame = WIDGET(task->data_24->widgets_1F8[8])->frame_28;

            skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin, with its list */
            ((void (*)(s16, s16, const char *))text_queue_at_position)(336.0f + (frame->x_04 + frame->width_1C),
                        y + (frame->y_08 - frame->height_20), shop_quantity_label_text);
        }
        {
            ShopFrame *frame = WIDGET(task->data_24->widgets_1F8[8])->frame_28;

            ((void (*)(int, s32, s32, s32))text_queue_number)((s16)(360.0f + (frame->x_04 + frame->width_1C)),
                        y + (frame->y_08 - frame->height_20), task->data_24->quantity_04,
                        0xC002);
            skies_widescreen_pin(skies_pin);
        }
        text_colour_stack_pop(1);
        text_style_set_depth(scale);
        shop_update_price(task);
        shop_counter_set_step(task);
        break;

    case 6:
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            (*(ShopSave *)&game_progress).gold_34C -= task->data_24->price_11C;
            task->data_24->price_11C = 0;
        } else if (task->data_24->price_11C <= task->data_24->step_124) {
            (*(ShopSave *)&game_progress).gold_34C -= task->data_24->price_11C;
            task->data_24->price_11C = 0;
        } else {
            task->data_24->price_11C -= task->data_24->step_124;
            (*(ShopSave *)&game_progress).gold_34C -= task->data_24->step_124;
        }
        if (task->data_24->price_11C == 0) {
            inventory_add_count(task->data_24->item_06, (u8)task->data_24->quantity_04);
            shop_build_buy_list(task);
            task->data_24->state_03 = 7;
            menu_sound_play_replacing(0x18);
            task->data_24->step_124 = 0;
        }
        break;

    case 7:
        task->data_24->members_10[0] = task->data_24->members_10[1] =
            task->data_24->members_10[2] = task->data_24->members_10[3] = -1;
        task->data_24->member_count_0B = 0;
        task->data_24->widgets_1F8[14] = task->data_24->widgets_1F8[15] =
            task->data_24->widgets_1F8[16] = task->data_24->widgets_1F8[17] = 0;
        shop_store_item_free_count((s16)task->data_24->item_06);
        task->data_24->stats_14[0][0] = task->data_24->stats_14[0][1] =
            task->data_24->stats_14[0][2] = task->data_24->stats_14[0][3] = 0;
        task->data_24->stats_14[1][0] = task->data_24->stats_14[1][1] =
            task->data_24->stats_14[1][2] = task->data_24->stats_14[1][3] = 0;
        task->data_24->stats_14[2][0] = task->data_24->stats_14[2][1] =
            task->data_24->stats_14[2][2] = task->data_24->stats_14[2][3] = 0;
        task->data_24->stats_14[3][0] = task->data_24->stats_14[3][1] =
            task->data_24->stats_14[3][2] = task->data_24->stats_14[3][3] = 0;
        switch (item_category(task->data_24->item_06)) {
        case 0:
            if (shop_count_rows_able_to_equip(task->data_24->item_06)) {
                task->data_24->members_10[0] = shop_first_row_able_to_equip(task->data_24->item_06);
                task->data_24->accessory_34 = shop_row_weapon_element(task->data_24->members_10[0]);
                task->data_24->member_count_0B = 1;
                shop_open_members(task);
            } else {
                task->data_24->state_03 = 10;
            }
            break;
        case 1:
        case 2:
            task->data_24->member_0A = 0;
            for (i = 0; i < 4; i++) {
                if (equipment_check_usable(SHOP_STATE(shop_screen_task)->party_38[i].member_04,
                                (s16)task->data_24->item_06) != 0) {
                    task->data_24->members_10[task->data_24->member_count_0B] = i;
                    task->data_24->stats_14[i][0] = SHOP_STATE(shop_screen_task)->party_38[i].equipment_0A[0];
                    task->data_24->stats_14[i][1] = SHOP_STATE(shop_screen_task)->party_38[i].equipment_0A[1];
                    task->data_24->stats_14[i][2] = SHOP_STATE(shop_screen_task)->party_38[i].equipment_0A[2];
                    task->data_24->member_count_0B++;
                    if (((s32 (*)(s16, u8))shop_row_has_equipped)(task->data_24->item_06, i) != 0) {
                        task->data_24->member_0A++;
                    }
                }
            }
            if (task->data_24->member_0A == task->data_24->member_count_0B) {
                task->data_24->member_0A = 4;
            }
            if (task->data_24->member_count_0B == 0) {
                task->data_24->state_03 = 10;
            } else {
                shop_open_members(task);
            }
            break;
        case 5:
        case 6:
            switch (script_byte_variables.mode_06) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 12:
                task->data_24->state_03 = 10;
                break;
            default:
                if (equipment_check_usable(0, (s16)task->data_24->item_06) == 2 &&
                    (*(ShopSave *)&game_progress).ship_1568 != -1) {
                    shop_open_members(task);
                } else {
                    task->data_24->state_03 = 10;
                }
                break;
            }
            break;
        case 3:
        case 4:
        case 7:
            task->data_24->state_03 = 10;
            break;
        }
        break;

    case 8:
        if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[2])->frame_28) != 0) {
            if ((pad_record_table[0]->pressed & 0x100) == 0) {
                break;
            }
            shop_release_child_visuals(task);
        }
        switch (item_category(task->data_24->item_06)) {
        case 0:
            shop_show_windows(task);
            task->data_24->member_0A = 0;
            task->data_24->widgets_1F8[12] = GUEST(shop_item_count_line_create(task));
            task->data_24->widgets_1F8[18] = GUEST(shop_selection_panel_create(task));
            task->data_24->widgets_1F8[10] = GUEST(shop_equipment_comparison_create(task, 0, task->data_24->members_10[0]));
            task->data_24->widgets_1F8[11] = GUEST(shop_equipment_comparison_create(task, 1, task->data_24->members_10[0]));
            task->data_24->widgets_1F8[13] = GUEST(shop_create_member_status_panel(task, 0, task->data_24->members_10[0]));
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[13])->frame_28, 6, 4, -8.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[13])->frame_28, 15, 2);
            task->data_24->stats_14[0][0] =
                SHOP_STATE(shop_screen_task)->party_38[task->data_24->members_10[0]].equipment_0A[0];
            shop_preview_member_equipment((s16)task->data_24->item_06, task->data_24->members_10[0]);
            task->data_24->widgets_1F8[14] = GUEST(shop_option_list_panel_create(task));
            WIDGET(task->data_24->widgets_1F8[14])->cursor_30->page_18 =
                ((u8 (*)(s32, u8))shop_moon_stone_step)(0, shop_row_weapon_element(task->data_24->members_10[0]));
            task->data_24->changed_0C[task->data_24->members_10[0]] = 0;
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[14])->frame_28, 6, 4, -8.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[14])->frame_28, 15, 4);
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 6, 5, -8.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 15, 0);
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 6, 5, -8.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 15, 6);
            shop_open_compare(task);
            task->data_24->state_03 = 0xB;
            break;
        case 1:
        case 2:
            shop_show_windows(task);
            task->data_24->widgets_1F8[12] = GUEST(shop_item_count_line_create(task));
            task->data_24->widgets_1F8[18] = GUEST(shop_selection_panel_create(task));
            i = 0;
            usable = 0;
            task->data_24->changed_0C[0] = task->data_24->changed_0C[1] =
                task->data_24->changed_0C[2] = task->data_24->changed_0C[3] = 0;
            for (; i < task->data_24->member_count_0B; i++) {
                if (((s32 (*)(s16, u8))shop_row_has_equipped)(task->data_24->item_06, task->data_24->members_10[i]) != 0) {
                    value = 0.7f;
                    usable++;
                } else {
                    value = 1.0f;
                }
                shop_preview_member_equipment((s16)task->data_24->item_06, task->data_24->members_10[i]);
                task->data_24->widgets_1F8[shop_member_panel_slots[i].widget_00] = GUEST(shop_create_member_status_panel_alpha(task, i, task->data_24->members_10[i], value));
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[i].widget_00])->frame_28, 6, 4, shop_member_panel_slots[i].open_x_04);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[i].widget_00])->frame_28, 15, i * 2 + 2);
            }
            if (usable == task->data_24->member_count_0B) {
                i = 0;
                task->data_24->member_0A = 4;
            } else {
                for (i = 0; i < task->data_24->member_count_0B; i++) {
                    if (((s32 (*)(s16, u8))shop_row_has_equipped)(task->data_24->item_06, task->data_24->members_10[i]) == 0) {
                        break;
                    }
                }
                task->data_24->member_0A = i;
            }
            task->data_24->widgets_1F8[10] = GUEST(shop_equipment_comparison_create(task, 0, task->data_24->members_10[i]));
            task->data_24->widgets_1F8[11] = GUEST(shop_equipment_comparison_create(task, 1, task->data_24->members_10[i]));
            member = task->data_24->member_count_0B * 2 + 2;
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 6, 5, -8.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 15, 0);
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 6, 5, -8.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 15, member);
            shop_open_compare(task);
            task->data_24->state_03 = 0xF;
            break;
        case 5:
            task->data_24->ship_37 = 0;
            task->data_24->member_0A = 0;
            task->data_24->changed_0C[0] = task->data_24->changed_0C[1] =
                task->data_24->changed_0C[2] = task->data_24->changed_0C[3] = 0;
            task->data_24->widgets_1F8[10] =
                GUEST(shop_equipment_comparison_create(task, 2, ship_cannon_slot_kind((s16)task->data_24->item_06)));
            task->data_24->widgets_1F8[11] =
                GUEST(shop_equipment_comparison_create(task, 3, ship_cannon_slot_kind((s16)task->data_24->item_06)));
            task->data_24->stats_14[0][0] = SHOP_STATE(shop_screen_task)->parts_D8[0].id_00;
            task->data_24->stats_14[0][1] = SHOP_STATE(shop_screen_task)->parts_D8[1].id_00;
            task->data_24->stats_14[0][2] = SHOP_STATE(shop_screen_task)->parts_D8[2].id_00;
            task->data_24->stats_14[0][3] = SHOP_STATE(shop_screen_task)->parts_D8[3].id_00;
            shop_preview_ship_part((s16)task->data_24->item_06, 0);
            shop_preview_ship_part((s16)task->data_24->item_06, 1);
            shop_preview_ship_part((s16)task->data_24->item_06, 2);
            shop_preview_ship_part((s16)task->data_24->item_06, 3);
            for (i = 0; i < 4; i++) {
                if ((*(ShopSave *)&game_progress).ship_items_158A[i] == task->data_24->item_06) {
                    value = 0.7f;
                } else {
                    value = 1.0f;
                }
                task->data_24->widgets_1F8[shop_member_panel_slots[i].widget_00] = GUEST(shop_titled_mode_box_create(task, i, 0, value));
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[i].widget_00])->frame_28, 6, 4, shop_member_panel_slots[i].open_x_04);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[i].widget_00])->frame_28, 15, i * 2 + 2);
            }
            goto open_ship;
        case 6:
            task->data_24->member_0A = 0;
            task->data_24->ship_37 = 1;
            task->data_24->changed_0C[0] = task->data_24->changed_0C[1] =
                task->data_24->changed_0C[2] = task->data_24->changed_0C[3] = 0;
            task->data_24->widgets_1F8[10] = GUEST(shop_equipment_comparison_create(task, 4, 0));
            task->data_24->widgets_1F8[11] = GUEST(shop_equipment_comparison_create(task, 5, 0));
            task->data_24->stats_14[0][0] = SHOP_STATE(shop_screen_task)->accessories_10A[0];
            task->data_24->stats_14[0][1] = SHOP_STATE(shop_screen_task)->accessories_10A[1];
            task->data_24->stats_14[0][2] = SHOP_STATE(shop_screen_task)->accessories_10A[2];
            shop_preview_ship_part((s16)task->data_24->item_06, 0);
            shop_preview_ship_part((s16)task->data_24->item_06, 1);
            shop_preview_ship_part((s16)task->data_24->item_06, 2);
            for (i = 0; i < 3; i++) {
                if ((*(ShopSave *)&game_progress).ship_parts_1580[i] == task->data_24->item_06) {
                    value = 0.7f;
                } else {
                    value = 1.0f;
                }
                task->data_24->widgets_1F8[shop_member_panel_slots[i].widget_00] = GUEST(shop_titled_mode_box_create(task, i, 1, value));
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[i].widget_00])->frame_28, 6, 4, shop_member_panel_slots[i].open_x_04);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[i].widget_00])->frame_28, 15, i * 2 + 2);
            }
        open_ship:
            shop_show_windows(task);
            task->data_24->widgets_1F8[12] = GUEST(shop_item_count_line_create(task));
            task->data_24->widgets_1F8[18] = GUEST(shop_selection_panel_create(task));
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 6, 5, -8.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 15, 0);
            panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 6, 5, -8.0f);
            panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 15, (u8)(i * 2 + 2));
            shop_open_compare(task);
            task->data_24->state_03 = 0x13;
            break;
        case 3:
        case 4:
        case 7:
            task->data_24->member_0A = 0;
            task->data_24->state_03 = 10;
            break;
        }
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(task);
        }
        break;

    case 10:
        task->data_24->state_03 = 9;
        goto close_quantity;

    case 9:
        if (menu_input_fires(0, 1) != 0 || (pad_record_table[0]->pressed & 0x200) != 0) {
            shop_release_child_visuals(task);
        reopen_list:
            *WIDGET(task->data_24->widgets_1F8[2])->visible_24 = 1;
            shop_return_to_list(task);
        } else if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[2])->frame_28) == 0 &&
                   panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[9])->frame_28) == 0) {
            goto reopen_list;
        }
        break;

    case 11:
        if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[18])->frame_28) == 0 &&
            panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[11])->frame_2C) == 0) {
            task->data_24->state_03 = 0xC;
            if (shop_check_party_members(task) != 0) {
                task->data_24->member_0A = 4;
            }
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(task);
            task->data_24->state_03 = 0xC;
            if (shop_check_party_members(task) != 0) {
                task->data_24->member_0A = 4;
            }
        }
        break;

    case 12:
        if ((pad_record_table[0]->pressed & 0x200) != 0) {
            if (task->data_24->member_0A != 4) {
                WIDGET(task->data_24->widgets_1F8[14])->scroll_38->arrows_0A = 1;
                task->data_24->changed_0C[task->data_24->members_10[0]] = 0;
                ((PartyStatus *)shop_screen_task->slots[1])[task->data_24->members_10[0]].accessory_6C = -1;
                shop_row_equip_item(task->data_24->stats_14[0][0], task->data_24->members_10[0]);
                shop_row_set_weapon_element(task->data_24->members_10[0], task->data_24->accessory_34);
                shop_init_entry_table();
                shop_store_item_free_count((s16)task->data_24->item_06);
                shop_check_party_members(task);
            }
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            switch (task->data_24->member_0A) {
            case 0:
            case 1:
            case 2:
            case 3:
                if (task->data_24->usable_09 != 0 &&
                    WIDGET(task->data_24->widgets_1F8[14])->scroll_38->arrows_0A != 0) {
                    shop_row_equip_item(task->data_24->item_06, task->data_24->members_10[0]);
                    if (moon_stones_owned_mask() != 0) {
                        shop_row_set_weapon_element(task->data_24->members_10[0],
                                    WIDGET(task->data_24->widgets_1F8[14])->cursor_30->page_18);
                        ((PartyStatus *)shop_screen_task->slots[1])[task->data_24->members_10[0]].accessory_6C =
                            WIDGET(task->data_24->widgets_1F8[14])->cursor_30->page_18;
                        task->data_24->changed_0C[task->data_24->members_10[0]] = 1;
                    } else {
                        shop_row_set_weapon_element(task->data_24->members_10[0], task->data_24->accessory_34);
                        ((PartyStatus *)shop_screen_task->slots[1])[task->data_24->members_10[0]].accessory_6C =
                            task->data_24->accessory_34;
                        task->data_24->changed_0C[task->data_24->members_10[0]] = 1;
                    }
                    shop_init_entry_table();
                    shop_store_item_free_count((s16)task->data_24->item_06);
                    if (shop_check_party_members(task) != 0) {
                        task->data_24->member_0A = 4;
                    }
                    menu_sound_play_replacing(0x16);
                    SHOP_HIGHLIGHT(task);
                    WIDGET(task->data_24->widgets_1F8[14])->scroll_38->arrows_0A = 0;
                } else {
                    menu_sound_play_replacing(3);
                }
                break;
            case 4:
                menu_sound_play_replacing(2);
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[13])->frame_28, 6, 5, -348.0f);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[13])->frame_28, 15, 4);
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[14])->frame_28, 6, 5, -348.0f);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[14])->frame_28, 15, 2);
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 6, 5, -348.0f);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 15, 6);
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 6, 5, -348.0f);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 15, 0);
                shop_close_compare(task);
                task->data_24->state_03 = 0xE;
                break;
            }
        } else if (shop_move_five_way_selector(task) == 0) {
            if (menu_input_fires(0, 6) != 0) {
                if (task->data_24->member_0A == 0 &&
                    WIDGET(task->data_24->widgets_1F8[14])->scroll_38->arrows_0A != 0 &&
                    task->data_24->stats_14[0][0] ==
                        SHOP_STATE(shop_screen_task)->party_38[task->data_24->members_10[0]].equipment_0A[0]) {
                    before = WIDGET(task->data_24->widgets_1F8[14])->cursor_30->page_18;
                    WIDGET(task->data_24->widgets_1F8[14])->cursor_30->page_18 = ((u8 (*)(s32, u8))shop_moon_stone_step)(-1, before);
                    if (before != WIDGET(task->data_24->widgets_1F8[14])->cursor_30->page_18) {
                        menu_sound_play(0);
                    }
                }
            } else if (menu_input_fires(0, 7) != 0) {
                if (task->data_24->member_0A == 0 &&
                    WIDGET(task->data_24->widgets_1F8[14])->scroll_38->arrows_0A != 0 &&
                    task->data_24->stats_14[0][0] ==
                        SHOP_STATE(shop_screen_task)->party_38[task->data_24->members_10[0]].equipment_0A[0]) {
                    before = WIDGET(task->data_24->widgets_1F8[14])->cursor_30->page_18;
                    WIDGET(task->data_24->widgets_1F8[14])->cursor_30->page_18 = ((u8 (*)(s32, u8))shop_moon_stone_step)(1, before);
                    if (before != WIDGET(task->data_24->widgets_1F8[14])->cursor_30->page_18) {
                        menu_sound_play(0);
                    }
                }
            }
        }
        break;

    case 14:
        if (menu_input_fires(0, 1) != 0 || (pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(task);
            shop_release_child_task_slot(task, 12);
            shop_release_child_task_slot(task, 18);
            shop_release_child_task_slot(task, 10);
            shop_release_child_task_slot(task, 11);
            shop_release_child_task_slot(task, 13);
            shop_release_child_task_slot(task, 14);
            shop_reset_party_select_children(task);
            shop_release_child_visuals(task);
            shop_return_to_list(task);
        } else {
            if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[10])->frame_28) == 0) {
                shop_release_child_task_slot(task, 12);
                shop_release_child_task_slot(task, 18);
                shop_release_child_task_slot(task, 10);
                shop_release_child_task_slot(task, 11);
                shop_release_child_task_slot(task, 13);
                shop_release_child_task_slot(task, 14);
                shop_reset_party_select_children(task);
                task->data_24->state_03 = 0x17;
            }
        }
        break;

    case 15:
        if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[18])->frame_28) == 0 &&
            panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[11])->frame_2C) == 0) {
            task->data_24->state_03 = 0x10;
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(task);
            task->data_24->state_03 = 0x10;
        }
        break;

    case 16:
        if ((pad_record_table[0]->pressed & 0x200) != 0) {
            if (task->data_24->member_0A == 4) {
                break;
            }
            switch (item_category(task->data_24->item_06)) {
            case 1:
                if (task->data_24->item_06 ==
                    task->data_24->stats_14[task->data_24->members_10[task->data_24->member_0A]][1]) {
                    break;
                }
                task->data_24->changed_0C[task->data_24->members_10[task->data_24->member_0A]] = 0;
                party_member_set_armor(SHOP_STATE(shop_screen_task)
                                ->party_38[task->data_24->members_10[task->data_24->member_0A]]
                                .member_04,
                            task->data_24->stats_14[task->data_24->members_10[task->data_24->member_0A]][1]);
                goto refresh_members;
            case 2:
                if (task->data_24->item_06 ==
                    task->data_24->stats_14[task->data_24->members_10[task->data_24->member_0A]][2]) {
                    break;
                }
                task->data_24->changed_0C[task->data_24->members_10[task->data_24->member_0A]] = 0;
                party_member_set_accessory(SHOP_STATE(shop_screen_task)
                                ->party_38[task->data_24->members_10[task->data_24->member_0A]]
                                .member_04,
                            task->data_24->stats_14[task->data_24->members_10[task->data_24->member_0A]][2]);
            refresh_members:
                shop_init_entry_table();
                shop_store_item_free_count((s16)task->data_24->item_06);
                if (shop_check_party_members(task) != 0) {
                    task->data_24->member_0A = 4;
                }
                shop_check_party_members(task);
                break;
            }
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            switch (task->data_24->member_0A) {
            case 0:
            case 1:
            case 2:
            case 3:
                if (task->data_24->usable_09 != 0 &&
                    ((s32 (*)(s16, u8))shop_row_has_equipped)(task->data_24->item_06,
                                task->data_24->members_10[task->data_24->member_0A]) == 0) {
                    task->data_24->changed_0C[task->data_24->members_10[task->data_24->member_0A]] = 1;
                    shop_row_equip_item(task->data_24->item_06,
                                task->data_24->members_10[task->data_24->member_0A]);
                    menu_sound_play_replacing(0x16);
                    goto refresh_members;
                } else {
                    menu_sound_play_replacing(3);
                }
                break;
            case 4:
                menu_sound_play_replacing(2);
                shop_check_party_members(task);
                for (k = 0, subcode = task->data_24->member_count_0B * 2;
                     k < (count = task->data_24->member_count_0B); k++, subcode -= 2) {
                    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[k].widget_00])->frame_28, 6, 5, shop_member_panel_slots[k].close_x_08);
                    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[k].widget_00])->frame_28, 15, subcode);
                }
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 6, 5, -348.0f);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 15, (u8)(count * 2 + 2));
                panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 6, 5, -348.0f);
                panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 15, 0);
                shop_close_compare(task);
                task->data_24->state_03 = 0x11;
                break;
            }
        } else if (shop_move_five_way_selector(task) != 0) {
            if (task->data_24->member_0A != 4) {
                selected = task->data_24->members_10[task->data_24->member_0A];
                if (selected != -1) {
                    WIDGET(task->data_24->widgets_1F8[11])->frame_28->highlight_56 = selected;
                    WIDGET(task->data_24->widgets_1F8[10])->frame_28->highlight_56 = selected;
                }
            }
        }
        break;

    case 17:
        if (menu_input_fires(0, 1) != 0 || (pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(task);
            shop_release_child_task_slot(task, 12);
            shop_release_child_task_slot(task, 18);
            shop_release_child_task_slot(task, 10);
            shop_release_child_task_slot(task, 11);
            for (i = 0; i < 4; i++) {
                shop_release_child_task_slot(task, i + 14);
            }
            shop_reset_party_select_children(task);
            shop_release_child_visuals(task);
            shop_return_to_list(task);
        } else {
            if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[12])->frame_28) == 0) {
                shop_release_child_task_slot(task, 12);
                shop_release_child_task_slot(task, 18);
                shop_release_child_task_slot(task, 10);
                shop_release_child_task_slot(task, 11);
                for (i = 0; i < 4; i++) {
                    shop_release_child_task_slot(task, i + 14);
                }
                shop_reset_party_select_children(task);
                shop_return_to_list(task);
            }
        }
        break;

    case 18:
        task->data_24->state_03 = 0x12;
        break;

    case 19:
        shop_store_item_free_count((s16)task->data_24->item_06);
        if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[18])->frame_28) == 0 &&
            panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[11])->frame_2C) == 0) {
            task->data_24->state_03 = 0x14;
            if (shop_check_four_members(task) != 0) {
                task->data_24->member_0A = 4;
            }
            shop_check_four_members(task);
            SHOP_HIGHLIGHT(task);
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(task);
            task->data_24->state_03 = 0x14;
            if (shop_check_four_members(task) != 0) {
                task->data_24->member_0A = 4;
            }
            shop_check_four_members(task);
            SHOP_HIGHLIGHT(task);
        }
        break;

    case 20:
        if (menu_input_fires(0, 1) != 0) {
            index = shop_selected_member(task);
            if (index < 4 && task->data_24->changed_0C[index] != 0) {
                if (task->data_24->ship_37 == 0) {
                    (*(ShopSave *)&game_progress).ship_parts_1580[index] = task->data_24->stats_14[0][index];
                } else {
                    (*(ShopSave *)&game_progress).ship_items_158A[index] = task->data_24->stats_14[0][index];
                }
                shop_mark_changed(task, 0);
                ship_stats_selectors_apply_to(party_derived_stats + 0x2DC, &(*(ShopSave *)&game_progress).ship_1568);
                shop_copy_ship();
                shop_store_item_free_count((s16)task->data_24->item_06);
                shop_check_four_members(task);
                SHOP_HIGHLIGHT(task);
            }
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            switch (task->data_24->member_0A) {
            case 0:
            case 1:
            case 2:
            case 3:
                if (task->data_24->ship_37 == 0) {
                    if ((*(ShopSave *)&game_progress).ship_parts_1580[task->data_24->member_0A] !=
                            task->data_24->item_06 &&
                        task->data_24->usable_09 != 0) {
                        (*(ShopSave *)&game_progress).ship_parts_1580[task->data_24->member_0A] =
                            task->data_24->item_06;
                        shop_mark_changed(task, 1);
                        menu_sound_play_replacing(0x16);
                    } else {
                        menu_sound_play_replacing(3);
                        break;
                    }
                } else {
                    if (((*(ShopSave *)&game_progress).ship_items_158A[shop_selected_member(task)] == (s16)task->data_24->item_06 ? 1 : 0) == 0 &&
                        task->data_24->usable_09 != 0) {
                        (*(ShopSave *)&game_progress).ship_items_158A[shop_selected_member(task)] = (s16)task->data_24->item_06;
                        shop_mark_changed(task, 1);
                        menu_sound_play_replacing(0x16);
                    } else {
                        menu_sound_play_replacing(3);
                        break;
                    }
                }
                menu_sound_play_replacing(2);
                ship_stats_selectors_apply_to(party_derived_stats + 0x2DC, &(*(ShopSave *)&game_progress).ship_1568);
                shop_copy_ship();
                shop_store_item_free_count((s16)task->data_24->item_06);
                if (shop_check_four_members(task) != 0) {
                    task->data_24->member_0A = 4;
                }
                shop_check_four_members(task);
                SHOP_HIGHLIGHT(task);
                break;
            case 4:
                if (task->data_24->ship_37 == 0) {
                    for (subcode = 0, k = 8; subcode < 4; subcode++, k -= 2) {
                        panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[subcode].widget_00])->frame_28, 6, 4, shop_member_panel_slots[subcode].close_x_08);
                        panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[subcode].widget_00])->frame_28, 15, k + 2);
                    }
                    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 6, 5, -348.0f);
                    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 15, 12);
                    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 6, 5, -348.0f);
                    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 15, 0);
                    shop_close_compare(task);
                } else {
                    for (subcode = 0, k = 6; subcode < 3; subcode++, k -= 2) {
                        panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[subcode].widget_00])->frame_28, 6, 4, shop_member_panel_slots[subcode].close_x_08);
                        panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[shop_member_panel_slots[subcode].widget_00])->frame_28, 15, k + 2);
                    }
                    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 6, 5, -348.0f);
                    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[12])->frame_28, 15, 10);
                    panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 6, 5, -348.0f);
                    panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[18])->frame_28, 15, 0);
                    shop_close_compare(task);
                }
                task->data_24->state_03 = 0x15;
                menu_sound_play_replacing(2);
                break;
            }
        } else if (menu_input_fires(0, 4) != 0) {
            page = task->data_24->member_0A;
            if (task->data_24->ship_37 == 0) {
                if (task->data_24->member_0A == 0) {
                    task->data_24->member_0A = 4;
                } else {
                    task->data_24->member_0A--;
                }
            } else if (task->data_24->member_0A == 0) {
                task->data_24->member_0A = 4;
            } else if (task->data_24->member_0A == 4) {
                task->data_24->member_0A = 2;
            } else {
                task->data_24->member_0A--;
            }
            member = task->data_24->member_0A;
            if (member != 4) {
                WIDGET(task->data_24->widgets_1F8[11])->frame_28->highlight_56 = member;
                WIDGET(task->data_24->widgets_1F8[10])->frame_28->highlight_56 = member;
            }
            if (page != task->data_24->member_0A) {
                menu_sound_play(4);
            }
            SHOP_HIGHLIGHT(task);
        } else if (menu_input_fires(0, 5) != 0) {
            page = task->data_24->member_0A;
            if (task->data_24->ship_37 == 0) {
                task->data_24->member_0A = page + 1;
                if (task->data_24->member_0A == 5) {
                    task->data_24->member_0A = 0;
                }
            } else {
                task->data_24->member_0A = page + 1;
                if (task->data_24->member_0A == 3) {
                    task->data_24->member_0A = 4;
                } else if (task->data_24->member_0A == 5) {
                    task->data_24->member_0A = 0;
                }
            }
            member = task->data_24->member_0A;
            if (member != 4) {
                WIDGET(task->data_24->widgets_1F8[11])->frame_28->highlight_56 = member;
                WIDGET(task->data_24->widgets_1F8[10])->frame_28->highlight_56 = member;
            }
            SHOP_HIGHLIGHT(task);
            if (page != task->data_24->member_0A) {
                menu_sound_play(4);
            }
        }
        break;

    case 21:
        if (menu_input_fires(0, 1) != 0 || (pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(task);
        } else if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[12])->frame_28) != 0) {
            break;
        }
        shop_release_child_task_slot(task, 12);
        shop_release_child_task_slot(task, 18);
        shop_release_child_task_slot(task, 10);
        shop_release_child_task_slot(task, 11);
        shop_release_child_task_slot(task, 14);
        shop_release_child_task_slot(task, 14);
        shop_release_child_task_slot(task, 15);
        shop_release_child_task_slot(task, 16);
        shop_release_child_task_slot(task, 17);
        shop_reset_party_select_children(task);
        task->data_24->state_03 = 0x17;
        break;

    case 23:
        if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[1])->frame_28) == 0) {
            shop_return_to_list(task);
        } else if ((pad_record_table[0]->pressed & 0x100) != 0 || menu_input_fires(0, 1) != 0) {
            shop_release_child_visuals(task);
            shop_return_to_list(task);
        }
        break;

    case 24:
        panel_record_start_two_axis(WIDGET(task->data_24->widgets_1F8[7])->frame_28, 6, -1, 640.0f, 480.0f);
        panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[7])->frame_28, 15, 0);
        panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[8])->frame_28, 6, -1, 648.0f);
        panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[8])->frame_28, 15, 0);
        panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[9])->frame_28, 6, -1, -624.0f);
        panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[9])->frame_28, 15, 0);
        panel_record_start_transition(WIDGET(task->data_24->widgets_1F8[9])->frame_2C, 6, -1, -624.0f);
        panel_record_set_animation_state(WIDGET(task->data_24->widgets_1F8[9])->frame_2C, 15, 0);
        task->data_24->state_03 = 0x19;
    case 25:
        if (menu_input_fires(0, 1) != 0) {
            shop_release_child_task_slot(task, 7);
            shop_release_child_task_slot(task, 8);
            shop_release_child_task_slot(task, 9);
            shop_release_child_task_slot(task, 2);
            *WIDGET(task->data_24->widgets_1F8[4])->visible_24 = 0;
            *WIDGET(task->data_24->widgets_1F8[5])->visible_24 = 0;
            task->data_24->state_03 = 0x1A;
        } else if (panel_record_is_animating(WIDGET(task->data_24->widgets_1F8[7])->frame_28) == 0) {
            shop_release_child_task_slot(task, 7);
            shop_release_child_task_slot(task, 8);
            shop_release_child_task_slot(task, 9);
            shop_release_child_task_slot(task, 2);
            *WIDGET(task->data_24->widgets_1F8[4])->visible_24 = 0;
            *WIDGET(task->data_24->widgets_1F8[5])->visible_24 = 0;
            task->data_24->state_03 = 0x1A;
        }
        break;

    case 26:
        task->state_19 = 5;
        break;
    }
}

/* --- 0x801AACB0: check the four party members and mark their visuals --- */

#define SHOP_CHECK_FOUR_MEMBERS_MEMBER(word) ((ShopCheckFourMembersMember *)HOST(word))

/*
 * Departure from the decomp: the shop screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0
 * bytes) keeps its retail layout, so its child task words (+0x1F8 + 4 * i) hold guest
 * addresses (guest.h; tasks live in MEM1), read through HOST(); the decomp's view
 * declared 8-byte pointers at host +0x230 + 8 * i. A child is a task with the host
 * header (task.h), whose visual is slot 1 (retail +0x28, host +0x30); the decomp's view
 * read host +0x28, slot 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * The fixed-count party check: by the party level (item_category; 5 four members, 6
 * three) asks shop_row_has_equipped about each member and sets the members' visual scales to
 * lbl_8034B7F4 (pass) or lbl_8034B7F8 (fail); returns 1 when every member passes or the
 * party is not forced.
 */

/* A child task (task.h): its visual is slot 1, retail +0x28, host +0x30. */

/* A child task named by a state word. */

s32 shop_check_four_members(ShopCheckFourMembersObject *object)
{
    s32 result = 0;
    u32 hits;
    u32 i;

    switch (item_category(object->party_24->id_06)) {
    case 5:
        hits = 0;
        if (object->party_24->forced_09 != 0) {
            if (shop_row_has_equipped(object->party_24->id_06, 0) != 0) {
                hits++;
            }
            if (shop_row_has_equipped(object->party_24->id_06, 1) != 0) {
                hits++;
            }
            if (shop_row_has_equipped(object->party_24->id_06, 2) != 0) {
                hits++;
            }
            if (shop_row_has_equipped(object->party_24->id_06, 3) != 0) {
                hits++;
            }
            if (hits != 4) {
                goto partial4;
            }
        }
        result = 1;
        SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[0])->target_28->scale_34 = 0.7f;
        SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[1])->target_28->scale_34 = 0.7f;
        SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[2])->target_28->scale_34 = 0.7f;
        SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[3])->target_28->scale_34 = 0.7f;
        break;
    partial4:
        for (i = 0; i < 4; i++) {
            if (shop_row_has_equipped(object->party_24->id_06, (u8)i) != 0) {
                SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[i])->target_28->scale_34 = 0.7f;
            } else {
                SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[i])->target_28->scale_34 = 1.0f;
            }
        }
        break;
    case 6:
        hits = 0;
        if (object->party_24->forced_09 != 0) {
            if (shop_row_has_equipped(object->party_24->id_06, 0) != 0) {
                hits++;
            }
            if (shop_row_has_equipped(object->party_24->id_06, 1) != 0) {
                hits++;
            }
            if (shop_row_has_equipped(object->party_24->id_06, 2) != 0) {
                hits++;
            }
            if (hits != 3) {
                goto partial3;
            }
        }
        result = 1;
        SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[0])->target_28->scale_34 = 0.7f;
        SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[1])->target_28->scale_34 = 0.7f;
        SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[2])->target_28->scale_34 = 0.7f;
        break;
    partial3:
        for (i = 0; i < 3; i++) {
            if (shop_row_has_equipped(object->party_24->id_06, (u8)i) != 0) {
                SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[i])->target_28->scale_34 = 0.7f;
            } else {
                SHOP_CHECK_FOUR_MEMBERS_MEMBER(object->party_24->members_230[i])->target_28->scale_34 = 1.0f;
            }
        }
        break;
    }
    return result;
}

/* --- 0x801AAFAC: check the party's members and mark their visuals --- */

#define SHOP_CHECK_PARTY_MEMBERS_MEMBER(word) ((ShopCheckFourMembersMember *)HOST(word))

/*
 * Departure from the decomp: the shop screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0
 * bytes) keeps its retail layout, so its child task words (+0x1F8 + 4 * i) hold guest
 * addresses (guest.h; tasks live in MEM1), read through HOST(); the decomp's view
 * declared 8-byte pointers at host +0x230 + 8 * i. A child is a task with the host
 * header (task.h), whose visual is slot 1 (retail +0x28, host +0x30); the decomp's view
 * read host +0x28, slot 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Walks the party's count members, asks shop_row_has_equipped (party id, the member's flag byte)
 * about each and sets its visual's scale to lbl_8034B7F4 (pass, or fail when not
 * forced) or lbl_8034B7F8 (fail while forced); returns 1 when the whole party passes or
 * a member fails while not forced.
 */

/* A child task (task.h): its visual is slot 1, retail +0x28, host +0x30. */

/* A child task named by a state word. */

s32 shop_check_party_members(ShopCheckPartyMembersObject *object)
{
    u32 i;
    u32 hits;
    s32 result = 0;

    for (i = hits = 0; i < object->party_24->count_0B; i++) {
        ShopCheckPartyMembersParty *party = object->party_24;
        s16 id = party->id_06;
        if (shop_row_has_equipped(id, party->flags_10[i]) != 0) {
            SHOP_CHECK_PARTY_MEMBERS_MEMBER(object->party_24->members_230[i])->target_28->scale_34 = 0.7f;
            hits++;
            if (hits == object->party_24->count_0B) {
                result = 1;
            }
        } else if (object->party_24->forced_09 != 0) {
            SHOP_CHECK_PARTY_MEMBERS_MEMBER(object->party_24->members_230[i])->target_28->scale_34 = 1.0f;
        } else {
            SHOP_CHECK_PARTY_MEMBERS_MEMBER(object->party_24->members_230[i])->target_28->scale_34 = 0.7f;
            result = 1;
        }
    }
    return result;
}

/* --- 0x801AB094: move the shop's five-way selector --- */

#define RECORD(word) ((ShopMoveFiveWaySelectorRecord *)HOST(word))

/*
 * Departure from the decomp: the shop
 * screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its
 * retail layout, so its child task words (+0x1F8 + 4 * i) hold guest addresses
 * (guest.h; tasks live in MEM1), read through HOST(); the decomp's view declared 8-byte
 * pointers at host +0x230 + 8 * i. A child is a task with the host header (task.h),
 * whose visual is slot 1 (retail +0x28, host +0x30); the decomp's view read host +0x28,
 * slot 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Moves the selector on inputs 4 and 5, wrapping and skipping the missing children with
 * retail's scan rules; signals a change (menu_sound_play(0)) and sets each present child's
 * visual to mode 0x15 when selected, else 0x14 (panel_record_set_animation_state).
 */

/* A child task (task.h): its visual is slot 1, retail +0x28, host +0x30. */

/* A child task named by a state word. */

int shop_move_five_way_selector(ShopMoveFiveWaySelectorObject *self) {
    int changed = 0;
    u8 old_index = self->payload_24->index_0A;
    int i;
    int mode;

    if (menu_input_fires(0, 4) != 0) {
        changed = 1;
        if (self->payload_24->index_0A == 0) {
            self->payload_24->index_0A = 4;
        } else {
            self->payload_24->index_0A--;
        }

        if (RECORD(self->payload_24->records[self->payload_24->index_0A]) == 0) {
            for (i = 5; i; i--) {
                if (RECORD(self->payload_24->records[self->payload_24->index_0A]) != 0) {
                    break;
                }
                if (self->payload_24->index_0A == 0) {
                    self->payload_24->index_0A = 5;
                } else {
                    self->payload_24->index_0A--;
                }
            }
        }
    } else if (menu_input_fires(0, 5) != 0) {
        changed = 1;
        self->payload_24->index_0A++;
        if (self->payload_24->index_0A == 5) {
            self->payload_24->index_0A = 0;
        }

        if (RECORD(self->payload_24->records[self->payload_24->index_0A]) == 0) {
            for (i = 5; i; i--) {
                if (RECORD(self->payload_24->records[self->payload_24->index_0A]) != 0) {
                    break;
                }
                self->payload_24->index_0A++;
                if (self->payload_24->index_0A == 5) {
                    self->payload_24->index_0A = 0;
                }
            }
        }
    }

    if (old_index != self->payload_24->index_0A) {
        ((void (*)(int))menu_sound_play)(0);
    }

    mode = 0x14;
    if (self->payload_24->index_0A == 0) {
        mode = 0x15;
    }
    panel_record_set_animation_state(RECORD(self->payload_24->records[0])->value_28, mode, 0);
    {
        ShopMoveFiveWaySelectorRecord *record = RECORD(self->payload_24->records[1]);
        void *value;
        if (record != 0) {
            mode = 0x14;
            value = record->value_28;
            if (self->payload_24->index_0A == 1) {
                mode = 0x15;
            }
            panel_record_set_animation_state(value, mode, 0);
        }
    }
    {
        ShopMoveFiveWaySelectorRecord *record = RECORD(self->payload_24->records[2]);
        void *value;
        if (record != 0) {
            mode = 0x14;
            value = record->value_28;
            if (self->payload_24->index_0A == 2) {
                mode = 0x15;
            }
            panel_record_set_animation_state(value, mode, 0);
        }
    }
    {
        ShopMoveFiveWaySelectorRecord *record = RECORD(self->payload_24->records[3]);
        void *value;
        if (record != 0) {
            mode = 0x14;
            value = record->value_28;
            if (self->payload_24->index_0A == 3) {
                mode = 0x15;
            }
            panel_record_set_animation_state(value, mode, 0);
        }
    }
    mode = 0x14;
    if (self->payload_24->index_0A == 4) {
        mode = 0x15;
    }
    panel_record_set_animation_state(RECORD(self->payload_24->records[4])->value_28, mode, 0);

    return changed;
}

/* --- 0x801AB328: reset the shop's party-select children --- */

#define COMPONENT(word) ((ShopResetPartySelectChildrenComponent *)HOST(word))

/*
 * Departure from the decomp: the
 * shop screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps
 * its retail layout, so its child task words (+0x1F8 + 4 * i) hold guest addresses
 * (guest.h; tasks live in MEM1), read through HOST(); the decomp's view declared 8-byte
 * pointers, putting the words at host +0x1F8 .. +0x238. The children are tasks with the
 * host header (task.h), whose slots the decomp's child view already reads.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Clears the state byte of six children (words 0, 1, 3, 7, 8 and 9 of the state) and
 * starts their visuals' transitions with retail's durations, modes and constants; sets
 * child 9's +0x08 word to 0xFFFF and clears child 8's +0x1E byte.
 */

/* A child task named by a state word. */

void shop_reset_party_select_children(ShopResetPartySelectChildrenObject *self) {
    COMPONENT(self->context_24->component_1F8)->state_24->value_00 = 0;
    COMPONENT(self->context_24->component_204)->state_24->value_00 = 0;
    COMPONENT(self->context_24->component_1FC)->state_24->value_00 = 0;
    COMPONENT(self->context_24->component_218)->state_24->value_00 = 0;
    COMPONENT(self->context_24->component_214)->state_24->value_00 = 0;

    COMPONENT(self->context_24->component_1F8)->state_24->value_00 = 0;
    panel_record_start_transition(COMPONENT(self->context_24->component_1F8)->record_28, 6, 4,
                -8.0f);
    ((void (*)(void *, int, int))panel_record_set_animation_state)(COMPONENT(self->context_24->component_1F8)->record_28, 0xF, 0);

    COMPONENT(self->context_24->component_204)->state_24->value_00 = 0;
    panel_record_start_transition(COMPONENT(self->context_24->component_204)->record_28, 6, 4,
                -8.0f);
    ((void (*)(void *, int, int))panel_record_set_animation_state)(COMPONENT(self->context_24->component_204)->record_28, 0xF, 1);

    COMPONENT(self->context_24->component_1FC)->state_24->value_00 = 0;
    panel_record_start_transition(COMPONENT(self->context_24->component_1FC)->record_28, 6, 4,
                -8.0f);
    ((void (*)(void *, int, int))panel_record_set_animation_state)(COMPONENT(self->context_24->component_1FC)->record_28, 0xF, 2);

    COMPONENT(self->context_24->component_218)->state_24->value_00 = 0;
    panel_record_start_transition(COMPONENT(self->context_24->component_218)->record_28, 6, -1,
                240.0f);
    ((void (*)(void *, int, int))panel_record_set_animation_state)(COMPONENT(self->context_24->component_218)->record_28, 0xF, 0);

    COMPONENT(self->context_24->component_214)->state_24->value_00 = 0;
    panel_record_start_two_axis(COMPONENT(self->context_24->component_214)->record_28, 6, -1,
                24.0f, 384.0f);
    ((void (*)(void *, int, int))panel_record_set_animation_state)(COMPONENT(self->context_24->component_214)->record_28, 0xF, 1);

    COMPONENT(self->context_24->component_21C)->state_24->value_00 = 0;
    panel_record_start_transition(COMPONENT(self->context_24->component_21C)->record_28, 6, -1,
                -8.0f);
    ((void (*)(void *, int, int))panel_record_set_animation_state)(COMPONENT(self->context_24->component_21C)->record_28, 0xF, 1);
    COMPONENT(self->context_24->component_21C)->state_24->value_08 = 0xFFFF;
    COMPONENT(self->context_24->component_218)->data_30->value_1E = 0;
}

/* --- 0x801AB580: build the shop Buy list --- */

/*
 * Departure from the decomp: two layout
 * fixes.
 * - The shop table shop_records is 43 records of 0x68 retail bytes: a 4-byte head, the
 *   resource pointer shop_create_detail_window reads at +0x04, and 48 s16 item ids at +0x08
 *   (-1 for none). Its host layout (config/data_layouts.json) moves the pointer to +0x08
 *   and the items to +0x10, at a 0x70 stride, the shape shop_create_detail_window's view compiles
 *   to. The decomp walked the record as halfwords from its retail start, so on the host
 *   it read the items from the pointer and the next record's head.
 * - The list is the shop task's slot 2 (retail +0x2C, host +0x38, task.h), where the shop
 *   menu reads it (src/game/menus/fn_801A6BDC.c, ShopTask list_2C). The decomp's
 *   `char pad[0x2C]; s8 *` is slot 1 (host +0x30) on the host.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0012 (the shop screen's state).
 *
 * For the table's current shop (shop_number), writes 48 six-byte records at +0x08 of
 * the list: a flag at +0, the item's class (item_category) at +1 and the item at
 * +2, or -1 in all three for an empty slot. The flag at +0 is 1 when the item's price
 * (item_base_price) is 0 or more than the party's gold (game_progress + 0x34C), or when the
 * party holds 99 of it (inventory_owned_count). Then the item count goes at +0x06 and the six-row
 * page count at +0x04.
 */

/*
 * shop_build_buy_list: builds the shop's Buy list from the current shop's stock.
 *
 * Game: the stock a shop keeper offers on the Buy screen (Erinn in Pirate Isle's hideout:
 *   Sacri Crystal, Magic Droplet, Curia Crystal; docs/game/shops.md), paged six rows at a time.
 * In: self, the shop task; the current shop shop_number; the shop table shop_records (43
 *   records, 48 s16 item ids each); the party's gold at game_progress + 0x34C; price
 *   (item_base_price), class (item_category) and count held (inventory_owned_count).
 * Out: nothing.
 * Side effects: fills the 0x128-byte list in task slot 2 (retail +0x2C, host +0x38): 48 six-byte
 *   entries from +0x08 {flag, class, item} (flag 1 when the price is 0 or above the gold, or 99
 *   are held; the flag's on-screen use is inferred), item count at +0x06, page count at +0x04.
 * Confirmed: the wrong slot (slot 1) and the half-swapped table were found by the byte-order
 *   sweep and fixed in PR #43 (the development notes; decision 0012's shop addendum;
 *   the development notes, "A record walked as halfwords"). A buy at Erinn's shop matches
 *   Dolphin frame for frame (PR #88, tools/routes/hideout-shop.ap); inferred to run there.
 */
void shop_build_buy_list(SkiesTask *self) {
    s8 *output = self->slots[2]; /* skies: slot 2, host +0x38 (task.h) */
    const s16 *items = shop_records[shop_number].items_08;
    s16 key;
    s32 offset;
    u32 i;
    u32 entry_count;
    s32 available;
    s32 invalid;
    u32 page_count;

    entry_count = 0;
    offset = 0;

    for (i = 0; i < 0x30; i++, offset += 6) {
        if (items[i] != -1) {
            *(s16 *)(output + offset + 0xa) = items[i];
            output[offset + 9] = item_category(items[i]);
            key = (s16)(u16)items[i];
            if ((u16)item_base_price(key) == 0) {
                available = 1;
            } else if ((*(s32 *)(((u8 *)&game_progress) + 0x34c) / (u16)item_base_price(key)) == 0) {
                available = 1;
            } else if ((s8)inventory_owned_count(key) >= skies_rule_shop_hold_limit()) {
                /* skies: mod rules: the console's test is == 99, the most anyone holds; a mod's
                 * lower limit greys an item held past it too (mod_rules.h). */
                available = 1;
            } else {
                available = 0;
            }
            entry_count++;
            output[offset + 8] = available;
        } else {
            invalid = -1;
            output[offset + 9] = invalid;
            *(s16 *)(output + offset + 0xa) = invalid;
            output[offset + 8] = invalid;
        }
    }

    ((u16 *)output)[3] = entry_count;
    page_count = entry_count / 6 + ((entry_count % 6) != 0);
    ((u16 *)output)[2] = page_count;
}

/* --- 0x801AB6E8: step the moon stone choice --- */

/*
 * shop_moon_stone_step: step the moon stone choice.
 *
 * Game: moves the buy-and-equip menu's moon stone choice to the next stone the party owns in a
 *   direction, wrapping round the six.
 * In: step (the step, a signed byte), current_stone (the current stone).
 * Out: the new stone, the current one when none is found, 0 when the party owns none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u8 shop_moon_stone_step(int step_wide, int current_stone_wide) { u8 step = (u8)step_wide; u8 current_stone = (u8)current_stone_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 mask = moon_stones_owned_mask();
    s32 index;
    s32 i;

    if (mask == 0) {
        return 0;
    }

    index = (s32)(s8)current_stone + (s32)(s8)step;
    if (index < 0) {
        index = 5;
    }
    if (index >= 6) {
        index = 0;
    }

    for (i = 0; i < 6; i++) {
        if (index == 7) {
            index = 0;
        }
        if (mask & (1 << index)) {
            return (u8)index;
        }
        index += (s32)(s8)step;
    }

    return current_stone;
}

/* --- 0x801AB82C: step the buy count --- */

/*
 * shop_buy_count_step: step the buy count.
 *
 * Game: changes how many of an item the player is buying: modes 4 and 8 step by one, 1 and 2 by
 *   ten, kept between 1 and the most the gold affords, 99, and 99 less the number owned; plays
 *   the cursor sound when it changes.
 * In: mode (the direction), current (the count), key (the item).
 * Out: the new count, 0 when the party cannot afford one.
 * Side effects: menu_sound_play(0).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u8 shop_buy_count_step(s32 mode, int current_wide, int key_wide) { u8 current = (u8)current_wide; s16 key = (s16)key_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 factor;
    u32 maximum;
    s32 upper;
    u32 result;

    factor = (u16)item_base_price(key);
    maximum = *(u32 *)(((u8 *)&game_progress) + 0x34C) / factor;
    if (maximum == 0) {
        return 0;
    }

    /* skies: mod rules: 99 on the console (mod_rules.h, shop_hold_limit). */
    if (maximum > (u32)skies_rule_shop_hold_limit()) {
        maximum = (u32)skies_rule_shop_hold_limit();
    }

    upper = skies_rule_shop_hold_limit() - (s8)inventory_owned_count(key);
    if (maximum > (u32)upper) {
        maximum = (u32)upper;
    }

    result = current;
    switch (mode) {
    case 4:
        if (result > 1) {
            result--;
        }
        break;
    case 8:
        if (result < maximum) {
            result++;
        }
        break;
    case 1:
        if (maximum + 1 < 10) {
            result = 1;
        } else {
            if (result < 10) {
                result = 1;
            } else {
                result -= 10;
            }
            if (result == 0) {
                result = 1;
            }
        }
        break;
    case 2:
        if (maximum + 1 < 10) {
            result = maximum;
        } else {
            result += 10;
            if (result >= maximum + 1) {
                result = maximum;
            }
        }
        break;
    }

    if (result != current) {
        ((void * (*)(int))menu_sound_play)(0);
    }
    return result;
}

/* --- 0x801AB98C: reset a list cursor's display position --- */

#define CURSOR(obj) ((ListCursorResetDisplayPositionChild *)(obj)->slots[3])

/*
 * Departure from the decomp: its callers pass a widget task with the host header (task.h) (src/game/menus/fn_801B9B48.c,
 * src/game/menus/fn_801B7624.c, src/game/menus/fn_801BA9CC.c), whose cursor is slot 3 (retail
 * +0x30, host +0x40; shop_item_exchange_menu's Widget cursor, shop_buy_menu_task's cursor_30). The decomp
 * declared `char pad[0x30]; Child *`, which on the host is slot 1 (+0x30), the widget's
 * window record: the row was read from, and the position written into, the window.
 * src/game/menus/fn_801B5644.c fixed the same pattern.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Sets the cursor's y (+0x0C) to its row (+0x1A) times 24 and its x (+0x08) to
 * lbl_8034B7C4.
 */

/* The cursor: task slot 3 (retail +0x30, host +0x40; task.h). */

/* Resets a list cursor's display position: y = row * 24, x = 0. */
void list_cursor_reset_display_position(SkiesTask *obj) {
  CURSOR(obj)->field_0C = (float)(CURSOR(obj)->field_1A * 0x18);
  CURSOR(obj)->field_08 = 0.0f;
}
