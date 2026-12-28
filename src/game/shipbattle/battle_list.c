/*
 * battle_list: the battle list's rows and the party slots' flags..
 */

#include "guest.h"
#include "task.h"
#include "name_caption.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "number_display.h"
#include "language_text.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;
typedef signed int s32;
typedef unsigned short u16;

typedef struct ShipListCursorPairDrawEvent {
    void *list;
    f32 field04;
    f32 field08;
    u32 flags;
    u32 mode;
    f32 field14;
    f32 field18;
} ShipListCursorPairDrawEvent;

typedef struct ShipBattleListDrawRowsObject {
    u8 pad00[0x14];
    f32 field14;
    f32 field18;
} ShipBattleListDrawRowsObject;

typedef struct ShipBattleListDrawRowsPayload {
    u8 pad00[0x0C];
    GuestPtr entries[6];
    s8 textIds[6];
    s8 resourceIds[6];
    u8 pad30[4];
} ShipBattleListDrawRowsPayload;

typedef struct ShipBattleListDrawRowsState {
    u8 pad00[0x24];
    ShipBattleListDrawRowsPayload *payload;
    ShipBattleListDrawRowsObject **resources;
} ShipBattleListDrawRowsState;

typedef struct ShipBattleListDrawCommandsResource {
    s32 field_00;
    u8 pad_04[0x10];
    u32 color_14;
    f32 field_18;
} ShipBattleListDrawCommandsResource;

typedef struct ShipBattleListDrawCommandsSprite {
    u8 pad_00[4];
    GuestPtr resource_04; /* ShipBattleListDrawCommandsResource[] */
    u8 pad_08[0x10];
    f32 field_18;
} ShipBattleListDrawCommandsSprite;

typedef struct ShipBattleListDrawCommandsPayload {
    u8 pad_00[2];
    s8 kind_02;
    u8 pad_03;
    s16 mask_04;
    s8 selected_06;
    s8 flag_07;
    u8 pad_08;
    s8 index_09;
    u8 pad_0A[0x27];
    s8 flag_31;
    u8 pad_32[2];
    f32 alpha_34;
} ShipBattleListDrawCommandsPayload;

typedef struct ShipBattleListDrawCommandsState {
    u8 pad_00[0x24];
    ShipBattleListDrawCommandsPayload *payload_24;
    ShipBattleListDrawCommandsSprite **sprites_28;
} ShipBattleListDrawCommandsState;

typedef struct ShipBattleListDrawCommandsArg {
    ShipBattleListDrawCommandsSprite *list;
    f32 depth_04;
    f32 angle_08;
    u32 flags_0C;
    u32 mode_10;
    f32 rgb_14;
    f32 alpha_18;
} ShipBattleListDrawCommandsArg;

typedef struct ShipBattleListLoadResourcesState {
    unsigned char pad[0x30];
    void **field_28;
} ShipBattleListLoadResourcesState;

typedef struct ShipNameCaptionTaskRecord {
    void *field_00;
} ShipNameCaptionTaskRecord;

typedef struct ShipNameCaptionTaskState {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    NameCaption *field_24;
    ShipNameCaptionTaskRecord *field_28;
} ShipNameCaptionTaskState;

typedef struct ShipNameCaptionDrawFramePayload {
    unsigned char pad_00[2];
    s8 field_02;
} ShipNameCaptionDrawFramePayload;

typedef struct ShipNameCaptionDrawFrameResource {
    GuestPtr field_00;
    unsigned char pad_04[0x10];
    f32 field_14;
    f32 field_18;
} ShipNameCaptionDrawFrameResource;

typedef struct ShipNameCaptionDrawFrameRecord {
    ShipNameCaptionDrawFrameResource *field_00;
} ShipNameCaptionDrawFrameRecord;

typedef struct ShipNameCaptionDrawFrameState {
    unsigned char pad_00[0x24];
    ShipNameCaptionDrawFramePayload *field_24;
    ShipNameCaptionDrawFrameRecord *field_28;
} ShipNameCaptionDrawFrameState;

typedef struct ShipNameCaptionDrawFrameArg {
    void *list;
    f32 field_04;
    f32 field_08;
    u32 flags;
    u32 mode;
    f32 field_14;
    f32 field_18;
} ShipNameCaptionDrawFrameArg;

typedef struct ShipPartyPanelTaskAsset {
    void *field_0;
} ShipPartyPanelTaskAsset;

typedef struct ShipPartyPanelTaskState {
    unsigned char pad[0x24];
    s8 *field_24;
    ShipPartyPanelTaskAsset *field_28;
} ShipPartyPanelTaskState;

typedef struct ShipPartyPanelTaskObject {
    unsigned char pad[0x18];
    u8 flags;
    u8 state;
} ShipPartyPanelTaskObject;

typedef struct ShipPartySlotMarkerDrawInfo {
    u8 pad_00[0x0A];
    s8 category_0A[8];
    u8 pad_12[0x02];
    s32 value_14[8];
} ShipPartySlotMarkerDrawInfo;

typedef struct ShipPartySlotObjectPlaceRecord {
    ShipBattleListDrawRowsObject *field00;
} ShipPartySlotObjectPlaceRecord;

typedef struct ShipPartySlotObjectPlaceState {
    u8 pad00[0x30];
    ShipPartySlotObjectPlaceRecord *field28;
} ShipPartySlotObjectPlaceState;

typedef struct ShipRankPanelInModes1316Payload {
    u8 pad0;
    u8 kind;
} ShipRankPanelInModes1316Payload;

typedef struct ShipRankPanelSetRowCountState {
    u8 pad0[0x24];
    u8 *field_24;
    void **field_28;
} ShipRankPanelSetRowCountState;

typedef struct Destination {
    char pad_00[0x0C];
    u32 values_0C[8];
} Destination;

typedef struct SelectionPayload {
    u8 field_00[0xA4];
    s16 selection;
} SelectionPayload;

typedef struct ShipRankPanelFlagSetSelectionPayload {
    u8 field_00;
    s8 active;
} ShipRankPanelFlagSetSelectionPayload;

typedef void (*ShipRankPanelCreateTaskCallback)(void);

typedef struct ShipRankPanelTaskState {
    u8 pad0[0x18];
    u8 flags;
    u8 mode;
} ShipRankPanelTaskState;

typedef struct ShipRankPanelTaskGlobal {
    u8 pad0[0x24];
    void *payload_24;
    void **field_28;
} ShipRankPanelTaskGlobal;

_Static_assert(__builtin_offsetof(ShipBattleListDrawRowsPayload, textIds) == 0x24, "the text ids are retail +0x24");
_Static_assert(sizeof(ShipBattleListDrawRowsPayload) == 0x34, "the payload view is 0x34 retail bytes");
_Static_assert(__builtin_offsetof(ShipBattleListDrawCommandsSprite, resource_04) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipBattleListDrawCommandsSprite, field_18) == 0x18, "a sprite group's origin y is retail +0x18 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipBattleListDrawCommandsResource, color_14) == 0x14, "an entry's colour is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipBattleListLoadResourcesState, field_28) == __builtin_offsetof(SkiesTask, slots[1]), "retail +0x28 is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(ShipNameCaptionTaskState, field_28) == 0x30, "retail +0x28 is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(ShipNameCaptionDrawFrameResource, field_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipPartyPanelTaskState, field_28) == 0x30, "retail +0x28 is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(ShipRankPanelSetRowCountState, field_28) == 0x30, "retail +0x28 is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(ShipRankPanelTaskGlobal, field_28) == 0x30, "retail +0x28 is task slot 1, host +0x30 (task.h)");

extern void *ship_rank_icons[];
extern void *ship_hud_sprites0;
extern void *ship_hud_sprites2;
extern void *ship_hud_sprites3;
extern SkiesTask *ship_battle_list;
extern unsigned char *ship_name_caption;
extern unsigned char *ship_party_panel;
extern SkiesTask *ship_rank_panel;
extern void *task_layer4;
extern const char ship_battle_list_draw_rows_text[4];
extern const char ship_battle_list_draw_rows_number_format[4];

extern void ship_draw_sprite_group_context_f4(ShipListCursorPairDrawEvent *);
extern void ship_draw_sprite_group_context_f0(ShipListCursorPairDrawEvent *);
extern s32 ship_rank_panel_run(void);
extern void ship_rank_panel_colours_from_values(void);
extern void ship_rank_panel_colours_all(void);
extern void ship_rank_panel_payload_init(void *);
extern void ship_draw_right_aligned_number(NumberDisplay *, s32);
extern void *sprite_file_find_group(void *, int);
extern void *arena_allocate_tracked(int size);
extern void text_queue_at_position(int x, int y, const char *text);
extern void *text_queue_fitted(int x, int y, const char *text, int letters); /* skies: language */
extern void text_add_debug_line(s16 x, s16 y, const char *format, ...);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 value);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);
extern SkiesTask *task_set_task(void *parent, void (*callback)(void *));

void ship_list_cursor_pair_draw(void);
void ship_battle_list_draw_rows(void);
void ship_battle_list_draw_commands(void);
void ship_battle_list_load_resources(void);
void ship_battle_list_reset_payload(void);
void ship_name_caption_set_side(int side);
void ship_name_caption_set_text(const char *text);
void ship_name_caption_set_hidden(int active);
void ship_name_caption_request_shutdown(void);
void ship_name_caption_create_task(void);
void ship_name_caption_task(ShipNameCaptionTaskState *task);
void ship_name_caption_draw_frame(void);
void ship_party_slot_set_value(int index_wide, void *value);
void ship_party_slot_set_category(int index_wide, int value_wide);
void ship_party_slot_set_hidden(int index_wide, int value_wide);
void ship_party_slot_set_label(int index_wide, void *value);
void ship_party_panel_set_hidden(int value_wide);
void ship_party_panel_request_shutdown(void);
void ship_party_panel_create(void);
void ship_party_panel_task(ShipPartyPanelTaskObject *task);
void ship_party_slot_marker_draw(int slot_index_wide);
void ship_party_slot_object_place(int slot_index_wide);
s32 ship_rank_panel_in_modes_13_16(void);
void ship_rank_panel_set_row_count(int count_wide);
void ship_rank_panel_recolour_and_publish(void);
void ship_rank_panel_cache_words(u32 *words);
void ship_rank_panel_set_selection_block(const u32 *source);
void ship_rank_panel_set_selection(int selection_wide);
u32 ship_rank_panel_flag_set(void);
void ship_rank_panel_set_mode(int value_wide);
void ship_rank_panel_set_byte0(int value_wide);
void ship_rank_panel_request_finish(void);
void ship_rank_panel_create_task(void);
void ship_rank_panel_task(ShipRankPanelTaskState *task);

/* --- 0x8012E6EC: draw the two bouncing cursor assets --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_list_cursor_pair_draw: draw the two bouncing cursor assets.
 *
 * Game: advances and bounces a phase, picks the asset pair by mode, positions each and submits
 *   them with fixed or phase-driven opacity.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_list_cursor_pair_draw(void) {
    *(f32 *)(((u8 *)TASK_SLOT0(ship_battle_list)) + 0x34) +=
        (s8)((u8 *)TASK_SLOT0(ship_battle_list))[0x33] / 15.0f;
    if (*(f32 *)(((u8 *)TASK_SLOT0(ship_battle_list)) + 0x34) < 0.0f ||
        1.0f < *(f32 *)(((u8 *)TASK_SLOT0(ship_battle_list)) + 0x34)) {
        ((u8 *)TASK_SLOT0(ship_battle_list))[0x33] *= -1;
        *(f32 *)(((u8 *)TASK_SLOT0(ship_battle_list)) + 0x34) +=
            (s8)((u8 *)TASK_SLOT0(ship_battle_list))[0x33] / 15.0f;
    }

    if ((s8)((u8 *)TASK_SLOT0(ship_battle_list))[0x32] == 1) {
        int i;
        int base;
        switch ((s8)((u8 *)TASK_SLOT0(ship_battle_list))[2]) {
        case 0:
            base = 0;
            break;
        case 1:
            base = 6;
            break;
        }

        {
            for (i = 0; i < 2; i++) {
                ShipListCursorPairDrawEvent event;
                int mode;
                int offset;
                f32 opacity;

                if (i == 0) {
                    u8 *state;
                    event.list = sprite_file_find_group(ship_hud_sprites2, 0x6D);
                    state = ((u8 *)TASK_SLOT0(ship_battle_list));
                    *(f32 *)((u8 *)event.list + 0x14) =
                        (f32)(((s8)state[6] - base) * 0x30 + 0x113);
                    mode = 0;
                    offset = 0;
                    opacity = 1.0f;
                } else {
                    u8 *state;
                    event.list = sprite_file_find_group(ship_hud_sprites2, 0x6E);
                    state = ((u8 *)TASK_SLOT0(ship_battle_list));
                    opacity = *(f32 *)(state + 0x34);
                    *(f32 *)((u8 *)event.list + 0x14) =
                        (f32)(((s8)state[6] - base) * 0x30 + 0x10E);
                    mode = 1;
                    offset = 2;
                }

                event.field04 = 0.001f * (f32)(offset + 2) +
                                 (-1.2f);
                event.field08 = 1.0f;
                event.flags = 0;
                event.mode = mode;
                event.field14 = 1.0f;
                event.field18 = opacity;
                ship_draw_sprite_group_context_f0(&event);
            }
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8012E970: draw the battle list's rows --- */

/*
 * Departure from the decomp: the list
 * payload (0x38 bytes, ship_battle_list_create_task) keeps its retail layout, as its setters write it
 * at retail offsets (ship_battle_list_copy_row_entries and its siblings), so its six row entries
 * (+0x0C..+0x20) are guest addresses (guest.h), read through HOST(), and the text and
 * resource ids follow at +0x24/+0x2A. The decomp's host view, with 8-byte entries,
 * put them at +0x10..+0x3F and the ids past the block.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header).
 *
 * For each row with an entry, picks the row's icon by its resource id into resource
 * slot 0x0B, draws it, then draws the entry text and, for a text id, its value; rows
 * not enabled in the +0x30 mask are dimmed.
 */

void ship_battle_list_draw_rows(void) {
    f32 saved;
    const char *entry;
    s16 row;
    s8 textId;
    s8 index;
    s32 y;
    saved = text_style_get_depth();

    text_style_set_depth(-1.199f);
    for (index = 0; index < 6; index++) {
        ShipBattleListDrawRowsPayload *payload;
        s8 resourceId;
        ShipListCursorPairDrawEvent arg;

        text_colour_stack_push();
        payload = (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->payload;
        entry = HOST(payload->entries[index]);
        if (entry != 0) {
            row = index * 0x18;
            resourceId = payload->resourceIds[index];
            textId = payload->textIds[index];

            switch (resourceId) {
            case 0:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x40);
                break;
            case 1:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x41);
                break;
            case 2:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x42);
                break;
            case 3:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x43);
                break;
            case 4:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x44);
                break;
            case 5:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x45);
                break;
            case 6:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x46);
                break;
            case 7:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x47);
                break;
            case 8:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x54);
                break;
            case 9:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x55);
                break;
            case 10:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x61);
                break;
            case 11:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x71);
                break;
            case 12:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x62);
                break;
            case 13:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x88);
                break;
            default:
                (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x47);
                break;
            }

            y = row + 0x12D;
            arg.list = (*(ShipBattleListDrawRowsState * *)&ship_battle_list)->resources[0x0B];
            ((ShipBattleListDrawRowsObject *)arg.list)->field14 = 284.0f;
            ((ShipBattleListDrawRowsObject *)arg.list)->field18 = (f32)y;
            arg.field04 = -1.199f;
            arg.field08 = 1.0f;
            arg.flags = 0;
            arg.mode = 0;
            {
                u32 active;
                active = ((s8 *)(*(ShipBattleListDrawRowsState * *)&ship_battle_list)->payload)[0x30] & (1 << index);
                active = active != 0;
                if ((s32)active == 1) {
                    arg.field14 = 1.0f;
                    text_style_set_colour((s32)0xFFC8C8C8);
                } else {
                    arg.field14 = 0.5f;
                    text_style_set_colour((s32)0xFF606060);
                }
            }
            arg.field18 = 1.0f;
            ship_draw_sprite_group_context_f0(&arg);
            ((void (*)(s16, s16, const char *))text_queue_at_position)(0x144, y, entry);
            if (textId != -1) {
                if (textId == -2) {
                    ((void (*)(s16, s16, const char *))text_queue_at_position)(0x21C, y, ship_battle_list_draw_rows_text);
                } else {
                    text_add_debug_line(0x21C, y, ship_battle_list_draw_rows_number_format, textId);
                }
            }
        }
        text_colour_stack_pop(1);
    }
    text_style_set_depth(saved);
}

/* --- 0x8012ECF8: draw the battle command list --- */

#define ENTRIES(list) ((ShipBattleListDrawCommandsResource *)HOST((list)->resource_04))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the sprite
 * groups it draws (the list's resource table, ship_battle_list_load_resources, and sprite_file_find_group's) are game
 * data at retail layout (src/game/include/sprite.h), so a group's entries word (+0x04) is a guest
 * address, read through HOST(), and an entry's first word is a texture index; the
 * decomp's views declared both pointers, which put the group's origin y at host +0x20 and
 * the entry colour at host +0x18. The list's task slots and resource table were already
 * read as the host header (task.h) and ship_battle_list_load_resources have them.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws groups 9 and 10 (9 tinted by the selected command, or group 0x2B/0x20 by the
 * list kind), 12 .. 14 while the list is open (14 pulsing), the cursor 15 at the selected
 * row, then the enabled command icons 0 .. 8, the selected one in front (ship_draw_sprite_group_context_f0).
 */

void ship_battle_list_draw_commands(void)
{
    ShipBattleListDrawCommandsArg arg;
    ShipBattleListDrawCommandsPayload *payload;
    s32 i;
    u32 mode;
    f32 alpha;
    s32 set;

    for (i = 0; i < 16; i++) {
        if (i >= 0 && i < 9) {
        } else if (i >= 9 && i < 11) {
            arg.list = (*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->sprites_28[i];
            if (i == 9) {
                payload = (*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->payload_24;
                if (payload->kind_02 != 2) {
                    switch (payload->selected_06) {
                    case 0:
                        if (payload->kind_02 == 3) {
                            ENTRIES(arg.list)->color_14 = 0xC8101010;
                        } else {
                            ENTRIES(arg.list)->color_14 = 0xC8004000;
                        }
                        break;
                    case 1:
                        ENTRIES(arg.list)->color_14 = 0xC8400000;
                        break;
                    case 2:
                        ENTRIES(arg.list)->color_14 = 0xC820002A;
                        break;
                    case 3:
                        ENTRIES(arg.list)->color_14 = 0xC8000040;
                        break;
                    case 4:
                        ENTRIES(arg.list)->color_14 = 0xC82A2000;
                        break;
                    case 5:
                        ENTRIES(arg.list)->color_14 = 0xDC101820;
                        break;
                    case 6:
                    case 7:
                        ENTRIES(arg.list)->color_14 = 0xC8101010;
                        break;
                    case 8:
                    case 9:
                    default:
                        ENTRIES(arg.list)->color_14 = 0xC8101010;
                        break;
                    }
                    arg.depth_04 = 0.001f * (f32)i + (-1.3f);
                    arg.angle_08 = 1.0f;
                    arg.flags_0C = 0;
                    arg.mode_10 = 0;
                    arg.rgb_14 = 1.0f;
                    arg.alpha_18 = 1.0f;
                    ship_draw_sprite_group_context_f0(&arg);
                }
            } else {
                switch ((*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->payload_24->kind_02) {
                case 2:
                    arg.list = sprite_file_find_group(ship_hud_sprites2, 0x2B);
                    break;
                default:
                    arg.list = sprite_file_find_group(ship_hud_sprites2, 0x20);
                    break;
                }
                arg.depth_04 = 0.001f * (f32)i + (-1.3f);
                arg.angle_08 = 1.0f;
                arg.flags_0C = 0;
                arg.mode_10 = 0;
                arg.rgb_14 = 1.0f;
                arg.alpha_18 = 1.0f;
                ship_draw_sprite_group_context_f0(&arg);
            }
        } else if (i >= 11 && i < 12) {
        } else if (i >= 12 && i < 15) {
            if ((*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->payload_24->flag_31 == 1 && (*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->payload_24->flag_07 != 1) {
                arg.list = (*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->sprites_28[i];
                arg.depth_04 = 2.0f * (0.0001f * (f32)i) + (-1.288f);
                if (i != 14) {
                    mode = 0;
                    alpha = 1.0f;
                } else {
                    mode = 1;
                    alpha = (*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->payload_24->alpha_34;
                }
                arg.angle_08 = 1.0f;
                arg.flags_0C = 0;
                arg.mode_10 = mode;
                arg.rgb_14 = 1.0f;
                arg.alpha_18 = alpha;
                ship_draw_sprite_group_context_f0(&arg);
            }
        } else if (i >= 15) {
            payload = (*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->payload_24;
            if (payload->index_09 != -1) {
                arg.list = (*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->sprites_28[i];
                arg.list->field_18 = (f32)(payload->index_09 * 0x18 + 0x12A);
                arg.depth_04 = -1.1989f;
                arg.angle_08 = 1.0f;
                arg.flags_0C = 0;
                arg.mode_10 = 1;
                arg.rgb_14 = 1.0f;
                arg.alpha_18 = 1.0f;
                ship_draw_sprite_group_context_f0(&arg);
            }
        }
    }
    for (i = 0; i < 16; i++) {
        if (i >= 0 && i < 9) {
            set = !!((*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->payload_24->mask_04 & (1 << i));
            if (set == 1) {
                arg.list = (*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->sprites_28[i];
                if (i == (*(ShipBattleListDrawCommandsState * *)&ship_battle_list)->payload_24->selected_06) {
                    arg.depth_04 = -1.2f;
                } else {
                    arg.depth_04 = -1.3f;
                }
                arg.angle_08 = 1.0f;
                arg.flags_0C = 0;
                arg.mode_10 = 0;
                arg.rgb_14 = 1.0f;
                arg.alpha_18 = 1.0f;
                ship_draw_sprite_group_context_f0(&arg);
            }
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8012F13C: load the battle list resources --- */

/*
 * Departure from the decomp: the
 * resource table is task slot 1, retail +0x28, which the host header (task.h) puts at
 * +0x30 (the decomp's `pad[0x28]` put it on slot 0, the list payload). The table holds
 * 16 host pointers, as ship_battle_list_draw_rows, ship_battle_list_draw_commands and ship_list_cursor_pair_draw index it, so it is
 * allocated 16 pointers wide instead of retail's 0x40 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Allocates the list's resource table, loads its 16 resources (sprite_file_find_group) and resets
 * the payload (ship_battle_list_reset_payload).
 */

void ship_battle_list_load_resources(void) {
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28 = arena_allocate_tracked(0x10 * sizeof(void *));
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x00] = sprite_file_find_group(ship_hud_sprites2, 0x38);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x01] = sprite_file_find_group(ship_hud_sprites2, 0x39);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x02] = sprite_file_find_group(ship_hud_sprites2, 0x3A);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x03] = sprite_file_find_group(ship_hud_sprites2, 0x3B);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x04] = sprite_file_find_group(ship_hud_sprites2, 0x3C);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x05] = sprite_file_find_group(ship_hud_sprites2, 0x3D);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x06] = sprite_file_find_group(ship_hud_sprites2, 0x3E);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x07] = sprite_file_find_group(ship_hud_sprites2, 0x3F);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x08] = sprite_file_find_group(ship_hud_sprites2, 0x20);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x09] = sprite_file_find_group(ship_hud_sprites2, 0x1F);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x0A] = sprite_file_find_group(ship_hud_sprites2, 0x20);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x0B] = sprite_file_find_group(ship_hud_sprites2, 0x40);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x0C] = sprite_file_find_group(ship_hud_sprites2, 0x34);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x0D] = sprite_file_find_group(ship_hud_sprites2, 0x36);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x0E] = sprite_file_find_group(ship_hud_sprites2, 0x37);
    (*(ShipBattleListLoadResourcesState * *)&ship_battle_list)->field_28[0x0F] = sprite_file_find_group(ship_hud_sprites2, 0x48);
    ship_battle_list_reset_payload();
}

/* --- 0x8012F2EC: reset the battle list payload --- */

/*
 * Departure from the decomp: the list
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Writes the battle list payload's defaults: kind 0, sprite mask 0x3F, tab 0, flag_07
 * 1, no highlighted row, the six rows empty (entry 0, value -1, icon 7), the cursor
 * flags 0, +0x33 -1 and the +0x34 float.
 */

void ship_battle_list_reset_payload(void) {
    u8 *state = ((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]);

    state[0x02] = 0;
    (((u16 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x04 / 2] = 0x3F;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x06] = 0;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x07] = 1;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x08] = 0;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x09] = 0;
    (((u32 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x0C / 4] = 0;
    (((s8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x24] = -1;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x2A] = 7;
    (((u32 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x10 / 4] = 0;
    (((s8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x25] = -1;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x2B] = 7;
    (((u32 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x14 / 4] = 0;
    (((s8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x26] = -1;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x2C] = 7;
    (((u32 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x18 / 4] = 0;
    (((s8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x27] = -1;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x2D] = 7;
    (((u32 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x1C / 4] = 0;
    (((s8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x28] = -1;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x2E] = 7;
    (((u32 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x20 / 4] = 0;
    (((s8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x29] = -1;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x2F] = 7;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x31] = 0;
    (((u8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x32] = 0;
    (((s8 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x33] = -1;
    (((f32 *)((SkiesTask *)(*(u8 * *)&ship_battle_list))->slots[0]))[0x34 / 4] = 1.0f;
}

/* --- 0x8012F458: set the name caption's side byte --- */

/*
 * Departure from the decomp: the
 * caption task's slot 0 (its payload) is at host +0x28, as the host header (task.h)
 * has it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets the name caption's side byte (payload +2), which picks the caption's y position
 * in ship_name_caption_task.
 */

void ship_name_caption_set_side(int side) {
    unsigned char *inner = (unsigned char *)((SkiesTask *)ship_name_caption)->slots[0];
    inner[2] = side;
}

/* --- 0x8012F468: set the name caption's text --- */

/*
 * Departure from the decomp: the caption
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24. The payload is the host NameCaption
 * (name_caption.h): the text is a host pointer at host +0x08, which ship_name_caption_task reads.
 * The decomp took it as an int and stored 32 bits at +4, truncating it; its six callers
 * all pass a char pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * Sets the name caption's text pointer.
 */

void ship_name_caption_set_text(const char *text) {
    NameCaption *caption = (NameCaption *)((SkiesTask *)ship_name_caption)->slots[0];
    caption->text_08 = text;
}

/* --- 0x8012F478: set the name caption's hidden flag --- */

/*
 * Departure from the decomp: the
 * caption task's slot 0 (its payload) is at host +0x28, as the host header (task.h)
 * has it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets the name caption's hidden flag (payload +0) when the task exists.
 */

void ship_name_caption_set_hidden(int active) {
    unsigned char *outer = ship_name_caption;
    if (outer != 0) {
        unsigned char *inner = (unsigned char *)((SkiesTask *)outer)->slots[0];
        inner[0] = active;
    }
}

/* --- 0x8012F490: requests shutdown of the ship_name_caption name caption task (state 2) --- */

/* Requests shutdown of the ship_name_caption name caption task (state 2). */
void ship_name_caption_request_shutdown(void) {
    ship_name_caption[0x19] = 2;
}

/* --- 0x8012F4A0: create the name caption task --- */

/*
 * Departure from the decomp: the payload
 * is the host NameCaption (name_caption.h), allocated at its sizeof (0x10) where the
 * decomp allocated retail's 8 bytes, which the host text pointer at +0x08 overran.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * Creates the name caption task (callback ship_name_caption_task) under task_layer4 with its
 * payload in slot 0 and starts it hidden.
 */

void ship_name_caption_create_task(void) {
    (*(SkiesTask * *)&ship_name_caption) = task_set_task(task_layer4, ship_name_caption_task);
    TASK_SLOT0(*(SkiesTask * *)&ship_name_caption) = arena_allocate_tracked(sizeof(NameCaption));

    if ((*(SkiesTask * *)&ship_name_caption) != 0) {
        ((NameCaption *)TASK_SLOT0(*(SkiesTask * *)&ship_name_caption))->hidden_00 = 1;
    }
}

/* --- 0x8012F4F8: name caption task callback --- */

/*
 * Departure from the decomp: the caption's
 * record (task slot 1) holds the sprite group sprite_file_find_group returns as a host pointer, as
 * ship_name_caption_draw_frame reads it; the decomp allocated retail's 4 bytes, which the 8-byte host store
 * overran, so the block is one pointer wide. The payload (task slot 0) is the host
 * NameCaption (name_caption.h), with the text pointer at host +0x08 where ship_name_caption_set_text
 * stores it; ship_name_caption_create_task allocates it at that size.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * States 0/0xFE allocate the record, load the caption frame (group 0x35) and clear the
 * text and side; state 1, while shown, draws the frame (ship_name_caption_draw_frame) and the text above
 * or below by the side byte; state 2 goes to 0xFF, which sets the kill flag.
 */

void ship_name_caption_task(ShipNameCaptionTaskState *task) {
    int state = task->state_19;

    switch (state) {
    case 0:
    case 0xFE:
        (*(ShipNameCaptionTaskState * *)&ship_name_caption)->field_28 = arena_allocate_tracked(sizeof(ShipNameCaptionTaskRecord));
        (*(ShipNameCaptionTaskState * *)&ship_name_caption)->field_28->field_00 = sprite_file_find_group(ship_hud_sprites2, 0x35);
        (*(ShipNameCaptionTaskState * *)&ship_name_caption)->field_24->text_08 = 0;
        (*(ShipNameCaptionTaskState * *)&ship_name_caption)->field_24->side_02 = 0;
        task->state_19 = 1;
        break;
    case 1:
        if ((signed char)(*(ShipNameCaptionTaskState * *)&ship_name_caption)->field_24->hidden_00 == 0) {
            ship_name_caption_draw_frame();
            if ((*(ShipNameCaptionTaskState * *)&ship_name_caption)->field_24->text_08 != 0) {
                signed char value = (*(ShipNameCaptionTaskState * *)&ship_name_caption)->field_24->side_02 == 1;
                text_queue_at_position(0x20, (short)(value * -0x64 + 0x18D), (*(ShipNameCaptionTaskState * *)&ship_name_caption)->field_24->text_08);
            }
        }
        break;
    case 2:
        task->state_19 = 0xFF;
        break;
    case 0xFF:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8012F61C: draw the name caption's frame --- */

/*
 * Departure from the decomp: the frame is a
 * sprite group (ship_name_caption_task stores sprite_file_find_group's result in the caption's record) at retail
 * layout (src/game/include/sprite.h), so its texture word (+0x00) is 4 bytes; the decomp's view
 * declared it a pointer, which put the origin at host +0x18/+0x1C.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Places the frame at x 16 and y 0x182, or 100 higher when the side byte is 1, and draws
 * it (ship_draw_sprite_group_context_f0).
 */

void ship_name_caption_draw_frame(void) {
    ShipNameCaptionDrawFrameArg arg;
    s8 value;

    arg.list = (*(ShipNameCaptionDrawFrameState * *)&ship_name_caption)->field_28->field_00;
    value = (*(ShipNameCaptionDrawFrameState * *)&ship_name_caption)->field_24->field_02 == 1;

    ((ShipNameCaptionDrawFrameResource *)arg.list)->field_14 = 16.0f;
    ((ShipNameCaptionDrawFrameResource *)arg.list)->field_18 = (f32)(value * -100 + 0x182);
    arg.field_04 = -1.1f;
    arg.field_08 = 1.0f;
    arg.flags = 0;
    arg.mode = 0;
    arg.field_14 = 1.0f;
    arg.field_18 = 1.0f;
    ship_draw_sprite_group_context_f0(&arg);
}

/* --- 0x8012F6C4: set a party slot's value word --- */

/*
 * Departure from the decomp: the party
 * panel task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24. The payload is a 0x54-byte block
 * (ship_party_panel_create) at retail offsets whose values at +0x14 + 4 * index are s32 numbers
 * (ship_party_slot_marker_draw draws `value_14[8]`); the decomp stores the `void *` parameter, which
 * carries the number, as a pointer, so on the host it would write 8 bytes over the
 * next slot's value. It stores the low 32 bits.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Sets party slot `index`'s value word (payload +0x14 + 4 * index), drawn
 * as a number by ship_party_slot_marker_draw. */
void ship_party_slot_set_value(int index_wide, void *value) {
    char index = (char)index_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned char *inner = (unsigned char *)((SkiesTask *)ship_party_panel)->slots[0];

    inner += index << 2;
    *(unsigned int *)(inner + 0x14) = (unsigned int)(__UINTPTR_TYPE__)value;
}

/* --- 0x8012F6E0: set a party slot's category --- */

/*
 * Departure from the decomp: the party
 * panel task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Sets party slot `index`'s category (payload +0x0A + index, -1 = none). */
void ship_party_slot_set_category(int index_wide, int value_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    char index = (char)index_wide;
    unsigned char value = (unsigned char)value_wide;
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_party_panel)->slots[0]);

    inner[index + 0xA] = value;
}

/* --- 0x8012F6F8: set a party slot's hidden flag --- */

/*
 * Departure from the decomp: the party
 * panel task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Sets party slot `index`'s hidden flag (payload +0x02 + index). */
void ship_party_slot_set_hidden(int index_wide, int value_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    char index = (char)index_wide;
    unsigned char value = (unsigned char)value_wide;
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_party_panel)->slots[0]);

    inner[index + 2] = value;
}

/* --- 0x8012F710: set a party slot's label --- */

/*
 * Departure from the decomp: the party panel
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24. The payload is a 0x54-byte block (ship_party_panel_create)
 * at retail offsets, so the label slots at +0x34 + 4 * index are 4 bytes wide and
 * hold the label's guest address (guest.h); ship_list_refresh_name_rows passes its name buffers in
 * ship_list_name_rows (retail data). ship_party_panel_task reads them back.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Sets party slot `index`'s label text pointer (payload +0x34 + 4 * index). */
void ship_party_slot_set_label(int index_wide, void *value) {
    char index = (char)index_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned char *inner = (unsigned char *)((SkiesTask *)ship_party_panel)->slots[0];

    inner += index << 2;
    *(GuestPtr *)(inner + 0x34) = GUEST(value);
}

/* --- 0x8012F72C: sets the party slot panel's hidden flag (payload +0) when the task exists --- */

/* Sets the party slot panel's hidden flag (payload +0) when the task exists. */
void ship_party_panel_set_hidden(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *state = (*(SkiesTask * *)&ship_party_panel);

    if (state != 0) {
        ((u8 *)TASK_SLOT0(state))[0] = value;
    }
}

/* --- 0x8012F744: requests shutdown of the party slot panel task (state 2) when it exists --- */

/*
 * ship_party_panel_request_shutdown: requests shutdown of the party slot panel task.
 *
 * Game: puts the task in state 2 when it exists; its next two runs end it.
 * In: none.
 * Out: none.
 * Side effects: writes the task's state.
 * Confirmed: an ASan replay of the Blackbeard battle's end: ship_route_segment_end reaches it twice,
 *   through ship_gauge_windows_shutdown and ship_hud_tasks_shutdown, the second time after the
 *   task was freed (2026-12-15; the development notes).
 */
void ship_party_panel_request_shutdown(void) {
    unsigned char *state = ship_party_panel;

    if (state != 0) {
        state[0x19] = 2;
    }
}

/* --- 0x8012F75C: create the party slot panel --- */

/*
 * Departure from the decomp: the task's
 * slot 0 is at host +0x28, which the decomp's `pad[0x24]` declaration already gives.
 * The 0x54-byte payload keeps its retail layout (ship_party_slot_marker_draw reads the value words as
 * `s32 value_14[8]`, ship_party_panel_task the label words at a 4-byte stride): the decomp's
 * 8-byte `void *` stores of 0 into the 4-byte label (+0x34 + 4i) and value (+0x14 + 4i)
 * words are 32-bit stores here, so the last one no longer writes past the payload.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Creates the party slot panel task (callback ship_party_panel_task) and initialises its
 * 0x54-byte payload: hidden, then eight empty, hidden slots with no category.
 */

void ship_party_panel_create(void) {
    int sentinel = -1;

    (*(SkiesTask * *)&ship_party_panel) = task_set_task(task_layer4, ship_party_panel_task);
    TASK_SLOT0(*(SkiesTask * *)&ship_party_panel) = arena_allocate_tracked(0x54);

    if ((*(SkiesTask * *)&ship_party_panel) != 0) {
        ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[0] = 1;
    }

    if ((*(SkiesTask * *)&ship_party_panel) != 0) {
        ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[1] = 0;
    }

    /* Per slot i: label +0x34+4i, hidden +2+i, category +0xA+i, value +0x14+4i. */
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x34) = 0;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[2] = 1;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[0x0A] = sentinel;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x14) = 0;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x38) = 0;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[3] = 1;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[0x0B] = sentinel;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x18) = 0;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x3C) = 0;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[4] = 1;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[0x0C] = sentinel;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x1C) = 0;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x40) = 0;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[5] = 1;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[0x0D] = sentinel;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x20) = 0;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x44) = 0;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[6] = 1;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[0x0E] = sentinel;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x24) = 0;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x48) = 0;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[7] = 1;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[0x0F] = sentinel;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x28) = 0;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x4C) = 0;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[8] = 1;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[0x10] = sentinel;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x2C) = 0;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x50) = 0;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[9] = 1;
    ((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))[0x11] = sentinel;
    *(unsigned int *)(((signed char *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel)) + 0x30) = 0;
}

/* --- 0x8012F958: party panel task callback --- */

/*
 * Departure from the decomp: the cursor record
 * (task slot 1) holds the sprite group sprite_file_find_group returns as a host pointer, as
 * ship_party_slot_object_place reads it; the decomp allocated retail's 4 bytes, which the 8-byte host store
 * overran, so the block is one pointer wide. The payload's label words (+0x34 + 4i) hold
 * guest addresses (ship_party_slot_set_label stores them), read through HOST(); the decomp read them as
 * 8-byte pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * States 0/0xFE allocate the cursor record and load the cursor (group 0x23); state 1,
 * while the panel is shown, draws each visible slot's cursor (ship_party_slot_object_place), label and,
 * when it has a category, its badge (ship_party_slot_marker_draw); state 2 goes to 0xFF, which sets the
 * kill flag and clears ship_party_panel (port only).
 *
 * ship_party_panel_task: the ship battle's party panel task.
 * Game: the captions along the bottom of a ship battle, two columns of four slots:
 *   each character's action ("Awaiting Orders", a weapon) with its cursor, and its
 *   badge with a value (damage, SP).
 * In: task, the task.
 * Out: nothing.
 * Side effects: as above. With --widescreen the left column's slots are drawn at the
 *   wide frame's left side and the right column's at its right, text included
 *   (skies_widescreen_pin; port only, off by default).
 * Confirmed: the s35 replay's ship battles (frames 31511-31570, 41810) at 4:3, 16:9
 *   and 21:9; docs/widescreen.md "Edge pinning".
 */

static inline void ship_party_panel_task_update(ShipPartyPanelTaskObject *task)
{
    int skies_pin; /* skies: --widescreen edge pin */
    s8 slot;
    f32 saved;
    s32 x;
    s32 y;
    s32 offset;
    s32 i;

    switch (task->state) {
        case 0:
        case 0xFE:
            (*(ShipPartyPanelTaskState * *)&ship_party_panel)->field_28 = arena_allocate_tracked(sizeof(ShipPartyPanelTaskAsset));
            (*(ShipPartyPanelTaskState * *)&ship_party_panel)->field_28->field_0 = sprite_file_find_group(ship_hud_sprites0, 0x23);
            task->state = 1;
            break;
        case 1:
            if ((*(ShipPartyPanelTaskState * *)&ship_party_panel)->field_24[0] == 0) {
                i = 0;
                offset = i;
                for (; i < 8; i++, offset += 4) {
                    if ((*(ShipPartyPanelTaskState * *)&ship_party_panel)->field_24[i + 2] != 0) {
                        continue;
                    }
                    /* skies: --widescreen edge pin: slots 0-3 are the left column, 4-7 the right */
                    skies_pin = skies_widescreen_pin(i < 4 ? SKIES_PIN_LEFT : SKIES_PIN_RIGHT);
                    ((void (*)(s8))ship_party_slot_object_place)((s8)i);
                    if (*(u32 *)((*(ShipPartyPanelTaskState * *)&ship_party_panel)->field_24 + offset + 0x34) != 0) {
                        slot = (s8)i;

                        if (slot >= 0 && slot < 4) {
                            x = 8;
                            y = (s16)(0x1A8 - (slot << 5));
                        } else {
                            x = 0x1B1;
                            y = (s16)(0x1A8 - ((slot - 4) << 5));
                        }
                        saved = text_style_get_depth();
                        text_style_set_depth(-1.2989999f);
                        text_queue_fitted(x, y, HOST(*(GuestPtr *)((*(ShipPartyPanelTaskState * *)&ship_party_panel)->field_24 + slot * 4 + 0x34)), 16); /* skies: language */
                        text_style_set_depth(saved);
                    }
                    if ((*(ShipPartyPanelTaskState * *)&ship_party_panel)->field_24[i + 0xA] != -1) {
                        ((void (*)(s8))ship_party_slot_marker_draw)((s8)i);
                    }
                    skies_widescreen_pin(skies_pin);
                }
            }
            break;
        case 2:
            task->state = 0xFF;
            break;
        case 0xFF:
            task->flags |= 0x40;
            /* Departure: retail leaves ship_party_panel on the task it is about to free, and the end
             * of a battle asks for the shutdown twice (ship_gauge_windows_shutdown, then
             * ship_hud_tasks_shutdown), so the second request wrote the state into freed memory.
             * ship_party_panel_request_shutdown does nothing without a task. */
            if (ship_party_panel == (unsigned char *)task) {
                ship_party_panel = 0;
            }
            break;
    }
}

void ship_party_panel_task(ShipPartyPanelTaskObject *task)
{
    ship_party_panel_task_update(task);
}

/* --- 0x8012FB10: draw one party slot's marker --- */

/*
 * ship_party_slot_marker_draw: draw one party slot's marker.
 *
 * Game: slots 0 to 3 use the left column (x 0x90) and the others the right (x 0x23E), 32 apart
 *   upward from y 0x1A3; draws the frame and its contents: a word (category 0 missed, 1 the target
 *   gone) or a number (2 damage in red, 3 healing in green).
 * In: the slot (8-bit); the slot's category and value in the party panel's payload.
 * Out: none.
 * Side effects: draws.
 * Confirmed: Dolphin and the port in French with each word's category forced ("MANQUÉ", "DISPARU"),
 *   and a damage number in the Blackbeard battle (2026-12-15).
 */
void ship_party_slot_marker_draw(int slot_index_wide) { s8 slot_index = (s8)slot_index_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 x;
    u32 index;
    s16 y;
    s32 category;
    s16 text_x;
    s16 text_y;
    s32 offset;
    ShipListCursorPairDrawEvent draw;
    NumberDisplay text;

    if (slot_index >= 0 && slot_index < 4) {
        x = 0x90;
        y = 0x1A3 - (slot_index << 5);
    } else {
        x = 0x23E;
        y = 0x1A3 - ((slot_index - 4) << 5);
    }

    draw.list = sprite_file_find_group(ship_hud_sprites0, 0x24);
    ((ShipBattleListDrawRowsObject *)draw.list)->field14 = (f32)x;
    ((ShipBattleListDrawRowsObject *)draw.list)->field18 = (f32)y;
    draw.field04 = -1.098f;
    draw.field08 = 1.0f;
    draw.flags = 0;
    draw.mode = 0;
    draw.field14 = 1.0f;
    draw.field18 = 1.0f;
    ship_draw_sprite_group_context_f4(&draw);

    draw.list = 0;
    index = slot_index;
    category = ((ShipPartySlotMarkerDrawInfo *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))->category_0A[index];
    switch (category) {
    case 0:
        draw.list = sprite_file_find_group(ship_hud_sprites0, 0x25);
        break;
    case 1:
        draw.list = sprite_file_find_group(ship_hud_sprites0, 0x26);
        break;
    case 2:
        draw.list = 0;
        text.color = 0xFFE62020;
        break;
    case 3:
        draw.list = 0;
        text.color = 0xFF20FA20;
        break;
    }

    if (draw.list != 0) {
        if (slot_index >= 0 && slot_index < 4) {
            /* skies: language: the European executable (0x8013038C) moves the left column's
             * words left, for its own pictures of them (decision 0049). */
            x = skies_language_european() ? 0x96 : 0xA1;
            y = 0x1A7 - (slot_index << 5);
        } else {
            x = 0x24F;
            y = 0x1A7 - ((slot_index - 4) << 5);
        }
        ((ShipBattleListDrawRowsObject *)draw.list)->field14 = (f32)x;
        ((ShipBattleListDrawRowsObject *)draw.list)->field18 = (f32)y;
        draw.field04 = -1.097f;
        draw.field08 = 1.0f;
        draw.flags = 0;
        draw.mode = 0;
        draw.field14 = 1.0f;
        draw.field18 = 1.0f;
        ship_draw_sprite_group_context_f4(&draw);
    } else {
        s32 value = ((ShipPartySlotMarkerDrawInfo *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))->value_14[index];

        if (value < 10) {
            offset = 0x16;
        } else if (value < 100) {
            offset = 0x1C;
        } else if (value < 1000) {
            offset = 0x21;
        } else if (value < 10000) {
            offset = 0x26;
        } else {
            offset = 0x2C;
        }

        if (slot_index >= 0 && slot_index < 4) {
            text_x = 0x96;
            text_y = 0x1A7 - (slot_index << 5);
        } else {
            text_x = 0x244;
            text_y = 0x1A7 - ((slot_index - 4) << 5);
        }
        text.x_00 = text_x + offset;
        text.y_02 = text_y;
        text.value_04 = ((ShipPartySlotMarkerDrawInfo *)TASK_SLOT0(*(SkiesTask * *)&ship_party_panel))->value_14[index];
        text.scale = -1.097f;
        text.zero = 1.0f;
        ship_draw_right_aligned_number(&text, 0xB);
    }
}

/* --- 0x8012FE2C: position a slot's object and submit its record --- */

/*
 * ship_party_slot_object_place: position a slot's object and submit its record.
 *
 * Game: derives the coordinates from the slot index and submits the record.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_party_slot_object_place(int slot_index_wide) { s8 slot_index = (s8)slot_index_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 x;
    s16 y;
    ShipPartySlotObjectPlaceRecord *record;
    ShipListCursorPairDrawEvent arg;

    if (slot_index >= 0 && slot_index < 4) {
        x = 3;
        y = 0x1A5 - (slot_index << 5);
    } else {
        x = 0x1AC;
        y = 0x1A5 - ((slot_index - 4) << 5);
    }

    record = (*(ShipPartySlotObjectPlaceState * *)&ship_party_panel)->field28;
    arg.list = record->field00;
    ((ShipBattleListDrawRowsObject *)arg.list)->field14 = (f32)x;
    ((ShipBattleListDrawRowsObject *)arg.list)->field18 = (f32)y;
    arg.field04 = -1.3f;
    arg.field08 = 1.0f;
    arg.flags = 0;
    arg.mode = 0;
    arg.field14 = 1.0f;
    arg.field18 = 1.0f;
    ship_draw_sprite_group_context_f4(&arg);
}

/* --- 0x8012FF08: test whether the rank panel is in modes 13 to 16 --- */

/* Returns 1 while the ship_rank_panel panel's mode byte (payload +1) is
 * 13, 14, 15 or 16. */
/*
 * ship_rank_panel_in_modes_13_16: test whether the rank panel is in modes 13 to 16.
 *
 * Game: reads the mode byte of the ship_rank_panel payload.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_rank_panel_in_modes_13_16(void) {
    u32 kind = ((ShipRankPanelInModes1316Payload *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->kind;
    s32 signed_kind = (s8)kind;

    if (signed_kind == 13) {
        goto matched;
    }

    /* 14 or 15. */
    if ((u8)(kind - 14) <= 1) {
        goto matched;
    }

    if (signed_kind == 16) {
        goto matched;
    }

    goto failed;

matched:
    return 1;

failed:
    return 0;
}

/* --- 0x8012FF48: set the rank panel's row count --- */

/*
 * Departure from the decomp: the
 * resource table (task slot 1 of ship_rank_panel, ship_rank_panel_task) is an array of host
 * pointers, as ship_rank_panel_payload_init and ship_rank_panel_draw_row_markers index it; the decomp's raw
 * `*(void **)(table + 0x10)` stores at retail byte offsets, which on the host overlap
 * one another, so they are written as that array's elements 0x00 / 4 .. 0x18 / 4.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Stores the panel's row count (payload +0x94) and loads its four resources, from
 * ship_hud_sprites2 for three rows, else from ship_hud_sprites3.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Stores the panel's row count (payload +0x94) and loads its four
 * resources, from ship_hud_sprites2 for three rows, else from ship_hud_sprites3. */
void ship_rank_panel_set_row_count(int count_wide) {
    s8 count = (s8)count_wide; /* skies: narrowed on entry, as on PowerPC */
    (*(ShipRankPanelSetRowCountState * *)&ship_rank_panel)->field_24[0x94] = count;

    if (count == 3) {
        (*(ShipRankPanelSetRowCountState * *)&ship_rank_panel)->field_28[0x00 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x64);
        (*(ShipRankPanelSetRowCountState * *)&ship_rank_panel)->field_28[0x10 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x68);
        (*(ShipRankPanelSetRowCountState * *)&ship_rank_panel)->field_28[0x18 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x84);
        (*(ShipRankPanelSetRowCountState * *)&ship_rank_panel)->field_28[0x04 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x83);
    } else {
        (*(ShipRankPanelSetRowCountState * *)&ship_rank_panel)->field_28[0x00 / 4] = sprite_file_find_group(ship_hud_sprites3, 0x64);
        (*(ShipRankPanelSetRowCountState * *)&ship_rank_panel)->field_28[0x10 / 4] = sprite_file_find_group(ship_hud_sprites3, 0x68);
        (*(ShipRankPanelSetRowCountState * *)&ship_rank_panel)->field_28[0x18 / 4] = sprite_file_find_group(ship_hud_sprites3, 0x84);
        (*(ShipRankPanelSetRowCountState * *)&ship_rank_panel)->field_28[0x04 / 4] = sprite_file_find_group(ship_hud_sprites3, 0x83);
    }
}

/* --- 0x80130040: recolour the panel and publish its eight words --- */

/* Recolour the panel (ship_rank_panel_colours_all), then copy the eight cached words at
   payload +0xC8..+0xE4 into the published block at +0xA8..+0xC4. */
/*
 * ship_rank_panel_recolour_and_publish: recolour the panel and publish its eight words.
 *
 * Game: turns the eight selection words into colours (ship_rank_panel_colours_all) and publishes them.
 * In: none.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_rank_panel_recolour_and_publish(void) {
    ship_rank_panel_colours_all();

    *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xA8) = *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xC8);
    *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xAC) = *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xCC);
    *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xB0) = *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xD0);
    *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xB4) = *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xD4);
    *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xB8) = *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xD8);
    *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xBC) = *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xDC);
    *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xC0) = *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xE0);
    *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xC4) = *(u32 *)(((u8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xE4);
}

/* --- 0x801300E0: cache eight words and publish the selected suffix --- */

/*
 * ship_rank_panel_cache_words: cache eight words and publish the selected suffix.
 *
 * Game: stores them at the payload and copies the words the state byte +0x94 selects.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_rank_panel_cache_words(u32 *words) {
    s32 start;
    s32 i;
    s32 dst_offset;

    *(u32 *)(((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xC8) = words[0];
    *(u32 *)(((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xCC) = words[1];
    *(u32 *)(((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xD0) = words[2];
    *(u32 *)(((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xD4) = words[3];
    *(u32 *)(((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xD8) = words[4];
    *(u32 *)(((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xDC) = words[5];
    *(u32 *)(((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xE0) = words[6];
    *(u32 *)(((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel)) + 0xE4) = words[7];

    start = ((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))[0x94];
    i = start;
    dst_offset = start * 4;
    for (; i < 8; dst_offset += 4, i++) {
        s8 *field_24 = ((s8 *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel));

        *(u32 *)(field_24 + 0xA8 + dst_offset) =
            *(u32 *)(field_24 + 0xC8 + ((i - start) * 4));
    }
}

/* --- 0x80130264: copy an eight-word selection block into the panel and apply it --- */

/*
 * ship_rank_panel_set_selection_block: copy an eight-word selection block into the panel and apply it.
 *
 * Game: as titled.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_rank_panel_set_selection_block(const u32 *source) {
    ((Destination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[0] = source[0];
    ((Destination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[1] = source[1];
    ((Destination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[2] = source[2];
    ((Destination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[3] = source[3];
    ((Destination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[4] = source[4];
    ((Destination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[5] = source[5];
    ((Destination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[6] = source[6];
    ((Destination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[7] = source[7];
    ship_rank_panel_colours_from_values();
}

/* --- 0x80130304: store the current selection in the panel --- */

/*
 * ship_rank_panel_set_selection: store the current selection in the panel.
 *
 * Game: sign-extends the byte and stores it in the payload.
 * In: the selection.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_rank_panel_set_selection(int selection_wide) { s8 selection = (s8)selection_wide; /* skies: narrowed on entry, as on PowerPC */
    ((SelectionPayload *)TASK_SLOT0(*(SkiesTask* *)&ship_rank_panel))->selection = selection;
}

/* --- 0x80130318: test the panel's flag --- */

/*
 * ship_rank_panel_flag_set: test the panel's flag.
 *
 * Game: returns whether the payload flag is non-zero.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
u32 ship_rank_panel_flag_set(void) {
    return ((ShipRankPanelFlagSetSelectionPayload *)TASK_SLOT0(*(SkiesTask* *)&ship_rank_panel))->active != 0;
}

/* --- 0x80130338: set the panel payload's mode byte +1 (the byte ship_rank_panel_run switches on) --- */

/* Set the panel payload's mode byte +1 (the byte ship_rank_panel_run switches on). */
void ship_rank_panel_set_mode(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *state = ship_rank_panel;

    if (state != 0) {
        ((u8 *)TASK_SLOT0(state))[1] = value;
    }
}

/* --- 0x80130350: set the panel payload's byte 0 --- */

/* Set the panel payload's byte 0: 1 hides the panel, 0 lets ship_rank_panel_run
   draw it. */
void ship_rank_panel_set_byte0(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *state = ship_rank_panel;

    if (state != 0) {
        ((u8 *)TASK_SLOT0(state))[0] = value;
    }
}

/* --- 0x80130368: ask the panel task to finish --- */

/* Ask the panel task to finish: state 2 leads to 0xFF and the end flag
   in ship_rank_panel_task. */
void ship_rank_panel_request_finish(void) {
    /* task state byte +0x19 */
    (*(unsigned char * *)&ship_rank_panel)[0x19] = 2;
}

/* --- 0x80130378: create the panel task and its 0xE8-byte payload --- */

/* Create the panel task (callback ship_rank_panel_task) under the root task and
   give it a 0xE8-byte payload, initially hidden (byte 0 = 1). */
/*
 * ship_rank_panel_create_task: create the panel task and its 0xE8-byte payload.
 *
 * Game: creates the ship_rank_panel_task task into ship_rank_panel and allocates the payload.
 * In: none.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_rank_panel_create_task(void) {
    ship_rank_panel = ((SkiesTask * (*)(void *, ShipRankPanelCreateTaskCallback))task_set_task)(task_layer4, ship_rank_panel_task);
    /* stored before the task pointer is null-tested (retail order) */
    TASK_SLOT0(ship_rank_panel) = arena_allocate_tracked(0xE8);

    if (ship_rank_panel != 0) {
        ((u8 *)TASK_SLOT0(ship_rank_panel))[0] = 1;
    }
}

/* --- 0x801303D0: rank panel task callback --- */

/*
 * Departure from the decomp: the resource
 * table is task slot 1 of ship_rank_panel, retail +0x28, which the host header (task.h)
 * puts at +0x30; the decomp's `u8 pad0[0x28]` put it at +0x28, on slot 0 (the panel
 * payload its readers take there). The table holds seven sprite groups as host
 * pointers, as ship_rank_panel_payload_init and ship_rank_panel_draw_row_markers index it, so it is allocated at seven host
 * pointers instead of retail's 0x1C bytes, which the stores overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * States 0/0xFE load the seven panel resources and the 2x4 rank icon table
 * ship_rank_icons; state 1 runs ship_rank_panel_run each frame; state 2 goes to 0xFF, which
 * sets the task's kill flag.
 */

/* Panel task callback: states 0/0xFE load the seven panel resources and the
   2x4 rank icon table ship_rank_icons; state 1 runs ship_rank_panel_run each frame;
   state 2 -> 0xFF; 0xFF sets the task end flag. */
void ship_rank_panel_task(ShipRankPanelTaskState *task) {
    void *item;

    switch (task->mode) {
    case 0:
    case 0xFE:
        /* seven resource handles from table ship_hud_sprites2 */
        (*(ShipRankPanelTaskGlobal * *)&ship_rank_panel)->field_28 = arena_allocate_tracked(7 * sizeof(void *));

        item = sprite_file_find_group(ship_hud_sprites2, 0x64);
        (*(ShipRankPanelTaskGlobal * *)&ship_rank_panel)->field_28[0] = item;
        item = sprite_file_find_group(ship_hud_sprites2, 0x66);
        (*(ShipRankPanelTaskGlobal * *)&ship_rank_panel)->field_28[2] = item;
        item = sprite_file_find_group(ship_hud_sprites2, 0x67);
        (*(ShipRankPanelTaskGlobal * *)&ship_rank_panel)->field_28[5] = item;
        item = sprite_file_find_group(ship_hud_sprites2, 0x65);
        (*(ShipRankPanelTaskGlobal * *)&ship_rank_panel)->field_28[3] = item;
        item = sprite_file_find_group(ship_hud_sprites2, 0x68);
        (*(ShipRankPanelTaskGlobal * *)&ship_rank_panel)->field_28[4] = item;
        item = sprite_file_find_group(ship_hud_sprites2, 0x83);
        (*(ShipRankPanelTaskGlobal * *)&ship_rank_panel)->field_28[1] = item;
        item = sprite_file_find_group(ship_hud_sprites2, 0x84);
        (*(ShipRankPanelTaskGlobal * *)&ship_rank_panel)->field_28[6] = item;

        /* the argument is unused by ship_rank_panel_payload_init */
        ship_rank_panel_payload_init(item);

        /* rank icons: row 0 from ship_hud_sprites2, row 1 from ship_hud_sprites3 */
        ship_rank_icons[0] = sprite_file_find_group(ship_hud_sprites2, 0x84);
        ship_rank_icons[1] = sprite_file_find_group(ship_hud_sprites2, 0x85);
        ship_rank_icons[2] = sprite_file_find_group(ship_hud_sprites2, 0x86);
        ship_rank_icons[3] = sprite_file_find_group(ship_hud_sprites2, 0x87);
        ship_rank_icons[4] = sprite_file_find_group(ship_hud_sprites3, 0x84);
        ship_rank_icons[5] = sprite_file_find_group(ship_hud_sprites3, 0x85);
        ship_rank_icons[6] = sprite_file_find_group(ship_hud_sprites3, 0x86);
        ship_rank_icons[7] = sprite_file_find_group(ship_hud_sprites3, 0x87);
        task->mode = 1;
        break;
    case 1:
        /* ship_rank_panel_run always returns 1, so only ship_rank_panel_request_finish ends state 1 */
        if (ship_rank_panel_run() == 0) {
            task->mode = 2;
        }
        break;
    case 2:
        task->mode = 0xFF;
        break;
    case 0xFF:
        /* task end flag */
        task->flags |= 0x40;
        break;
    }
}
