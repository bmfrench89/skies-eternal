/*
 * node_label: the labelled menu node.
 */

#include "guest.h"
#include "task.h"
#include "menu_payload.h"
#include "menu_page.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned char u8;
typedef float f32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;

typedef struct Child {
    s32 pad_00;
    s32 text_04;
    u8 pad_08[0x10];
    s32 mode_18;
} Child;

typedef struct Selection { u8 pad0[0x10]; s32 index; } Selection;

typedef struct LabelNodeDrawTwoLineEntryEntry {
    GuestPtr name_00;
    s32 value_04;
    GuestPtr name_08;
    s32 value_0C;
    u8 pad_10[4];
    s8 locked_14;
} LabelNodeDrawTwoLineEntryEntry;

typedef struct Pair { float first_00; float second_04; } Pair;

_Static_assert(sizeof(Child) == 0x1C, "the label record keeps its retail 0x1C bytes");
_Static_assert(__builtin_offsetof(LabelNodeDrawTwoLineEntryEntry, locked_14) == 0x14, "the entry record keeps its retail offsets");
_Static_assert(sizeof(LabelNodeDrawTwoLineEntryEntry) <= 0x1C, "the entry record is 0x1C bytes");

extern u8 crew_duty_labels[][9];
extern const char *skies_language_string(const char *us);
extern u8 *crew_portrait_groups[];
extern void *field_menu_sprites0;
extern void *field_menu_sprites2;
extern void *field_menu_sprites3;
extern SkiesTask *field_menu_root;
extern s32 reset_in_progress;

extern s32 moonberry_screen_next_special_art(void);
extern s32 field_menu_selected_member_query_byte(void);
extern void *party_current_title_name(void);
extern void *field_menu_cupil_name(void);
extern s32 crew_member_is_on_duty(s32);
extern void *crew_role_name_record(s32);
extern s32 crew_member_role(signed char);
extern void *crew_member_record(signed char);
extern void menu_node_draw_sprite_layers(MenuPayload *menu);
extern void node_panel_record_step(PanelRecord *record);
extern void menu_node_free_record(void *payload);
extern void menu_draw_state_set_layer_entry(MenuDraw*,int,u32,int,int,int);
extern void panel_record_update_corners(PanelRecord *record);
extern void sprite_group_draw_quads_state2_default(void *resource, void *state_flags, void *mode, void *flags, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sprite_group_emit_shared_textures(void *, void *, void *, f32, f32, f32, f32);
extern void *sprite_file_find_group(void *table, u32 index); extern void menu_draw_state_allocate_layers(MenuDraw*,int,int,int);
extern void text_queue_at_position(s16 x, s16 y, void *text);
extern void *text_queue_fitted(s32 x, s32 y, const char *text, s32 letters); /* skies: language */
extern void text_add_debug_line(s16 x, s16 y, const char *format, ...);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);

void label_node_callback(SkiesTask *task);
void label_node_draw_cupil_entry(MenuPayload *object);
void label_node_draw_selection_row(MenuPayload *object);
void label_node_draw_two_line_entry(MenuPayload *self);
void label_node_setup_style(void *object, int mode);
void label_node_setup_style3(MenuDraw* s);
void label_node_setup_style2(MenuDraw* s);
void label_node_setup_style1(MenuDraw* s);
void label_node_setup_style0(MenuDraw* s);

/* --- 0x8016E220: labelled menu node callback --- */

/*
 * Departure from the decomp: the menu payload
 * keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at +0xBC is a
 * guest address, read through HOST(); the decomp's 8-byte pointer put it at host +0xC0,
 * past the block. The record is the 0x1C-byte block its creators (field_menu_create_node_32,
 * field_menu_create_nodes_95_96, field_menu_create_nodes_6a_6b, field_menu_create_nodes_83_86) allocate and fill by retail offset, so it keeps
 * retail layout: its +0x04 word is a 32-bit value (label_node_draw_two_line_entry reads it as a number) and
 * the draw mode is +0x18.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * A set reset_in_progress forces state 0xFF. States 0 and 0xFE become 1; state 1 updates the
 * payload's box record (+8) and, for payload mode 1, draws the payload (menu_node_draw_sprite_layers) and
 * dispatches the record's mode 0/1/2 to label_node_draw_two_line_entry/label_node_draw_selection_row/label_node_draw_cupil_entry, mode 3
 * drawing the party_current_title_name label at the origin + (16, 17) with the text depth
 * lbl_8034ACA0 + payload +0x74. State 0x64 becomes 0xFF; state 0xFF frees the payload
 * (menu_node_free_record) and sets node flag 0x40.
 */

void label_node_callback(SkiesTask *task) {
    f32 saved;
    s16 y;
    s16 x;
    MenuPayload *payload;
    SkiesTask *self = task;
    PanelRecord *panel = &MENU_PAYLOAD(self)->panel;
    Child *child = HOST(MENU_PAYLOAD(self)->kind_data);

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
            switch (child->mode_18) {
            case 0: label_node_draw_two_line_entry(MENU_PAYLOAD(self)); break;
            case 1: label_node_draw_selection_row(MENU_PAYLOAD(self)); break;
            case 2: label_node_draw_cupil_entry(MENU_PAYLOAD(self)); break;
            case 3:
                payload = MENU_PAYLOAD(self);
                x = (s16)payload->panel.top_right_x;
                y = (s16)payload->panel.top_right_y;
                saved = text_style_get_depth();
                text_style_set_depth(10.0f + payload->draw.depth);
                text_colour_stack_push();
                text_style_set_colour(0xFF201008);
                text_queue_fitted((s16)(x + 0x10), (s16)(y + 0x11), party_current_title_name(), 24); /* skies: language */
                text_colour_stack_pop(1);
                text_style_set_depth(saved);
                break;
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

/* --- 0x8016E3E0: draw Cupil's entry --- */

/*
 * label_node_draw_cupil_entry: draw Cupil's entry.
 *
 * Game: a row with sprite group 0x1D and Cupil's name (field_menu_cupil_name).
 * In: object (the panel: position at +0x2C/+0x30, depth at +0x74).
 * Out: none.
 * Side effects: queues the sprite and the text.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void label_node_draw_cupil_entry(MenuPayload *object)
{
    f32 saved;
    s16 x = (s16)object->panel.top_right_x;
    s16 y = (s16)object->panel.top_right_y;
    f32 value = object->panel.brightness;
    u8 *resource;

    saved = text_style_get_depth();
    text_style_set_depth(10.0f + object->draw.depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    resource = (u8 *)((void * (*)(void *, s32))sprite_file_find_group)(field_menu_sprites2, 0x1D);
    *(f32 *)(resource + 0x14) = (f32)(x + 16);
    *(f32 *)(resource + 0x18) = (f32)(y - 2);
    sprite_group_draw_quads_state2_default(resource, 0, 0, (void *)1,
                20.0f + object->draw.depth,
                0.0f, value, 1.0f);
    text_queue_at_position((s16)(x + 0x54), (s16)(y + 6), field_menu_cupil_name());

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8016E52C: draw a labelled node's selection row, record mode 1 --- */

/*
 * Departure from the decomp: the menu payload keeps its retail 0xC0-byte layout (menu_payload.h), so the
 * kind's record at +0xBC (label_node_callback's 0x1C-byte record, selection index at +0x10) is a
 * guest address, read through HOST(); the decomp's 8-byte pointer put it at host +0xC0,
 * past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * With the text depth lbl_8034ACA0 + payload +0x74 and colour 0xFF201008, a selection
 * index other than -1 draws the icon crew_portrait_groups[index] at the origin + (16, -2)
 * (sprite_group_emit_shared_textures, scale payload +0x3C) and three labels: crew_member_record at + (0x60, 0x1E), the
 * crew_member_role/crew_role_name_record name at + (0x54, 6) and crew_duty_labels[crew_member_is_on_duty] at
 * + (0xC0, 6). The depth is restored after.
 */
/*
 * label_node_draw_selection_row: draws a crew member's row on the Change Crew screen.
 *
 * Game: pressing A on a crew post shows its member: the portrait, the name, the post's name and
 *   whether they are active or on stand-by.
 * In: object (the node's panel: position at +0x2C/+0x30, brightness, depth at +0x74; its record's
 *   +0x10 is the crew member, -1 for none).
 * Out: nothing.
 * Side effects: writes the portrait group's origin; queues the portrait and three texts.
 * Confirmed: seen in the port in English and French (session crew-change). The 22 portrait groups
 *   crew_portrait_groups points at have no reader that names them, so they had stayed big-endian: their
 *   count of 1 read as 0x01000000 and the screen crashed.
 */

void label_node_draw_selection_row(MenuPayload *object)
{
    f32 saved;
    s16 x = (s16)object->panel.top_right_x;
    s16 y = (s16)object->panel.top_right_y;
    Selection *selection = HOST(object->kind_data);
    f32 value = object->panel.brightness;
    u8 *resource;

    saved = text_style_get_depth();
    text_style_set_depth(10.0f + object->draw.depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    if (selection->index != -1) {
        resource = crew_portrait_groups[selection->index];
        *(f32 *)(resource + 0x14) = (f32)(x + 16);
        *(f32 *)(resource + 0x18) = (f32)(y - 2);
        sprite_group_emit_shared_textures(resource, 0, 0, 20.0f + object->draw.depth,
                    0.0f, value, 1.0f);
        text_queue_at_position((s16)(x + 0x60), (s16)(y + 0x1E), crew_member_record((signed char)selection->index));
        text_queue_at_position((s16)(x + 0x54), (s16)(y + 6), crew_role_name_record(crew_member_role((signed char)selection->index)));
        text_queue_at_position((s16)(x + 0xC0), (s16)(y + 6), (void *)skies_language_string((const char *)crew_duty_labels[crew_member_is_on_duty(selection->index)])); /* skies: language */
    }

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8016E6E8: draw a labelled node's two-line entry, record mode 0 --- */

/*
 * Departure from the decomp: the menu payload keeps its retail 0xC0-byte layout (menu_payload.h), so the
 * kind's record at +0xBC is a guest address, read through HOST(); the decomp's 8-byte
 * pointer put it at host +0xC0, past the block. The record is label_node_callback's 0x1C-byte
 * block, allocated and filled by retail offset (field_menu_create_nodes_6a_6b), so it keeps retail layout:
 * its label words +0x00 and +0x08 are guest addresses read through HOST(), the values
 * +0x04 and +0x0C and the lock byte +0x14 stay. The menu root field_menu_root (SkiesTask,
 * task.h) is read through its slot 0 at host +0x28, which the decomp's view already
 * declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * With the text depth lbl_8034ACB8 + lbl_8034ACA0 + payload +0x74 and colour 0xFF201008,
 * draws the first label at the origin + (0x18, 6) and its value at + (0x110, 6); when the
 * entry is not locked and the root's selection equals moonberry_screen_next_special_art(), refreshes the second
 * value from field_menu_selected_member_query_byte() and draws the second line 0x18 lower. The depth is restored
 * after.
 */

__declspec(section ".sdata2") extern const char label_node_draw_two_line_entry_number_format[];

void label_node_draw_two_line_entry(MenuPayload *self)
{
    s32 left;
    s32 x;
    s32 y;
    LabelNodeDrawTwoLineEntryEntry *entry;
    MenuPageRecord *context;
    f32 saved;
    s32 top;
    s32 right;
    x = (s32)self->panel.top_right_x;
    y = (s32)self->panel.top_right_y;
    entry = HOST(self->kind_data);
    context = MENU_PAGE();

    saved = text_style_get_depth();
    text_style_set_depth(10.1f + (10.0f + self->draw.depth));
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    left = x + 0x18;
    top = y + 6;
    right = x + 0x110;

    text_queue_at_position((s16)left, (s16)top, HOST(entry->name_00));
    text_add_debug_line((s16)right, (s16)top, label_node_draw_two_line_entry_number_format, entry->value_04);

    if (entry->locked_14 == 0 && context->lists[0].selected == moonberry_screen_next_special_art()) {
        entry->value_0C = field_menu_selected_member_query_byte();
        text_queue_at_position((s16)left, (s16)(top + 0x18), HOST(entry->name_08));
        text_add_debug_line((s16)right, (s16)(top + 0x18), label_node_draw_two_line_entry_number_format, entry->value_0C);
    }

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8016E818: set up a label node by style --- */

/*
 * label_node_setup_style: set up a label node by style.
 *
 * Game: chooses one of the four label node setups (label_node_setup_style0 to style3).
 * In: object, mode (0 to 3; others do nothing).
 * Out: none.
 * Side effects: what the chosen setup does.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void label_node_setup_style(void *object, int mode) {
    switch (mode) {
    case 0:
        label_node_setup_style0(object);
        break;
    case 1:
        label_node_setup_style1(object);
        break;
    case 2:
        label_node_setup_style2(object);
        break;
    case 3:
        label_node_setup_style3(object);
        break;
    }
}

/* --- 0x8016E878: label_node_setup_style's style 3: set up a menu node's draw state --- */

#define WORDS(p) ((u32 *)HOST(p))

#define PAIRS(p) ((Pair *)HOST(p))

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout
 * (menu_payload.h, MenuDraw), which menu_draw_state_allocate_layers fills and the kinds read by retail offset,
 * so the layer arrays at +0x20/+0x24, +0x2C/+0x30 and +0x38/+0x3C are guest addresses read
 * through HOST(); the layer words and +0x44 hold the guest addresses of the sprite groups
 * that sprite_file_find_group returns as host pointers (the decomp declared u32, truncating them).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the leading defaults, allocates one entry per layer (menu_draw_state_allocate_layers(1, 1, 1)),
 * publishes sprite groups 0x0A, 2 and 0x3A in the three layers with their offsets and
 * group 4 at +0x44.
 */

void label_node_setup_style3(MenuDraw* s) {
 s->depth=-6340.0f; s->auxiliary_04=0.0f; s->field_10=1.0f; s->field_14=0.0f; s->alpha=1.0f; s->alpha_offset=0.0f; s->mode=0; s->render_flags=0;
 menu_draw_state_allocate_layers(s,1,1,1);
 *WORDS(s->first.groups)=GUEST(sprite_file_find_group(field_menu_sprites2,0x0A)); PAIRS(s->first.offsets)->first_00=0.0f; PAIRS(s->first.offsets)->second_04=0.0f;
 *WORDS(s->third.groups)=GUEST(sprite_file_find_group(field_menu_sprites0,2)); PAIRS(s->third.offsets)->first_00=0.0f; PAIRS(s->third.offsets)->second_04=0.0f;
 *WORDS(s->second.groups)=GUEST(sprite_file_find_group(field_menu_sprites3,0x3A)); PAIRS(s->second.offsets)->first_00=12.0f; PAIRS(s->second.offsets)->second_04=42.0f;
 s->group=GUEST(sprite_file_find_group(field_menu_sprites2,4));
}

/* --- 0x8016E96C: label_node_setup_style's style 2: set up a menu node's draw state --- */

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout
 * (menu_payload.h, MenuDraw), which menu_draw_state_allocate_layers fills and the kinds read by retail offset,
 * so the layer arrays at +0x20/+0x24, +0x2C/+0x30 and +0x38/+0x3C are guest addresses read
 * through HOST(); the layer words and +0x44 hold the guest addresses of the sprite groups
 * that sprite_file_find_group returns as host pointers (the decomp declared u32, truncating them).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the leading defaults, allocates one entry per layer (menu_draw_state_allocate_layers(1, 1, 1)),
 * publishes sprite groups 7, 1 and 0 in the three layers with their offsets and group 1 at
 * +0x44.
 */

void label_node_setup_style2(MenuDraw* s) {
 s->depth=-6190.0f; s->auxiliary_04=0.0f; s->field_10=1.0f; s->field_14=0.0f; s->alpha=1.0f; s->alpha_offset=0.0f; s->mode=0; s->render_flags=0;
 menu_draw_state_allocate_layers(s,1,1,1);
 *WORDS(s->first.groups)=GUEST(sprite_file_find_group(field_menu_sprites2,7)); PAIRS(s->first.offsets)->first_00=0.0f; PAIRS(s->first.offsets)->second_04=0.0f;
 *WORDS(s->third.groups)=GUEST(sprite_file_find_group(field_menu_sprites0,1)); PAIRS(s->third.offsets)->first_00=0.0f; PAIRS(s->third.offsets)->second_04=0.0f;
 *WORDS(s->second.groups)=GUEST(sprite_file_find_group(field_menu_sprites3,0)); PAIRS(s->second.offsets)->first_00=85.0f; PAIRS(s->second.offsets)->second_04=29.0f;
 s->group=GUEST(sprite_file_find_group(field_menu_sprites2,1));
}

/* --- 0x8016EA60: label_node_setup_style's style 1: set up a menu node's draw state --- */

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout
 * (menu_payload.h, MenuDraw), which menu_draw_state_allocate_layers fills and the kinds read by retail offset,
 * so the layer arrays at +0x20/+0x24, +0x2C/+0x30 and +0x38/+0x3C are guest addresses read
 * through HOST(); the layer words hold the guest addresses of the sprite groups that
 * sprite_file_find_group returns as host pointers (the decomp declared u32, truncating them).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * As label_node_setup_style2: installs the leading defaults, allocates one entry per layer
 * (menu_draw_state_allocate_layers(1, 1, 1)) and publishes sprite groups 7, 1 and 0 with their offsets, but
 * clears +0x44.
 */

void label_node_setup_style1(MenuDraw* s) {
 s->depth=-6190.0f; s->auxiliary_04=0.0f; s->field_10=1.0f; s->field_14=0.0f; s->alpha=1.0f; s->alpha_offset=0.0f; s->mode=0; s->render_flags=0;
 menu_draw_state_allocate_layers(s,1,1,1);
 *WORDS(s->first.groups)=GUEST(sprite_file_find_group(field_menu_sprites2,7)); PAIRS(s->first.offsets)->first_00=0.0f; PAIRS(s->first.offsets)->second_04=0.0f;
 *WORDS(s->third.groups)=GUEST(sprite_file_find_group(field_menu_sprites0,1)); PAIRS(s->third.offsets)->first_00=0.0f; PAIRS(s->third.offsets)->second_04=0.0f;
 *WORDS(s->second.groups)=GUEST(sprite_file_find_group(field_menu_sprites3,0)); PAIRS(s->second.offsets)->first_00=85.0f; PAIRS(s->second.offsets)->second_04=29.0f;
 s->group=0;
}

/* --- 0x8016EB4C: label_node_setup_style's style 0: set up a menu node's draw state --- */

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout
 * (menu_payload.h, MenuDraw), which menu_draw_state_allocate_layers fills and the kinds read by retail offset,
 * so the layer arrays at +0x20/+0x24 and +0x2C/+0x30 are guest addresses read through
 * HOST(); the layer words and +0x44 hold the guest addresses of the sprite groups that
 * sprite_file_find_group returns as host pointers (the decomp declared u32, truncating them), and so
 * does the word menu_draw_state_set_layer_entry stores into the second layer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the leading defaults, allocates one entry per layer (menu_draw_state_allocate_layers(1, 1, 1)),
 * stores sprite group 0x36 at (0x10, 0x1F) in the second layer (menu_draw_state_set_layer_entry mode 2),
 * publishes groups 2 and 0x0A in the third and first layers with zero offsets and group 1
 * at +0x44.
 */

void label_node_setup_style0(MenuDraw* s) {
 s->depth=-6190.0f; s->auxiliary_04=0.0f; s->field_10=1.0f; s->field_14=0.0f; s->alpha=1.0f; s->alpha_offset=0.0f; s->mode=0; s->render_flags=0;
 menu_draw_state_allocate_layers(s,1,1,1);
 menu_draw_state_set_layer_entry(s,0,GUEST(sprite_file_find_group(field_menu_sprites3,0x36)),0x10,0x1F,2);
 *WORDS(s->third.groups)=GUEST(sprite_file_find_group(field_menu_sprites0,2)); PAIRS(s->third.offsets)->first_00=0.0f; PAIRS(s->third.offsets)->second_04=0.0f;
 *WORDS(s->first.groups)=GUEST(sprite_file_find_group(field_menu_sprites2,0x0A)); PAIRS(s->first.offsets)->first_00=0.0f; PAIRS(s->first.offsets)->second_04=0.0f;
 s->group=GUEST(sprite_file_find_group(field_menu_sprites2,1));
}
