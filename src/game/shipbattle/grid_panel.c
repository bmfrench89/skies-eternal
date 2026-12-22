/*
 * grid_panel: the grid panel's choice icons and its reset..
 */

#include "guest.h"
#include "task.h"

typedef signed char s8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;

typedef struct ResourceChild {
    unsigned char pad_00[0x14];
    u32 color_14;
} ResourceChild;

typedef struct Resource {
    unsigned char pad_00[4];
    GuestPtr child_04; /* ResourceChild[] */
    s32 count_08;
    unsigned char pad_0C[8];
    f32 x_14;
    f32 y_18;
} Resource;

typedef struct Payload {
    unsigned char pad_00[2];
    s8 hide_markers_02;
    s8 row_03;
    f32 phase_04;
    s8 direction_08;
    s8 cells_09[8][4][4];
    s8 markers_89[8][4];
    s8 choices[4];
    s8 selected;
    s8 table_select_AE;
} Payload;

typedef struct State {
    unsigned char pad_00[0x24];
    Payload *payload_24;
    Resource **resources_28;
} State;

typedef struct DrawArg {
    Resource *resource_00;
    f32 x_04;
    f32 y_08;
    u32 flags_0C;
    u32 mode_10;
    f32 scale_x_14;
    f32 scale_y_18;
} DrawArg;

typedef struct ShipGridPanelDrawCellsPayload {
    unsigned char pad_00[2];
    s8 hide_markers_02;
    s8 row_03;
    f32 phase_04;
    s8 direction_08;
    s8 cells_09[8][4][4];
    s8 markers_89[8][4];
    unsigned char pad_A9[5];
    s8 table_select_AE;
} ShipGridPanelDrawCellsPayload;

typedef struct ShipGridPanelDrawCellsState {
    unsigned char pad_00[0x24];
    ShipGridPanelDrawCellsPayload *payload_24;
    Resource **resources_28;
} ShipGridPanelDrawCellsState;

typedef struct ShipGridPanelDrawTwoEntriesArg {
    void *list;
    f32 field_04;
    f32 field_08;
    u32 flags;
    u32 mode;
    f32 field_14;
    f32 field_18;
} ShipGridPanelDrawTwoEntriesArg;

typedef struct ShipGridPanelDrawTwoEntriesState {
    unsigned char pad_00[0x30];
    void **resources_28;
} ShipGridPanelDrawTwoEntriesState;

typedef struct {
    char unknown_00[0x24];
    s8 *data;
    void **resources;
} ShipGridPanelResetSlotsState;

typedef struct {
    s8 first, second, third, value;
} Defaults;

typedef struct {
    s8 row, column, slot;
    s8 value, row_value;
} SlotCommand;

typedef struct {
    s8 pad[9];
    s8 slots[8][4][4];
    s8 rows[8][4];
} Table;

_Static_assert(__builtin_offsetof(Resource, child_04) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(Resource, count_08) == 0x08, "a sprite group's count is retail +0x08 (sprite.h)");
_Static_assert(__builtin_offsetof(Resource, x_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");

extern u8 party_derived_stats[];
extern void *ship_hud_sprites2;
extern void *ship_hud_sprites3;
extern State *ship_choice_grid;
extern unsigned char *ship_third_panel;
extern void *task_layer4;
extern u32 sprite_group_draw_unblended;

extern void ship_draw_sprite_group_context_f0(DrawArg *arg);
extern void ship_third_panel_task(void *task);
extern Resource *sprite_file_find_group(void *bank, int id);
extern void *arena_allocate_tracked(int size);
extern SkiesTask *task_set_task(void *parent, void (*callback)(void *));

void ship_grid_panel_draw_choice_icons(void);
void ship_grid_panel_draw_cells(void);
void ship_grid_panel_draw_two_entries(void);
void ship_grid_panel_reset_slots(void);
void ship_third_panel_request_finish(void);
void ship_third_panel_create_task(void);

/* --- 0x80131820: draw the grid panel's choice icons --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * sprite groups it reads (the panel's resource pair, ship_grid_panel_task, and sprite_file_find_group's) are
 * game data at retail layout (src/game/include/sprite.h), so a group's entries word (+0x04) is a
 * 4-byte guest address; the decomp's view declared it a pointer, which moved the entry
 * count to host +0x10 and the origin to host +0x1C/+0x20. The panel's task slots and
 * resource pair were already read as the host header (task.h) and ship_grid_panel_reset_slots have them.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Places the choice icons after the two header groups (their entry counts set the
 * column) and draws each set choice (groups 0x72 .. 0x77), the selected one at full
 * scale (ship_draw_sprite_group_context_f0).
 */

void ship_grid_panel_draw_choice_icons(void)
{
    DrawArg arg;
    f32 base_x;
    f32 base;
    s8 i;

    {
        State *state = ship_choice_grid;
        Resource **resources = state->resources_28;

        base_x = 0.0001f;
        base_x = base_x * (resources[0]->count_08 + resources[1]->count_08) + (-1.2f);
    }
    base = 0.0002f + base_x;
    for (i = 0; i < 4; ++i) {
        s8 kind = ship_choice_grid->payload_24->choices[i];
        Resource *resource;
        float scale;

        if (kind == -1) {
            continue;
        }
        switch (kind) {
        case 0:
            resource = sprite_file_find_group(ship_hud_sprites2, 0x72);
            break;
        case 1:
            resource = sprite_file_find_group(ship_hud_sprites2, 0x73);
            break;
        case 2:
            resource = sprite_file_find_group(ship_hud_sprites2, 0x74);
            break;
        case 3:
            resource = sprite_file_find_group(ship_hud_sprites2, 0x75);
            break;
        case 4:
            resource = sprite_file_find_group(ship_hud_sprites2, 0x76);
            break;
        case 5:
            resource = sprite_file_find_group(ship_hud_sprites2, 0x77);
            break;
        default:
            resource = sprite_file_find_group(ship_hud_sprites2, 0x72);
            break;
        }
        resource->x_14 = 216.0f;
        resource->y_18 = (float)(i * 25 + 109);
        scale = i == ship_choice_grid->payload_24->selected ? 1.0f : 0.5f;
        arg.resource_00 = resource;
        arg.x_04 = base;
        arg.y_08 = 1.0f;
        arg.flags_0C = 0;
        arg.mode_10 = 0;
        arg.scale_x_14 = scale;
        arg.scale_y_18 = 1.0f;
        ship_draw_sprite_group_context_f0(&arg);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80131A04: draw the grid panel's cells and markers --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the sprite groups it reads (the panel's resource pair, ship_grid_panel_task, and sprite_file_find_group's)
 * are game data at retail layout (src/game/include/sprite.h), so a group's entries word (+0x04)
 * is a guest address, read through HOST(); the decomp's view declared it a pointer, which
 * moved the entry count to host +0x10 and the origin to host +0x1C/+0x20. The panel's
 * task slots and resource pair were already read as the host header (task.h) and
 * ship_grid_panel_reset_slots have them.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Steps the marker pulse, then for each grid cell draws its layers' icons (groups 0x54
 * .. 0x8B; group 0x63 with sprite_group_draw_unblended set) and its marker (group 0x6C, tinted by the
 * marker kind), then, unless hidden, the row cursor (group 0x6F/0x70 of ship_hud_sprites2 or
 * ship_hud_sprites3 by the table select) (ship_draw_sprite_group_context_f0).
 */

void ship_grid_panel_draw_cells(void)
{
    DrawArg arg;
    f32 base_x;
    f32 marker_x;
    s8 row;
    s8 column;
    s8 layer;

    {
        ShipGridPanelDrawCellsState *state = (*(ShipGridPanelDrawCellsState * *)&ship_choice_grid);
        ShipGridPanelDrawCellsPayload *payload = state->payload_24;
        Resource **resources = state->resources_28;

        base_x = 0.0001f *
                     (resources[0]->count_08 + resources[1]->count_08) +
                 (-1.2f);
        payload->phase_04 +=
            (0.54f * payload->direction_08) / 15.0f;
    }

    if ((*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->phase_04 < 0.16f ||
        0.7f < (*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->phase_04) {
        (*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->direction_08 *= -1;
        (*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->phase_04 +=
            (0.54f * (*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->direction_08) /
            15.0f;
    }

    marker_x = 0.0004f + base_x;

    for (row = 0; row < 8; row++) {
        for (column = 0; column < 4; column++) {
            s8 marker = (*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->markers_89[row][column];

            for (layer = 0; layer < 4; layer++) {
                s8 cell = (*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->cells_09[row][column][layer];
                Resource *resource;

                if (cell == -1) {
                    continue;
                }

                switch (cell) {
                case 0: resource = sprite_file_find_group(ship_hud_sprites2, 0x54); break;
                case 1: resource = sprite_file_find_group(ship_hud_sprites2, 0x55); break;
                case 2: resource = sprite_file_find_group(ship_hud_sprites2, 0x56); break;
                case 3: resource = sprite_file_find_group(ship_hud_sprites2, 0x57); break;
                case 4: resource = sprite_file_find_group(ship_hud_sprites2, 0x58); break;
                case 5: resource = sprite_file_find_group(ship_hud_sprites2, 0x59); break;
                case 6: resource = sprite_file_find_group(ship_hud_sprites2, 0x5B); break;
                case 7: resource = sprite_file_find_group(ship_hud_sprites2, 0x5A); break;
                case 8: resource = sprite_file_find_group(ship_hud_sprites2, 0x5C); break;
                case 9: resource = sprite_file_find_group(ship_hud_sprites2, 0x5D); break;
                case 10: resource = sprite_file_find_group(ship_hud_sprites2, 0x5E); break;
                case 11: resource = sprite_file_find_group(ship_hud_sprites2, 0x5F); break;
                case 12: resource = sprite_file_find_group(ship_hud_sprites2, 0x60); break;
                case 13: resource = sprite_file_find_group(ship_hud_sprites2, 0x61); break;
                case 14: resource = sprite_file_find_group(ship_hud_sprites2, 0x62); break;
                case 15: resource = sprite_file_find_group(ship_hud_sprites2, 0x71); break;
                case 16: resource = sprite_file_find_group(ship_hud_sprites2, 0x63); break;
                case 17: resource = sprite_file_find_group(ship_hud_sprites2, 0x78); break;
                case 18: resource = sprite_file_find_group(ship_hud_sprites2, 0x79); break;
                case 19: resource = sprite_file_find_group(ship_hud_sprites2, 0x7F); break;
                case 20: resource = sprite_file_find_group(ship_hud_sprites2, 0x80); break;
                case 21: resource = sprite_file_find_group(ship_hud_sprites2, 0x81); break;
                case 22: resource = sprite_file_find_group(ship_hud_sprites2, 0x89); break;
                case 23: resource = sprite_file_find_group(ship_hud_sprites2, 0x8A); break;
                case 24: resource = sprite_file_find_group(ship_hud_sprites2, 0x8B); break;
                case 25: resource = sprite_file_find_group(ship_hud_sprites2, 0x88); break;
                default: resource = sprite_file_find_group(ship_hud_sprites2, 0x54); break;
                }

                resource->x_14 = (f32)(row * 25 + 250);
                resource->y_18 = (f32)(column * 25 + 109);
                arg.resource_00 = resource;
                arg.x_04 = 0.0001f * (f32)layer + base_x;
                arg.y_08 = 1.0f;
                arg.flags_0C = 0;
                arg.mode_10 = 0;
                arg.scale_x_14 = 1.0f;
                arg.scale_y_18 = 1.0f;

                if (resource == sprite_file_find_group(ship_hud_sprites2, 0x63)) {
                    sprite_group_draw_unblended = 1;
                }
                ship_draw_sprite_group_context_f0(&arg);
                sprite_group_draw_unblended = 0;
            }

            if (marker != -1) {
                Resource *resource = sprite_file_find_group(ship_hud_sprites2, 0x6C);
                u32 color;
                f32 phase;

                switch (marker) {
                case 1:
                    color = 0x28808040;
                    phase = 1.0f;
                    break;
                case 2:
                    color = 0xB4404080;
                    phase = 1.0f;
                    break;
                case 0:
                    color = 0xB4808040;
                    phase = (*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->phase_04;
                    break;
                default:
                    color = 2;
                    phase = 1.0f;
                    break;
                }

                resource->x_14 = (f32)(row * 25 + 250);
                resource->y_18 = (f32)(column * 25 + 109);
                ((ResourceChild *)HOST(resource->child_04))->color_14 = color;
                arg.resource_00 = resource;
                arg.x_04 = marker_x;
                arg.y_08 = 1.0f;
                arg.flags_0C = 0;
                arg.mode_10 = 1;
                arg.scale_x_14 = 1.0f;
                arg.scale_y_18 = phase;
                ship_draw_sprite_group_context_f0(&arg);
            }
        }
    }

    if ((*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->hide_markers_02 == 0) {
        Resource *resource;

        if ((*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->table_select_AE == 3) {
            resource = sprite_file_find_group(ship_hud_sprites2, 0x6F);
        } else {
            resource = sprite_file_find_group(ship_hud_sprites3, 0x6F);
        }
        {
            f32 one = 1.0f;
            f32 depth = -1.1f;

            resource->x_14 = 235.0f;
            resource->y_18 =
                (f32)((*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->row_03 * 25 + 114);
            arg.resource_00 = resource;
            arg.x_04 = depth;
            arg.y_08 = one;
            arg.flags_0C = 0;
            arg.mode_10 = 0;
            arg.scale_x_14 = one;
            arg.scale_y_18 = one;
            ship_draw_sprite_group_context_f0(&arg);
        }

        {
            f32 phase = (*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->phase_04;

            if ((*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->table_select_AE == 3) {
                resource = sprite_file_find_group(ship_hud_sprites2, 0x70);
            } else {
                resource = sprite_file_find_group(ship_hud_sprites3, 0x70);
            }

            {
                f32 one = 1.0f;
                f32 depth = -1.0998f;

                resource->x_14 = 230.0f;
                resource->y_18 =
                    (f32)((*(ShipGridPanelDrawCellsState * *)&ship_choice_grid)->payload_24->row_03 * 25 + 109);
                arg.resource_00 = resource;
                arg.x_04 = depth;
                arg.y_08 = one;
                arg.flags_0C = 0;
                arg.mode_10 = 1;
                arg.scale_x_14 = one;
                arg.scale_y_18 = phase;
                ship_draw_sprite_group_context_f0(&arg);
            }
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80132128: draw the grid panel's two shared entries --- */

/*
 * ship_grid_panel_draw_two_entries: draw the grid panel's two shared entries.
 *
 * Game: builds a draw record for each and calls ship_draw_sprite_group_context_f0.
 * In: none.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_grid_panel_draw_two_entries(void) {
    s32 i;
    ShipGridPanelDrawTwoEntriesArg arg;

    for (i = 0; i < 2; i++) {
        arg.list = (*(ShipGridPanelDrawTwoEntriesState * *)&ship_choice_grid)->resources_28[i];
        arg.field_04 = -1.2f;
        arg.field_08 = 1.0f;
        arg.flags = 0;
        arg.mode = 0;
        arg.field_14 = 1.0f;
        arg.field_18 = 1.0f;
        ship_draw_sprite_group_context_f0(&arg);
    }
}

/* --- 0x801321DC: reset grid slots, command defaults, and the selected resource pair --- */

/* Reset grid slots, command defaults, and the selected resource pair. */
static inline void set_command(Defaults *command) {
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0xa9] = command->first;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0xaa] = command->second;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0xab] = command->third;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0xac] = command->value;
}
static inline void set_slot(SlotCommand *command) {
    s8 row = command->row, column = command->column, slot = command->slot;
    Table *table = (Table *)(*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data;
    table->slots[row][column][slot] = command->value;
    table = (Table *)(*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data;
    table->rows[row][column] = command->row_value;
}

void ship_grid_panel_reset_slots(void) {
    s8 row, column, slot;
    Defaults defaults;
    Defaults *command = &defaults;
    SlotCommand slot_command;
    for (row = 0; row < 8; row++)
        for (column = 0; column < 4; column++)
            for (slot = 0; slot < 4; slot++) {
                slot_command.row = row;
                slot_command.column = column;
                slot_command.slot = slot;
                slot_command.value = -1;
                slot_command.row_value = -1;
                set_slot(&slot_command);
            }
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[2] = 0;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[3] = 0;
    *(float *)((*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data + 4) = 0.7f;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[8] = -1;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0x29] = 0;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0x91] = 0;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0xd] = 4;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0x8a] = 1;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0x21] = 10;
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0x8f] = 2;
    command->first = command->second = command->third = 0;
    command->value = -1;
    set_command(command);
    (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0xad] = 0;
    if (((*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->data[0xae] = party_derived_stats[0x2d4]) == 3) {
        (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->resources[0] = sprite_file_find_group(ship_hud_sprites2, 0x52);
        (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->resources[1] = sprite_file_find_group(ship_hud_sprites2, 0x53);
    } else {
        (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->resources[0] = sprite_file_find_group(ship_hud_sprites3, 0x52);
        (*(ShipGridPanelResetSlotsState * *)&ship_choice_grid)->resources[1] = sprite_file_find_group(ship_hud_sprites3, 0x53);
    }
}

/* --- 0x801323F0: ask the third panel task (ship_third_panel) to finish (state byte +0x19 = 2) --- */

/* Ask the third panel task (ship_third_panel) to finish (state byte +0x19 = 2). */
void ship_third_panel_request_finish(void) {
    ship_third_panel[0x19] = 2;
}

/* --- 0x80132400: create the third status panel task --- */

/*
 * Departure from the decomp: the
 * panel record is ship_third_panel_draw's host view (four member slots with host texture
 * pointers, see ship_third_panel_task), 0xB0 host bytes, so it is allocated at that size instead
 * of retail's 0x7C, which the host slots overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header) and Decision 0010 (private
 * payloads).
 *
 * Creates the panel task (callback ship_third_panel_task) with its record, initially hidden
 * (byte 0 = 1).
 */

/* Create the third panel task (callback ship_third_panel_task) with its record,
   initially hidden (byte 0 = 1). */
void ship_third_panel_create_task(void) {
    (*(SkiesTask * *)&ship_third_panel) = task_set_task(task_layer4, ship_third_panel_task);
    TASK_SLOT0(*(SkiesTask * *)&ship_third_panel) = arena_allocate_tracked(0xB0); /* sizeof(ShipThirdPanelTaskRecordView) on the host */

    if ((*(SkiesTask * *)&ship_third_panel) != 0) {
        ((unsigned char *)TASK_SLOT0(*(SkiesTask * *)&ship_third_panel))[0] = 1;
    }
}
