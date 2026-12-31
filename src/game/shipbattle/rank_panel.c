/*
 * rank_panel: the rank panel and the choice grid's cells..
 */

#include "guest.h"
#include "panel_task.h"
#include "sprite.h"
#include "battle_bar_art.h"

typedef signed char s8;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;

typedef struct ShipRankPanelRunState {
    s8 done_00;
    s8 mode_01;
    u8 pad_02[2];
    s32 counter_04;
    s8 flags_08;
    u8 pad_09[0x43];
    f32 left_4C[8];
    f32 right_6C[8];
    f32 value_8C;
    f32 value_90;
    s8 count_94;
    u8 pad_95[3];
    f32 rate_98;
    f32 step_9C;
    f32 step_A0;
    u8 pad_A4[4];
    u32 current_A8[8];
    u32 target_C8[8];
} ShipRankPanelRunState;

typedef struct ShipRankPanelRunObject {
    void *resources_00[7];
} ShipRankPanelRunObject;

typedef struct ShipRankPanelRunGlobal {
    u8 pad_00[0x24];
    ShipRankPanelRunState *state_24;
    ShipRankPanelRunObject *object_28;
} ShipRankPanelRunGlobal;

typedef struct ShipRankPanelColoursFromValuesDestination {
    unsigned char pad_00[0x0C];
    u32 values_0C[8];
    u32 colors_2C[8];
    unsigned char pad_4C[0x48];
    s8 start_94;
} ShipRankPanelColoursFromValuesDestination;

typedef struct ShipRankPanelColoursAllDestination {
    u8 pad_00[0x0C];
    u32 values_0C[8];
    u32 colors_2C[8];
} ShipRankPanelColoursAllDestination;

typedef union ShipRankPanelDrawEntriesStateByte {
    u8 raw;
    s8 signed_value;
} ShipRankPanelDrawEntriesStateByte;

typedef struct ShipRankPanelDrawEntriesPayload {
    u8 pad_00;
    ShipRankPanelDrawEntriesStateByte state_01;
    u8 pad_02[0xA2];
    s16 selection_A4;
} ShipRankPanelDrawEntriesPayload;

typedef struct ShipRankPanelDrawEntriesState {
    u8 pad_00[0x24];
    ShipRankPanelDrawEntriesPayload *payload_24;
    void **resources_28;
} ShipRankPanelDrawEntriesState;

typedef struct ShipRankPanelDrawEntriesResource {
    u8 pad_00[0x14];
    f32 field_14;
} ShipRankPanelDrawEntriesResource;

typedef struct ShipRankPanelDrawEntriesDrawArg {
    void *list;
    f32 field_04;
    f32 field_08;
    u32 flags;
    u32 mode;
    f32 field_14;
    f32 field_18;
} ShipRankPanelDrawEntriesDrawArg;

typedef struct ShipRankPanelDrawRowMarkersChild {
    u8 pad_00[0x14];
    u32 color_14;
} ShipRankPanelDrawRowMarkersChild;

typedef struct ShipRankPanelDrawRowMarkersPayload {
    u8 pad_00;
    ShipRankPanelDrawEntriesStateByte state_01;
    u8 pad_02[6];
    s8 mask_08;
    u8 pad_09[0x23];
    u32 colors_2C[8];
    f32 scale_x_4C[8];
    f32 scale_y_6C[8];
    f32 x_8C;
    f32 y_90;
    s8 count_94;
    u8 pad_95[0x13];
    s32 kinds_A8[8];
} ShipRankPanelDrawRowMarkersPayload;

typedef struct ShipRankPanelDrawRowMarkersState {
    u8 pad_00[0x24];
    ShipRankPanelDrawRowMarkersPayload *payload_24;
    SpriteGroup **resources_28;
} ShipRankPanelDrawRowMarkersState;

typedef struct ShipRankPanelDrawRowMarkersDrawArg {
    SpriteGroup *resource_00;
    f32 x_04;
    f32 y_08;
    u32 flags_0C;
    u32 mode_10;
    f32 scale_x_14;
    f32 scale_y_18;
} ShipRankPanelDrawRowMarkersDrawArg;

typedef struct ShipRankPanelPayloadInitPayload {
    u8 pad_00;
    u8 mode_01;
    u8 pad_02[2];
    u32 field_04;
    s8 state_08;
    u8 pad_09[0x23];
    u32 color_2C;
    u32 color_30;
    u32 color_34;
    u32 color_38;
    u32 color_3C;
    u32 color_40;
    u32 color_44;
    u32 color_48;
    f32 value_4C;
    f32 value_50;
    f32 value_54;
    f32 value_58;
    f32 value_5C;
    f32 value_60;
    f32 value_64;
    f32 value_68;
    f32 value_6C;
    f32 value_70;
    f32 value_74;
    f32 value_78;
    f32 value_7C;
    f32 value_80;
    f32 value_84;
    f32 value_88;
    f32 value_8C;
    f32 value_90;
    s8 setting_94;
    f32 value_98;
    f32 value_9C;
    f32 value_A0;
    s16 selection_A4;
} ShipRankPanelPayloadInitPayload;

typedef struct ShipRankPanelPayloadInitState {
    u8 pad_00[0x24];
    ShipRankPanelPayloadInitPayload *payload_24;
    void **resources_28;
} ShipRankPanelPayloadInitState;

typedef struct Payload {
    char pad_00[0xAE];
    s8 mode_AE;
} Payload;

typedef struct ResourcePair {
    void *first_00;
    void *second_04;
} ResourcePair;

typedef struct Task {
    char pad_00[0x24];
    Payload *payload_24;
    ResourcePair *resources_28;
} Task;

typedef struct ShipChoiceGridSetCellValueEntryTable {
    unsigned char pad0[0x89];
    unsigned char values[1][4];
} ShipChoiceGridSetCellValueEntryTable;

typedef struct ShipChoiceGridSetSlotAndRowCommand {
    s8 row;
    s8 column;
    s8 slot;
    u8 value;
    u8 row_value;
} ShipChoiceGridSetSlotAndRowCommand;

typedef struct ShipChoiceGridSetSlotAndRowTable {
    u8 pad_00[9];
    u8 slot_values[8][4][4];
    u8 row_values[1][4];
} ShipChoiceGridSetSlotAndRowTable;

typedef struct ShipGridPanelTaskAssetPair {
    void *field_0;
    void *field_4;
} ShipGridPanelTaskAssetPair;

typedef struct ShipGridPanelTaskState {
    unsigned char pad[0x24];
    signed char *field_24;
    ShipGridPanelTaskAssetPair *field_28;
} ShipGridPanelTaskState;

typedef struct ShipGridPanelTaskObject {
    unsigned char pad[0x18];
    u8 flags;
    u8 state;
} ShipGridPanelTaskObject;

_Static_assert(__builtin_offsetof(ShipRankPanelRunGlobal, object_28) == 0x30, "retail +0x28 is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(ShipChoiceGridSetCellValueEntryTable, values) == 0x89, "the row table is record +0x89");
_Static_assert(__builtin_offsetof(ShipChoiceGridSetSlotAndRowTable, slot_values) == 0x09, "the slot table is record +0x09");
_Static_assert(__builtin_offsetof(ShipChoiceGridSetSlotAndRowTable, row_values) == 0x89, "the row table is record +0x89");
_Static_assert(__builtin_offsetof(ShipGridPanelTaskState, field_28) == 0x30, "retail +0x28 is task slot 1, host +0x30 (task.h)");

extern void *ship_rank_icons[][4];
extern u8 party_derived_stats[];
extern void *ship_hud_sprites2;
extern void *ship_hud_sprites3;
extern ShipRankPanelRunGlobal *ship_rank_panel;
extern unsigned char *ship_choice_grid;
extern void *task_layer4;

extern void ship_draw_sprite_group_context_f0(ShipRankPanelDrawEntriesDrawArg *arg);
extern void ship_grid_panel_draw_choice_icons(void);
extern void ship_grid_panel_draw_cells(void);
extern void ship_grid_panel_draw_two_entries(void);
extern void ship_grid_panel_reset_slots(void);
extern SpriteGroup *sprite_file_find_group(void *table, s32 index);
extern void *arena_allocate_tracked(int size);
extern SkiesTask *task_set_task(void *parent, void (*callback)(void *));

s32 ship_rank_panel_run(void);
void ship_rank_panel_colours_from_values(void);
void ship_rank_panel_colours_all(void);
void ship_rank_panel_draw_entries(void);
void ship_rank_panel_draw_row_markers(void);
void ship_rank_panel_payload_init(void *unused);
void ship_grid_panel_set_mode(int mode_wide);
void ship_grid_panel_set_selected_choice(int choice);
void ship_choice_grid_copy_kinds(unsigned char *kinds);
void ship_grid_panel_set_byte_03(int value);
void ship_grid_panel_set_byte_02(int value);
void ship_choice_grid_set_cell_value(int row_wide, int column_wide, int value_wide);
void ship_choice_grid_set_slot(int row_wide, int column_wide, int value_wide);
void ship_choice_grid_set_slot_and_row(ShipChoiceGridSetSlotAndRowCommand *command);
void ship_choice_grid_show_or_hide(int mode);
void ship_grid_panel_request_finish(void);
void ship_grid_panel_create_task(void);
void ship_grid_panel_task(ShipGridPanelTaskObject *task);

/* --- 0x801305E4: run the rank panel --- */

/*
 * Departure from the decomp: the resource table
 * (task slot 1 of ship_rank_panel, ship_rank_panel_task) is an array of host pointers, as
 * ship_rank_panel_payload_init and ship_rank_panel_draw_row_markers index it, so the rank icon the decomp stores at the
 * table's retail +0x18 goes to element 0x18 / 4 instead of host +0x18 (element 3).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Steps the panel's mode machine: the bars slide in and out, the targets are copied
 * to the current values, and modes 0xD..0x10 cycle the rank icon (ship_rank_icons, row by
 * the row count) before refreshing the panel (ship_rank_panel_colours_all).
 */

static inline void copy_targets(void)
{
    ship_rank_panel->state_24->current_A8[0] = ship_rank_panel->state_24->target_C8[0];
    ship_rank_panel->state_24->current_A8[1] = ship_rank_panel->state_24->target_C8[1];
    ship_rank_panel->state_24->current_A8[2] = ship_rank_panel->state_24->target_C8[2];
    ship_rank_panel->state_24->current_A8[3] = ship_rank_panel->state_24->target_C8[3];
    ship_rank_panel->state_24->current_A8[4] = ship_rank_panel->state_24->target_C8[4];
    ship_rank_panel->state_24->current_A8[5] = ship_rank_panel->state_24->target_C8[5];
    ship_rank_panel->state_24->current_A8[6] = ship_rank_panel->state_24->target_C8[6];
    ship_rank_panel->state_24->current_A8[7] = ship_rank_panel->state_24->target_C8[7];
}

static inline void advance_bars(void)
{
    s32 i;

    for (i = 0; i < ship_rank_panel->state_24->count_94; i++) {
        ship_rank_panel->state_24->left_4C[i] += ship_rank_panel->state_24->step_A0;
    }
    for (i = ship_rank_panel->state_24->count_94; i < ship_rank_panel->state_24->count_94 * 2; i++) {
        ship_rank_panel->state_24->right_6C[i] += ship_rank_panel->state_24->step_9C;
    }
}

s32 ship_rank_panel_run(void)
{
    ShipRankPanelRunGlobal *global = ship_rank_panel;
    ShipRankPanelRunState *state = global->state_24;
    s32 count = state->count_94;
    s32 row = count - 3;
    s32 i;
    s32 third;

    switch (state->mode_01) {
    case 0:
        state->counter_04 = 0;
        break;
    case 0xA:
        state->rate_98 = (f32)(count * 25) / 12.0f;
        ship_rank_panel->state_24->step_9C = 0.16666667f;
        ship_rank_panel->state_24->step_A0 = 0.0f;
        if (ship_rank_panel != 0) {
            ship_rank_panel->state_24->mode_01 = 0xB;
        }
    case 0xB:
        ship_rank_panel->state_24->counter_04++;
        ship_rank_panel->state_24->value_8C -= ship_rank_panel->state_24->rate_98;
        third = ship_rank_panel->state_24->counter_04 / 3;
        if (ship_rank_panel->state_24->counter_04 % 3 == 0) {
            ship_rank_panel->state_24->flags_08 &= ~(1 << (third - 1));
        }
        if (ship_rank_panel->state_24->counter_04 < 12) {
            break;
        }
        if (ship_rank_panel != 0) {
            ship_rank_panel->state_24->mode_01 = 0xC;
        }
        ship_rank_panel->state_24->flags_08 = -1;
        ship_rank_panel->state_24->value_8C = 250.0f;
        ship_rank_panel->state_24->value_90 = 77.0f;
        for (i = 0; i < ship_rank_panel->state_24->count_94; i++) {
            ship_rank_panel->state_24->left_4C[i] = 1.0f;
            ship_rank_panel->state_24->right_6C[i] = 1.0f;
        }
        for (i = ship_rank_panel->state_24->count_94; i < 8; i++) {
            ship_rank_panel->state_24->left_4C[i] = 1.0f;
            ship_rank_panel->state_24->right_6C[i] = 0.0f;
        }
        ship_rank_panel_colours_all();
        copy_targets();
        ship_rank_panel->state_24->counter_04 = 0;
        break;
    case 0xC:
        state->counter_04++;
        advance_bars();
        if (ship_rank_panel->state_24->counter_04 >= 6) {
            if (ship_rank_panel != 0) {
                ship_rank_panel->state_24->mode_01 = 0;
            }
            ship_rank_panel->state_24->counter_04 = 0;
        }
        break;
    case 0xD:
        global->object_28->resources_00[0x18 / 4] = ship_rank_icons[row][1];
        if (ship_rank_panel != 0) {
            ship_rank_panel->state_24->mode_01 = 0xE;
        }
        break;
    case 0xE:
        global->object_28->resources_00[0x18 / 4] = ship_rank_icons[row][2];
        if (ship_rank_panel != 0) {
            ship_rank_panel->state_24->mode_01 = 0xF;
        }
        break;
    case 0xF:
        global->object_28->resources_00[0x18 / 4] = ship_rank_icons[row][3];
        if (ship_rank_panel != 0) {
            ship_rank_panel->state_24->mode_01 = 0x10;
        }
        break;
    case 0x10:
        global->object_28->resources_00[0x18 / 4] = ship_rank_icons[row][0];
        if (ship_rank_panel != 0) {
            ship_rank_panel->state_24->mode_01 = 0;
        }
        ship_rank_panel_colours_all();
        copy_targets();
        break;
    }
    if (ship_rank_panel->state_24->done_00 == 0) {
        ship_rank_panel_draw_entries();
    }
    return 1;
}

/* --- 0x80130B64: turn a run of selection values into colours --- */

/*
 * ship_rank_panel_colours_from_values: turn a run of selection values into colours.
 *
 * Game: writes the destination colour table from the signed values.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_rank_panel_colours_from_values(void)
{
    s32 start;
    s32 i;

    start = ((ShipRankPanelColoursFromValuesDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->start_94;
    for (i = start; i < 8; i++) {
        switch (((ShipRankPanelColoursFromValuesDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[i - start]) {
        case 0:
            ((ShipRankPanelColoursFromValuesDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFF40DC40;
            break;
        case 4:
            ((ShipRankPanelColoursFromValuesDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFF40DCDC;
            break;
        case 1:
            ((ShipRankPanelColoursFromValuesDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFFDCDC40;
            break;
        case 5:
            ((ShipRankPanelColoursFromValuesDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFFDC7040;
            break;
        case 2:
            ((ShipRankPanelColoursFromValuesDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFFDC4040;
            break;
        case 3:
            ((ShipRankPanelColoursFromValuesDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0;
            break;
        default:
            ((ShipRankPanelColoursFromValuesDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFF40DC40;
            break;
        }
    }
}

/* --- 0x80130C6C: turn all eight selection values into colours --- */

/*
 * ship_rank_panel_colours_all: turn all eight selection values into colours.
 *
 * Game: walks the shared record's eight words.
 * In: none.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_rank_panel_colours_all(void)
{
    u32 i;

    for (i = 0; i < 8; i++) {
        switch (((ShipRankPanelColoursAllDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->values_0C[i]) {
        case 0:
            ((ShipRankPanelColoursAllDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFF40DC40;
            break;
        case 4:
            ((ShipRankPanelColoursAllDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFF40DCDC;
            break;
        case 1:
            ((ShipRankPanelColoursAllDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFFDCDC40;
            break;
        case 5:
            ((ShipRankPanelColoursAllDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFFDC7040;
            break;
        case 2:
            ((ShipRankPanelColoursAllDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFFDC4040;
            break;
        case 3:
            ((ShipRankPanelColoursAllDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0;
            break;
        default:
            ((ShipRankPanelColoursAllDestination *)TASK_SLOT0(*(SkiesTask * *)&ship_rank_panel))->colors_2C[i] = 0xFF40DC40;
            break;
        }
    }
}

/* --- 0x80130D30: draw the selection UI's seven entries --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_rank_panel_draw_entries: draw the selection UI's seven entries.
 *
 * Game: draws the special and state-dependent entries, then the rest.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_rank_panel_draw_entries(void) {
    ShipRankPanelDrawEntriesDrawArg arg;
    s32 i;

    for (i = 0; i < 7; i++) {
        switch (i) {
        case 2:
            ship_rank_panel_draw_row_markers();
            break;
        case 5:
            if ((*(ShipRankPanelDrawEntriesState * *)&ship_rank_panel)->payload_24->selection_A4 != -1) {
                arg.list = (*(ShipRankPanelDrawEntriesState * *)&ship_rank_panel)->resources_28[i];
                ((ShipRankPanelDrawEntriesResource *)arg.list)->field_14 =
                    (*(ShipRankPanelDrawEntriesState * *)&ship_rank_panel)->payload_24->selection_A4 * 25 + 251;
                arg.field_04 = 0.001f * (f32)i + (-1.2f);
                arg.field_08 = 1.0f;
                arg.flags = 0;
                arg.mode = 1;
                arg.field_14 = 1.0f;
                arg.field_18 = 1.0f;
                ship_draw_sprite_group_context_f0(&arg);
            }
            break;
        case 1:
            {
                u8 raw_state = (*(ShipRankPanelDrawEntriesState * *)&ship_rank_panel)->payload_24->state_01.raw;
                s8 state = (*(ShipRankPanelDrawEntriesState * *)&ship_rank_panel)->payload_24->state_01.signed_value;
                s32 disabled;

                if (state == 13 || (u8)(raw_state - 14) <= 1 || state == 16) {
                    disabled = 1;
                } else {
                    disabled = 0;
                }

                if (disabled == 0) {
                    arg.list = (*(ShipRankPanelDrawEntriesState * *)&ship_rank_panel)->resources_28[i];
                    arg.field_04 = 0.001f * (f32)i + (-1.2f);
                    arg.field_08 = 1.0f;
                    arg.flags = 0;
                    arg.mode = 0;
                    arg.field_14 = 1.0f;
                    arg.field_18 = 1.0f;
                    ship_draw_sprite_group_context_f0(&arg);
                }
            }
            break;
        case 6:
            arg.list = (*(ShipRankPanelDrawEntriesState * *)&ship_rank_panel)->resources_28[i];
            arg.field_04 = 0.001f * (f32)i + (-1.2f);
            arg.field_08 = 1.0f;
            arg.flags = 0;
            arg.mode = 0;
            arg.field_14 = 1.0f;
            arg.field_18 = 1.0f;
            break;
        case 3:
            break;
        case 0:
        case 4:
        default:
            arg.list = (*(ShipRankPanelDrawEntriesState * *)&ship_rank_panel)->resources_28[i];
            arg.field_04 = 0.001f * (f32)i + (-1.2f);
            arg.field_08 = 1.0f;
            arg.flags = 0;
            arg.mode = 0;
            arg.field_14 = 1.0f;
            arg.field_18 = 1.0f;
            break;
        }

        if ((u32)(i - 1) > 2 && i != 5) {
            ship_draw_sprite_group_context_f0(&arg);
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80130FB4: draw the rank panel's row markers --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the sprite
 * groups it draws (the panel's resource table, ship_rank_panel_task, and sprite_file_find_group's) are game
 * data at retail layout (src/game/include/sprite.h), so a group's entries word (+0x04) is a guest
 * address, read through HOST(); the decomp's view declared it a pointer, which put the
 * origin at host +0x1C/+0x20. The panel's task slots and resource table were already read
 * as the host header (task.h) and ship_rank_panel_set_row_count have them.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For each row shown (the second half only outside states 13 .. 16), draws the row
 * marker (table entry 2) tinted and scaled by the row's colour and scales, then the row's
 * kind icon (groups 0x7C .. 0x7E) when it has one (ship_draw_sprite_group_context_f0).
 */

void ship_rank_panel_draw_row_markers(void)
{
    ShipRankPanelDrawRowMarkersDrawArg arg;
    s32 i;
    s32 base_y;
    s32 x;
    ShipRankPanelDrawRowMarkersPayload *payload;
    f32 scale_y;
    f32 scale_x;

    base_y = (s16)(s32)(*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24->x_8C;
    x = (s32)(*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24->y_90;
    for (i = 0; i < (*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24->count_94 * 2; i++) {
        if (i >= (*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24->count_94) {
            u8 raw_state = (*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24->state_01.raw;
            s8 state = (*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24->state_01.signed_value;
            s32 disabled;

            if (state == 13 || (u8)(raw_state - 14) <= 1 || state == 16) {
                disabled = 1;
            } else {
                disabled = 0;
            }
            if (disabled == 1) {
                continue;
            }
        }
        if (((*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24->mask_08 & (1 << i)) == 0) {
            continue;
        }
        arg.resource_00 = (*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->resources_28[2];
        arg.resource_00->origin_x_14 = (f32)(base_y + i * 25);
        arg.resource_00->origin_y_18 = (f32)(s16)x;
        payload = (*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24;
        scale_x = payload->scale_x_4C[i];
        scale_y = payload->scale_y_6C[i];
        ((ShipRankPanelDrawRowMarkersChild *)HOST(arg.resource_00->entries_04))->color_14 = payload->colors_2C[i];
        arg.x_04 = -1.1980001f;
        arg.y_08 = 1.0f;
        arg.flags_0C = 0;
        arg.mode_10 = 0;
        arg.scale_x_14 = scale_x;
        arg.scale_y_18 = scale_y;
        ship_draw_sprite_group_context_f0(&arg);

        if ((*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24->kinds_A8[i] == 0) {
            continue;
        }
        switch ((*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24->kinds_A8[i]) {
        case 1:
            arg.resource_00 = sprite_file_find_group(ship_hud_sprites2, 0x7C);
            break;
        case 2:
            arg.resource_00 = sprite_file_find_group(ship_hud_sprites2, 0x7D);
            break;
        case 3:
            arg.resource_00 = sprite_file_find_group(ship_hud_sprites2, 0x7E);
            break;
        default:
            arg.resource_00 = sprite_file_find_group(ship_hud_sprites2, 0x7C);
            break;
        }
        arg.resource_00->origin_x_14 = (f32)(base_y + i * 25);
        arg.resource_00->origin_y_18 = (f32)(s16)x;
        payload = (*(ShipRankPanelDrawRowMarkersState * *)&ship_rank_panel)->payload_24;
        scale_x = payload->scale_x_4C[i];
        scale_y = payload->scale_y_6C[i];
        arg.x_04 = -1.1960001f;
        arg.y_08 = 1.0f;
        arg.flags_0C = 0;
        arg.mode_10 = 0;
        arg.scale_x_14 = scale_x;
        arg.scale_y_18 = scale_y;
        ship_draw_sprite_group_context_f0(&arg);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80131254: initialise the panel payload from the configuration --- */

/*
 * ship_rank_panel_payload_init: initialise the panel payload from the configuration.
 *
 * Game: picks the mode's resources into slots 0, 1, 4 and 6, fills the eight colour words with
 *   0xFF40DC40 and resets the state.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_rank_panel_payload_init(void *unused)
{
    (void)unused;
    if (((*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->setting_94 = party_derived_stats[0x2D4]) == 3) {
        (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->resources_28[0] = sprite_file_find_group(ship_hud_sprites2, 0x64);
        (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->resources_28[4] = sprite_file_find_group(ship_hud_sprites2, 0x68);
        (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->resources_28[6] = sprite_file_find_group(ship_hud_sprites2, 0x84);
        (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->resources_28[1] = sprite_file_find_group(ship_hud_sprites2, 0x83);
    } else {
        (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->resources_28[0] = sprite_file_find_group(ship_hud_sprites3, 0x64);
        (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->resources_28[4] = sprite_file_find_group(ship_hud_sprites3, 0x68);
        (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->resources_28[6] = sprite_file_find_group(ship_hud_sprites3, 0x84);
        (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->resources_28[1] = sprite_file_find_group(ship_hud_sprites3, 0x83);
    }
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->color_2C = 0xFF40DC40;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_4C = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_6C = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->color_30 = 0xFF40DC40;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_50 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_70 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->color_34 = 0xFF40DC40;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_54 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_74 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->color_38 = 0xFF40DC40;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_58 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_78 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->color_3C = 0xFF40DC40;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_5C = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_7C = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->color_40 = 0xFF40DC40;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_60 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_80 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->color_44 = 0xFF40DC40;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_64 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_84 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->color_48 = 0xFF40DC40;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_68 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_88 = 1.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->state_08 = -1;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_8C = 250.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_90 = 77.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->selection_A4 = 0;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->mode_01 = 0;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->field_04 = 0;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_98 = 0.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_9C = 0.0f;
    (*(ShipRankPanelPayloadInitState * *)&ship_rank_panel)->payload_24->value_A0 = 0.0f;
}

/* --- 0x80131500: record the grid panel's mode and install its resource pair --- */

/*
 * ship_grid_panel_set_mode: record the grid panel's mode and install its resource pair.
 *
 * Game: as titled.
 * In: the mode.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_grid_panel_set_mode(int mode_wide) { s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    (*(Task * *)&ship_choice_grid)->payload_24->mode_AE = mode;
    if (mode == 3) {
        (*(Task * *)&ship_choice_grid)->resources_28->first_00 = sprite_file_find_group(ship_hud_sprites2, 0x52);
        (*(Task * *)&ship_choice_grid)->resources_28->second_04 = sprite_file_find_group(ship_hud_sprites2, 0x53);
    } else {
        (*(Task * *)&ship_choice_grid)->resources_28->first_00 = sprite_file_find_group(ship_hud_sprites3, 0x52);
        (*(Task * *)&ship_choice_grid)->resources_28->second_04 = sprite_file_find_group(ship_hud_sprites3, 0x53);
    }
}

/* --- 0x80131598: set the grid panel's selected choice --- */

/*
 * Departure from the decomp: the
 * choice grid task ship_choice_grid has the host header (panel_task.h), so its record is
 * slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24, the
 * record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores the value in the grid record's byte +0xAD.
 */

/* Set the grid panel's selected choice (payload +0xAD). */
/*
 * ship_grid_panel_set_selected_choice: set the grid panel's selected choice.
 *
 * Game: stores the byte at payload +0xAD of ship_choice_grid; that choice draws larger.
 * In: the value.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_grid_panel_set_selected_choice(int choice) {
    unsigned char *inner = ((unsigned char *)PANEL_RECORD(ship_choice_grid));
    inner[0xAD] = choice;
}

/* --- 0x801315A8: copy four choice kinds into the choice grid --- */

/*
 * Departure from the decomp: the choice grid task ship_choice_grid has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24,
 * the record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Copies the four choice kinds into the grid record's +0xA9..+0xAC (-1 = no choice).
 */

/* Copy four choice kinds into the grid panel payload +0xA9..+0xAC
   (-1 = no choice). */
void ship_choice_grid_copy_kinds(unsigned char *kinds) {
    (((unsigned char *)PANEL_RECORD(ship_choice_grid)))[0xA9] = kinds[0];
    (((unsigned char *)PANEL_RECORD(ship_choice_grid)))[0xAA] = kinds[1];
    (((unsigned char *)PANEL_RECORD(ship_choice_grid)))[0xAB] = kinds[2];
    (((unsigned char *)PANEL_RECORD(ship_choice_grid)))[0xAC] = kinds[3];
}

/* --- 0x801315EC: set grid panel byte +3 --- */

/*
 * Departure from the decomp: the
 * choice grid task ship_choice_grid has the host header (panel_task.h), so its record is
 * slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24, the
 * record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores the value in the grid record's byte +0x03.
 */

/* Set grid panel payload byte +3. */
/*
 * ship_grid_panel_set_byte_03: set grid panel byte +3.
 *
 * Game: as titled.
 * In: the value.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_grid_panel_set_byte_03(int value) {
    unsigned char *inner = ((unsigned char *)PANEL_RECORD(ship_choice_grid));
    inner[3] = value;
}

/* --- 0x801315FC: set grid panel byte +2 --- */

/*
 * Departure from the decomp: the
 * choice grid task ship_choice_grid has the host header (panel_task.h), so its record is
 * slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24, the
 * record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores the value in the grid record's byte +0x02.
 */

/* Set grid panel payload byte +2 (menus pass 0 or 1). */
/*
 * ship_grid_panel_set_byte_02: set grid panel byte +2.
 *
 * Game: as titled; the command menus call it.
 * In: the value.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_grid_panel_set_byte_02(int value) {
    unsigned char *inner = ((unsigned char *)PANEL_RECORD(ship_choice_grid));
    inner[2] = value;
}

/* --- 0x8013160C: set a choice grid cell's value --- */

/*
 * Departure from the decomp: the choice
 * grid task ship_choice_grid has the host header (panel_task.h), so its record is slot 0
 * at host +0x28, where the decomp read it as eight bytes at raw +0x24, the record
 * pointer's low half and the slot before it (ship_grid_panel_set_byte_02 and ship_grid_panel_set_byte_03 read the same
 * record).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores the value in the record's 4-byte row table at +0x89, at [row][column].
 *
 * Its 8-bit parameters are taken as int and narrowed on entry, as the PowerPC callee
 * did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void ship_choice_grid_set_cell_value(int row_wide, int column_wide, int value_wide) {
    signed char row = (signed char)row_wide;
    signed char column = (signed char)column_wide;
    unsigned char value = (unsigned char)value_wide;
    ShipChoiceGridSetCellValueEntryTable *table = (ShipChoiceGridSetCellValueEntryTable *)PANEL_RECORD((*(void * *)&ship_choice_grid));
    table->values[(int)row][(int)column] = value;
}

/* --- 0x80131630: choice grid slot set --- */

/*
 * Departure from the decomp: the choice
 * grid task ship_choice_grid has the host header (panel_task.h), so its record is slot 0
 * at host +0x28, where the decomp read it as eight bytes at raw +0x24, the record
 * pointer's low half and the slot before it (as ship_choice_grid_set_cell_value did). The first ship
 * battle crashed here clearing its empty columns (ship_command_window_clear_empty_cells).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores the value in slots[row][column][0] of the record's 8x4x4 slot grid at +0x09.
 *
 * Its 8-bit parameters are taken as int and narrowed on entry, as the PowerPC callee
 * did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * ship_choice_grid_set_slot: sets the first byte of one slot of the choice grid.
 *
 * Game: marks a cell of the ship battle's command grid (inferred to be the turn grid: a
 *   row per crew member, a column per phase); ship_command_window_clear_empty_cells calls it to clear the empty
 *   columns.
 * In: row_wide, column_wide, value_wide (narrowed to 8 bits). Reads the choice grid task
 *   ship_choice_grid's record (slot 0).
 * Out: nothing.
 * Side effects: writes slots[row][column][0] of the record's 8x4x4 grid at +0x09.
 * Confirmed: the first ship battle's replay crashed here clearing the empty columns while
 *   it read slot 0 at raw +0x24 (PR #91; the development notes).
 */
void ship_choice_grid_set_slot(int row_wide, int column_wide, int value_wide) {
    signed char row = (signed char)row_wide;
    signed char column = (signed char)column_wide;
    unsigned char value = (unsigned char)value_wide;
    unsigned char *table = PANEL_RECORD((*(void * *)&ship_choice_grid));
    table[(int)row * 0x10 + (int)column * 4 + 9] = value;
}

/* --- 0x80131658: set a choice grid slot's value and its row value --- */

/*
 * Departure from the decomp: the choice grid task ship_choice_grid has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28, where the decomp read it twice as eight bytes at raw
 * +0x24, the record pointer's low half and the slot before it (ship_grid_panel_set_byte_02 and
 * ship_grid_panel_set_byte_03 read the same record).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores the command's value in the record's slot table at +0x09, at
 * [row][column][slot], then its row value in the row table at +0x89, at [row][column].
 */

void ship_choice_grid_set_slot_and_row(ShipChoiceGridSetSlotAndRowCommand *command) {
    s8 row = command->row;
    s8 column = command->column;
    s8 slot = command->slot;
    ShipChoiceGridSetSlotAndRowTable *table = (ShipChoiceGridSetSlotAndRowTable *)PANEL_RECORD((*(void * *)&ship_choice_grid));

    table->slot_values[row][column][slot] = command->value;
    table = (ShipChoiceGridSetSlotAndRowTable *)PANEL_RECORD((*(void * *)&ship_choice_grid));
    table->row_values[row][column] = command->row_value;
}

/* --- 0x801316B4: choice grid show/hide --- */

/*
 * Departure from the decomp: the choice
 * grid task ship_choice_grid has the host header (panel_task.h), so its record is slot 0
 * at host +0x28, where the decomp read it as eight bytes at raw +0x24 (as ship_choice_grid_set_cell_value
 * did).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets the record's byte 0: 1 hides the panel, 0 lets ship_grid_panel_task draw it.
 */

/*
 * ship_choice_grid_show_or_hide: shows or hides the choice grid panel.
 *
 * Game: hides or shows the ship battle's command grid panel (the same grid as
 *   ship_choice_grid_set_slot).
 * In: mode, 1 to hide, 0 to let ship_grid_panel_task draw it.
 * Out: nothing.
 * Side effects: writes byte 0 of ship_choice_grid's record (slot 0).
 * Confirmed: read from code; read slot 0 at raw +0x24 until the first ship battle's
 *   replay reached it (PR #91; the development notes).
 */
void ship_choice_grid_show_or_hide(int mode) {
    if ((*(void * *)&ship_choice_grid) != 0) {
        PANEL_RECORD((*(void * *)&ship_choice_grid))[0] = mode;
    }
}

/* --- 0x801316CC: ask the grid-panel task to finish (state byte +0x19 = 2) --- */

/* Ask the grid-panel task to finish (state byte +0x19 = 2). */
void ship_grid_panel_request_finish(void) {
    ship_choice_grid[0x19] = 2;
}

/* --- 0x801316DC: create the grid-panel task and its 0xB0-byte payload --- */

/* Create the grid-panel task (callback ship_grid_panel_task) with a 0xB0-byte
   payload, initially hidden (byte 0 = 1). */
/*
 * ship_grid_panel_create_task: create the grid-panel task and its 0xB0-byte payload.
 *
 * Game: creates the ship_grid_panel_task task into ship_choice_grid.
 * In: none.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_grid_panel_create_task(void) {
    (*(SkiesTask * *)&ship_choice_grid) = task_set_task(task_layer4, ship_grid_panel_task);
    TASK_SLOT0(*(SkiesTask * *)&ship_choice_grid) = arena_allocate_tracked(0xB0);

    if ((*(SkiesTask * *)&ship_choice_grid) != 0) {
        ((unsigned char *)TASK_SLOT0(*(SkiesTask * *)&ship_choice_grid))[0] = 1;
    }
}

/* --- 0x80131734: grid panel task callback --- */

/*
 * Departure from the decomp: the resource pair
 * (task slot 1) holds the two sprite groups sprite_file_find_group returns as host pointers, as its
 * readers ship_grid_panel_reset_slots, ship_grid_panel_set_mode, ship_grid_panel_draw_choice_icons and ship_grid_panel_draw_cells index it; the decomp
 * allocated retail's 8 bytes, which the two 8-byte host stores overran, so the block is
 * two pointers wide.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Grid-panel task callback: states 0/0xFE load the resource pair and reset
   the grid (ship_grid_panel_reset_slots); state 1 draws while payload byte 0 is 0;
   state 2 -> 0xFF; 0xFF sets the task end flag. */
void ship_grid_panel_task(ShipGridPanelTaskObject *task) {
    switch (task->state) {
        case 0:
        case 0xFE:
            (*(ShipGridPanelTaskState * *)&ship_choice_grid)->field_28 = arena_allocate_tracked(sizeof(ShipGridPanelTaskAssetPair));
            (*(ShipGridPanelTaskState * *)&ship_choice_grid)->field_28->field_0 = sprite_file_find_group(ship_hud_sprites2, 0x52);
            (*(ShipGridPanelTaskState * *)&ship_choice_grid)->field_28->field_4 = sprite_file_find_group(ship_hud_sprites2, 0x53);
            ship_grid_panel_reset_slots();
            task->state = 1;
            break;
        case 1:
            if ((*(ShipGridPanelTaskState * *)&ship_choice_grid)->field_24[0] == 0) {
                ship_grid_panel_draw_two_entries();
                ship_grid_panel_draw_cells();
                ship_grid_panel_draw_choice_icons();
                ship_bar_draw_on_grid(); /* skies: --battle-bar */
            }
            break;
        case 2:
            task->state = 0xFF;
            break;
        case 0xFF:
            /* task end flag */
            task->flags |= 0x40;
            break;
    }
}
