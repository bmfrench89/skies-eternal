/*
 * node_party_panel: the party member panel node and the typed nodes beside it.
 */

#include "guest.h"
#include "task.h"
#include "menu_payload.h"
#include "character_record.h"
#include "game_progress.h"
#include "language_text.h"

typedef unsigned int u32;

typedef unsigned char u8;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef float f32;

typedef struct Pair {
    float first_00;
    float second_04;
} Pair;



typedef struct PartyPanelDrawMemberEntry {
    u8 pad_00[0x0B];
    u8 field_0B;
    u8 pad_0C[0x01];
    s8 field_0D;
    s8 field_0E;
    u8 pad_0F[0x09];
    s16 field_18;
    s16 field_1A;
} PartyPanelDrawMemberEntry;

typedef struct PartyPanelDrawMemberChild {
    u8 pad_00[0x05];
    u8 index_05;
    u8 pad_06[0x02];
    GuestPtr entry_08; /* PartyPanelDrawMemberEntry * */
    s8 value_0C;
    u8 pad_0D[0x03];
    s32 value_10;
    s32 value_14;
    s32 value_18;
    s32 value_1C;
} PartyPanelDrawMemberChild;

typedef struct PartyPanelInitMemberRecordState {
    float value_00;
    char pad_04;
    s8 index_05;
    char pad_06[0x02];
    GuestPtr entry_08; /* Entry * */
    u8 field_0C;
    char pad_0D[0x03];
    int field_10;
    int field_14;
    int field_18;
    int field_1C;
} PartyPanelInitMemberRecordState;

typedef struct {
    u8 first;
    u8 second;
    char pad[2];
    float value;
} ModeLabelNodeInitUnk;

_Static_assert(sizeof(PartyPanelDrawMemberChild) == 0x20, "the member panel record is 0x20 retail bytes (field_menu_create_member_nodes)");
_Static_assert(sizeof(PartyPanelInitMemberRecordState) == 0x20, "the member panel record is 0x20 retail bytes (field_menu_create_member_nodes)");

extern s32 strlen(const s8 *text);
extern void *menu_page_headings[];
extern void* field_menu_sprites0;
extern void* field_menu_sprites2;
extern void* field_menu_sprites3;
extern int reset_in_progress;

extern void menu_node_draw_sprite_layers(MenuPayload *payload);
extern void node_panel_record_step(PanelRecord *record);
extern void menu_node_free_record(MenuPayload *payload);
extern void menu_draw_state_allocate_layers(MenuDraw*, int, int, int);
extern void panel_record_update_corners(PanelRecord *record);
extern void *sprite_file_find_group(void *table, u32 index);
extern void *text_queue_at_position(s16 x, s16 y, const void *text);
extern void *text_queue_fitted(s32 x, s32 y, const char *text, s32 letters); /* skies: language */
extern void *text_add_debug_line(s16 x, s16 y, const char *format, ...);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(PartyPanelDrawMemberEntry *entry, u8 index);
extern void text_style_set_colour(s32 value);
extern void text_colour_stack_pop(s32 value);
extern void text_colour_stack_push(void);

void party_panel_setup_typed_state(MenuDraw* state, int type_wide, float value, int layout_index_wide);
void party_panel_node_callback(SkiesTask *node);
void party_panel_draw_member(MenuPayload *payload);
void party_panel_init_member_record(PartyPanelInitMemberRecordState *state, int index_wide, float value);
void mode_label_node_init(ModeLabelNodeInitUnk *inner, int first, int variant, float value);
void mode_label_node_task(SkiesTask *task);
void party_panel_setup_state_by_variant(MenuDraw* state, int variant_wide, float value);
void party_panel_draw_mode_label(u8 *payload);

/* --- 0x8016EC3C: set up a typed menu node's draw state --- */

#define WORDS(p) ((u32 *)HOST(p))

#define PAIRS(p) ((Pair *)HOST(p))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), which menu_draw_state_allocate_layers fills and the kinds read by retail offset, so the layer
 * arrays at +0x20/+0x24, +0x2C/+0x30 and +0x38/+0x3C are guest addresses read through
 * HOST(); the layer words and +0x44 hold the guest addresses of the sprite groups that
 * sprite_file_find_group returns as host pointers (the decomp declared u32, truncating them).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Derives +0x00 from the layout index, installs the input and the defaults, allocates two
 * first-layer entries and one in each other layer (menu_draw_state_allocate_layers(2, 1, 1)), publishes sprite
 * group 7 and the type's group (0x0B..0x10 for types 0..5, else 0x0B) in the first layer,
 * groups 1 and 0 in the third and second layers with their offsets and group 1 at +0x44.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void party_panel_setup_typed_state(MenuDraw* state, int type_wide, float value,
                 int layout_index_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    signed char type = (signed char)type_wide;
    signed char layout_index = (signed char)layout_index_wide;
    void *second_payload;

    state->depth = 150.0f * (float)layout_index + (-7990.0f);
    state->auxiliary_04 = 0.0f;
    state->field_10 = 0.7f;
    state->field_14 = value;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 0;
    state->render_flags = 0;
    menu_draw_state_allocate_layers(state, 2, 1, 1);

    WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 7));
    PAIRS(state->first.offsets)[0].first_00 = 0.0f;
    PAIRS(state->first.offsets)[0].second_04 = 0.0f;

    switch (type) {
    case 0:
        second_payload = sprite_file_find_group(field_menu_sprites2, 0x0B);
        break;
    case 1:
        second_payload = sprite_file_find_group(field_menu_sprites2, 0x0C);
        break;
    case 2:
        second_payload = sprite_file_find_group(field_menu_sprites2, 0x0D);
        break;
    case 3:
        second_payload = sprite_file_find_group(field_menu_sprites2, 0x0E);
        break;
    case 4:
        second_payload = sprite_file_find_group(field_menu_sprites2, 0x0F);
        break;
    case 5:
        second_payload = sprite_file_find_group(field_menu_sprites2, 0x10);
        break;
    default:
        second_payload = sprite_file_find_group(field_menu_sprites2, 0x0B);
        break;
    }

    WORDS(state->first.groups)[1] = GUEST(second_payload);
    PAIRS(state->first.offsets)[1].first_00 = 24.0f;
    PAIRS(state->first.offsets)[1].second_04 = -2.0f;
    *WORDS(state->third.groups) = GUEST(sprite_file_find_group(field_menu_sprites0, 1));
    PAIRS(state->third.offsets)->first_00 = 0.0f;
    PAIRS(state->third.offsets)->second_04 = 0.0f;
    *WORDS(state->second.groups) = GUEST(sprite_file_find_group(field_menu_sprites3, 0));
    PAIRS(state->second.offsets)->first_00 = 85.0f;
    PAIRS(state->second.offsets)->second_04 = 29.0f;
    state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 1));
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8016EE2C: party status panel node callback --- */

/*
 * Departure from the decomp: the node is
 * a host task (SkiesTask, task.h), so its payload is slot 0 at host +0x28, not the raw
 * retail +0x24 the decomp's accessor reads.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * States 0 and 0xFE become 1. In state 1 a set reset_in_progress forces state 0xFF; otherwise
 * it updates the payload's box record (+8) and for payload mode 1 draws the panel
 * (party_panel_draw_member) and the payload (menu_node_draw_sprite_layers). State 0x64 becomes 0xFF; state 0xFF frees
 * the payload (menu_node_free_record) and sets node flag 0x40.
 */

static inline u8 *NodeFlags(SkiesTask *node)
{
    return &node->flags;
}

static inline u8 *NodeState(SkiesTask *node)
{
    return &node->state;
}

static inline MenuPayload *NodePayload(SkiesTask *node)
{
    return MENU_PAYLOAD(node);
}

static inline int PayloadMode(MenuPayload *payload)
{
    return payload->shown;
}

void party_panel_node_callback(SkiesTask *node)
{
    MenuPayload *payload = NodePayload(node);
    PanelRecord *panel = &payload->panel;

    switch (*NodeState(node)) {
    case 0:
    case 0xFE:
        *NodeState(node) = 1;
    case 1:
        if (reset_in_progress != 0) {
            *NodeState(node) = 0xFF;
            break;
        }
        node_panel_record_step(panel);
        panel_record_update_corners(panel);
        if (PayloadMode(NodePayload(node)) == 1) {
            party_panel_draw_member(NodePayload(node));
            menu_node_draw_sprite_layers(NodePayload(node));
        }
        break;
    case 0x64:
        *NodeState(node) = 0xFF;
        break;
    case 0xFF:
        menu_node_free_record(payload);
        *NodeFlags(node) |= 0x40;
        break;
    }
}

/* --- 0x8016EF10: draw a party member panel --- */

/*
 * Departure from the decomp: the node payload
 * keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at +0xBC is a
 * guest address read through HOST(); that record is the 0x20-byte block field_menu_create_member_nodes
 * allocates and party_panel_init_member_record fills (retail layout), whose entry word +0x08 (a row of
 * game_progress, retail data) is a guest address too. The decomp's 8-byte pointers put
 * the record word at host +0xC0, past the block, and moved the record's later fields.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Refreshes the record from the member's 0x5C-byte entry (as party_panel_init_member_record does), then
 * prints the entry's text and the record's five numbers with their labels at the
 * payload's position (+0x2C/+0x30), at text depth lbl_8034AD08 + the payload's +0x74.
 */

__declspec(section ".sdata2") extern const char party_panel_draw_member_text1[];
__declspec(section ".sdata2") extern const char party_panel_draw_member_number_format1[];
__declspec(section ".sdata2") extern const char party_panel_draw_member_text2[];
__declspec(section ".sdata2") extern const char party_panel_draw_member_number_format2[];
__declspec(section ".sdata2") extern const char party_panel_draw_member_text3[];

/* Retail passes the record and its raw index byte (r3/r4 live into this call,
 * `lbz r4 / extsb r3, r4` at 0x8016EF38); text_style_get_depth never reads them.
 * Standing allowance. */

/*
 * Game: one member's box in the field menu: the name, level, HP and MP over their maxima.
 * In: the node's payload (its place at +0x2C and +0x30, the member's numbers behind +0xBC).
 * Out: nothing. Side effects: draws text at the payload's depth.
 * Confirmed: the field menu in us, fr, de and es runs; French's label place read from the
 *   European executable (0x8016FA60).
 */
void party_panel_draw_member(MenuPayload *payload)
{
    PartyPanelDrawMemberChild *child = (PartyPanelDrawMemberChild *)HOST(payload->kind_data);
    PartyPanelDrawMemberEntry *entry;
    u8 index;
    s16 x;
    s16 y;
    f32 saved;

    index = child->index_05;
    entry = (PartyPanelDrawMemberEntry *)(((u8 *)&game_progress) + (s8)index * 0x5C);
    child->entry_08 = GUEST(entry);
    child->value_0C = entry->field_0B;
    child->value_10 = entry->field_18;
    child->value_14 = entry->field_1A;
    child->value_18 = entry->field_0D;
    child->value_1C = entry->field_0E;

    x = (s16)payload->panel.top_right_x;
    y = (s16)payload->panel.top_right_y;
    saved = text_style_get_depth(entry, index);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    text_style_set_depth(10.0f + payload->draw.depth);

    text_queue_at_position((s16)(x + 0x56), (s16)(y + 6), HOST(child->entry_08));
    if (skies_language_script_value() == SKIES_SCRIPT_FRENCH) {
        /* skies: language: the European executable (0x8016FA60) makes room for French's
         * three-letter "Niv" (decision 0049). */
        text_queue_at_position((s16)(x + 0xD4), (s16)(y + 5), party_panel_draw_member_text1);
    } else {
        text_queue_at_position((s16)(x + 0xE0), (s16)(y + 6), party_panel_draw_member_text1);
    }
    text_add_debug_line((s16)(x + 0xF8), (s16)(y + 6), party_panel_draw_member_number_format1, child->value_0C);
    text_queue_at_position((s16)(x + 0x56), (s16)(y + 0x1E), party_panel_draw_member_text2);
    text_add_debug_line((s16)(x + 0x6E), (s16)(y + 0x1E), party_panel_draw_member_number_format2, child->value_10);
    text_add_debug_line((s16)(x + 0xAC), (s16)(y + 0x1E), party_panel_draw_member_number_format2, child->value_14);
    text_queue_at_position((s16)(x + 0xE0), (s16)(y + 0x1E),
                           skies_language_string(party_panel_draw_member_text3)); /* skies: language */
    text_add_debug_line((s16)(x + 0xF8), (s16)(y + 0x1E), party_panel_draw_member_number_format1, child->value_18);
    text_add_debug_line((s16)(x + 0x11C), (s16)(y + 0x1E), party_panel_draw_member_number_format1, child->value_1C);

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x8016F0D4: initialise a party member panel record --- */

/*
 * Departure from the decomp: the
 * record is the 0x20-byte block field_menu_create_member_nodes allocates at the payload's +0xBC (Decision
 * 0012), which keeps its retail layout, so the entry word +0x08 (a 0x5C-byte row of
 * game_progress, retail data) is a guest address. The decomp's 8-byte pointer moved every
 * later field by 4 bytes and ran past the block; src/game/menus/fn_8016EF10.c reads the record
 * at retail layout.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Stores the float and the signed index, selects the member's 0x5C-byte entry, stores
 * its address, then copies the entry's byte +0x0B, halfwords +0x18/+0x1A and signed bytes
 * +0x0D/+0x0E into the 32-bit fields +0x0C .. +0x1C.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void party_panel_init_member_record(PartyPanelInitMemberRecordState *state, int index_wide, float value) {
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    CharacterRecord *entry;

    state->value_00 = value;
    state->index_05 = index;
    entry = &((CharacterRecord *)&game_progress)[index];
    state->entry_08 = GUEST(entry);
    state->field_0C = entry->level;
    state->field_10 = entry->hp;
    state->field_14 = entry->max_hp;
    state->field_18 = entry->mp;
    state->field_1C = entry->max_mp;
}

/* --- 0x8016F128: initialise a mode label node's record --- */

/*
 * Initialises the 8-byte inner record of an mode_label_node_task node: two bytes
 * (the second is the node variant) and a float.
 */
/*
 * mode_label_node_init: initialise a mode label node's record.
 *
 * Game: gives a mode label node its two bytes (the second is the node variant) and its float.
 * In: inner (the 8-byte record), first, variant, value.
 * Out: none.
 * Side effects: writes the field(s).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void mode_label_node_init(ModeLabelNodeInitUnk *inner, int first, int variant, float value) {
    inner->first = first;
    inner->second = variant;
    inner->value = value;
}

/* --- 0x8016F138: run a mode label node --- */

/*
 * mode_label_node_task: run a mode label node.
 *
 * Game: a field menu panel with a mode label.
 * In: self (a field menu node task: state at +0x19, record at +0x24 with its panel record at +8).
 * Out: none.
 * Side effects: steps the panel record and its corners; in mode 1 queues the sprite layers and
 *   calls party_panel_draw_mode_label. State 0x64 or the menu-wide close flag reset_in_progress moves
 *   to 0xFF, which frees the record and sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void mode_label_node_task(SkiesTask *task) {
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
            party_panel_draw_mode_label(MENU_PAYLOAD(self));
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

/* --- 0x8016F21C: set up a menu node's draw state by variant --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the draw state at payload +0x74 keeps its retail 0x48-byte layout (menu_payload.h,
 * MenuDraw), which menu_draw_state_allocate_layers fills and the kinds read by retail offset, so the layer
 * arrays at +0x20/+0x24, +0x2C/+0x30 and +0x38/+0x3C are guest addresses read through
 * HOST(); the layer words and +0x44 hold the guest addresses of the sprite groups that
 * sprite_file_find_group returns as host pointers (the decomp declared u32, truncating them).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Derives +0x00 from the variant, installs the input and the defaults, allocates two
 * first-layer entries and one in each other layer (menu_draw_state_allocate_layers(2, 1, 1)), publishes the
 * variant's two sprite groups in the first layer (variants 10..19 grouped for the first,
 * a full switch with 0x15 as the default for the second), groups 1 and 1 in the third and
 * second layers with their offsets and group 1 at +0x44.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void party_panel_setup_state_by_variant(MenuDraw* state, int variant_wide, float value)
{
    s8 variant = (s8)variant_wide; /* skies: narrowed on entry, as on PowerPC */
    void *second_payload;

    state->depth = 150.0f * (float)variant + (-7090.0f);
    state->auxiliary_04 = 0.0f;
    state->field_10 = 0.7f;
    state->field_14 = value;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 0;
    state->render_flags = 0;
    menu_draw_state_allocate_layers(state, 2, 1, 1);

    if (variant == 10 || variant == 11) {
        WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 9));
    } else if (variant == 12 || variant == 13) {
        WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 0x65));
    } else if (variant == 14 || variant == 15) {
        WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 0x65));
    } else if (variant == 16 || variant == 17) {
        WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 0x65));
    } else if (variant == 18 || variant == 19) {
        WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 9));
    } else {
        WORDS(state->first.groups)[0] = GUEST(sprite_file_find_group(field_menu_sprites2, 6));
    }
    PAIRS(state->first.offsets)[0].first_00 = 0.0f;
    PAIRS(state->first.offsets)[0].second_04 = 0.0f;

    switch (variant) {
    case 0: second_payload = sprite_file_find_group(field_menu_sprites2, 0x15); break;
    case 1: second_payload = sprite_file_find_group(field_menu_sprites2, 0x18); break;
    case 2: second_payload = sprite_file_find_group(field_menu_sprites2, 0x17); break;
    case 3: second_payload = sprite_file_find_group(field_menu_sprites2, 0x14); break;
    case 4: second_payload = sprite_file_find_group(field_menu_sprites2, 0x14); break;
    case 5: second_payload = sprite_file_find_group(field_menu_sprites2, 0x1D); break;
    case 10: second_payload = sprite_file_find_group(field_menu_sprites2, 0x11); break;
    case 11: second_payload = sprite_file_find_group(field_menu_sprites2, 0x12); break;
    case 6: second_payload = sprite_file_find_group(field_menu_sprites2, 0x16); break;
    case 7: second_payload = sprite_file_find_group(field_menu_sprites2, 0x1A); break;
    case 8: second_payload = sprite_file_find_group(field_menu_sprites2, 0x19); break;
    case 9: second_payload = sprite_file_find_group(field_menu_sprites2, 0x13); break;
    case 12: second_payload = sprite_file_find_group(field_menu_sprites2, 0x1B); break;
    case 13: second_payload = sprite_file_find_group(field_menu_sprites2, 0x1C); break;
    case 14: second_payload = sprite_file_find_group(field_menu_sprites2, 0x6E); break;
    case 15: second_payload = sprite_file_find_group(field_menu_sprites2, 0x6F); break;
    case 16: second_payload = sprite_file_find_group(field_menu_sprites2, 0x66); break;
    case 17: second_payload = sprite_file_find_group(field_menu_sprites2, 0x67); break;
    case 18:
    case 19:
        second_payload = sprite_file_find_group(field_menu_sprites2, 0x48);
        break;
    default:
        second_payload = sprite_file_find_group(field_menu_sprites2, 0x15);
        break;
    }

    WORDS(state->first.groups)[1] = GUEST(second_payload);
    PAIRS(state->first.offsets)[1].first_00 = 24.0f;
    PAIRS(state->first.offsets)[1].second_04 = -2.0f;
    *WORDS(state->third.groups) = GUEST(sprite_file_find_group(field_menu_sprites0, 1));
    PAIRS(state->third.offsets)->first_00 = 0.0f;
    PAIRS(state->third.offsets)->second_04 = 0.0f;
    *WORDS(state->second.groups) = GUEST(sprite_file_find_group(field_menu_sprites3, 1));
    PAIRS(state->second.offsets)->first_00 = 100.0f;
    PAIRS(state->second.offsets)->second_04 = 13.0f;
    state->group = GUEST(sprite_file_find_group(field_menu_sprites2, 1));
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8016F594: draw a mode_label_node_task node's mode label --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the menu
 * payload keeps its retail 0xC0-byte layout (menu_payload.h), so the kind's record at
 * +0xBC (mode_label_node_task's 8-byte record) is a guest address, read through HOST(); the
 * decomp's 8-byte pointer load there read past the block's retail +0xBC word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Draws the label menu_page_headings[record mode] (the record's s8 at +1) at the payload
 * origin + (0x5A, 0x11) for modes 0x0E/0x0F, + (0x6C, 0x11) for mode 0x12, else
 * + (0x74, 0x11), with colour 0xFF201008 and the text depth lbl_8034AD88 + payload +0x74,
 * restoring the depth after.
 */

/*
 * Game: the field menu's heading for the page that is open ("Change Equipment", "Learn S.Move").
 * In: the node's payload, whose record's s8 at +1 is the page (an index of menu_page_headings).
 * Out: nothing. Side effects: draws the text, then restores the text depth.
 * Confirmed: the menu pages in us, fr, de and es runs; the places by language read from the
 *   European executable (0x801701CC).
 */
void party_panel_draw_mode_label(u8 *payload)
{
    s16 x = (s16)*(f32 *)(payload + 0x2C);
    s16 y = (s16)*(f32 *)(payload + 0x30);
    u8 *sub = HOST(*(GuestPtr *)(payload + 0xBC));
    f32 saved = ((f32 (*)(void))text_style_get_depth)();
    s8 mode;
    void *text;
    s32 x_offset;
    s32 y_offset;
    s32 room;

    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    text_style_set_depth(10.0f + *(f32 *)(payload + 0x74));

    mode = *(s8 *)(sub + 1);
    text = menu_page_headings[(s32)mode];
    if (mode == 0x0E || mode == 0x0F) {
        x_offset = 0x5A;
        y_offset = 0x11;
    } else if (mode == 0x12) {
        x_offset = 0x6C;
        y_offset = 0x11;
    } else {
        x_offset = 0x74;
        y_offset = 0x11;
    }

    /* skies: language: the European executable (0x801701CC) centres its longer labels: in
     * French the crew change and the two page entries, and "Learn S.Move" in English only
     * (decision 0049). */
    if (skies_language_script_value() == SKIES_SCRIPT_FRENCH) {
        if (mode == 7 || mode == 0x0A || mode == 0x0B) {
            x_offset = 0x6C;
        }
    }
    if (mode == 0x12 && skies_language_script_value() != SKIES_SCRIPT_ENGLISH) {
        x_offset = 0x74;
    }

    room = 0x7F;
    if (skies_language_fan_text()) {
        /* skies: language (decision 0058): a longer heading ("Lista Procurados") is centred where
         * the disc's own are, in narrower letters past the 12 its frame holds. The equipment
         * pages' frame holds 16. */
        const s32 letters = strlen((const s8 *)skies_language_string(text));
        s32 centred;
        room = x_offset == 0x5A ? 16 : 12;
        centred = 0xB6 - 6 * (letters < room ? letters : room);
        if (room == 12 && centred < x_offset) {
            x_offset = centred;
        }
    }
    text_queue_fitted((s16)(x + x_offset), (s16)(y + y_offset), text, room);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}
#pragma STDC FP_CONTRACT OFF
