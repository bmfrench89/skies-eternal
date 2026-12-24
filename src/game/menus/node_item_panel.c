/*
 * node_item_panel: the list and item panel nodes.
 */

#include "task.h"
#include "guest.h"
#include "menu_payload.h"
#include "menu_page.h"
#include "character_record.h"
#include "game_progress.h"

extern const char *skies_language_string(const char *us);

typedef unsigned char u8;

typedef signed int s32;
typedef unsigned int u32;
typedef signed short s16;
typedef float f32;
typedef signed char s8;

typedef struct ItemPanelSetupOneGroupStatePair {
    float first_00;
    float second_04;
} ItemPanelSetupOneGroupStatePair;

typedef struct SkillTableCopyPairsPair {
    s32 first;
    s32 second;
} SkillTableCopyPairsPair;

typedef struct SkillTableCopyPairsState {
    SkillTableCopyPairsPair entries[11];
    u32 mask_first;
    u32 mask_second;
} SkillTableCopyPairsState;

typedef struct Child {
    s32 pad_00;
    void *text_04;
} Child;

typedef unsigned int u32; typedef struct Pair { float a,b; } Pair;

typedef struct OutputRecord {
    unsigned char active;
    signed char index;
    unsigned char value;
    unsigned char pad;
    float amount;
    GuestPtr descriptor; /* unsigned char (*)[0x2C] */
} OutputRecord;

typedef struct ItemPanelRunNodeChild {
    char state0;
    signed char state1;
} ItemPanelRunNodeChild;

typedef struct Sprite {
    u8 pad_00[0x14];
    s32 frame_14;
} Sprite;

typedef struct Resource {
    u8 pad_00[4];
    GuestPtr sprite_04;
    u8 pad_08[0x0C];
    f32 x_14;
    f32 y_18;
} Resource;

typedef struct Entry {
    s8 kind_00;
    u8 pad_01[3];
    s32 owner_04;
    GuestPtr name_08;
    u32 members_0C;
    s32 text_10[7];
} Entry;

typedef struct DisplayState {
    s8 subtype_00;
    s8 mode_01;
    u8 pad_02[6];
    GuestPtr entry_08;
} DisplayState;

typedef enum ItemPanelDrawBool {
    ITEM_PANEL_DRAW_FALSE,
    ITEM_PANEL_DRAW_TRUE
} ItemPanelDrawBool;

_Static_assert(sizeof(OutputRecord) == 0x0C, "the output record is 0x0C retail bytes");
_Static_assert(sizeof(Resource) == 0x1C, "a sprite group is 0x1C bytes (sprite.h)");
_Static_assert(sizeof(Entry) == 0x2C, "a descriptor row of item_stat_rows is 0x2C bytes");
_Static_assert(sizeof(DisplayState) == 0x0C, "the kind's record is 0x0C bytes (menu_output_record_init)");

extern char item_panel_header_right_text[];
extern char crew_role_names[];
extern char menu_empty_name[];
extern unsigned char item_stat_rows[][0x2C];
extern u8 menu_page_records[];
extern char lbl_803467B0[8];
extern void *field_menu_sprites0;
extern void *field_menu_sprites2;
extern void* field_menu_sprites3;
extern u8 *field_menu_root;
extern s32 reset_in_progress;
extern char item_panel_header_left_text[];

extern void field_menu_node_queue(const void *payload);
extern void command_row_draw_member_icons(MenuPayload *state);
extern const char *crew_member_record(int index);
extern s32 field_menu_table_cell_is_set(s32 entries[][2], s32 row, s32 column);
extern void field_menu_tint_icon_by_member(s8 member, Resource *resource);
extern void field_menu_fill_stat_row(s8 slot, s32 value, s8 state);
extern void panel_record_set_position(PanelRecord *record, float x, float y);
extern void panel_record_set_target(PanelRecord *record, float x, float y);
extern void menu_node_draw_sprite_layers(void *payload);
extern void node_panel_record_step(PanelRecord *payload);
extern void menu_node_free_record(void *payload);
extern void menu_draw_state_allocate_layers(MenuDraw* state, int first, int second, int third);
extern void menu_draw_eight_digit_number(s32 value, u32 color, s8 style, f32 x, f32 y, f32 depth);
extern void panel_record_update_corners(PanelRecord *payload);
extern void sprite_group_draw_quads_state2_default(Resource *resource, u32 state_flags, u32 mode, s32 flag, f32 depth, f32 scale, f32 scale_x, f32 scale_y);
extern void sprite_group_emit_menu_fourth(Resource *resource, u32 arg0, u32 amount, f32 depth, f32 scale, f32 scale_x, f32 scale_y);
extern void* sprite_file_find_group(void* owner, u32 index);
extern void *text_queue_at_position(s16 x, s16 y, const char *text);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);

void item_panel_run_type_66_node(SkiesTask *task);
void item_panel_setup_one_group_state(MenuDraw* state);
void skill_table_copy_pairs(SkillTableCopyPairsState *state, SkillTableCopyPairsPair *source);
void item_panel_run_list_node(SkiesTask *task);
void item_panel_draw_crew_roles(int x_wide, int y_wide, s32 entries[][2]);
void item_panel_setup_grouped_state(MenuDraw* s);
void menu_output_record_init(OutputRecord* output, int value_wide, int index_wide, int active_wide, float amount);
void item_panel_run_node(SkiesTask *task);
void item_panel_draw(MenuPayload *payload);

/* --- 0x801867B8: run a type-0x66 menu node --- */

/*
 * Departure from the decomp: the menu root
 * field_menu_root is a host task (task.h) whose slot 0, a holder block of one host
 * pointer, is at host +0x28, not raw +0x24. The node view already puts the payload at
 * host +0x28, and the payload view has scalars only.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * For payload type 0x66 reads menu_page_records + 0x61C and sets both endpoint pairs of the
 * record (+8) to (lbl_8034B288, index * 0x18 + 0x7C). States 0 and 0xFE become 1; state 1
 * advances and recalculates the record, then for mode 1 copies the held record's
 * +0x74 into payload +0x8C and draws the payload through field_menu_node_queue. State 0x64 becomes
 * 0xFF; 0xFF frees the payload (menu_node_free_record) and sets node flag 0x40.
 */

void item_panel_run_type_66_node(SkiesTask *task) {
    PanelRecord *record = &MENU_PAYLOAD(task)->panel;
    s32 index;
    float value;

    switch (MENU_PAYLOAD(task)->id) {
    case 0x66:
        index = *(s32 *)(menu_page_records + 0x61C);
    }

    value = (float)(index * 0x18 + 0x7C);
    panel_record_set_target(record, 0.0f, value);
    panel_record_set_position(record, 0.0f, value);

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

/* --- 0x80186908: set up a node's draw state with one sprite group in its second layer --- */

/*
 * Departure from the decomp: the draw state (payload +0x74) keeps its retail layout
 * (MenuDraw, menu_payload.h), so the second layer's word and pair arrays (+0x38/+0x3C)
 * are guest addresses, read through HOST(), and the word holds the guest address of the
 * sprite group that sprite_file_find_group returns as a host pointer (the decomp declared it u32,
 * truncating it, and its 8-byte pointers put +0x44 at host +0x4C).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Sets the leading floats and the draw mode/flags (1, 0), looks up group 0x4C of
 * field_menu_sprites3, allocates the layers (menu_draw_state_allocate_layers(state, 0, 1, 0)), stores the group as
 * the second layer's word 0 with the pair (lbl_8034B2A0, lbl_8034B2A4) and clears +0x44.
 */

void item_panel_setup_one_group_state(MenuDraw* state) {
    u32 value;

    state->depth = -3940.0f;
    state->auxiliary_04 = 0.0f;
    state->field_10 = 1.0f;
    state->field_14 = 1.0f;
    state->alpha = 1.0f;
    state->alpha_offset = 0.0f;
    state->mode = 1;
    state->render_flags = 0;

    value = GUEST(sprite_file_find_group(field_menu_sprites3, 0x4C));
    menu_draw_state_allocate_layers(state, 0, 1, 0);
    *(u32*)HOST(state->second.groups) = value;
    ((ItemPanelSetupOneGroupStatePair*)HOST(state->second.offsets))->first_00 = 36.0f;
    ((ItemPanelSetupOneGroupStatePair*)HOST(state->second.offsets))->second_04 = 31.0f;
    state->group = 0;
}

/* --- 0x801869B8: copy a skill table and mark its filled entries --- */

/*
 * skill_table_copy_pairs: copy a skill table and mark its filled entries.
 *
 * Game: copies eleven pairs of words into a screen's table and builds two masks: a bit for each
 *   entry whose first word is not -1, and a bit where the second is not -1 either.
 * In: state (the table and its two masks), source (eleven pairs).
 * Out: none.
 * Side effects: writes the table and the masks.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void skill_table_copy_pairs(SkillTableCopyPairsState *state, SkillTableCopyPairsPair *source) {
    s32 i;
    u32 bit;

    state->mask_first = 0;
    state->mask_second = 0;
    for (i = 0; i < 11; i++) {
        bit = 1u << i;
        state->entries[i].first = source[i].first;
        if (source[i].first != -1) {
            state->mask_first |= bit;
            if (source[i].second != -1) {
                state->mask_second |= bit;
            }
        }
        state->entries[i].second = source[i].second;
        if (source[i].first != -1) {
            state->mask_first |= bit;
            if (source[i].second != -1) {
                state->mask_second |= bit;
            }
        }
    }
}

/* --- 0x80186A60: run a list node and draw its header --- */

/*
 * Departure from the decomp: the
 * menu payload keeps its retail layout (MenuPayload, menu_payload.h), so the kind's
 * record at +0xBC is a guest address, read through HOST() (the decomp's 8-byte pointer
 * put it at host +0xC0, past the 0xC0-byte block). The node view already puts the
 * payload at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * A nonzero reset_in_progress forces state 0xFF. States 0 and 0xFE become 1; state 1 advances
 * and recalculates the record (+8), then for mode 1 draws the payload (menu_node_draw_sprite_layers) and
 * the header: the two titles at (x + 152, y + 4) and (x + 320, y + 4) in colour
 * 0xFF201008 at depth lbl_8034B2A8, and the entries of the kind's record
 * (item_panel_draw_crew_roles). State 0x64 becomes 0xFF; 0xFF frees the payload (menu_node_free_record) and sets
 * node flag 0x40.
 */

static inline void draw_header(MenuPayload *payload)
{
    s32 left;
    s32 top;
    s16 x;
    s16 y;
    Child *child;
    f32 saved;

    child = (Child *)HOST(payload->kind_data);
    x = (s16)payload->panel.top_right_x;
    y = (s16)payload->panel.top_right_y;
    saved = text_style_get_depth();
    text_style_set_depth(-3930.0f);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    left = x;
    text_queue_at_position((s16)(left + 152), (s16)(top = y + 4), skies_language_string(item_panel_header_left_text)); /* skies: language */
    text_queue_at_position((s16)(left + 320), (s16)top, skies_language_string(item_panel_header_right_text)); /* skies: language */
    ((void (*)(s16, s16, void *))item_panel_draw_crew_roles)(x, y, child);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

void item_panel_run_list_node(SkiesTask *task) {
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
            draw_header(MENU_PAYLOAD(self));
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

/* --- 0x80186BE4: draws the crew role table --- */

/*
 * Draws the crew role table: 11 rows (role names at crew_role_names, 9-byte
 * strings) with two crew-name columns each. An entry of -1 is empty and
 * draws the placeholder lbl_803467B0 instead.
 */
void item_panel_draw_crew_roles(int x_wide, int y_wide, s32 entries[][2]) { s16 x = (s16)x_wide; s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
  s32 row_y = y + 30;
  s32(*row_entries)[2] = entries;
  s32 label_x = x + 36;
  s32 first_x = x + 158;
  s32 second_x = x + 326;
  s32 row, column;
  for (row = 0; row < 11; row++, row_y += 24, row_entries++) {
    if (field_menu_table_cell_is_set(entries, row, 0)) {
      text_colour_stack_push();
      /* Filled row: role name in colour 0xFF201008. */
      text_style_set_colour(0xFF201008);
      text_queue_at_position(label_x, row_y, skies_language_string(crew_role_names + row * 9)); /* skies: language */
    } else {
      text_colour_stack_push();
      /* Empty row: placeholder in colour 0x40201008 (only the top byte differs). */
      text_style_set_colour(0x40201008);
      text_queue_at_position(label_x, row_y, lbl_803467B0);
    }
    for (column = 0; column < 2; column++) {
      s16 draw_x, draw_y;
      if (column == 0) {
        draw_x = first_x;
        draw_y = row_y;
      } else {
        draw_x = second_x;
        draw_y = row_y;
      }
      if (field_menu_table_cell_is_set(entries, row, column)) {
        /* Crew name from the 0x24-byte crew table crew_records. */
        text_queue_at_position(draw_x, draw_y, crew_member_record((s8)(*row_entries)[column]));
      } else {
        text_queue_at_position(draw_x, draw_y, lbl_803467B0);
      }
    }
    text_colour_stack_pop(1);
  }
}

/* --- 0x80186D2C: set up a node's draw state with a sprite group in each layer and a draw group --- */

#define WORDS(p) ((u32*)HOST(p))

#define PAIRS(p) ((Pair*)HOST(p))

/*
 * Departure from the decomp: the draw state (payload +0x74) keeps its retail
 * layout (MenuDraw, menu_payload.h), so the layers' word and pair arrays (+0x20/+0x24,
 * +0x2C/+0x30, +0x38/+0x3C) are guest addresses, read through HOST(), and the words and
 * +0x44 hold the guest addresses of the sprite groups that sprite_file_find_group returns as host
 * pointers (the decomp declared it u32, truncating them, and its 8-byte pointers put
 * +0x44 at host +0x64).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Sets the leading floats and the draw mode/flags (0, 0), allocates the three layers
 * (menu_draw_state_allocate_layers(s, 1, 1, 1)) and stores group 0x3F of field_menu_sprites3 in the layer at +0x38
 * (pair lbl_8034B2A0, lbl_8034B2B8), group 0x55 of field_menu_sprites2 at +0x20 and group 8 of
 * field_menu_sprites0 at +0x2C (pairs zero), and group 0x52 of field_menu_sprites2 as +0x44.
 */

void item_panel_setup_grouped_state(MenuDraw* s) {
 s->depth=-4090.0f; s->auxiliary_04=0.0f; s->field_10=1.0f; s->field_14=0.0f; s->alpha=1.0f; s->alpha_offset=0.0f; s->mode=0; s->render_flags=0; menu_draw_state_allocate_layers(s,1,1,1);
 *WORDS(s->second.groups)=GUEST(sprite_file_find_group(field_menu_sprites3,0x3F)); PAIRS(s->second.offsets)->a=36.0f; PAIRS(s->second.offsets)->b=28.0f;
 *WORDS(s->first.groups)=GUEST(sprite_file_find_group(field_menu_sprites2,0x55)); PAIRS(s->first.offsets)->a=0.0f; PAIRS(s->first.offsets)->b=0.0f;
 *WORDS(s->third.groups)=GUEST(sprite_file_find_group(field_menu_sprites0,8)); PAIRS(s->third.offsets)->a=0.0f; PAIRS(s->third.offsets)->b=0.0f;
 s->group=GUEST(sprite_file_find_group(field_menu_sprites2,0x52));
}

/* --- 0x80186E20: initialise a menu output record --- */

/*
 * Departure from the decomp: the record is
 * the 0x0C-byte block that field_menu_create_nodes_95_96, field_menu_create_nodes_5d_5e and field_menu_create_nodes_5a_5c allocate at the
 * payload's +0xBC (Decision 0012), which keeps its retail layout, so the descriptor word
 * +0x08 (a row of item_stat_rows, retail .bss) is a guest address. The decomp's 8-byte
 * pointer ran 4 bytes past the block; src/game/menus/fn_80186F58.c and fn_8018796C.c read the
 * word through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Initialises a 0xC-byte menu output record: three bytes, a float and
 * the descriptor row &item_stat_rows[index] (0x2C-byte rows).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void menu_output_record_init(OutputRecord* output, int value_wide, int index_wide,
                 int active_wide, float amount) {
    /* skies: narrowed on entry, as on PowerPC */
    unsigned char value = (unsigned char)value_wide;
    signed char index = (signed char)index_wide;
    unsigned char active = (unsigned char)active_wide;
    output->active = active;
    output->index = index;
    output->value = value;
    output->amount = amount;
    output->descriptor = GUEST(item_stat_rows[index]);
}

/* --- 0x80186E4C: run an item panel node --- */

/*
 * Departure from the decomp: the menu payload
 * keeps its retail layout (MenuPayload, menu_payload.h), so the kind's record at +0xBC
 * (the 0x0C-byte record field_menu_create_nodes_5a_5c allocates) is a guest address, read through HOST()
 * (the decomp's 8-byte pointer, aligned, put it at host +0xC0, past the 0xC0-byte
 * block). The node view already puts the payload at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * A nonzero reset_in_progress forces state 0xFF. States 0 and 0xFE become 1; state 1 advances
 * and recalculates the record (+8), then for mode 1 draws the payload (menu_node_draw_sprite_layers) and
 * its panel: command_row_draw_member_icons when the kind's record byte +0x01 is 4, else item_panel_draw. State
 * 0x64 becomes 0xFF; 0xFF frees the payload (menu_node_free_record) and sets node flag 0x40.
 */

void item_panel_run_node(SkiesTask *task) {
    SkiesTask *self = task;
    PanelRecord *panel = &MENU_PAYLOAD(self)->panel;
    ItemPanelRunNodeChild *child =
        (ItemPanelRunNodeChild *)HOST(MENU_PAYLOAD(self)->kind_data);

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
            switch (child->state1) {
            case 4:
                command_row_draw_member_icons(MENU_PAYLOAD(self));
                break;
            default:
                item_panel_draw(MENU_PAYLOAD(self));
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

/* --- 0x80186F58: draw an item panel: owner icon, name and seven stat values --- */

#define SPRITE(resource) ((Sprite *)HOST((resource)->sprite_04))

#define ENTRY(state) ((Entry *)HOST((state)->entry_08))

/*
 * Departure from the decomp: the layouts it reads keep retail's:
 * - the menu payload (MenuPayload, menu_payload.h): the draw mode +0x7C and render-state
 *   flags +0x80 are 32-bit scalars handed to sprite_group_draw_quads_state2_default/sprite_group_emit_menu_fourth (the decomp's
 *   `void *` moved +0xBC to host +0xC8), and the kind's record at +0xBC is a guest
 *   address, read through HOST();
 * - the kind's record (0x0C bytes, menu_output_record_init): its descriptor word +0x08 is the guest
 *   address of a row of item_stat_rows;
 * - a descriptor row (0x2C bytes, filled by field_menu_fill_stat_row): the name word +0x08 is a guest
 *   address (item_data_row's item record, whose name leads it) and the seven words from
 *   +0x10 are s32 stat values, which menu_draw_eight_digit_number draws as numbers (the decomp declared
 *   them `char *` and menu_draw_eight_digit_number with a text parameter; its definition takes
 *   (s32 value, u32 color, s8 style, f32 x, f32 y, f32 depth));
 * - the icons are sprite groups (sprite.h): the entries word +0x04 is a guest address
 *   and the origin is +0x14/+0x18.
 * Port rule: preserve retail ABI and data assumptions
 * and the item_panel_draw entry of "Retail bugs the port must handle"; Decision 0008 and
 * Decision 0012.
 *
 * Picks the icon by the record's mode (+0x01): 0 the first owner in the row's member mask
 * (+0x0C) as sprite group 0x2B + member, tinted through field_menu_tint_icon_by_member; 1 and 2 groups 0x31
 * and 0x33; 3 by the row's kind (1 like mode 0, tinted only when the member's id is the
 * row's owner +0x04, else its tint reset; 2/3 like modes 1/2); 5 member 2's group 0x2D after
 * refreshing row 5 (field_menu_fill_stat_row). The icon is drawn at (x + 0x18, y + 6) and its tint
 * reset; then the name (or menu_empty_name for owner -1) at (x + 0x32, y + 6), and the seven
 * stat frames (groups 0x10 .. 0x16 of field_menu_sprites3) with their values, at depth
 * +0x74 + 10. For other modes, and mode 3 with a kind outside 1..3, retail draws an
 * icon pointer it never assigned; the host draws no icon (the porting rules entry).
 */

/* Party member record in the save block; id_10 is compared with an entry's owner. */

void item_panel_draw(MenuPayload *payload)
{
    DisplayState *state = (DisplayState *)HOST(payload->kind_data);
    Resource *icon = 0;
    Resource *frame;
    s16 member;
    ItemPanelDrawBool found;
    CharacterRecord *record;
    s16 x = payload->panel.top_right_x;
    s16 y = payload->panel.top_right_y;
    f32 saved = text_style_get_depth();

    text_style_set_depth(10.0f + payload->draw.depth);
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    switch (state->mode_01) {
    case 0:
        for (member = 0; member < 6; member++) {
            found = (ENTRY(state)->members_0C & (1 << member)) != 0;
            if ((s32)found == ITEM_PANEL_DRAW_TRUE) {
                break;
            }
        }
        switch (member) {
        case 0: icon = sprite_file_find_group(field_menu_sprites2, 0x2B); break;
        case 1: icon = sprite_file_find_group(field_menu_sprites2, 0x2C); break;
        case 2: icon = sprite_file_find_group(field_menu_sprites2, 0x2D); break;
        case 3: icon = sprite_file_find_group(field_menu_sprites2, 0x2E); break;
        case 4: icon = sprite_file_find_group(field_menu_sprites2, 0x2F); break;
        case 5: icon = sprite_file_find_group(field_menu_sprites2, 0x30); break;
        default: icon = sprite_file_find_group(field_menu_sprites2, 0x2B); break;
        }
        field_menu_tint_icon_by_member(member, icon);
        break;
    case 1:
        icon = sprite_file_find_group(field_menu_sprites2, 0x31);
        break;
    case 2:
        icon = sprite_file_find_group(field_menu_sprites2, 0x33);
        break;
    case 3:
        switch (ENTRY(state)->kind_00) {
        case 1:
            for (member = 0; member < 6; member++) {
                found = (ENTRY(state)->members_0C & (1 << member)) != 0;
                if ((s32)found == ITEM_PANEL_DRAW_TRUE) {
                    break;
                }
            }
            switch (member) {
            case 0: icon = sprite_file_find_group(field_menu_sprites2, 0x2B); break;
            case 1: icon = sprite_file_find_group(field_menu_sprites2, 0x2C); break;
            case 2: icon = sprite_file_find_group(field_menu_sprites2, 0x2D); break;
            case 3: icon = sprite_file_find_group(field_menu_sprites2, 0x2E); break;
            case 4: icon = sprite_file_find_group(field_menu_sprites2, 0x2F); break;
            case 5: icon = sprite_file_find_group(field_menu_sprites2, 0x30); break;
            default: icon = sprite_file_find_group(field_menu_sprites2, 0x2B); break;
            }
            record = &((CharacterRecord *)&game_progress)[member];
            if (record->weapon == ENTRY(state)->owner_04) {
                field_menu_tint_icon_by_member(member, icon);
            } else {
                SPRITE(icon)->frame_14 = -1;
            }
            break;
        case 2:
            icon = sprite_file_find_group(field_menu_sprites2, 0x31);
            break;
        case 3:
            icon = sprite_file_find_group(field_menu_sprites2, 0x33);
            break;
        }
        break;
    case 5:
        field_menu_fill_stat_row(5, ((CharacterRecord *)&game_progress)[2].weapon, 1);
        icon = sprite_file_find_group(field_menu_sprites2, 0x2D);
        if (((CharacterRecord *)&game_progress)[2].weapon == ENTRY(state)->owner_04) {
            field_menu_tint_icon_by_member(2, icon);
        } else {
            SPRITE(icon)->frame_14 = -1;
        }
        break;
    }

    if (icon != 0) {
        icon->x_14 = x + 0x18;
        icon->y_18 = y + 6;
        sprite_group_draw_quads_state2_default(icon, payload->draw.render_flags, payload->draw.mode, 1, 10.0f + payload->draw.depth,
                    payload->draw.auxiliary_04, 1.0f, 1.0f);
        SPRITE(icon)->frame_14 = -1;
    }

    if (ENTRY(state)->owner_04 == -1) {
        text_queue_at_position(x + 0x32, y + 6, menu_empty_name);
    } else {
        text_queue_at_position(x + 0x32, y + 6, (char *)HOST(ENTRY(state)->name_08));
    }

    frame = sprite_file_find_group(field_menu_sprites3, 0x10);
    frame->x_14 = x + 4;
    frame->y_18 = y + 0x1E;
    sprite_group_emit_menu_fourth(frame, payload->draw.render_flags, payload->draw.mode, 10.0f + payload->draw.depth, payload->draw.auxiliary_04,
                1.0f, 1.0f);
    menu_draw_eight_digit_number(ENTRY(state)->text_10[0], 0xFF201008, 0, x + 0x33, y + 0x22,
                10.0f + payload->draw.depth);

    frame = sprite_file_find_group(field_menu_sprites3, 0x11);
    frame->x_14 = x + 0x4C;
    frame->y_18 = y + 0x1E;
    sprite_group_emit_menu_fourth(frame, payload->draw.render_flags, payload->draw.mode, 10.0f + payload->draw.depth, payload->draw.auxiliary_04,
                1.0f, 1.0f);
    menu_draw_eight_digit_number(ENTRY(state)->text_10[1], 0xFF201008, 0, x + 0x7B, y + 0x22,
                10.0f + payload->draw.depth);

    frame = sprite_file_find_group(field_menu_sprites3, 0x12);
    frame->x_14 = x + 0x94;
    frame->y_18 = y + 0x1E;
    sprite_group_emit_menu_fourth(frame, payload->draw.render_flags, payload->draw.mode, 10.0f + payload->draw.depth, payload->draw.auxiliary_04,
                1.0f, 1.0f);
    menu_draw_eight_digit_number(ENTRY(state)->text_10[2], 0xFF201008, 0, x + 0xC3, y + 0x22,
                10.0f + payload->draw.depth);

    frame = sprite_file_find_group(field_menu_sprites3, 0x13);
    frame->x_14 = x + 0xDC;
    frame->y_18 = y + 0x1E;
    sprite_group_emit_menu_fourth(frame, payload->draw.render_flags, payload->draw.mode, 10.0f + payload->draw.depth, payload->draw.auxiliary_04,
                1.0f, 1.0f);
    menu_draw_eight_digit_number(ENTRY(state)->text_10[3], 0xFF201008, 0, x + 0x10B, y + 0x22,
                10.0f + payload->draw.depth);

    frame = sprite_file_find_group(field_menu_sprites3, 0x14);
    frame->x_14 = x + 4;
    frame->y_18 = y + 0x36;
    sprite_group_emit_menu_fourth(frame, payload->draw.render_flags, payload->draw.mode, 10.0f + payload->draw.depth, payload->draw.auxiliary_04,
                1.0f, 1.0f);
    menu_draw_eight_digit_number(ENTRY(state)->text_10[4], 0xFF201008, 0, x + 0x33, y + 0x3A,
                10.0f + payload->draw.depth);

    frame = sprite_file_find_group(field_menu_sprites3, 0x15);
    frame->x_14 = x + 0x4C;
    frame->y_18 = y + 0x36;
    sprite_group_emit_menu_fourth(frame, payload->draw.render_flags, payload->draw.mode, 10.0f + payload->draw.depth, payload->draw.auxiliary_04,
                1.0f, 1.0f);
    menu_draw_eight_digit_number(ENTRY(state)->text_10[5], 0xFF201008, 0, x + 0x7B, y + 0x3A,
                10.0f + payload->draw.depth);

    frame = sprite_file_find_group(field_menu_sprites3, 0x16);
    frame->x_14 = x + 0x94;
    frame->y_18 = y + 0x36;
    sprite_group_emit_menu_fourth(frame, payload->draw.render_flags, payload->draw.mode, 10.0f + payload->draw.depth, payload->draw.auxiliary_04,
                1.0f, 1.0f);
    menu_draw_eight_digit_number(ENTRY(state)->text_10[6], 0xFF201008, 0, x + 0xC3, y + 0x3A,
                10.0f + payload->draw.depth);

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}
