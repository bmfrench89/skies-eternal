/*
 * node_command_list: the command-menu item lists, the help text node and the option rows.
 */

#include "guest.h"
#include "menu_payload.h"
#include "sprite.h"
#include "task.h"
#include "menu_page.h"
#include "character_record.h"
#include "game_progress.h"
#include "node_command_list.h"

typedef unsigned int u32;

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef float f32;

typedef struct Child {
    s8 kind_00;
    u8 pad_01[2];
    u8 flag_03;
} Child;

typedef struct CommandListDrawItemsItem {
    u8 pad_00[5];
    s8 count_05;
    u8 highlight_06;
    s8 element_07;
    s32 id_08;
    GuestPtr label_0C;
} CommandListDrawItemsItem;

typedef struct State {
    float field_00;
    float field_04;
    u32 field_08;
    u32 field_0C;
    float field_10;
    float field_14;
    float field_18;
    float field_1C;
    GuestPtr field_20;
    GuestPtr field_24;
    char pad_28[4];
    GuestPtr field_2C;
    GuestPtr field_30;
    char pad_34[0x10];
    u32 field_44;
} State;

typedef struct Kind {
    s8 value;
} Kind;

typedef struct CommandListSetupTwoEntryStateState {
    float field_00, field_04; u32 field_08, field_0C;
    float field_10, field_14, field_18, field_1C;
    GuestPtr field_20; GuestPtr field_24; char pad_28[0x1C]; u32 field_44;
} CommandListSetupTwoEntryStateState;

typedef struct CommandListSetupOneEntryStateObject {
    float field_00;
    float field_04;
    u32 field_08;
    u32 field_0C;
    float field_10;
    float field_14;
    float field_18;
    float field_1C;
    GuestPtr field_20; /* u32[] */
    GuestPtr field_24; /* float[] */
    u8 pad_28[0x1C];
    u32 field_44;
} CommandListSetupOneEntryStateObject;

typedef struct Descriptor {
    u8 byte_00;
    s8 byte_01;
    s8 byte_02;
    s8 byte_03;
} Descriptor;

typedef struct CommandListEntryFillQuery {
    u8 bytes[0x88];
} CommandListEntryFillQuery;

typedef struct CommandListEntryFillDescriptor {
    u8 bytes[0x64];
} CommandListEntryFillDescriptor;

typedef struct HelpTextNodeCallbackChild {
    s32 pad_00;
    GuestPtr text_04; /* char * */
} HelpTextNodeCallbackChild;

typedef struct OptionRowDrawSub {
    s32 index;
} OptionRowDrawSub;

typedef struct OptionRowDrawEntry {
    char pad00[0x04];
    GuestPtr field04; /* the label */
    GuestPtr field08; /* the choices */
    GuestPtr field0C;
    char pad10[0x04];
} OptionRowDrawEntry;

_Static_assert(sizeof(CommandListDrawItemsItem) == 0x10, "list items are 0x10 bytes");
_Static_assert(sizeof(State) == 0x48, "the draw state keeps its retail 0x48 bytes");
_Static_assert(sizeof(CommandListSetupTwoEntryStateState) == 0x48, "the draw state keeps its retail 0x48 bytes");
_Static_assert(sizeof(CommandListSetupOneEntryStateObject) == 0x48, "the draw state keeps its retail 0x48 bytes");
_Static_assert(sizeof(HelpTextNodeCallbackChild) == 0x08, "the kind's record is 0x08 retail bytes (field_menu_create_node_60)");
_Static_assert(sizeof(OptionRowDrawEntry) == 0x14, "an option entry is 0x14 retail bytes");

extern OptionRowDrawEntry settings_options[];
extern char command_list_help_text1[];
extern char command_list_help_text2[];
/* skies: language (decision 0048): Japanese text the executable map moved (language.h). */
extern const char *skies_language_string(const char *us);
extern char command_list_help_text3[];
extern char command_list_help_text4[];
extern char command_list_help_text5[];
extern u32 menu_page_records[];
extern const f32 command_list_depth_offset[2];
extern void* field_menu_sprites0; extern void* field_menu_sprites2;
extern void *field_menu_sprites2;
extern void* field_menu_sprites3;
extern SkiesTask *field_menu_root;
extern s32 reset_in_progress;
extern const char command_list_draw_items_number_format[];

extern s32 field_menu_option_display_byte(s8 index_wide);
extern s32 field_menu_classify_ship_item(s32 id);
extern void field_menu_tint_icon_by_member(s8 member, u8 *icon);
extern void inventory_query_run(CommandListEntryFillQuery *entry, int selector, int category, int selected, int mode);
extern void menu_node_draw_sprite_layers(MenuPayload *menu);
extern void node_panel_record_step(PanelRecord *record);
extern void menu_node_free_record(void *payload);
extern void menu_draw_state_allocate_layers(MenuDraw* state, int first, int second, int third);
extern void panel_record_update_corners(PanelRecord *record);
extern void sprite_group_draw_quads_state2_default(void *list, u32 state_flags, u32 mode, u32 flags, f32 depth, f32 auxiliary, f32 rgb, f32 alpha);
extern void *sprite_file_find_group(void* owner, int size);
extern void text_queue_at_position(s16 x, s16 y, void *text);
extern void *text_queue_fitted(s32 x, s32 y, const char *text, s32 letters); /* skies: language */
extern void *text_add_debug_line(s16 x, s16 y, const char *format, ...);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);

void command_list_setup_one_layer_state(MenuDraw* state);
void command_list_node_callback(SkiesTask *task);
void command_list_draw_items(void *payload);
void command_list_setup_two_entry_state_by_kind(Kind* kind, State* state, int slot_wide, float value);
void command_list_setup_two_entry_state(void* unused, CommandListSetupTwoEntryStateState* state, float value);
void command_list_setup_two_entry_state_variant(void* context, CommandListSetupTwoEntryStateState* state, float value, int source_variant_wide, int layout_variant_wide);
void command_list_setup_one_entry_state(void *unused, CommandListSetupOneEntryStateObject *object, float value);
void command_list_setup_two_layer_state(State* state, float value);
void command_list_entry_init(Descriptor* descriptor, int byte_02_wide, int byte_01_wide, int byte_00_wide, int variant_wide);
void command_list_entry_fill(CommandListEntryFillDescriptor *descriptor, void *work, int member_wide, int category, int mode_wide, int selected);
int weapon_wielder_element_colour(int selector, u32 *out);
void help_text_node_callback(SkiesTask *task);
void help_text_setup_two_layer_state(State* state);
void option_row_node_set_index(s32 *record, int node_index_wide);
void option_row_node_task(SkiesTask *task);
void option_row_draw(MenuPayload *node_payload);
void option_row_setup_two_layer_state(State* state, int variant_wide);

/* --- 0x8018873C: set up a one-layer menu draw state --- */

#define WORDS(address) ((u32 *)HOST(address))

#define COMMAND_LIST_SETUP_ONE_LAYER_STATE_PAIRS(address) ((MenuPair *)HOST(address))

#define GROUP(table, index) GUEST(sprite_file_find_group(table, index))

/*
 * Departure from the decomp: the
 * draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), so its second layer's arrays (+0x38/+0x3C, allocated by menu_draw_state_allocate_layers) are
 * guest addresses read through HOST(), and the layer word holds the guest address of
 * the sprite group sprite_file_find_group returns (a host pointer the decomp truncated to u32).
 * The decomp's 8-byte pointers had moved +0x44 to host +0x4C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the family defaults with draw mode 1, fetches sprite group 0x4D, allocates
 * the second layer (menu_draw_state_allocate_layers(0, 1, 0)), publishes the group with its offset pair and
 * clears +0x44.
 */

void command_list_setup_one_layer_state(MenuDraw* state) {
    u32 value;

    state->depth = -3700.0f;
    state->auxiliary_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = 1.0f;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 1;
    state->render_flags = 0;

    value = GROUP(field_menu_sprites3, 0x4D);
    menu_draw_state_allocate_layers(state, 0, 1, 0);
    *WORDS(state->second.groups) = value;
    COMMAND_LIST_SETUP_ONE_LAYER_STATE_PAIRS(state->second.offsets)->x = 16.0f;
    COMMAND_LIST_SETUP_ONE_LAYER_STATE_PAIRS(state->second.offsets)->y = 12.0f;
    state->group = 0;
}

/* --- 0x801887EC: command-menu list node callback --- */

/*
 * Departure from the decomp: the menu
 * payload keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at
 * +0xBC, the 0x64-byte list state (see src/game/menus/fn_80188A18.c), is a guest address
 * read through HOST(); the decomp's 8-byte pointer put it at host +0xC0, past the
 * block. The screen table menu_screen_table keeps its retail layout (menu_payload.h), so
 * node `slot` is the guest address in word 4 + slot (MENU_WORD) rather than an 8-byte
 * pointer at host +8 (4 + slot).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * States zero and 0xFE enter one; state one updates the payload body and, for payload
 * mode one, calls menu_node_draw_sprite_layers, then draws the item list (command_list_draw_items) when the list's
 * ready byte is one, or else picks the slot node and text of the list mode (0 -> 0x33,
 * 1 -> 0x3A, 2 -> 0x48, 3 -> 0x41, 4 -> 0x4F) and, when that slot is not the payload's
 * own, draws the text at the slot node's position plus (0x34, 0x0C). State 0x64
 * becomes 0xFF; 0xFF frees the payload and sets flag 0x40.
 */

void command_list_node_callback(SkiesTask *task) {
    char *text;
    s32 slot;
    MenuPayload *payload;
    f32 saved;
    s16 x;
    s16 y;
    SkiesTask *self = task;
    PanelRecord *panel = &MENU_PAYLOAD(self)->panel;
    Child *child;

    child = (Child *)HOST(MENU_PAYLOAD(self)->kind_data);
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
            menu_node_draw_sprite_layers(MENU_PAYLOAD(self));
            if ((s32)child->flag_03 == 1) {
                command_list_draw_items(MENU_PAYLOAD(self));
            } else {
                switch (child->kind_00) {
                case 1:
                    slot = 0x3a;
                    text = (char *)skies_language_string(command_list_help_text3); /* skies: language */
                    break;
                case 0:
                    slot = 0x33;
                    text = (char *)skies_language_string(command_list_help_text2); /* skies: language */
                    break;
                case 3:
                    slot = 0x41;
                    text = command_list_help_text1;
                    break;
                case 2:
                    slot = 0x48;
                    text = (char *)skies_language_string(command_list_help_text4); /* skies: language */
                    break;
                case 4:
                    slot = 0x4f;
                    text = (char *)skies_language_string(command_list_help_text5); /* skies: language */
                    break;
                }
                if (slot != MENU_PAYLOAD(self)->id) {
                    payload = ((MenuPayload *)TASK_SLOT0((SkiesTask *)HOST(MENU_WORD(4 + slot))));
                    x = (s16)payload->panel.top_right_x;
                    y = (s16)payload->panel.top_right_y;
                    text_colour_stack_push();
                    text_style_set_colour(0xFF201008);
                    saved = text_style_get_depth();
                    text_style_set_depth(MENU_PAYLOAD(self)->draw.depth);
                    text_queue_at_position((s16)(x + 0x34), (s16)(y + 0x0C), text);
                    text_style_set_depth(saved);
                    text_colour_stack_pop(1);
                }
            }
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

/* --- 0x80188A18: draw a command-menu item list with icons and counts --- */

/*
 * Whole-function asm in the decomp, written from its C reference in
 * the decompiled source and the arithmetic of the asm. Layouts:
 * - the menu payload (0xC0 bytes, arena_allocate_tracked(0xC0) in its creators field_menu_create_nodes_3a_40,
 *   field_menu_create_nodes_41_47, field_menu_create_nodes_4f_55) keeps its retail layout (menu_payload.h), so the
 *   list-state word +0xBC holds a guest address, read through HOST(), as its
 *   creators store it and its runner command_list_node_callback reads it;
 * - the 0x64-byte list state keeps its retail layout, as command_list_entry_fill writes it by
 *   offset (0x10-byte items at +0x00: count +0x05, highlight +0x06, element +0x07,
 *   id +0x08, label word +0x0C), so the label word is a guest address;
 * - the icons are sprite groups (sprite.h): their entries word (+0x04) is a guest
 *   address, the tint is entry 0's colour (+0x14) and the position the origin
 *   (+0x14/+0x18);
 * - `field_menu_root` is the menu root task (SkiesTask, task.h) whose slot 0 is a
 *   holder block of one host pointer, the current menu_page_records record (field_menu_select_screen_record).
 * porting rules: "Assembly-owned replacement boundaries" (command_list_draw_items) and the
 * command_list_draw_items entry of "Retail bugs the port must handle"; "ABI and data assumptions
 * to preserve now"; Decision 0008, Decision 0009 (task
 * header) and Decision 0012.
 *
 * The party count is (s16) menu_page_records word +0x38C for list mode 0 and (s16) the
 * leading member's +0x44 for modes 1..4; a sub-mode of -1 clears the state's ready
 * byte, otherwise command_list_entry_fill refreshes the items. The origin is s16sat of the
 * payload's +0x2C/+0x30; the text depth is set to +0x74 (the old one restored at the
 * end). The rows are the first n items, n the number of non-null label words among
 * the six. Row i at y = y0 + 12 + 24 i: colour 0xFF201008 and icon alpha 1.0 when
 * highlighted, else 0x40201008 and 0.25; the icon is chosen by mode, sub-mode,
 * element and field_menu_classify_ship_item as the note lists (an element icon's tint comes from
 * field_menu_tint_icon_by_member, -1, or weapon_wielder_element_colour), placed at (x0 + 16, y), drawn with sprite_group_draw_quads_state2_default at
 * depth +0x74 + command_list_depth_offset[0] and its tint reset to -1; the label goes to
 * (x0 + 0x34, y). For modes 0..4 the count column at x0 + 0x104 shows icon 0x4F for
 * -1, nothing for -2, else "%2d". Retail converts the origin through the GQR5 s16
 * fast cast (psq_st), which truncates toward zero and saturates. For a list mode
 * outside 0..4 retail passes an unassigned count and draws an unassigned icon; the
 * host passes 0 and draws no icon.
 */

static s32 s16sat(f32 value)
{
    if (value >= 32767.0f) {
        return 32767;
    }
    if (value <= -32768.0f) {
        return -32768;
    }
    if (value != value) {
        return 0;
    }
    return (s16)value;
}

static SpriteGroup *command_list_draw_items_icon(u32 index)
{
    return (SpriteGroup *)sprite_file_find_group(field_menu_sprites2, index);
}

static void command_list_draw_items_tint(SpriteGroup *icon, u32 color)
{
    ((SpriteEntry *)HOST(icon->entries_04))->color_14 = color;
}

/* The icon of a weapon-type result (list modes 0/3 sub-mode 4, and mode 4). */
static SpriteGroup *command_list_draw_items_weapon(s32 type, s32 id, u32 fallback)
{
    switch (type) {
    case 0:
        return command_list_draw_items_icon(0x3D);
    case 1:
        return command_list_draw_items_icon(0x3E);
    case 2:
        return command_list_draw_items_icon(0x3F);
    case 3:
        return command_list_draw_items_icon(id == 0x1AF ? 100 : 0x40);
    case -1:
        return command_list_draw_items_icon(0x42);
    default:
        return command_list_draw_items_icon(fallback);
    }
}

void command_list_draw_items(void *payload)
{
    MenuPayload *menu = payload;
    NodeCommandList *list = (NodeCommandList *)HOST(menu->kind_data);
    CommandListDrawItemsItem *item;
    SpriteGroup *icon;
    u8 work[0x80];
    s32 count = 0;
    s32 x0;
    s32 y;
    s32 rows;
    s32 i;
    f32 depth;
    f32 saved;
    f32 alpha;
    u32 value;

    if (list->mode == 0) {
        count = (s16)menu_page_records[0x38C / 4];
    } else if (list->mode > 0 && list->mode < 5) {
        MenuPageRecord *member = MENU_PAGE();

        count = (s16) member->lists[4].selected;
    }

    if (list->sub_mode == -1) {
        list->ready = 0;
    } else {
        ((void (*)(void *, void *, s8, s32, u8, s32))command_list_entry_fill)(list, work, list->byte_02, list->sub_mode, (u8)list->mode, (s8)count);
    }

    x0 = s16sat(menu->panel.top_right_x);
    y = s16sat(menu->panel.top_right_y) + 0xC;
    depth = menu->draw.depth + command_list_depth_offset[0];
    saved = text_style_get_depth();
    text_style_set_depth(menu->draw.depth);

    item = (CommandListDrawItemsItem *)list;
    rows = 0;
    for (i = 0; i < 6; i++) {
        if (item[i].label_0C != 0) {
            rows++;
        }
    }

    for (i = 0; (s16)i < (s16)rows; i++, item++, y += 0x18) {
        text_colour_stack_push();
        if (item->highlight_06 == 1) {
            text_style_set_colour((s32)0xFF201008u);
            alpha = 1.0f;
        } else {
            text_style_set_colour(0x40201008);
            alpha = 0.25f;
        }

        icon = 0;
        switch (list->mode) {
        case 1:
            switch (list->sub_mode) {
            case 1:
                icon = command_list_draw_items_icon(0x35);
                break;
            case 2:
                icon = command_list_draw_items_icon(0x37);
                break;
            case 3:
                icon = command_list_draw_items_icon(0x36);
                break;
            case 4:
                icon = command_list_draw_items_icon(0x38);
                break;
            case 5:
                icon = command_list_draw_items_icon(0x39);
                break;
            default:
                icon = command_list_draw_items_icon(0x34);
                break;
            }
            break;

        case 0:
        case 3:
            switch (list->sub_mode) {
            case 1:
                switch (item->element_07) {
                case 1:
                    icon = command_list_draw_items_icon(0x2C);
                    break;
                case 2:
                    icon = command_list_draw_items_icon(0x2D);
                    break;
                case 3:
                    icon = command_list_draw_items_icon(0x2E);
                    break;
                case 4:
                    icon = command_list_draw_items_icon(0x2F);
                    break;
                case 5:
                    icon = command_list_draw_items_icon(0x30);
                    break;
                default:
                    icon = command_list_draw_items_icon(0x2B);
                    break;
                }
                if (item->count_05 == -1) {
                    field_menu_tint_icon_by_member(item->element_07, (u8 *)icon);
                } else if (item->count_05 == -2) {
                    command_list_draw_items_tint(icon, 0xFFFFFFFFu);
                } else if (weapon_wielder_element_colour(item->id_08, &value) == 0) {
                    command_list_draw_items_tint(icon, 0xFFFFFFFFu);
                } else {
                    command_list_draw_items_tint(icon, value);
                }
                break;
            case 2:
                icon = command_list_draw_items_icon(0x31);
                break;
            case 3:
                icon = command_list_draw_items_icon(0x33);
                break;
            case 4:
                switch (field_menu_classify_ship_item(item->id_08)) {
                case 1:
                    icon = command_list_draw_items_icon(0x3E);
                    break;
                case 0:
                    icon = command_list_draw_items_icon(0x3D);
                    break;
                case 2:
                    icon = command_list_draw_items_icon(0x3F);
                    break;
                case 3:
                    icon = command_list_draw_items_icon(item->id_08 == 0x1AF ? 100 : 0x40);
                    break;
                case -1:
                    icon = command_list_draw_items_icon(0x42);
                    break;
                default:
                    icon = command_list_draw_items_icon(0x41);
                    break;
                }
                break;
            case 5:
                icon = command_list_draw_items_icon(0x3C);
                break;
            default:
                icon = command_list_draw_items_icon(0x32);
                break;
            }
            break;

        case 2:
            icon = command_list_draw_items_icon(list->sub_mode == 1 ? 0x3B : 0x3A);
            break;

        case 4:
            icon = command_list_draw_items_weapon(field_menu_classify_ship_item(item->id_08), item->id_08, 0x42);
            break;

        default:
            break;
        }

        if (icon != 0) {
            icon->origin_x_14 = (f32)(x0 + 0x10);
            icon->origin_y_18 = (f32)y;
            sprite_group_draw_quads_state2_default(icon, menu->draw.render_flags, menu->draw.mode, 1, depth, menu->draw.auxiliary_04, 1.0f,
                        alpha);
            command_list_draw_items_tint(icon, 0xFFFFFFFFu);
        }
        /* skies: language: 17 letters fit before the count at +0x104 */
        text_queue_fitted((s16)(x0 + 0x34), (s16)y, (const char *)HOST(item->label_0C), 17);

        if (list->mode >= 0 && list->mode < 5) {
            if (item->count_05 == -1) {
                icon = command_list_draw_items_icon(0x4F);
                icon->origin_x_14 = (f32)(x0 + 0x104);
                icon->origin_y_18 = (f32)y;
                sprite_group_draw_quads_state2_default(icon, menu->draw.render_flags, menu->draw.mode, 1, menu->draw.depth, menu->draw.auxiliary_04,
                            1.0f, alpha);
            } else if (item->count_05 != -2) {
                text_add_debug_line((s16)(x0 + 0x104), (s16)y, command_list_draw_items_number_format, (s32)item->count_05);
            }
        }
        text_colour_stack_pop(1);
    }

    text_style_set_depth(saved);
}

/* --- 0x80189214: set up a two-entry menu draw state by kind and slot --- */

#define COMMAND_LIST_SETUP_TWO_ENTRY_STATE_BY_KIND_PAIRS(address) ((MenuPair *)HOST(address))

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout
 * (menu_payload.h, MenuDraw), so its layer arrays (allocated by menu_draw_state_allocate_layers) are guest
 * addresses read through HOST(), and the layer words hold the guest address of the
 * sprite group sprite_file_find_group returns (a host pointer the decomp truncated to u32). The
 * decomp's 8-byte pointers had moved +0x44 to host +0x58.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the defaults and the input scalar at +0x14; kind 1 or 0 picks the pair of
 * sprite groups for slots 0..5 (a kind-local default pair otherwise; another kind
 * leaves them unassigned, as retail does), allocates two first-layer entries
 * (menu_draw_state_allocate_layers(2, 0, 0)), publishes both groups, the second at x = slot * 0x30 + 0x14,
 * and clears +0x44.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void command_list_setup_two_entry_state_by_kind(Kind* kind, State* state, int slot_wide, float value)
{
    s8 slot = (s8)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 first_payload;
    u32 second_payload;

    state->field_00 = -4000.0f;
    state->field_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = value;
    state->field_18 = 1.0f;
    state->field_1C = 0.0f;
    state->field_08 = 0;
    state->field_0C = 0;

    switch (kind->value) {
    case 1:
        switch (slot) {
        case 0:
            first_payload = GROUP(field_menu_sprites2, 0x21);
            second_payload = GROUP(field_menu_sprites2, 0x34);
            break;
        case 1:
            first_payload = GROUP(field_menu_sprites2, 0x22);
            second_payload = GROUP(field_menu_sprites2, 0x35);
            break;
        case 2:
            first_payload = GROUP(field_menu_sprites2, 0x23);
            second_payload = GROUP(field_menu_sprites2, 0x37);
            break;
        case 3:
            first_payload = GROUP(field_menu_sprites2, 0x24);
            second_payload = GROUP(field_menu_sprites2, 0x36);
            break;
        case 4:
            first_payload = GROUP(field_menu_sprites2, 0x25);
            second_payload = GROUP(field_menu_sprites2, 0x38);
            break;
        case 5:
            first_payload = GROUP(field_menu_sprites2, 0x26);
            second_payload = GROUP(field_menu_sprites2, 0x39);
            break;
        default:
            first_payload = GROUP(field_menu_sprites2, 0x21);
            second_payload = GROUP(field_menu_sprites2, 0x34);
            break;
        }
        break;
    case 0:
        switch (slot) {
        case 0:
            first_payload = GROUP(field_menu_sprites2, 0x21);
            second_payload = GROUP(field_menu_sprites2, 0x32);
            break;
        case 1:
            first_payload = GROUP(field_menu_sprites2, 0x22);
            second_payload = GROUP(field_menu_sprites2, 0x5D);
            break;
        case 2:
            first_payload = GROUP(field_menu_sprites2, 0x23);
            second_payload = GROUP(field_menu_sprites2, 0x31);
            break;
        case 3:
            first_payload = GROUP(field_menu_sprites2, 0x24);
            second_payload = GROUP(field_menu_sprites2, 0x33);
            break;
        case 4:
            first_payload = GROUP(field_menu_sprites2, 0x25);
            second_payload = GROUP(field_menu_sprites2, 0x41);
            break;
        case 5:
            first_payload = GROUP(field_menu_sprites2, 0x26);
            second_payload = GROUP(field_menu_sprites2, 0x3C);
            break;
        default:
            first_payload = GROUP(field_menu_sprites2, 0x21);
            second_payload = GROUP(field_menu_sprites2, 0x32);
            break;
        }
        break;
    }

    menu_draw_state_allocate_layers(state, 2, 0, 0);
    WORDS(state->field_20)[0] = first_payload;
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_BY_KIND_PAIRS(state->field_24)[0].x = 0.0f;
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_BY_KIND_PAIRS(state->field_24)[0].y = -26.0f;
    WORDS(state->field_20)[1] = second_payload;
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_BY_KIND_PAIRS(state->field_24)[1].x = (float)(slot * 0x30 + 0x14);
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_BY_KIND_PAIRS(state->field_24)[1].y = -26.0f;
    state->field_44 = 0;
}

/* --- 0x801895C0: set up a two-entry menu draw state --- */

#define COMMAND_LIST_SETUP_TWO_ENTRY_STATE_PAIRS(address) ((MenuPair *)HOST(address))

/*
 * Departure from the decomp: the
 * draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), so its first layer's arrays (allocated by menu_draw_state_allocate_layers) are guest addresses
 * read through HOST(), and the layer words hold the guest address of the sprite group
 * sprite_file_find_group returns (a host pointer the decomp truncated to u32). The decomp's 8-byte
 * pointers had moved +0x44 to host +0x4C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the defaults and the input scalar at +0x14, allocates two first-layer
 * entries (menu_draw_state_allocate_layers(2, 0, 0)), publishes sprite groups 0x22 and 0x3B with their
 * offset pairs and clears +0x44.
 */

void command_list_setup_two_entry_state(void* unused, CommandListSetupTwoEntryStateState* state, float value) {
    state->field_00=-4000.0f; state->field_04=0.0f;
    state->field_10=1.0f; state->field_14=value;
    state->field_18=1.0f; state->field_1C=0.0f;
    state->field_08=0; state->field_0C=0;
    menu_draw_state_allocate_layers(state,2,0,0);
    WORDS(state->field_20)[0]=GROUP(field_menu_sprites2,0x22);
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_PAIRS(state->field_24)[0].x=0.0f;
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_PAIRS(state->field_24)[0].y=-26.0f;
    WORDS(state->field_20)[1]=GROUP(field_menu_sprites2,0x3B);
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_PAIRS(state->field_24)[1].x=68.0f;
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_PAIRS(state->field_24)[1].y=-26.0f;
    state->field_44=0;
}

/* --- 0x8018968C: set up a two-entry menu draw state for a layout variant --- */

#define COMMAND_LIST_SETUP_TWO_ENTRY_STATE_VARIANT_PAIRS(address) ((MenuPair *)HOST(address))

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout
 * (menu_payload.h, MenuDraw), so its first layer's arrays (allocated by menu_draw_state_allocate_layers) are
 * guest addresses read through HOST(), and the layer words hold the guest address of
 * the sprite group sprite_file_find_group returns (a host pointer the decomp truncated to u32). The
 * decomp's 8-byte pointers had moved +0x44 to host +0x4C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the defaults and the input scalar at +0x14, allocates two first-layer
 * entries (menu_draw_state_allocate_layers(2, 0, 0)), publishes sprite groups 0x21 and 0x3A, the second at
 * x = layout_variant * 0x30 + 0x14, and clears +0x44.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void command_list_setup_two_entry_state_variant(void* context, CommandListSetupTwoEntryStateState* state, float value,
                 int source_variant_wide, int layout_variant_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    signed char source_variant = (signed char)source_variant_wide;
    signed char layout_variant = (signed char)layout_variant_wide;
    state->field_00 = -4000.0f;
    state->field_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = value;
    state->field_18 = 1.0f;
    state->field_1C = 0.0f;
    state->field_08 = 0;
    state->field_0C = 0;
    menu_draw_state_allocate_layers(state, 2, 0, 0);

    WORDS(state->field_20)[0] = GROUP(field_menu_sprites2, 0x21);
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_VARIANT_PAIRS(state->field_24)[0].x = 0.0f;
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_VARIANT_PAIRS(state->field_24)[0].y = -26.0f;
    WORDS(state->field_20)[1] = GROUP(field_menu_sprites2, 0x3A);
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_VARIANT_PAIRS(state->field_24)[1].x = (float)(layout_variant * 0x30 + 0x14);
    COMMAND_LIST_SETUP_TWO_ENTRY_STATE_VARIANT_PAIRS(state->field_24)[1].y = -26.0f;
    state->field_44 = 0;
}

/* --- 0x80189788: set up a one-entry menu draw state --- */

/*
 * Departure from the decomp: the
 * draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), so its first layer's arrays (allocated by menu_draw_state_allocate_layers) are guest addresses
 * read through HOST(), and the layer word holds the guest address of the sprite group
 * sprite_file_find_group returns. The decomp's 8-byte pointers had moved +0x44 to host +0x4C and
 * stored the 8-byte group pointer into the 4-byte word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the defaults and the input scalar at +0x14, fetches sprite group 0x20,
 * allocates one first-layer entry (menu_draw_state_allocate_layers(1, 0, 0)), publishes the group with its
 * offset pair and clears +0x44.
 */

void command_list_setup_one_entry_state(void *unused, CommandListSetupOneEntryStateObject *object, float value)
{
    void *resource;

    object->field_00 = -4000.0f;
    object->field_04 = 0.0f;
    object->field_10 = 1.0f;
    object->field_14 = value;
    object->field_18 = 1.0f;
    object->field_1C = 0.0f;
    object->field_08 = 0;
    object->field_0C = 0;

    resource = sprite_file_find_group(field_menu_sprites2, 0x20);
    menu_draw_state_allocate_layers(object, 1, 0, 0);
    *(u32 *)HOST(object->field_20) = GUEST(resource);
    ((float *)HOST(object->field_24))[0] = 0.0f;
    ((float *)HOST(object->field_24))[1] = 2.0f;
    object->field_44 = 0;
    (void)unused;
}

/* --- 0x80189834: set up a two-layer menu draw state --- */

#define COMMAND_LIST_SETUP_TWO_LAYER_STATE_PAIRS(address) ((MenuPair *)HOST(address))

/*
 * Departure from the decomp: the
 * draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), so its layer arrays (allocated by menu_draw_state_allocate_layers) are guest addresses read
 * through HOST(), and the layer words and +0x44 hold the guest address of the sprite
 * group sprite_file_find_group returns (a host pointer the decomp truncated to u32). The decomp's
 * 8-byte pointers had moved +0x44 to host +0x58.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the defaults and the input scalar at +0x14, allocates the first and third
 * layers (menu_draw_state_allocate_layers(1, 0, 1)), publishes sprite groups 0x1F and 3 with their offset
 * pairs, and group 5 at +0x44.
 */

void command_list_setup_two_layer_state(State* state, float value) {
    state->field_00=-3850.0f; state->field_04=0.0f;
    state->field_10=1.0f; state->field_14=value;
    state->field_18=1.0f; state->field_1C=0.0f;
    state->field_08=0; state->field_0C=0;
    menu_draw_state_allocate_layers(state,1,0,1);
    *WORDS(state->field_20)=GROUP(field_menu_sprites2,0x1F);
    COMMAND_LIST_SETUP_TWO_LAYER_STATE_PAIRS(state->field_24)->x=0.0f; COMMAND_LIST_SETUP_TWO_LAYER_STATE_PAIRS(state->field_24)->y=160.0f;
    *WORDS(state->field_2C)=GROUP(field_menu_sprites0,3);
    COMMAND_LIST_SETUP_TWO_LAYER_STATE_PAIRS(state->field_30)->x=0.0f; COMMAND_LIST_SETUP_TWO_LAYER_STATE_PAIRS(state->field_30)->y=0.0f;
    state->field_44=GROUP(field_menu_sprites2,5);
}

/* --- 0x80189900: initialise a command list entry --- */

/*
 * command_list_entry_init: initialise a command list entry.
 *
 * Game: sets up one entry of a command list (a spell, S-move or item row with its availability):
 *   stores its kind, member and id, and fills in the rest from the inventory query unless the id
 *   is -1.
 * In: descriptor, byte_02 (the member), byte_01 (the id, -1 for none), byte_00 (the query kind),
 *   variant.
 * Out: none.
 * Side effects: writes the entry; byte +3 says whether the query found it (command_list_entry_fill).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void command_list_entry_init(Descriptor* descriptor, int byte_02_wide, int byte_01_wide, int byte_00_wide,
                 int variant_wide)
{ s8 byte_02 = (s8)byte_02_wide; s8 byte_01 = (s8)byte_01_wide; s8 byte_00 = (s8)byte_00_wide; s8 variant = (s8)variant_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned char work[0x80];

    descriptor->byte_00 = byte_00;
    descriptor->byte_02 = byte_02;
    descriptor->byte_01 = byte_01;

    if (byte_01 == -1) {
        descriptor->byte_03 = 0;
    } else {
        command_list_entry_fill(descriptor, work, byte_02, byte_01, descriptor->byte_00,
                    variant);
    }
}

/* --- 0x80189958: fill a command list entry from the inventory query --- */

/*
 * command_list_entry_fill: fill a command list entry from the inventory query.
 *
 * Game: runs the inventory query for the entry and, when it returns the id asked for, copies what
 *   the list draws (flags, counts, two words and a 16-bit value for each of the query's records)
 *   into the entry.
 * In: descriptor, work (unused), member (the member), category (the id), mode (unused), selected.
 * Out: none.
 * Side effects: runs inventory_query_run; writes the entry and its found byte (+3).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void command_list_entry_fill(CommandListEntryFillDescriptor *descriptor, void *work, int member_wide,
                 int category, int mode_wide, int selected)
{ s8 member = (s8)member_wide; u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    CommandListEntryFillQuery query;
    u8 *source;
    u8 *destination;

    (void)work;
    (void)mode;

    inventory_query_run(&query, member, category, selected, descriptor->bytes[0]);
    if (category != *(int *)(query.bytes + 4)) {
        descriptor->bytes[3] = 0;
        return;
    }

    descriptor->bytes[3] = 1;
    source = query.bytes;
    destination = descriptor->bytes;
    {
        int i;
        for (i = 0; i < 2; i++) {
            destination[5] = source[0x11];
            *(u32 *)(destination + 0x0C) = *(u32 *)(source + 0x1C);
            *(u32 *)(destination + 0x10) = *(u32 *)(source + 0x20);
            destination[6] = source[0x10];
            destination[7] = source[0x12];
            *(int *)(destination + 0x08) = *(s16 *)(source + 0x16);
            destination[0x15] = source[0x25];
            *(u32 *)(destination + 0x1C) = *(u32 *)(source + 0x30);
            *(u32 *)(destination + 0x20) = *(u32 *)(source + 0x34);
            destination[0x16] = source[0x24];
            destination[0x17] = source[0x26];
            *(int *)(destination + 0x18) = *(s16 *)(source + 0x2A);
            destination[0x25] = source[0x39];
            *(u32 *)(destination + 0x2C) = *(u32 *)(source + 0x44);
            *(u32 *)(destination + 0x30) = *(u32 *)(source + 0x48);
            destination[0x26] = source[0x38];
            destination[0x27] = source[0x3A];
            *(int *)(destination + 0x28) = *(s16 *)(source + 0x3E);
            source += 0x3C;
            destination += 0x30;
        }
    }
}

/* --- 0x80189A70: colour of the weapon's wielder's moon stone --- */

/*
 * weapon_wielder_element_colour: colour of the weapon's wielder's moon stone.
 *
 * Game: finds the party member wielding a weapon and gives the colour of the weapon's current
 *   element: green, red, purple, blue, yellow or silver (member record +0x0F, 0 to 5), white for
 *   anything else.
 * In: selector (the weapon id), out.
 * Out: 1 when a party member has it equipped (colour in *out), else 0 (*out is 0).
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int weapon_wielder_element_colour(int selector, u32 *out)
{
    s8 count;
    int i;

    *out = 0;
    count = *(s8 *)(((u8 *)&menu_screen_table) + 0x0C);
    for (i = 0; i < count; i++) {
        s8 index = *(s8 *)(((u8 *)&game_progress) + 0x328 + i);
        CharacterRecord *record = (CharacterRecord *)(((u8 *)&game_progress) + index * 0x5C);

        if (selector == record->weapon) {
            switch (record->weapon_element) {
            case 0:
                *out = 0xFF20FF0A;
                break;
            case 1:
                *out = 0xFFFF4020;
                break;
            case 2:
                *out = 0xFFC800FF;
                break;
            case 3:
                *out = 0xFF0096FF;
                break;
            case 4:
                *out = 0xFFFFC800;
                break;
            case 5:
                *out = 0xFFDCDCDC;
                break;
            default:
                *out = 0xFFFFFFFF;
                break;
            }
            return 1;
        }
    }
    return 0;
}

/* --- 0x80189B70: help text node callback, node 0x60 --- */

/*
 * Departure from the decomp: the
 * menu payload keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's
 * record at +0xBC is a guest address read through HOST(); the decomp's 8-byte pointer
 * put it at host +0xC0, past the block. The record is the 0x08-byte block field_menu_create_node_60
 * allocates (retail layout), whose word +0x04, the help text field_menu_set_help_text stores, is a
 * guest address too.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * States zero and 0xFE enter one; state one updates the payload body and, for payload
 * mode one, calls menu_node_draw_sprite_layers and, when the record holds a text, draws it at the
 * payload's position plus (0x14, 0x0C) in colour 0xFF201008 at depth
 * lbl_8034B350 + +0x74. State 0x64 becomes 0xFF; 0xFF frees the payload and sets flag
 * 0x40.
 */

void help_text_node_callback(SkiesTask *task) {
    HelpTextNodeCallbackChild *child;
    f32 saved;
    s16 y;
    s16 x;
    MenuPayload *payload;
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
            menu_node_draw_sprite_layers(MENU_PAYLOAD(self));
            payload = MENU_PAYLOAD(self);
            child = (HelpTextNodeCallbackChild *)HOST(payload->kind_data);
            if (child->text_04 != 0) {
                x = (s16)payload->panel.top_right_x;
                y = (s16)payload->panel.top_right_y;
                saved = text_style_get_depth();
                text_style_set_depth(10.0f + payload->draw.depth);
                text_colour_stack_push();
                text_style_set_colour(0xFF201008);
                text_queue_at_position((s16)(x + 0x14), (s16)(y + 0x0C), HOST(child->text_04));
                text_colour_stack_pop(1);
                text_style_set_depth(saved);
            }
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

/* --- 0x80189CF0: set up a two-layer menu draw state --- */

#define HELP_TEXT_SETUP_TWO_LAYER_STATE_PAIRS(address) ((MenuPair *)HOST(address))

/*
 * Departure from the decomp: the
 * draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), so its layer arrays (allocated by menu_draw_state_allocate_layers) are guest addresses read
 * through HOST(), and the layer words hold the guest address of the sprite group
 * sprite_file_find_group returns (a host pointer the decomp truncated to u32). The decomp's 8-byte
 * pointers had moved +0x44 to host +0x58.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the family defaults, allocates the first and third layers
 * (menu_draw_state_allocate_layers(1, 0, 1)), publishes sprite groups 0x27 and 4 with zero offsets and
 * clears +0x44.
 */

void help_text_setup_two_layer_state(State* state) {
    state->field_00=-3990.0f; state->field_04=0.0f;
    state->field_10=1.0f; state->field_14=0.0f;
    state->field_18=1.0f; state->field_1C=0.0f;
    state->field_08=0; state->field_0C=0;
    menu_draw_state_allocate_layers(state,1,0,1);
    *WORDS(state->field_20)=GROUP(field_menu_sprites2,0x27);
    HELP_TEXT_SETUP_TWO_LAYER_STATE_PAIRS(state->field_24)->x=0.0f; HELP_TEXT_SETUP_TWO_LAYER_STATE_PAIRS(state->field_24)->y=0.0f;
    *WORDS(state->field_2C)=GROUP(field_menu_sprites0,4);
    HELP_TEXT_SETUP_TWO_LAYER_STATE_PAIRS(state->field_30)->x=0.0f; HELP_TEXT_SETUP_TWO_LAYER_STATE_PAIRS(state->field_30)->y=0.0f;
    state->field_44=0;
}

/* --- 0x80189DB0: set an option row node's index --- */

/* Stores a sign-extended byte (the node index for field_menu_create_nodes_91_94). */
/*
 * option_row_node_set_index: set an option row node's index.
 *
 * Game: stores the node index in an option row node's record.
 * In: record (the record), node_index (the index, as a signed byte).
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void option_row_node_set_index(s32 *record, int node_index_wide) { s8 node_index = (s8)node_index_wide; /* skies: narrowed on entry, as on PowerPC */
    *record = node_index;
}

/* --- 0x80189DBC: run an option row node --- */

/*
 * option_row_node_task: run an option row node.
 *
 * Game: one row of an option list in the field menu.
 * In: self (a field menu node task: state at +0x19, record at +0x24 with its panel record at +8).
 * Out: none.
 * Side effects: steps the panel record and its corners; in mode 1 queues the sprite layers and
 *   calls option_row_draw. State 0x64 or the menu-wide close flag reset_in_progress moves to 0xFF,
 *   which frees the record and sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void option_row_node_task(SkiesTask *task) {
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
            menu_node_draw_sprite_layers(MENU_PAYLOAD(self));
            option_row_draw(MENU_PAYLOAD(self));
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

/* --- 0x80189EA0: draw an option row and its two choices, nodes 0x91.. --- */

/*
 * Departure from the decomp: the menu payload keeps its retail 0xC0-byte layout (menu_payload.h), so the
 * kind's record at +0xBC, the 0x04-byte index block field_menu_create_nodes_91_94 allocates, is a guest
 * address read through HOST(); the decomp's 8-byte pointer put it at host +0xC0, past the
 * block. The option table settings_options keeps its retail layout
 * (config/data_layouts.json), four 0x14-byte entries {s32 index; label, two choice texts
 * and a help text as guest addresses}, so the texts at +0x04/+0x08/+0x0C are read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Saves the text depth and sets lbl_8034B398 + +0x74, draws the row's label (entry
 * +0x04 of settings_options) at the payload's position plus (0x12, 0x11) in 0xFF201008,
 * then, for field_menu_option_display_byte results 0 and 1, draws the entry's choices +0x0C (x + 0x102) and
 * +0x08 (x + 0x92), the one drawn first (+0x0C for 0, +0x08 for 1) in 0x40201008, and
 * restores the depth.
 */

void option_row_draw(MenuPayload *node_payload) {
    MenuPayload *payload = node_payload;
    s16 y;
    s16 x;
    OptionRowDrawSub *sub = (OptionRowDrawSub *)HOST(payload->kind_data);
    f32 saved;
    x = (s16)payload->panel.top_right_x;
    y = (s16)payload->panel.top_right_y;
    saved = text_style_get_depth();

    text_style_set_depth(10.0f + payload->draw.depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    text_queue_at_position((s16)(x + 0x12), (s16)(y + 0x11), HOST(settings_options[sub->index].field04));

    switch ((s16)field_menu_option_display_byte((s8)sub->index)) {
    case 0:
        text_colour_stack_push();
        text_style_set_colour(0x40201008);
        text_queue_at_position((s16)(x + 0x102), (s16)(y + 0x11), HOST(settings_options[sub->index].field0C));
        text_colour_stack_pop(1);
        text_queue_at_position((s16)(x + 0x92), (s16)(y + 0x11), HOST(settings_options[sub->index].field08));
        break;
    case 1:
        text_colour_stack_push();
        text_style_set_colour(0x40201008);
        text_queue_at_position((s16)(x + 0x92), (s16)(y + 0x11), HOST(settings_options[sub->index].field08));
        text_colour_stack_pop(1);
        text_queue_at_position((s16)(x + 0x102), (s16)(y + 0x11), HOST(settings_options[sub->index].field0C));
        break;
    }

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8018A07C: set up a two-layer menu draw state for a variant --- */

#define OPTION_ROW_SETUP_TWO_LAYER_STATE_PAIRS(address) ((MenuPair *)HOST(address))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout
 * (menu_payload.h, MenuDraw), so its layer arrays (allocated by menu_draw_state_allocate_layers) are guest
 * addresses read through HOST(), and the layer words and +0x44 hold the guest address
 * of the sprite group sprite_file_find_group returns (a host pointer the decomp truncated to u32).
 * The decomp's 8-byte pointers had moved +0x44 to host +0x58.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Derives the leading scalar from the signed variant, installs the family defaults,
 * allocates the first and third layers (menu_draw_state_allocate_layers(1, 0, 1)), publishes sprite groups
 * 0x5C and 0x0A with their offset pairs, and group 0x5B at +0x44.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void option_row_setup_two_layer_state(State* state, int variant_wide)
{
    s8 variant = (s8)variant_wide; /* skies: narrowed on entry, as on PowerPC */
    state->field_00 = 150.0f * (float)variant + (-5590.0f);
    state->field_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = 0.0f;
    state->field_18 = 1.0f;
    state->field_1C = 0.0f;
    state->field_08 = 0;
    state->field_0C = 0;
    menu_draw_state_allocate_layers(state, 1, 0, 1);

    *WORDS(state->field_20) = GROUP(field_menu_sprites2, 0x5C);
    OPTION_ROW_SETUP_TWO_LAYER_STATE_PAIRS(state->field_24)->x = 0.0f;
    OPTION_ROW_SETUP_TWO_LAYER_STATE_PAIRS(state->field_24)->y = 0.0f;
    *WORDS(state->field_2C) = GROUP((*(void* *)&field_menu_sprites0), 0x0A);
    OPTION_ROW_SETUP_TWO_LAYER_STATE_PAIRS(state->field_30)->x = 0.0f;
    OPTION_ROW_SETUP_TWO_LAYER_STATE_PAIRS(state->field_30)->y = 0.0f;
    state->field_44 = GROUP(field_menu_sprites2, 0x5B);
}
#pragma STDC FP_CONTRACT OFF
