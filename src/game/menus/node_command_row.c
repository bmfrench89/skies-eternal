/*
 * node_command_row: the member icons, the command row's slot markers and the list row cursor.
 */

#include "guest.h"
#include "task.h"
#include "menu_payload.h"
#include "menu_page.h"
#include "character_record.h"
#include "game_progress.h"
#include "sprite.h"

typedef signed char s8;

typedef signed short s16;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef signed int s32;

typedef struct PartyFlags {
    u8 pad_00[0x0C];
    u32 dimmed;
} PartyFlags;

typedef struct PartyOwner {
    u8 pad_00[8];
    GuestPtr flags; /* PartyFlags * */
} PartyOwner;

typedef struct SpriteColor {
    u8 pad_00[0x14];
    u32 color;
} SpriteColor;

typedef struct Resource {
    u8 pad_00[4];
    GuestPtr tint; /* SpriteColor * */
    u8 pad_08[0x0C];
    f32 x;
    f32 y;
} Resource;

typedef unsigned int u32; typedef struct Pair { float a,b; } Pair;

typedef struct CommandRowSetupTwoLayerStatePair {
    float first_00;
    float second_04;
} CommandRowSetupTwoLayerStatePair;

typedef struct CommandRowSetupTwoLayerStateState {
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
} CommandRowSetupTwoLayerStateState;

typedef struct CommandRowBindSelectionRecordObject {
    unsigned char pad00[0x1C];
    s32 firstIndex;
    s32 secondIndex;
} CommandRowBindSelectionRecordObject;

typedef struct CommandRowBindSelectionRecordState {
    GuestPtr object; /* CommandRowBindSelectionRecordObject * */
    s8 index;
} CommandRowBindSelectionRecordState;

typedef struct Item {
    short x;
    short y;
    float scale;
    float depth;
    s8 kind;
} Item;

typedef struct CommandRowSlotMarkersState {
    float first;
    float scale;
    u32 draw_mode_08;
    u32 state_flags_0C;
    float a;
    float b;
    float offset;
    float amount;
} CommandRowSlotMarkersState;

typedef struct Selection {
    u8 pad_00[0x14];
    int selected_14;
} Selection;

typedef struct Menu {
    GuestPtr selection_00; /* Selection * */
    s8 enabled_04;
} Menu;

typedef struct Object {
    u8 pad_00[0x2C];
    float x_2C;
    float y_30;
    u8 pad_34[0x40];
    CommandRowSlotMarkersState state_74;
    u8 pad_94[0x28];
    GuestPtr menu_BC; /* Menu * */
} Object;

_Static_assert(sizeof(PartyOwner) == 0x0C, "the output record is 0x0C retail bytes (menu_output_record_init)");
_Static_assert(__builtin_offsetof(Resource, x) == 0x14, "a sprite group's origin is +0x14 (sprite.h)");
_Static_assert(sizeof(CommandRowSetupTwoLayerStateState) == 0x48, "the draw state keeps its retail 0x48 bytes");
_Static_assert(sizeof(CommandRowBindSelectionRecordState) == 0x08, "the selection record is 0x08 retail bytes (field_menu_create_node_5f)");
_Static_assert(sizeof(CommandRowSlotMarkersState) == 0x20, "the draw state's head keeps its retail offsets (MenuDraw)");
_Static_assert(sizeof(Menu) == 0x08, "the kind's record is 0x08 retail bytes (field_menu_create_node_5f)");
_Static_assert(__builtin_offsetof(Object, menu_BC) == 0xBC, "the kind's record is payload +0xBC");
_Static_assert(sizeof(Object) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");

extern u8 menu_page_records[];
extern u32 event_flag_bits[];
extern void *field_menu_sprites0;
extern void *field_menu_sprites2;
extern void *field_menu_sprites3;
extern u8 *field_menu_root;
extern int reset_in_progress;

extern void field_menu_node_queue(const void *payload);
extern void panel_record_set_position(PanelRecord *record, f32 x, f32 y);
extern void panel_record_set_target(PanelRecord *record, f32 x, f32 y);
extern void menu_node_draw_sprite_layers(MenuPayload *menu);
extern void node_panel_record_step(PanelRecord *record);
extern void menu_node_free_record(MenuPayload *payload);
extern void menu_draw_state_allocate_layers(MenuDraw*,int,int,int);
extern void panel_record_update_corners(PanelRecord *record);
extern void sprite_group_draw_quads_state2_default(Resource *resource, u32 state_flags, u32 mode, int flag, f32 depth, f32 scale, f32 rgb, f32 alpha);
extern void sprite_group_emit_menu_fourth(SpriteGroup *,u32,u32,float,float,float,float);
extern Resource *sprite_file_find_group(void *table, int index);
extern void text_style_set_depth(f32 depth);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(u32 color);
extern void text_colour_stack_pop(int count);
extern void text_colour_stack_push(void);
extern s8 moon_stones_owned_mask(void);

void command_row_draw_member_icons(MenuPayload *state);
void command_row_setup_three_layer_state(MenuDraw* s,float value);
void command_row_setup_two_layer_state(CommandRowSetupTwoLayerStateState* state);
void command_row_bind_selection_record(CommandRowBindSelectionRecordState *state, CommandRowBindSelectionRecordObject *object);
int moon_stones_owned_mask_byte(void* object);
void command_row_marker_node_task(SkiesTask *task);
void command_row_slot_markers(Object *object);
void command_row_draw_slot_marker(Item *item, CommandRowSlotMarkersState *state);
void command_row_setup_marker_state(CommandRowSetupTwoLayerStateState* state);
void command_row_list_cursor_callback(SkiesTask *task);

/* --- 0x8018796C: draw the party member icons --- */

#define FLAGS(owner) ((PartyFlags *)HOST((owner)->flags))

#define TINT(resource) ((SpriteColor *)HOST((resource)->tint))

/*
 * Departure from the decomp: the menu
 * payload keeps its retail 0xC0-byte layout (menu_payload.h), so the draw mode and
 * render-state flags at +0x7C/+0x80 are u32 scalars handed to sprite_group_draw_quads_state2_default and the
 * kind's record at +0xBC is a guest address; that record is the 0x0C-byte output
 * record menu_output_record_init fills (retail layout), whose descriptor word +0x08 (a row of
 * item_stat_rows) is a guest address too. The decomp's 8-byte pointers put the record
 * word at host +0xC8, past the block. The icons are sprite groups (sprite.h): the
 * entries word +0x04 is a guest address and the origin is +0x14/+0x18.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Draws the six party member icons enabled by bits 0x402..0x407 of event_flag_bits at
 * (x + 0x16 + 0x30 i, y + 0x0C), dimmed by the descriptor's +0x0C mask, each with
 * the category overlay 0x4E tinted by the member's colour byte.
 */

static inline u32 party_icon_mask(void) {
    u32 mask;
    int j;

    mask = 0;
    for (j = 0x402; j < 0x408; j++) {
        if (((event_flag_bits[(u32)j >> 5] & (1u << (j & 31))) != 0) & 1U)
            mask |= 1u << (j - 0x402);
    }
    return mask;
}

void command_row_draw_member_icons(MenuPayload *state) {
    f32 saved_depth;
    u32 enabled;
    int origin_x;
    int origin_y;
    s16 i;
    PartyOwner *owner;

    origin_x = (int)state->panel.top_right_x;
    origin_y = (int)state->panel.top_right_y;
    owner = (PartyOwner *)HOST(state->kind_data);
    saved_depth = text_style_get_depth();
    text_style_set_depth(10.0f + state->draw.depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    enabled = party_icon_mask();

    for (i = 0; i < 6; i++) {
        Resource *icon;
        Resource *overlay;
        f32 rgb;

        if ((int)(((enabled & (1u << i)) != 0) & 1U) == 1) {
            if ((FLAGS(owner)->dimmed & (1u << i)) == 0) {
                rgb = 0.5f;
            } else {
                rgb = 1.0f;
            }

            switch (i) {
            case 0:
                icon = sprite_file_find_group(field_menu_sprites2, 0x48);
                break;
            case 1:
                icon = sprite_file_find_group(field_menu_sprites2, 0x49);
                break;
            case 2:
                icon = sprite_file_find_group(field_menu_sprites2, 0x4A);
                break;
            case 3:
                icon = sprite_file_find_group(field_menu_sprites2, 0x4B);
                break;
            case 4:
                icon = sprite_file_find_group(field_menu_sprites2, 0x4C);
                break;
            case 5:
                icon = sprite_file_find_group(field_menu_sprites2, 0x4D);
                break;
            }

            overlay = sprite_file_find_group(field_menu_sprites2, 0x4E);
            switch (((CharacterRecord *)&game_progress)[i].weapon_element) {
            case 0:
                TINT(overlay)->color = 0xFF20FF0A;
                break;
            case 1:
                TINT(overlay)->color = 0xFFFF4020;
                break;
            case 2:
                TINT(overlay)->color = 0xFFC800FF;
                break;
            case 3:
                TINT(overlay)->color = 0xFF0096FF;
                break;
            case 4:
                TINT(overlay)->color = 0xFFFFC800;
                break;
            case 5:
                TINT(overlay)->color = 0xFFDCDCDC;
                break;
            }

            icon->x = (s16)origin_x + 0x16 + i * 0x30;
            icon->y = (s16)origin_y + 0x0C;
            sprite_group_draw_quads_state2_default(icon, state->draw.render_flags, state->draw.mode, 1,
                        10.0f + state->draw.depth, state->draw.auxiliary_04, rgb, 1.0f);

            overlay->x = (s16)origin_x + 0x16 + i * 0x30;
            overlay->y = (s16)origin_y + 0x0C;
            sprite_group_draw_quads_state2_default(overlay, state->draw.render_flags,
                        state->draw.mode, 1, 0.05f + (10.0f + state->draw.depth), state->draw.auxiliary_04,
                        rgb, 1.0f);
        }
    }

    text_colour_stack_pop(1);
    text_style_set_depth(saved_depth);
}

/* --- 0x80187D78: set up a three-layer menu draw state --- */

#define WORDS(address) ((u32 *)HOST(address))

#define COMMAND_ROW_SETUP_THREE_LAYER_STATE_PAIRS(address) ((Pair *)HOST(address))

#define GROUP(table, index) GUEST(((void * (*)(void *, int))sprite_file_find_group)(table, index))

/*
 * Departure from the decomp: the
 * draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), so its layer arrays (+0x20/+0x24, +0x2C/+0x30, +0x38/+0x3C, allocated by
 * menu_draw_state_allocate_layers) are guest addresses read through HOST(), and the layer words and +0x44
 * hold the guest address of the sprite group sprite_file_find_group returns (a host pointer the
 * decomp truncated to u32). The decomp's 8-byte pointers had moved +0x44 to host
 * +0x64.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Stores the leading scalar at +0x10 and the family defaults, clears the mode and
 * flags, allocates one entry per layer (menu_draw_state_allocate_layers(1, 1, 1)) and publishes sprite
 * groups 0x2A, 5 and 0x37 with their offsets, and group 0x28 at +0x44.
 */

void command_row_setup_three_layer_state(MenuDraw* s,float value) {
 s->depth=-6190.0f; s->auxiliary_04=0.0f; s->field_10=value; s->field_14=0.0f; s->alpha=1.0f; s->alpha_offset=0.0f; s->mode=0; s->render_flags=0; menu_draw_state_allocate_layers(s,1,1,1);
 *WORDS(s->first.groups)=GROUP(field_menu_sprites2,0x2A); COMMAND_ROW_SETUP_THREE_LAYER_STATE_PAIRS(s->first.offsets)->a=0.0f; COMMAND_ROW_SETUP_THREE_LAYER_STATE_PAIRS(s->first.offsets)->b=0.0f;
 *WORDS(s->third.groups)=GROUP(field_menu_sprites0,5); COMMAND_ROW_SETUP_THREE_LAYER_STATE_PAIRS(s->third.offsets)->a=0.0f; COMMAND_ROW_SETUP_THREE_LAYER_STATE_PAIRS(s->third.offsets)->b=0.0f;
 *WORDS(s->second.groups)=GROUP(field_menu_sprites3,0x37); COMMAND_ROW_SETUP_THREE_LAYER_STATE_PAIRS(s->second.offsets)->a=6.0f; COMMAND_ROW_SETUP_THREE_LAYER_STATE_PAIRS(s->second.offsets)->b=6.0f;
 s->group=GROUP(field_menu_sprites2,0x28);
}

/* --- 0x80187E68: set up a two-layer menu draw state --- */

#define COMMAND_ROW_SETUP_TWO_LAYER_STATE_PAIRS(address) ((CommandRowSetupTwoLayerStatePair *)HOST(address))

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
 * Installs the family defaults, clears the mode and flags, allocates the first and
 * third layers (menu_draw_state_allocate_layers(1, 0, 1)), publishes sprite groups 0x0A and 2 with zero
 * offsets, and group 4 at +0x44.
 */

void command_row_setup_two_layer_state(CommandRowSetupTwoLayerStateState* state) {
    state->field_00 = -6190.0f;
    state->field_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = 0.0f;
    state->field_18 = 1.0f;
    state->field_1C = 0.0f;
    state->field_08 = 0;
    state->field_0C = 0;

    menu_draw_state_allocate_layers(state, 1, 0, 1);
    *WORDS(state->field_20) = GROUP(field_menu_sprites2, 0x0A);
    COMMAND_ROW_SETUP_TWO_LAYER_STATE_PAIRS(state->field_24)->first_00 = 0.0f;
    COMMAND_ROW_SETUP_TWO_LAYER_STATE_PAIRS(state->field_24)->second_04 = 0.0f;
    *WORDS(state->field_2C) = GROUP(field_menu_sprites0, 2);
    COMMAND_ROW_SETUP_TWO_LAYER_STATE_PAIRS(state->field_30)->first_00 = 0.0f;
    COMMAND_ROW_SETUP_TWO_LAYER_STATE_PAIRS(state->field_30)->second_04 = 0.0f;
    state->field_44 = GROUP(field_menu_sprites2, 4);
}

/* --- 0x80187F30: bind the selection record of the node 0x5F kind --- */

#define OBJECT(state) ((CommandRowBindSelectionRecordObject *)HOST((state)->object))

/*
 * Departure from the decomp: the record is the 0x08-byte block field_menu_create_node_5f allocates at the payload's +0xBC
 * (Decision 0012), which keeps its retail layout, so its object word +0x00 (a row of
 * menu_page_records, retail data, from the menu root's holder) is a guest address and the
 * mask byte stays at +0x04. The decomp's 8-byte pointer put the mask at host +0x08, past
 * the block; src/game/menus/fn_80188098.c reads the record at retail layout.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Stores moon_stones_owned_mask's signed byte mask at +0x04 and the object at +0x00, then writes the
 * sign-extended mask to the object's +0x1C and +0x20.
 */

void command_row_bind_selection_record(CommandRowBindSelectionRecordState *state, CommandRowBindSelectionRecordObject *object) {
    state->index = moon_stones_owned_mask();
    state->object = GUEST(object);
    OBJECT(state)->firstIndex = state->index;
    OBJECT(state)->secondIndex = state->index;
}

/* --- 0x80187F90: the owned moon stones as a signed byte --- */

/*
 * moon_stones_owned_mask_byte: the owned moon stones as a signed byte.
 *
 * Game: moon_stones_owned_mask narrowed to a signed byte, for the selection screen.
 * In: object (passed through, unused by the callee).
 * Out: the mask.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int moon_stones_owned_mask_byte(void* object) {
    return (s8)((signed char (*)(void *))moon_stones_owned_mask)(object);
}

/* --- 0x80187FB4: run a command row marker node --- */

/*
 * command_row_marker_node_task: run a command row marker node.
 *
 * Game: a field menu row with slot markers.
 * In: self (a field menu node task: state at +0x19, record at +0x24 with its panel record at +8).
 * Out: none.
 * Side effects: steps the panel record and its corners; in mode 1 queues the sprite layers and
 *   calls command_row_slot_markers. State 0x64 or the menu-wide close flag reset_in_progress moves to
 *   0xFF, which frees the record and sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void command_row_marker_node_task(SkiesTask *task) {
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
            command_row_slot_markers(MENU_PAYLOAD(self));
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

/* --- 0x80188098: slot marker row with selection cursor --- */

#define SELECTION(menu) ((Selection *)HOST((menu)->selection_00))

/*
 * Departure from the decomp: the
 * menu payload keeps its retail 0xC0-byte layout (menu_payload.h), so the draw mode
 * and render-state flags at +0x7C/+0x80 are u32 scalars handed to sprite_group_draw_quads_state2_default and the
 * kind's record at +0xBC is a guest address; that record is the 0x08-byte selection
 * record field_menu_create_node_5f allocates and command_row_bind_selection_record fills (retail layout), whose word +0x00
 * (a row of menu_page_records from the menu root's holder) is a guest address too. The
 * decomp's 8-byte pointers put the record word at host +0xC8, past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * For slots 0..5 whose bit is set in the record's +0x04 mask it draws the slot marker
 * through command_row_draw_slot_marker at (x + 48 slot, y), scale 1.0 for the selected slot (the row's
 * +0x14) and 0.5 otherwise, depth 10 + +0x74; then places the cursor sprites 0x44 and
 * 0x43 at (x + 48 selected + 14 / 54, y + 17) and draws both at depth -4000.
 */

static inline int slot_enabled(int mask, int slot)
{
    return (mask & (1 << slot)) != 0;
}

void command_row_slot_markers(Object *object)
{
    Item item;
    short x = (int)object->x_2C;
    short y = object->y_30;
    short slot;
    CommandRowSlotMarkersState *state = &object->state_74;
    Menu *menu = (Menu *)HOST(object->menu_BC);
    int slot_x = x;
    SpriteGroup *resource;

    for (slot = 0; slot < 6; slot++) {
        if (slot_enabled(menu->enabled_04, slot) == 1) {
            float scale;

            if (slot == SELECTION(menu)->selected_14) {
                scale = 1.0f;
            } else {
                scale = 0.5f;
            }
            item.x = slot_x;
            item.y = y;
            item.scale = scale;
            item.kind = slot;
            item.depth = 10.0f + state->first;
            command_row_draw_slot_marker(&item, state);
        }
        slot_x += 48;
    }

    resource = sprite_file_find_group(field_menu_sprites2, 0x44);
    resource->origin_x_14 = x + SELECTION(menu)->selected_14 * 48 + 14;
    resource->origin_y_18 = y + 17;
    sprite_group_draw_quads_state2_default(resource, state->state_flags_0C, state->draw_mode_08, 1, -4000.0f, state->scale, 1.0f, 1.0f);

    resource = sprite_file_find_group(field_menu_sprites2, 0x43);
    resource->origin_x_14 = x + SELECTION(menu)->selected_14 * 48 + 54;
    resource->origin_y_18 = y + 17;
    sprite_group_draw_quads_state2_default(resource, state->state_flags_0C, state->draw_mode_08, 1, -4000.0f, state->scale, 1.0f, 1.0f);
}

/* --- 0x80188274: draw one slot marker of the command row --- */

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), so its +0x08/+0x0C are the u32 draw mode and render-state flags handed to
 * sprite_group_draw_quads_state2_default and sprite_group_emit_menu_fourth (the decomp declared them `void *`, which moved +0x18/+0x1C
 * to host +0x20/+0x24).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0012.
 *
 * Picks the back (field_menu_sprites3) and front (field_menu_sprites2) sprite groups of slot kind
 * 0..5, draws the front at (x + 28, y + 6) with sprite_group_draw_quads_state2_default and the back at
 * (x + 30, y + 30) with sprite_group_emit_menu_fourth, both at the item's depth and scale with alpha
 * +0x18 + +0x1C.
 */

void command_row_draw_slot_marker(Item *item, CommandRowSlotMarkersState *state)
{
    short x=item->x, y=item->y;
    float scale, depth;
    SpriteGroup *back,*front;
    depth=item->depth;
    scale=item->scale;
    /* The caller supplies the six menu slots, 0 through 5. */
    switch (item->kind) {
    case 0:
        back = sprite_file_find_group(field_menu_sprites3,0x2B);
        front = sprite_file_find_group(field_menu_sprites2,0x34);
        break;
    case 1:
        back = sprite_file_find_group(field_menu_sprites3,0x2C);
        front = sprite_file_find_group(field_menu_sprites2,0x35);
        break;
    case 2:
        back = sprite_file_find_group(field_menu_sprites3,0x2E);
        front = sprite_file_find_group(field_menu_sprites2,0x37);
        break;
    case 3:
        back = sprite_file_find_group(field_menu_sprites3,0x2D);
        front = sprite_file_find_group(field_menu_sprites2,0x36);
        break;
    case 4:
        back = sprite_file_find_group(field_menu_sprites3,0x2F);
        front = sprite_file_find_group(field_menu_sprites2,0x38);
        break;
    case 5:
        back = sprite_file_find_group(field_menu_sprites3,0x30);
        front = sprite_file_find_group(field_menu_sprites2,0x39);
        break;
    }
    front->origin_x_14=x+28;
    front->origin_y_18=y+6;
    sprite_group_draw_quads_state2_default(front,state->state_flags_0C,state->draw_mode_08,1,depth,state->scale,scale,state->offset+state->amount);
    back->origin_x_14=x+30;
    back->origin_y_18=y+30;
    sprite_group_emit_menu_fourth(back,state->state_flags_0C,state->draw_mode_08,depth,state->scale,scale,state->offset+state->amount);
}

/* --- 0x801884C4: set up a two-layer menu draw state --- */

#define COMMAND_ROW_SETUP_MARKER_STATE_PAIRS(address) ((CommandRowSetupTwoLayerStatePair *)HOST(address))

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
 * Installs the family defaults, clears the mode and flags, allocates the first and
 * third layers (menu_draw_state_allocate_layers(1, 0, 1)), publishes sprite groups 0x0A and 2 with zero
 * offsets, and group 1 at +0x44.
 */

void command_row_setup_marker_state(CommandRowSetupTwoLayerStateState* state) {
    state->field_00=-6790.0f; state->field_04=0.0f;
    state->field_10=1.0f; state->field_14=0.0f;
    state->field_18=1.0f; state->field_1C=0.0f;
    state->field_08=0; state->field_0C=0;
    menu_draw_state_allocate_layers(state,1,0,1);
    *WORDS(state->field_20)=GROUP(field_menu_sprites2,0x0A);
    COMMAND_ROW_SETUP_MARKER_STATE_PAIRS(state->field_24)->first_00=0.0f; COMMAND_ROW_SETUP_MARKER_STATE_PAIRS(state->field_24)->second_04=0.0f;
    *WORDS(state->field_2C)=GROUP(field_menu_sprites0,2);
    COMMAND_ROW_SETUP_MARKER_STATE_PAIRS(state->field_30)->first_00=0.0f; COMMAND_ROW_SETUP_MARKER_STATE_PAIRS(state->field_30)->second_04=0.0f;
    state->field_44=GROUP(field_menu_sprites2,1);
}

/* --- 0x8018858C: list row cursor callback of nodes 0x61..0x65 --- */

/*
 * Departure from the decomp: the menu root field_menu_root is a host task (task.h, SkiesTask), so its
 * slot 0, the holder of the current 0x78-byte menu_page_records record, is read at host
 * +0x28 rather than retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * Picks the row index for node 0x61..0x65 from menu_page_records, moves the payload's box
 * record to y = index * 0x18 + 0xCC (panel_record_set_target/panel_record_set_position), then runs the node
 * states: zero/0xFE enter one; one updates the box and, for payload mode one, copies
 * the row's +0x74 into payload +0x8C and draws it (field_menu_node_queue); 0x64 becomes 0xFF;
 * 0xFF frees the payload and sets flag 0x40.
 */

void command_row_list_cursor_callback(SkiesTask *task) {
    SkiesTask *self = task;
    u8 *record = MENU_PAYLOAD_BYTES(self) + 8;
    f32 value;
    s32 index;

    switch (MENU_PAYLOAD(self)->id) {
    case 0x61:
        index = *(s32 *)(menu_page_records + 0x34C);
        break;
    case 0x62:
        index = *(s32 *)(menu_page_records + 0x25C);
        break;
    case 0x63:
        index = *(s32 *)(menu_page_records + 0x43C);
        break;
    case 0x64:
        index = *(s32 *)(menu_page_records + 0x4B4);
        break;
    case 0x65:
        index = *(s32 *)(menu_page_records + 0x5A4);
        break;
    }

    value = (f32)(index * 0x18 + 0xCC);
    panel_record_set_target((f32 *)record, 328.0f, value);
    panel_record_set_position((f32 *)record, 328.0f, value);

    switch (self->state) {
    case 0:
    case 0xFE:
        self->state = 1;
    case 1:
        node_panel_record_step(record);
        panel_record_update_corners(record);
        if (MENU_PAYLOAD(self)->shown == 1) {
            MenuPageRecord **holder = (MenuPageRecord **)((SkiesTask *)field_menu_root)->slots[0];
            MenuPageRecord *page = *holder;
            MENU_PAYLOAD(self)->draw.alpha = page->pulse;
            field_menu_node_queue(MENU_PAYLOAD(self));
        }
        break;
    case 0x64:
        self->state = 0xFF;
        break;
    case 0xFF:
        menu_node_free_record(MENU_PAYLOAD(self));
        self->flags |= 0x40;
        break;
    }
}
