/*
 * node_sequence_panel: digit glyphs, the gauge panel and the item-sequence panel.
 */

#include "menu_payload.h"
#include "guest.h"
#include "menu_page.h"

extern const char *skies_language_string(const char *us);

typedef signed short s16;

typedef signed int s32;
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;
struct TextQueueAtPositionNode;
struct TextAddDebugLineNode;

typedef struct SequencePanelDrawGaugeInner {
    u8 pad_00[0xC];
    f32 width_0C;
    u8 pad_10[4];
    u32 color_14;
    u8 pad_18[0x28];
    f32 width_40;
    u8 pad_44[4];
    u32 color_48;
} SequencePanelDrawGaugeInner;

typedef struct SequencePanelDrawGaugeHandle {
    u8 pad_00[4];
    GuestPtr inner_04;
    u8 pad_08[0xC];
    f32 x_14;
    f32 y_18;
} SequencePanelDrawGaugeHandle;

typedef struct SequencePanelDrawGaugeRecord {
    u8 pad_00[0xC];
    u32 current_0C;
    u32 total_10;
    s32 kind_14;
    u8 pad_18[0x38];
} SequencePanelDrawGaugeRecord;

typedef struct SequencePanelDrawGaugeRow {
    s32 first;
    s32 second;
} SequencePanelDrawGaugeRow;

typedef struct {
    int value_0;
    GuestPtr table_4;
    GuestPtr field_8;
} SequencePanelInitHeaderObject;

typedef struct SequencePanelRunNodeSub {
    s32 mode;
    u8 pad4[0x4];
    GuestPtr handle;
} SequencePanelRunNodeSub;

typedef struct Resource { u8 pad_00[0x14]; f32 x_14; f32 y_18; } Resource;

typedef struct Item { s16 id_00; s16 code_02; } Item;

typedef struct Sequence { s16 count_00; Item items_02[12]; } Sequence;

typedef struct Sub { u8 pad_00[0x8]; GuestPtr sequence_08; } Sub;

typedef struct SequencePanelDrawCountersObject {
    unsigned char pad_00[0x2C];
    f32 x;
    f32 y;
    unsigned char pad_34[0x40];
    f32 scale;
} SequencePanelDrawCountersObject;

typedef struct SequencePanelDrawCountersAltStatus {
    u8 pad_00[0x25];
    u8 count_25;
    u8 pad_26[2];
    u32 value_28;
} SequencePanelDrawCountersAltStatus;

_Static_assert(__builtin_offsetof(SequencePanelDrawGaugeHandle, x_14) == 0x14, "a sprite group's origin is +0x14 (sprite.h)");
_Static_assert(sizeof(SequencePanelDrawGaugeHandle) == 0x1C, "a sprite group is 0x1C bytes");
_Static_assert(sizeof(SequencePanelInitHeaderObject) == 0x0C, "the sequence record is 0x0C retail bytes");
_Static_assert(sizeof(SequencePanelRunNodeSub) == 0x0C, "the kind's record is 0x0C bytes (field_menu_create_nodes_89_8c_97_9a)");
_Static_assert(sizeof(Sub) == 0x0C, "the kind's record is 0x0C bytes (field_menu_create_nodes_89_8c_97_9a)");

extern char sequence_panel_draw_item_page_text1[];
extern char sequence_panel_draw_item_page_text2[];
extern SequencePanelDrawGaugeRow sequence_gauge_rows[];
extern s16 sequence_gauge_offsets[][8];
extern void *sequence_counter_labels[];
extern s16 sequence_counter_offsets[];
extern void *sequence_counter_values[];
extern unsigned char lbl_8030741C[];
extern SequencePanelDrawGaugeRecord card_channel_records[];
extern s8 sequence_panel_pulse_direction;
extern void* field_menu_sprites0;
extern void* field_menu_sprites;
extern void *field_menu_sprites2;
extern void* field_menu_sprites3;
extern SkiesTask *field_menu_root;
extern s32 sequence_gauge_row_choice;
extern f32 sequence_panel_pulse;
extern s32 active_pad_index;
extern int reset_in_progress;
extern char sequence_panel_draw_item_page_number_format[];
extern char sequence_panel_draw_counters_number_format[];
extern char sequence_counter_format[];

extern s32 vm_exploration_count_stub(void);
extern u16 field_menu_gold_found(void);
extern void menu_node_draw_sprite_layers(MenuPayload *menu);
extern void node_panel_record_step(PanelRecord *record);
extern void menu_node_free_record(MenuPayload *payload);
extern void menu_draw_state_set_layer_entry(MenuDraw*, int, u32, int, int, int);
extern void menu_draw_state_allocate_layers(MenuDraw*, int, int, int);
extern void panel_record_update_corners(PanelRecord *record);
extern void sprite_group_draw_quads_state2_default(void *resource, u32 state_flags, u32 arg2, s32 mode, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sprite_group_emit_menu_fourth(void *resource, u32 depth, u32 state_mode, f32 value0, f32 value1, f32 value2, f32 value3);
extern void* sprite_file_find_group(void*, int);
extern void arena_free_list0_clone(void*);
extern struct TextQueueAtPositionNode *text_queue_at_position(s16 x, s16 y, const char *text);
extern void text_add_debug_line(s16, s16, void *, ...);
extern void text_style_set_depth(f32);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32);
extern void text_colour_stack_pop(s32);
extern void text_colour_stack_push(void);
extern void *item_data_row(s16);

void* sequence_panel_digit_group(int selection_wide);
void* sequence_panel_digit_group_second(int selection_wide);
void sequence_panel_node_set_words(s32 *record, s32 first_word, s32 second_word);
void sequence_panel_gauge_node_task(SkiesTask *task);
void sequence_panel_draw_gauge(MenuPayload *task);
void sequence_panel_setup_gauge_state(MenuDraw* state);
void sequence_panel_init_header(SequencePanelInitHeaderObject *object, int value);
void sequence_panel_run_node(SkiesTask* state);
void sequence_panel_draw_item_page(MenuPayload *self);
void sequence_panel_draw_counters(SequencePanelDrawCountersObject *self);
void sequence_panel_draw_counters_alt(SequencePanelDrawCountersObject *self);
void sequence_panel_setup_state_by_mode(MenuDraw* state, int mode);

/* --- 0x8019AB94: look up a digit glyph's sprite group --- */

/*
 * Departure from the decomp: sprite_file_find_group
 * returns a host pointer (src/engine/graphics/fn_801D68C4.c), which the decomp declared u32 and
 * truncated, so the group is returned as a pointer (its one caller, menu_draw_digit_glyph, draws it).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns group 4 .. 13 of field_menu_sprites for digits 0 .. 9, the first for any other.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void* sequence_panel_digit_group(int selection_wide)
{
    s16 selection = (s16)selection_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (selection) {
    case 0:
        return sprite_file_find_group(field_menu_sprites, 4);
    case 1:
        return sprite_file_find_group(field_menu_sprites, 5);
    case 2:
        return sprite_file_find_group(field_menu_sprites, 6);
    case 3:
        return sprite_file_find_group(field_menu_sprites, 7);
    case 4:
        return sprite_file_find_group(field_menu_sprites, 8);
    case 5:
        return sprite_file_find_group(field_menu_sprites, 9);
    case 6:
        return sprite_file_find_group(field_menu_sprites, 10);
    case 7:
        return sprite_file_find_group(field_menu_sprites, 11);
    case 8:
        return sprite_file_find_group(field_menu_sprites, 12);
    case 9:
        return sprite_file_find_group(field_menu_sprites, 13);
    case -1:
        return sprite_file_find_group(field_menu_sprites, 4);
    default:
        return sprite_file_find_group(field_menu_sprites, 4);
    }
}

/* --- 0x8019AC94: look up a digit glyph's sprite group --- */

/*
 * Departure from the decomp: sprite_file_find_group
 * returns a host pointer (src/engine/graphics/fn_801D68C4.c), which the decomp declared u32 and
 * truncated, so the group is returned as a pointer (its one caller, menu_draw_digit_glyph, draws it).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns group 5 .. 14 of field_menu_sprites3 for digits 0 .. 9, the first for any other.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void* sequence_panel_digit_group_second(int selection_wide)
{
    s16 selection = (s16)selection_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (selection) {
    case 0:
        return sprite_file_find_group(field_menu_sprites3, 5);
    case 1:
        return sprite_file_find_group(field_menu_sprites3, 6);
    case 2:
        return sprite_file_find_group(field_menu_sprites3, 7);
    case 3:
        return sprite_file_find_group(field_menu_sprites3, 8);
    case 4:
        return sprite_file_find_group(field_menu_sprites3, 9);
    case 5:
        return sprite_file_find_group(field_menu_sprites3, 10);
    case 6:
        return sprite_file_find_group(field_menu_sprites3, 11);
    case 7:
        return sprite_file_find_group(field_menu_sprites3, 12);
    case 8:
        return sprite_file_find_group(field_menu_sprites3, 13);
    case 9:
        return sprite_file_find_group(field_menu_sprites3, 14);
    case -1:
        return sprite_file_find_group(field_menu_sprites3, 5);
    default:
        return sprite_file_find_group(field_menu_sprites3, 5);
    }
}

/* --- 0x8019AD94: set the two words of a sequence panel node --- */

/* Stores two words at record +0x00/+0x04. */
/*
 * sequence_panel_node_set_words: set the two words of a sequence panel node.
 *
 * Game: stores the two words of a sequence panel node's record.
 * In: record (the record), first_word, second_word.
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sequence_panel_node_set_words(s32 *record, s32 first_word, s32 second_word) {
    record[0] = first_word;
    record[1] = second_word;
}

/* --- 0x8019ADA0: run a sequence panel gauge node --- */

/*
 * sequence_panel_gauge_node_task: run a sequence panel gauge node.
 *
 * Game: a field menu panel with a gauge.
 * In: self (a field menu node task: state at +0x19, record at +0x24 with its panel record at +8).
 * Out: none.
 * Side effects: steps the panel record and its corners; in mode 1 queues the sprite layers and
 *   calls sequence_panel_draw_gauge. State 0x64 or the menu-wide close flag reset_in_progress moves to
 *   0xFF, which frees the record and sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sequence_panel_gauge_node_task(SkiesTask *task) {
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
            sequence_panel_draw_gauge(MENU_PAYLOAD(self));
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

/* --- 0x8019AE84: draw the panel's gauge and its four sprites --- */

#define INNER(handle) ((SequencePanelDrawGaugeInner *)HOST((handle)->inner_04))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the node payload keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's
 * 0x08-byte record at +0xBC (sequence_panel_node_set_words) is a guest address read through HOST(), and the
 * draw mode (+0x7C) and render-state flags (+0x80) are 32-bit scalars passed as u32 to
 * sprite_group_draw_quads_state2_default and sprite_group_emit_menu_fourth; the decomp's 8-byte pointers put the record at host +0xC0,
 * past the block. The sprites are sprite groups (sprite.h), whose entries word (+0x04) is
 * a guest address read through HOST(); the decomp's 8-byte pointer there moved the origin
 * to host +0x1C. A record with a zero total and a kind other than 9 leaves the ratio
 * unassigned and a panel state other than 0/1 leaves two sprites unset; the host uses a
 * ratio of 0 and draws nothing for other states, as the porting rules entry asks.
 * Port rule: preserve retail ABI and data assumptions and
 * the sequence_panel_draw_gauge entry of "Recovered 2026-09-27 (batch 11)"; Decision 0008 and Decision
 * 0012.
 *
 * Fetches sprites 0x50/0x51 of field_menu_sprites3 and, by panel state 0/1, sprite 0x69 of
 * field_menu_sprites2 and 0x4F of field_menu_sprites3 in either order, places them at the payload
 * origin (+0x2C/+0x30) plus the state's offsets in sequence_gauge_offsets, sizes the gauge (sprite
 * 0x51's two entries) to 200 * ratio + lbl_8034B53C with a colour by record kind (kind 9
 * pulses sequence_panel_pulse), and draws the state's highlighted sprite with sprite_group_draw_quads_state2_default and the
 * others with sprite_group_emit_menu_fourth, each 10 depth units apart.
 */

void sequence_panel_draw_gauge(MenuPayload *task)
{
    SequencePanelDrawGaugeHandle *handles[4];
    s16 x;
    s16 y;
    SequencePanelDrawGaugeRecord *record;
    /* porting rules: retail leaves the ratio unassigned for a zero total; use 0. */
    f32 ratio = 0.0f;
    f32 width;
    u32 color;
    s32 row;
    s16 i;
    s32 *state;
    s16 sx;
    s16 sy;

    x = (s16)task->panel.top_right_x;
    y = (s16)task->panel.top_right_y;
    state = (s32 *)HOST(task->kind_data);
    handles[0] = sprite_file_find_group(field_menu_sprites3, 0x50);
    handles[1] = sprite_file_find_group(field_menu_sprites3, 0x51);
    switch (*state) {
    case 0:
        handles[2] = sprite_file_find_group(field_menu_sprites2, 0x69);
        handles[3] = sprite_file_find_group(field_menu_sprites3, 0x4F);
        break;
    case 1:
        handles[2] = sprite_file_find_group(field_menu_sprites3, 0x4F);
        handles[3] = sprite_file_find_group(field_menu_sprites2, 0x69);
        break;
    default:
        /* porting rules: retail leaves handles[2..3] unset; draw nothing. */
        return;
    }
    sx = x + sequence_gauge_offsets[*state][0];
    sy = y + sequence_gauge_offsets[*state][1];
    handles[0]->x_14 = sx;
    handles[0]->y_18 = sy;
    sx = x + sequence_gauge_offsets[*state][2];
    sy = y + sequence_gauge_offsets[*state][3];
    handles[1]->x_14 = sx;
    handles[1]->y_18 = sy;
    if (sequence_gauge_row_choice == 0) {
        row = sequence_gauge_rows[active_pad_index].first;
    } else {
        row = sequence_gauge_rows[active_pad_index].second;
    }
    record = &card_channel_records[row];
    /* Empty then-arm: retail reuses the 0x30/0x28 conversion slots (frame 0x60). */
    if (record->total_10 == 0) {
    } else {
        ratio = (f32)record->current_0C / (f32)record->total_10;
    }
    switch (record->kind_14) {
    case 11:
        color = 0xFF0080FF;
        break;
    case 12:
    case 13:
        color = 0xFFFF8000;
        break;
    case 9:
        sequence_panel_pulse = 0.06666667f * (f32)sequence_panel_pulse_direction + sequence_panel_pulse;
        if (sequence_panel_pulse < 0.0f || 1.0 < sequence_panel_pulse) {
            sequence_panel_pulse_direction *= -1;
            sequence_panel_pulse += 0.06666667f * (f32)sequence_panel_pulse_direction;
        }
        ratio = sequence_panel_pulse;
        color = 0xFFFF80FF;
        break;
    default:
        color = 0;
        break;
    }
    width = 200.0f * ratio + 0.0f;
    INNER(handles[1])->width_0C = width;
    INNER(handles[1])->width_40 = width;
    INNER(handles[1])->color_14 = color;
    INNER(handles[1])->color_48 = color;
    sx = x + sequence_gauge_offsets[*state][4];
    sy = y + sequence_gauge_offsets[*state][5];
    handles[2]->x_14 = sx;
    handles[2]->y_18 = sy;
    sx = x + sequence_gauge_offsets[*state][6];
    sy = y + sequence_gauge_offsets[*state][7];
    handles[3]->x_14 = sx;
    handles[3]->y_18 = sy;
    for (i = 0; i < 4; i++) {
        if (*state + 2 == i) {
            sprite_group_draw_quads_state2_default(handles[i], task->draw.render_flags, task->draw.mode, 1, 10.0f * (f32)(i + 1) + task->draw.depth, task->draw.auxiliary_04, 1.0f, task->draw.alpha + task->draw.alpha_offset);
        } else {
            sprite_group_emit_menu_fourth(handles[i], task->draw.render_flags, task->draw.mode, 10.0f * (f32)(i + 1) + task->draw.depth, task->draw.auxiliary_04, 1.0f, task->draw.alpha + task->draw.alpha_offset);
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8019B36C: set up the sequence_panel_gauge_node_task panel's draw state --- */

#define WORDS(address) ((u32 *)HOST(address))

#define PAIRS(address) ((MenuPair *)HOST(address))

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout (MenuDraw,
 * menu_payload.h), so the first (+0x20/+0x24) and third (+0x2C/+0x30) layers' word and
 * pair arrays are guest addresses of heap blocks (menu_draw_state_allocate_layers), read through HOST(), and
 * their words and the draw group at +0x44 hold sprite groups' guest addresses:
 * sprite_file_find_group returns a host pointer (src/engine/graphics/fn_801D68C4.c), which the decomp declared
 * u32 and truncated, so it is declared as a pointer and stored through GUEST(); the
 * decomp's 8-byte pointers put the third layer at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the transform defaults (lbl_8034B568/lbl_8034B53C/lbl_8034B550), clears the
 * draw mode and flags, allocates one first and one third layer entry (menu_draw_state_allocate_layers(state,
 * 1, 0, 1)), sets the third layer's word to sprite 2 of field_menu_sprites0 and the first's to
 * sprite 0x0A of field_menu_sprites2, both at offset (lbl_8034B53C, lbl_8034B53C), and clears
 * the draw group.
 */

void sequence_panel_setup_gauge_state(MenuDraw* state) {
    state->depth=-5440.0f; state->auxiliary_04=0.0f;
    state->field_10=1.0f; state->field_14=0.0f;
    state->alpha=1.0f; state->alpha_offset=0.0f;
    state->mode=0; state->render_flags=0;
    menu_draw_state_allocate_layers(state,1,0,1);
    *WORDS(state->third.groups)=GUEST(sprite_file_find_group(field_menu_sprites0,2));
    PAIRS(state->third.offsets)->x=0.0f; PAIRS(state->third.offsets)->y=0.0f;
    *WORDS(state->first.groups)=GUEST(sprite_file_find_group(field_menu_sprites2,0x0A));
    PAIRS(state->first.offsets)->x=0.0f; PAIRS(state->first.offsets)->y=0.0f;
    state->group=0;
}

/* --- 0x8019B42C: initialise a sequence record header --- */

/*
 * Departure from the decomp: the
 * record is the 0x0C-byte block that field_menu_create_nodes_89_8c_97_9a allocates at the payload's +0xBC
 * (Decision 0012), which keeps its retail layout: +0x00 is the row index field_menu_create_nodes_89_8c_97_9a
 * passes as an s32 (the decomp's `void *` widened it to 8 bytes), +0x04 the guest address
 * of lbl_8030741C + 8 (retail .bss) and +0x08 a guest address, cleared here. sequence_panel_run_node,
 * sequence_panel_draw_item_page and field_menu_gold_found read it at retail layout.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Stores the caller's value at +0x0, the shared table lbl_8030741C + 8 at +0x4 and clears
 * +0x8.
 */

void sequence_panel_init_header(SequencePanelInitHeaderObject *object, int value) {
    object->value_0 = value;
    object->table_4 = GUEST(lbl_8030741C + 8);
    object->field_8 = 0;
}

/* --- 0x8019B44C: run a sequence_panel_run_node panel node --- */

/*
 * Departure from the decomp: the node
 * payload keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's 0x0C-byte
 * record at +0xBC (field_menu_create_nodes_89_8c_97_9a, sequence_panel_init_header) is a guest address read through HOST(), and
 * the record keeps its retail layout (mode +0x00, the guest address of lbl_8030741C + 8
 * at +0x04, read by field_menu_gold_found), so its handle word +0x08, which is freed here and read
 * as sequence_panel_draw_item_page's sequence, is a guest address freed through HOST(); the decomp's 8-byte
 * pointers put the record at host +0xC0, past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Forces the close state when reset_in_progress is set. States 0/0xFE enter state 1 and clear
 * the handle; state 1 updates the box (node_panel_record_step, panel_record_update_corners) and, while the payload
 * mode is 1, draws the layers (menu_node_draw_sprite_layers) and the record mode's page (sequence_panel_draw_counters_alt,
 * sequence_panel_draw_counters or sequence_panel_draw_item_page); state 0x64 moves to 0xFF, which frees the handle, frees
 * the node's record and layers (menu_node_free_record) and marks the task finished (flag 0x40).
 */

void sequence_panel_run_node(SkiesTask* state) {
    MenuPayload* obj;
    void* base;
    SequencePanelRunNodeSub* sub;

    obj = MENU_PAYLOAD(state);
    sub = (SequencePanelRunNodeSub*)HOST(obj->kind_data);
    base = (void*)((u8*)obj + 0x8);

    if (reset_in_progress != 0) {
        state->state = 0xFF;
    }

    switch (state->state) {
    case 0:
    case 0xFE:
        state->state = 1;
        sub->handle = 0;
        /* fallthrough */
    case 1:
        node_panel_record_step(base);
        panel_record_update_corners(base);
        if (MENU_PAYLOAD(state)->shown == 1) {
            menu_node_draw_sprite_layers((MenuPayload *)MENU_PAYLOAD(state));
            switch (sub->mode) {
            case 0:
                sequence_panel_draw_counters_alt(MENU_PAYLOAD(state));
                break;
            case 1:
                sequence_panel_draw_counters(MENU_PAYLOAD(state));
                break;
            case 2:
                sequence_panel_draw_item_page(MENU_PAYLOAD(state));
                break;
            }
        }
        break;
    case 0x64:
        state->state = 0xFF;
        break;
    case 0xFF:
        if (sub->handle != 0) {
            arena_free_list0_clone(HOST(sub->handle));
            sub->handle = 0;
        }
        menu_node_free_record(MENU_PAYLOAD(state));
        state->flags |= 0x40;
        break;
    }
}

/* --- 0x8019B59C: draw the sequence_panel_run_node panel's item-sequence page --- */

/*
 * Departure from the decomp: the node payload keeps its retail 0xC0-byte layout (menu_payload.h), so the
 * kind's 0x0C-byte record at +0xBC is a guest address read through HOST(), and the record
 * keeps its retail layout (sequence_panel_init_header), so the sequence word at +0x08 is a guest address
 * read through HOST(); the decomp's 8-byte pointers put the record at host +0xC0, past
 * the block. vm_exploration_count_stub takes no arguments and field_menu_gold_found returns a u16, as their
 * definitions do (the decomp declared a pointer parameter and an s32 result). The menu
 * root's holder (field_menu_root slot 0, host +0x28) is a block of one host pointer, as the
 * view already reads it.
 * Port rule: preserve retail ABI and data assumptions,
 * the vm_exploration_count_stub entry of "Recovered 2026-09-27 (batch 11)" and "Retail bugs the port
 * must handle" (sequence_panel_draw_item_page declares field_menu_gold_found s32); Decision 0008 and Decision 0012.
 *
 * Prints the twelve-row page (field_menu_root's table +0x44) of the sequence at the payload
 * origin (+0x2C/+0x30) at depth lbl_8034B578 + +0x74: each item's name (item_data_row) and
 * code, the last row the gold label and field_menu_gold_found's value with sprite 0x52 of
 * field_menu_sprites3; an empty sequence prints the empty label and the gold row. The footer
 * prints vm_exploration_count_stub's count and the sprite.
 */

static inline void set_x(f32 value) { ((Resource * (*)(void *, s32))sprite_file_find_group)(field_menu_sprites3, 0x52)->x_14 = value; }
static inline void set_y(f32 value) { ((Resource * (*)(void *, s32))sprite_file_find_group)(field_menu_sprites3, 0x52)->y_18 = value; }
static inline void draw_icon(MenuPayload *self, s32 x, s32 y) {
    Resource *resource;
    set_x(x);
    set_y(y);
    resource = ((Resource * (*)(void *, s32))sprite_file_find_group)(field_menu_sprites3, 0x52);
    sprite_group_emit_menu_fourth(resource, 0, 0, 10.0f + self->draw.depth, 0.0f, 1.0f, 1.0f);
}

void sequence_panel_draw_item_page(MenuPayload *self) {
    s16 x;
    s16 y;
    s16 i;
    s16 start;
    f32 saved;
    s16 count;
    Sequence *sequence;
    MenuPageRecord *table;
    s32 row;

    x = self->panel.top_right_x;
    y = self->panel.top_right_y;
    table = (MenuPageRecord *)MENU_PAGE();
    sequence = (Sequence *)HOST(((Sub *)HOST(self->kind_data))->sequence_08);
    saved = text_style_get_depth();
    text_style_set_depth(10.0f + self->draw.depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    count = sequence->count_00 + 1;
    start = table->lists[4].selected * 12;
    if (count > 1) {
        for (i = start; i < start + 12; i++) {
            if (i >= count) break;
            if (i == count - 1) {
                row = y + 12 + (i - start) * 24;
                text_queue_at_position(x + 2, row, skies_language_string(sequence_panel_draw_item_page_text1)); /* skies: language */
                text_add_debug_line(x + 0xB4, row, sequence_panel_draw_item_page_number_format, field_menu_gold_found());
                draw_icon(self, x + 0xFE, row);
            } else {
                s16 code = sequence->items_02[i].code_02;
                void *name = item_data_row(sequence->items_02[i].id_00);
                row = y + 12 + (i - start) * 24;
                text_queue_at_position(x + 2, row, name);
                text_add_debug_line(x + 0xA8, row, sequence_panel_draw_counters_number_format, code);
            }
        }
    } else {
        text_queue_at_position(x + 2, y + 12, skies_language_string(sequence_panel_draw_item_page_text2)); /* skies: language */
        text_queue_at_position(x + 2, y + 36, skies_language_string(sequence_panel_draw_item_page_text1)); /* skies: language */
        text_add_debug_line(x + 0xB4, y + 36, sequence_panel_draw_item_page_number_format, field_menu_gold_found());
        draw_icon(self, x + 0xFE, y + 36);
    }
    text_add_debug_line(x + 0x90, y + 0x12D, sequence_panel_draw_counters_number_format, vm_exploration_count_stub());
    draw_icon(self, x + 0xFE, y + 0x12D);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8019B980: draw the sequence panel's three counters --- */

/*
 * sequence_panel_draw_counters: draw the sequence panel's three counters.
 *
 * Game: three label and number rows: labels 0, 1 and 3 of sequence_counter_labels with the three words of
 *   sequence_counter_values, at the offsets of sequence_counter_offsets.
 * In: self (position at +0 and scale).
 * Out: none.
 * Side effects: queues the text, saving and restoring the text depth and colour.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   three counters count has not been seen in a run
 */
void sequence_panel_draw_counters(SequencePanelDrawCountersObject *self) {
    f32 saved;
    s32 y;
    s32 x;

    x = (s32)self->x;
    y = (s32)self->y;
    saved = text_style_get_depth();
    text_style_set_depth(10.0f + self->scale);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    x = (s16)x;
    y = (s16)y;

    text_queue_at_position((s16)(x + sequence_counter_offsets[0]),
                (s16)(y + sequence_counter_offsets[1]), sequence_counter_labels[0]);
    ((void (*)(int, int, void *, ...))text_add_debug_line)((s16)(x + sequence_counter_offsets[0] + 0xA8),
                (s16)(y + sequence_counter_offsets[1]), sequence_counter_format,
                sequence_counter_values[0]);
    text_queue_at_position((s16)(x + sequence_counter_offsets[2]),
                (s16)(y + sequence_counter_offsets[3]), sequence_counter_labels[1]);
    ((void (*)(int, int, void *, ...))text_add_debug_line)((s16)(x + sequence_counter_offsets[2] + 0x90),
                (s16)(y + sequence_counter_offsets[3]), sequence_panel_draw_counters_number_format,
                sequence_counter_values[1]);
    text_queue_at_position((s16)(x + sequence_counter_offsets[6]),
                (s16)(y + sequence_counter_offsets[7]), sequence_counter_labels[3]);
    ((void (*)(int, int, void *, ...))text_add_debug_line)((s16)(x + sequence_counter_offsets[6] + 0xA8),
                (s16)(y + sequence_counter_offsets[7]), sequence_panel_draw_counters_number_format,
                sequence_counter_values[2]);

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8019BB54: draw the sequence panel's three counters, second layout --- */

/*
 * sequence_panel_draw_counters_alt: draw the sequence panel's three counters, second layout.
 *
 * Game: three label and number rows from lbl_8030741C (the count at +0x25 and the value at +0x28).
 *   The middle number is never assigned: retail prints whatever the caller left in a register
 *   (recovered retail undefined behaviour, kept as an unset local).
 * In: self (position and scale).
 * Out: none.
 * Side effects: queues the text, saving and restoring the text depth and colour.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sequence_panel_draw_counters_alt(SequencePanelDrawCountersObject *self) {
    s32 pos_x;
    s32 pos_y;
    f32 saved;
    /* Never assigned: retail passes the low half of the caller's r31 (recovered retail UB). */
    u16 unset;
    s16 y;
    s16 x;

    pos_x = (s32)self->x;
    pos_y = (s32)self->y;
    saved = text_style_get_depth();
    text_style_set_depth(10.0f + self->scale);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    x = pos_x;
    y = pos_y;

    text_queue_at_position(x + sequence_counter_offsets[0],
                y + sequence_counter_offsets[1], ((const char * *)&sequence_counter_labels)[0]);
    ((struct TextAddDebugLineNode * (*)(int, int, const char *, ...))text_add_debug_line)(x + sequence_counter_offsets[0] + 0xA8,
                y + sequence_counter_offsets[1], sequence_counter_format,
                (*(SequencePanelDrawCountersAltStatus *)&lbl_8030741C).count_25);
    text_queue_at_position(x + sequence_counter_offsets[2],
                y + sequence_counter_offsets[3], ((const char * *)&sequence_counter_labels)[1]);
    ((struct TextAddDebugLineNode * (*)(int, int, const char *, ...))text_add_debug_line)(x + sequence_counter_offsets[2] + 0x90,
                y + sequence_counter_offsets[3], sequence_panel_draw_counters_number_format, unset);
    text_queue_at_position(x + sequence_counter_offsets[4],
                y + sequence_counter_offsets[5], ((const char * *)&sequence_counter_labels)[2]);
    ((struct TextAddDebugLineNode * (*)(int, int, const char *, ...))text_add_debug_line)(x + sequence_counter_offsets[4] + 0x90,
                y + sequence_counter_offsets[5], sequence_panel_draw_counters_number_format,
                (s32)(*(SequencePanelDrawCountersAltStatus *)&lbl_8030741C).value_28);

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8019BD2C: set up the sequence_panel_run_node panel's draw state by mode --- */

/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout (MenuDraw,
 * menu_payload.h), so the first (+0x20/+0x24) and third (+0x2C/+0x30) layers' word and
 * pair arrays are guest addresses of heap blocks (menu_draw_state_allocate_layers), read through HOST(), and
 * their words and the draw group at +0x44 hold sprite groups' guest addresses:
 * sprite_file_find_group returns a host pointer (src/engine/graphics/fn_801D68C4.c), which the decomp declared
 * u32 and truncated, so it is declared as a pointer and stored through GUEST(); the
 * decomp's 8-byte pointers put the third layer at host +0x38. The second layer's word
 * goes through menu_draw_state_set_layer_entry, which takes the guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Installs the transform defaults and clears the draw mode and flags. Modes 0/1 allocate
 * one entry per layer, set the second layer to sprite 0x4E of field_menu_sprites3, the first to
 * 0x68 of field_menu_sprites2, the third to 0x0B of field_menu_sprites0 and the draw group to 0x6A of
 * field_menu_sprites2; mode 2 allocates two first and one third entry, sets the first to sprites
 * 0x20 and 0x1F of field_menu_sprites2 (offsets lbl_8034B5A0/lbl_8034B5A4), the third to 0x0C of
 * field_menu_sprites0 and the draw group to 0x6B. Other modes keep only the defaults.
 */

void sequence_panel_setup_state_by_mode(MenuDraw* state, int mode) {
    state->depth = -4000.0f;
    state->auxiliary_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = 0.0f;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 0;
    state->render_flags = 0;

    switch (mode) {
    case 0:
    case 1:
        menu_draw_state_allocate_layers(state, 1, 1, 1);
        menu_draw_state_set_layer_entry(state, 0, GUEST(sprite_file_find_group(field_menu_sprites3, 0x4E)), 0, 0, 2);
        WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 0x68));
        PAIRS(state->first.offsets)[0].x = 0.0f;
        PAIRS(state->first.offsets)[0].y = 0.0f;
        *WORDS(state->third.groups) = GUEST(sprite_file_find_group(field_menu_sprites0, 0x0B));
        PAIRS(state->third.offsets)->x = 0.0f;
        PAIRS(state->third.offsets)->y = 0.0f;
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 0x6A));
        break;
    case 2:
        menu_draw_state_allocate_layers(state, 2, 0, 1);
        WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 0x20));
        PAIRS(state->first.offsets)[0].x = 0.0f;
        PAIRS(state->first.offsets)[0].y = 2.0f;
        WORDS(state->first.groups)[1] = GUEST(sprite_file_find_group(field_menu_sprites2, 0x1F));
        PAIRS(state->first.offsets)[1].x = 0.0f;
        PAIRS(state->first.offsets)[1].y = 330.0f;
        *WORDS(state->third.groups) = GUEST(sprite_file_find_group(field_menu_sprites0, 0x0C));
        PAIRS(state->third.offsets)->x = 0.0f;
        PAIRS(state->third.offsets)->y = 0.0f;
        state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 0x6B));
        break;
    }
}
