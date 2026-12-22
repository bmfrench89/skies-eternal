/*
 * sailing_panel: the sailing panel and title panel, and the world map's explored flags..
 */

#include "guest.h"
#include "panel_task.h"
#include "vec3f.h"

typedef signed char s8;
typedef signed int s32;
typedef unsigned char u8;
typedef float f32;
typedef unsigned int u32;
typedef unsigned short u16;

typedef struct SailingPanelStepRecord {
    u8 mode_00;
    s8 hidden_01;
    s8 state_02;
    u8 pad_03;
    f32 current_x_04;
    f32 current_y_08;
    u8 pad_0C[0x1C];
    s8 phase_28;
} SailingPanelStepRecord;

typedef struct SailingPanelStepOwner {
    u8 pad_00[0x24];
    SailingPanelStepRecord *record_24;
} SailingPanelStepOwner;

typedef struct SailingPanelDrawSprite {
    u8 pad_00[0x14];
    u32 color_14;
} SailingPanelDrawSprite;

typedef struct SailingPanelDrawItem {
    u8 pad_00[4];
    GuestPtr sprite_04;
    u8 pad_08[0x0C];
    f32 x_14;
    f32 y_18;
} SailingPanelDrawItem;

typedef struct SailingPanelDrawArg {
    SailingPanelDrawItem *list;
    f32 x;
    f32 y;
    u32 flags;
    u32 mode;
    f32 scale_x;
    f32 scale_y;
} SailingPanelDrawArg;

typedef struct SailingPanelDrawRecord {
    s8 visible_00;
    u8 pad_01[3];
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x14];
    f32 position_20;
    u8 pad_24[8];
    f32 speed_2C;
    u8 pad_30[4];
    f32 level_34;
} SailingPanelDrawRecord;

typedef struct SailingPanelDrawOwner {
    u8 pad_00[0x24];
    SailingPanelDrawRecord *record_24;
    SailingPanelDrawItem **items_28;
} SailingPanelDrawOwner;

typedef struct SailingPanelStepGaugeRecord {
    u8 pad_00[0x20];
    f32 position_20;
    f32 base_24;
    u8 phase_28;
    u8 pad_29[3];
    f32 speed_2C;
    f32 swing_30;
    f32 level_34;
} SailingPanelStepGaugeRecord;

typedef struct SailingPanelStepGaugeOwner {
    u8 pad_00[0x24];
    SailingPanelStepGaugeRecord *record_24;
} SailingPanelStepGaugeOwner;

typedef struct GridDesc {float origin_x,origin_y,scale_x,scale_y,wrap_x,wrap_y;} GridDesc;

typedef struct WorldMapGridCellAtGridDesc {
    float origin_x;
    float origin_y;
    float scale_x;
    float scale_y;
    float wrap_x;
    float wrap_y;
} WorldMapGridCellAtGridDesc;

typedef struct GridCoord {
    float x;
    float y;
} GridCoord;

typedef struct WorldMapMarkCellsExploredGrid {
    f32 origin_x;
    f32 origin_y;
    f32 scale_x;
    f32 scale_y;
    f32 wrap_x;
    f32 wrap_y;
} WorldMapMarkCellsExploredGrid;

typedef struct WorldMapMarkCellsExploredCell {
    s32 x;
    s32 y;
} WorldMapMarkCellsExploredCell;

_Static_assert(__builtin_offsetof(SailingPanelDrawItem, x_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");
_Static_assert(sizeof(SailingPanelDrawItem) == 0x1C, "a sprite group is 0x1C bytes (sprite.h)");
_Static_assert(__builtin_offsetof(SailingPanelDrawOwner, record_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SailingPanelDrawOwner, items_28) == 0x30, "task slot 1 is at host +0x30 (task.h)");

extern char world_map_set_explored_grid_message1[];
extern char world_map_set_explored_grid_message2[];
extern u8 sailing_panel_group0[];
extern u8 sailing_panel_speed_gauge[];
extern u8 sailing_panel_group2[];
extern u8 sailing_panel_group3[];
extern u8 sailing_panel_group4[];
extern GridDesc worldmap_cell_grids[3];
extern u16 worldmap_zoom1_reveal_mask[];
extern s8 script_byte_variables[];
extern u32 event_flag_bits[];
extern u8 *sailing_panel_node;
extern void *task_layer4;

extern s32 interpolation_step_two_axis(f32 *interpolation);
extern void interpolation_target_set_six(f32 *interpolation, f32 x, f32 y);
extern void sprite_group_draw_slot1(SailingPanelDrawArg *arg);
extern void debug_print_compiled_out(char *format, ...);
extern void *arena_allocate_tracked(unsigned int size);
extern void *task_set_task(void *parent, void (*callback)(void));
extern float math_round_toward_zero(float value);

s32 sailing_panel_step(void);
void sailing_panel_draw(void);
int sailing_panel_step_gauge(int mode);
void sailing_panel_task(u8 *self);
void sailing_panel_request_close(void);
void sailing_panel_create_task(int value_wide);
void sailing_panel_set_step_kind(int value_wide);
void world_map_transfer_explored_cells(u32 target,int source,u32 *bits);
void world_map_set_explored_grid(u32 index);
void world_map_grid_cell_at(int *output, WorldMapGridCellAtGridDesc *desc, float x, float y);
void world_map_mark_cells_explored(WorldMapMarkCellsExploredCell *cell, Vec3f *position);
int world_map_reveal_cells_under_ship(void *position);

/* --- 0x8016C888: step the sailing panel --- */

/*
 * sailing_panel_step: step the sailing panel.
 *
 * Game: one frame of the world map's sailing panel (sailing_panel_node): by its state slides in (4) or
 *   out (5), waits for the slide (6), shows or hides at once (7, 8); then steps its
 *   gauge (sailing_panel_step_gauge) and draws the panel unless it is hidden.
 * In: none.
 * Out: 1, always.
 * Side effects: writes the panel record; calls sailing_panel_draw.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 sailing_panel_step(void) {
    SailingPanelStepOwner *owner = (*(SailingPanelStepOwner * *)&sailing_panel_node);
    SailingPanelStepRecord *record = owner->record_24;

    switch (record->state_02) {
    case 10:
        break;
    case 4:
        if (owner != 0) {
            record->hidden_01 = 0;
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_x_04 = 0.0f;
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_y_08 = 80.0f;
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            interpolation_target_set_six(&(*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_x_04, 0.0f, 0.0f);
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->state_02 = 6;
        }
        break;
    case 5:
        if (owner != 0) {
            record->hidden_01 = 0;
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_x_04 = 0.0f;
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_y_08 = 0.0f;
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            interpolation_target_set_six(&(*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_x_04, 0.0f, 80.0f);
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->state_02 = 6;
        }
        break;
    case 6:
        if (interpolation_step_two_axis(&record->current_x_04) == 1) {
            if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
                (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->state_02 = 10;
            }
        }
        break;
    case 7:
        if (owner != 0) {
            record->hidden_01 = 0;
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_x_04 = 0.0f;
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_y_08 = 0.0f;
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->state_02 = 10;
        }
        break;
    case 8:
        if (owner != 0) {
            record->hidden_01 = 1;
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_x_04 = 0.0f;
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->current_y_08 = 0.0f;
        }
        if ((*(SailingPanelStepOwner * *)&sailing_panel_node) != 0) {
            (*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->state_02 = 10;
        }
        break;
    }
    sailing_panel_step_gauge((*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->phase_28);
    if ((*(SailingPanelStepOwner * *)&sailing_panel_node)->record_24->hidden_01 == 0) {
        sailing_panel_draw();
    }
    return 1;
}

/* --- 0x8016CAB4: draw the sailing panel's five sprite groups --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the groups are the sky HUD's retail data (SpriteGroup, sprite.h; curated as
 * words in config/data_layouts.json), so a group's entries word (+0x04) is a guest
 * address (guest.h), read through HOST(); the decomp's 8-byte pointer there moved the
 * origin it moves to host +0x1C. The task's record and group array stay where the
 * decomp's own declaration puts them (host +0x28 and +0x30, panel_task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * For each group shifts its origin by the record's position for the draw (group 3 also
 * by the record's +0x20), scales group 1 by the speed and group 2 by the level, whose
 * first entry's alpha byte becomes 255 x level, draws it when the record is visible
 * (sprite_group_draw_slot1) and restores the origin.
 */

/* A sprite group (SpriteGroup, sprite.h) in the sky HUD data: retail layout, its
 * entries word (+0x04) a guest address. */

void sailing_panel_draw(void)
{
    SailingPanelDrawArg arg;
    SailingPanelDrawOwner *owner;
    SailingPanelDrawSprite *sprite;
    f32 saved_x;
    f32 saved_y;
    s32 i;

    for (i = 0; i < 5; i++) {
        owner = (*(SailingPanelDrawOwner * *)&sailing_panel_node);
        arg.list = owner->items_28[i];
        saved_x = arg.list->x_14;
        saved_y = arg.list->y_18;
        if (i == 3) {
            arg.list->x_14 = owner->record_24->position_20 + (owner->record_24->x_04 + saved_x);
        } else {
            arg.list->x_14 = owner->record_24->x_04 + saved_x;
        }
        arg.list->y_18 = (*(SailingPanelDrawOwner * *)&sailing_panel_node)->record_24->y_08 + (*(SailingPanelDrawOwner * *)&sailing_panel_node)->items_28[i]->y_18;
        arg.x = 0.01f * (f32)i + (-1.3f);
        arg.y = 1.0f;
        arg.flags = 0;
        arg.mode = 0;
        if (i == 1) {
            arg.scale_x = (*(SailingPanelDrawOwner * *)&sailing_panel_node)->record_24->speed_2C;
            arg.scale_y = 1.0f;
        } else if (i == 2) {
            arg.scale_x = 1.0f;
            arg.scale_y = (*(SailingPanelDrawOwner * *)&sailing_panel_node)->record_24->level_34;
            sprite = (SailingPanelDrawSprite *)HOST(arg.list->sprite_04);
            sprite->color_14 &= ~0xFF000000;
            sprite->color_14 |= (u32)(s32)(255.0f * (*(SailingPanelDrawOwner * *)&sailing_panel_node)->record_24->level_34) << 24;
        } else {
            arg.scale_x = 1.0f;
            arg.scale_y = 1.0f;
        }
        switch ((*(SailingPanelDrawOwner * *)&sailing_panel_node)->record_24->visible_00) {
        case 0:
            break;
        case 1:
            sprite_group_draw_slot1(&arg);
            break;
        case 2:
            break;
        }
        arg.list->x_14 = saved_x;
        arg.list->y_18 = saved_y;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8016CCD8: step the sailing panel's gauge --- */

/*
 * sailing_panel_step_gauge: step the sailing panel's gauge.
 *
 * Game: moves the panel's gauge by its phase: 1 drops it 3 a frame until below -5, 2 holds, 3
 *   raises it 1 a frame back to 0, 0 follows the base value (capped at 194) at brightness 0.24,
 *   and between 165 and 194 phase 4 pulses the brightness between 0.24 and 0.7.
 * In: mode (the phase).
 * Out: mode.
 * Side effects: writes the record's position (+0x20), phase (+0x28), speed (+0x2C), swing (+0x30)
 *   and level (+0x34).
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   gauge measures has not been seen in a run
 */
int sailing_panel_step_gauge(int mode) {
    SailingPanelStepGaugeOwner *owner = (*(SailingPanelStepGaugeOwner * *)&sailing_panel_node);
    SailingPanelStepGaugeRecord *record = owner->record_24;
    f32 level;

    switch (mode) {
    case 1:
        record->level_34 = 1.0f;
        record->speed_2C = 0.5f;
        record->position_20 -= 3.0f;
        if (record->position_20 < -5.0f) {
            (*(SailingPanelStepGaugeOwner * *)&sailing_panel_node)->record_24->phase_28 = 2;
        }
        break;
    case 2:
        record->level_34 = 1.0f;
        record->speed_2C = 0.5f;
        break;
    case 3:
        record->level_34 = 1.0f;
        record->speed_2C = 0.5f;
        record->position_20 += 1.0f;
        if (record->position_20 >= 0.0f) {
            (*(SailingPanelStepGaugeOwner * *)&sailing_panel_node)->record_24->phase_28 = 0;
        }
        break;
    case 0:
        if (165.0f < record->position_20 && record->position_20 < 194.0f) {
            record->level_34 = 0.69f;
            (*(SailingPanelStepGaugeOwner * *)&sailing_panel_node)->record_24->phase_28 = 4;
        } else {
            record->level_34 = 0.24f;
        }
        record->speed_2C = 1.0f;
        record = (*(SailingPanelStepGaugeOwner * *)&sailing_panel_node)->record_24;
        record->position_20 = record->base_24;
        if (record->position_20 > 194.0f) {
            record->position_20 = 194.0f;
        }
        break;
    case 4:
        if (165.0f >= record->position_20) {
            record->level_34 = 0.24f;
            (*(SailingPanelStepGaugeOwner * *)&sailing_panel_node)->record_24->phase_28 = 0;
        } else {
            level = record->level_34 + (0.46f * record->swing_30) / 10.0f;
            if (level < 0.24f || 0.7f < level) {
                record->swing_30 *= -1.0f;
                level += (0.46f * record->swing_30) / 10.0f;
            }
            record->level_34 = level;
        }
        record->speed_2C = 1.0f;
        record = (*(SailingPanelStepGaugeOwner * *)&sailing_panel_node)->record_24;
        record->position_20 = record->base_24;
        if (record->position_20 > 194.0f) {
            record->position_20 = 194.0f;
        }
        break;
    }
    return mode;
}

/* --- 0x8016CED8: sailing panel task callback --- */

/*
 * Departure from the decomp: the sailing
 * panel task sailing_panel_node has the host header (panel_task.h), so its record is slot 0
 * at host +0x28, where the decomp read it as eight bytes at raw +0x24, the record
 * pointer's low half and the slot before it; its sprite-group array is slot 1 at host
 * +0x30, where the decomp stored it at raw +0x28, over the record pointer's high half.
 * The group array holds five host pointers, so it is allocated at 5 * sizeof(void *)
 * instead of 0x14.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * State 0 (and 0xFE) allocates the group array and, for variant 1, fills it with the
 * five sprite groups of the sky HUD data, then runs; state 1 steps the panel
 * (sailing_panel_step) and closes it when done; 0xFF retires the task.
 */

void sailing_panel_task(u8 *self) {
    switch (self[0x19]) {
    case 0:
    case 0xFE:
        ((SkiesTask *)sailing_panel_node)->slots[1] = arena_allocate_tracked(5 * sizeof(void *));

        switch ((signed char)(((u8 *)PANEL_RECORD(sailing_panel_node)))[0]) {
        case 0:
            break;
        case 1:
            PANEL_GROUPS(sailing_panel_node)[0] = sailing_panel_group0;
            PANEL_GROUPS(sailing_panel_node)[1] = sailing_panel_speed_gauge;
            PANEL_GROUPS(sailing_panel_node)[2] = sailing_panel_group2;
            PANEL_GROUPS(sailing_panel_node)[3] = sailing_panel_group3;
            PANEL_GROUPS(sailing_panel_node)[4] = sailing_panel_group4;
            break;
        case 2:
            break;
        case 3:
            break;
        default:
            break;
        }

        self[0x19] = 1;
        break;
    case 1:
        if (sailing_panel_step() == 0) {
            self[0x19] = 2;
        }
        break;
    case 2:
        self[0x19] = 0xFF;
        break;
    case 0xFF:
        self[0x18] |= 0x40;
        if (sailing_panel_node != 0) {
            sailing_panel_node = 0;
        }
        break;
    }
}

/* --- 0x8016D01C: requests close of the title panel task (state 2) --- */

/* Requests close of the title panel task (state 2). */
void sailing_panel_request_close(void) {
    unsigned char *state = sailing_panel_node;

    if (state != 0) {
        state[0x19] = 2;
    }
}

/* --- 0x8016D034: create the sailing panel task --- */

/*
 * Departure from the decomp: the sailing
 * panel task sailing_panel_node has the host header (panel_task.h), so its record is slot 0
 * at host +0x28, where the decomp stored and read it as eight bytes at raw +0x24, the
 * record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Its 8-bit parameter is taken as int and narrowed on entry, as the PowerPC callee did
 * (Decision 0013).
 *
 * Creates the panel task sailing_panel_node with a 0x38-byte record (slot 0) and sets its
 * position, done flag, variant and the mode-1 constants.
 */

void sailing_panel_create_task(int value_wide) {
    signed char value = (signed char)value_wide;
    sailing_panel_node = task_set_task(task_layer4, sailing_panel_task);
    ((SkiesTask *)sailing_panel_node)->slots[0] = arena_allocate_tracked(0x38);

    if (sailing_panel_node != 0) {
        float initial = 0.0f;

        *(float *)(((u8 *)PANEL_RECORD(sailing_panel_node)) + 0x04) = initial;
        *(float *)(((u8 *)PANEL_RECORD(sailing_panel_node)) + 0x08) = initial;
    }

    if (sailing_panel_node != 0) {
        (((u8 *)PANEL_RECORD(sailing_panel_node)))[1] = 1;
    }

    if (sailing_panel_node != 0) {
        (((u8 *)PANEL_RECORD(sailing_panel_node)))[0] = value;
    }

    switch (value) {
    case 0:
        break;
    case 1:
        {
            const float finalValue = 0.24f;
            const float modeValue = 1.0f;

            *(float *)(((u8 *)PANEL_RECORD(sailing_panel_node)) + 0x30) = modeValue;
            *(float *)(((u8 *)PANEL_RECORD(sailing_panel_node)) + 0x2C) = modeValue;
            *(float *)(((u8 *)PANEL_RECORD(sailing_panel_node)) + 0x34) = finalValue;
        }
        break;
    case 2:
        break;
    default:
        break;
    }
}

/* --- 0x8016D114: set the sailing panel's step kind --- */

/*
 * Departure from the decomp: the
 * sailing panel task sailing_panel_node has the host header (panel_task.h), so its record is
 * slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24, the
 * record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Its 8-bit parameter is taken as int and narrowed on entry, as the PowerPC callee did
 * (Decision 0013).
 *
 * Sets the record's step kind (+0x02) while the panel exists.
 */

/* Sets the title panel's step kind (+0x02). */
void sailing_panel_set_step_kind(int value_wide) {
    unsigned char value = (unsigned char)value_wide;
    unsigned char *state = sailing_panel_node;

    if (state != 0) {
        unsigned char *child = ((unsigned char *)PANEL_RECORD(state));
        child[2] = value;
    }
}

/* --- 0x8016D12C: carry the explored cells over to another map grid --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
static inline void mark(int x,int y)
{
    u32 bit;
    if((u32)x<14 && (u32)y<12){bit=x+14*y+0x520;event_flag_bits[bit/32]|=1U<<(bit%32);}
}
static inline void masked_mark(int x,int y)
{
    /* Caller permits only grid0->grid1 here; all sampled coordinates fit. */
    if(worldmap_zoom1_reveal_mask[y] & (1U<<x))mark(x,y);
}
static inline int selected(u32 *bits,int index)
{return (bits[index/32] & (1U<<(index%32)))!=0;}
/*
 * world_map_transfer_explored_cells: carry the explored cells over to another map grid.
 *
 * Game: the explored-sky map is a 14 by 12 grid of cells (flags 0x520 to 0x5C7), and the game has
 *   three grids of different extent (worldmap_cell_grids). For every explored cell of the old grid this
 *   marks the cell of the new grid under its centre and under four points an eighth of a cell
 *   out, so the explored area keeps its shape when the map grows. Going to grid 1 only marks
 *   cells the mask worldmap_zoom1_reveal_mask allows.
 * In: target, source (grid numbers), bits (the 168 old cells).
 * Out: none.
 * Side effects: sets flags 0x520 + cell.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_map_transfer_explored_cells(u32 target,int source,u32 *bits)
{
    int i;
    GridDesc *to;
    GridDesc *from;
    float dx;
    float dy;
    int center[2];
    int corner[2];
    float x;
    float right;
    float top;
    float bottom;

    from=&worldmap_cell_grids[source];
    to=&worldmap_cell_grids[target];
    dx=from->scale_x/8.0f;
    dy=from->scale_y/8.0f;
    i=0;
    if(target==1){
        for(;i<168;i++)if(selected(bits,i)){
            float col;
            float row;
            float y;

            col=i%14;row=i/14;
            x=from->origin_x+(0.5f+col)*from->scale_x;
            y=from->origin_y+(0.5f+row)*from->scale_y;
            world_map_grid_cell_at(center,to,x,y);masked_mark(center[0],center[1]);
            right=x+dx;top=y+dy;
            world_map_grid_cell_at(corner,to,right,top);
            if(((u32)corner[0]<14 && (u32)corner[1]<12 && center[0]!=corner[0]) || center[1]!=corner[1])masked_mark(corner[0],corner[1]);
            x=x-dx;
            world_map_grid_cell_at(corner,to,x,top);
            if(((u32)corner[0]<14 && (u32)corner[1]<12 && center[0]!=corner[0]) || center[1]!=corner[1])masked_mark(corner[0],corner[1]);
            bottom=y-dy;
            world_map_grid_cell_at(corner,to,right,bottom);
            if(((u32)corner[0]<14 && (u32)corner[1]<12 && center[0]!=corner[0]) || center[1]!=corner[1])masked_mark(corner[0],corner[1]);
            world_map_grid_cell_at(corner,to,x,bottom);
            if(((u32)corner[0]<14 && (u32)corner[1]<12 && center[0]!=corner[0]) || center[1]!=corner[1])masked_mark(corner[0],corner[1]);
        }
    }else{
        for(;i<168;i++)if(selected(bits,i)){
            float col;
            float row;
            float y;
            col=i%14;row=i/14;
            x=from->origin_x+(0.5f+col)*from->scale_x;
            y=from->origin_y+(0.5f+row)*from->scale_y;
            world_map_grid_cell_at(center,to,x,y);mark(center[0],center[1]);
            right=x+dx;top=y+dy;
            world_map_grid_cell_at(corner,to,right,top);
            if(center[0]!=corner[0] || center[1]!=corner[1])mark(corner[0],corner[1]);
            x=x-dx;
            world_map_grid_cell_at(corner,to,x,top);
            if(center[0]!=corner[0] || center[1]!=corner[1])mark(corner[0],corner[1]);
            bottom=y-dy;
            world_map_grid_cell_at(corner,to,right,bottom);
            if(center[0]!=corner[0] || center[1]!=corner[1])mark(corner[0],corner[1]);
            world_map_grid_cell_at(corner,to,x,bottom);
            if(center[0]!=corner[0] || center[1]!=corner[1])mark(corner[0],corner[1]);
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8016D904: switch the explored map to a larger grid --- */

/*
 * world_map_set_explored_grid: switch the explored map to a larger grid.
 *
 * Game: a script command's helper for the moments the world map grows: with the grid number
 *   (script_byte_variables +0x30) and the request both 0 it clears the explored cells; a request above the
 *   current grid, and below 3, copies the explored cells out, clears them, and re-marks them in
 *   the new grid (world_map_transfer_explored_cells). Going back to a smaller grid is refused.
 * In: index (the new grid, 0 to 2).
 * Out: none.
 * Side effects: rewrites flags 0x520 to 0x5C7 and the grid number.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_map_set_explored_grid(u32 index)
{
    u32 words[6];
    s32 current;
    s32 i;
    u32 set;

    current = script_byte_variables[0x30];
    if (current == 0 && index == 0) {
        i = 0;
        do {
            event_flag_bits[(u32)(0x520 + i) >> 5] &= ~(1U << ((u32)(0x520 + i) & 0x1F));
            i++;
        } while (i < 0xA8);
        return;
    }
    if ((u32)current >= index) {
        debug_print_compiled_out(world_map_set_explored_grid_message1, current, index);
        return;
    }
    if (index >= 3) {
        debug_print_compiled_out(world_map_set_explored_grid_message2, index);
        return;
    }
    i = 0;
    do {
        set = event_flag_bits[(u32)(0x520 + i) >> 5] & (1U << ((u32)(0x520 + i) & 0x1F));
        set = (u32)(-set | set) >> 31;
        if (set) {
            words[i / 32] |= 1 << (i % 32);
        } else {
            words[i / 32] &= ~(1 << (i % 32));
        }
        i++;
    } while (i < 0xA8);
    i = 0;
    do {
        event_flag_bits[(u32)(0x520 + i) >> 5] &= ~(1U << ((u32)(0x520 + i) & 0x1F));
        i++;
    } while (i < 0xA8);
    world_map_transfer_explored_cells(index, current, words);
    script_byte_variables[0x30] = index;
}

/* --- 0x8016DAC4: the map grid cell under a position --- */

/*
 * world_map_grid_cell_at: the map grid cell under a position.
 *
 * Game: converts a world position to a cell of a map grid: subtracts the grid's origin, wraps both
 *   axes when the grid wraps, and divides by the cell size.
 * In: output (two ints: column, row), desc (the grid), x, y.
 * Out: none.
 * Side effects: writes output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_map_grid_cell_at(int *output, WorldMapGridCellAtGridDesc *desc, float x, float y)
{
    GridCoord coord;

    coord.x = x - desc->origin_x;
    coord.y = y - desc->origin_y;

    if (0.0f < desc->wrap_x) {
        if (0.0f > coord.x) {
            coord.x = desc->wrap_x + coord.x;
        } else if (desc->wrap_x <= coord.x) {
            coord.x -= desc->wrap_x;
        }

        if (0.0f > coord.y) {
            coord.y = desc->wrap_y + coord.y;
        } else if (desc->wrap_y <= coord.y) {
            coord.y -= desc->wrap_y;
        }
    }

    output[0] = (int)math_round_toward_zero(coord.x / desc->scale_x);
    output[1] = (int)math_round_toward_zero(coord.y / desc->scale_y);
}

/* --- 0x8016DBAC: mark world-map cells explored --- */

/* Sets the explored flag (event bit 0x520 + y * 14 + x) of a 14x12 map cell. */
static inline void reveal_cell(s32 x, s32 y)
{
    if ((u32)x < 14 && (u32)y < 12) {
        u32 bit = x + y * 14 + 0x520;

        event_flag_bits[bit >> 5] |= 1 << (bit & 31);
    }
}

/* Marks the map cells under a position and its four corner offsets explored.
   On the zoom-1 map, before story bit 0x200000 of word 0x31 is set, only the
   cells that worldmap_zoom1_reveal_mask marks as land are revealed. */
void world_map_mark_cells_explored(WorldMapMarkCellsExploredCell *cell, Vec3f *position)
{
    u32 zoom = *(s8 *)&((u8 *)&script_byte_variables)[0x30];
    WorldMapMarkCellsExploredGrid *grid;
    f32 dz;
    f32 dx;
    WorldMapMarkCellsExploredCell corner;

    if (zoom >= 3) {
        zoom = 2;
    }
    grid = &((WorldMapMarkCellsExploredGrid *)&worldmap_cell_grids)[zoom];
    dx = grid->scale_x / 8.0f;
    dz = grid->scale_y / 8.0f;
    world_map_grid_cell_at(cell, grid, position->x, position->z);
    if (zoom != 1 || (event_flag_bits[0x31] & 0x200000)) {
        /* The current cell is revealed with an inline copy of reveal_cell. */
        {
            u32 x = cell->x;
            u32 y = cell->y;

            if (x < 14 && y < 12) {
                u32 bit = x + y * 14 + 0x520;

                event_flag_bits[bit >> 5] |= 1 << (bit & 31);
            }
        }
        world_map_grid_cell_at(&corner, grid, position->x + dx, position->z + dz);
        if (cell->x != corner.x || cell->y != corner.y) {
            reveal_cell(corner.x, corner.y);
        }
        world_map_grid_cell_at(&corner, grid, position->x - dx, position->z + dz);
        if (cell->x != corner.x || cell->y != corner.y) {
            reveal_cell(corner.x, corner.y);
        }
        world_map_grid_cell_at(&corner, grid, position->x + dx, position->z - dz);
        if (cell->x != corner.x || cell->y != corner.y) {
            reveal_cell(corner.x, corner.y);
        }
        world_map_grid_cell_at(&corner, grid, position->x - dx, position->z - dz);
        if (cell->x != corner.x || cell->y != corner.y) {
            reveal_cell(corner.x, corner.y);
        }
    } else {
        if ((u32)cell->x < 14 && (u32)cell->y < 12 && (worldmap_zoom1_reveal_mask[cell->y] & (1 << cell->x))) {
            reveal_cell(cell->x, cell->y);
        }
        world_map_grid_cell_at(&corner, grid, position->x + dx, position->z + dz);
        if ((u32)corner.x < 14 && (u32)corner.y < 12 && (cell->x != corner.x || cell->y != corner.y) &&
            (worldmap_zoom1_reveal_mask[corner.y] & (1 << corner.x))) {
            reveal_cell(corner.x, corner.y);
        }
        world_map_grid_cell_at(&corner, grid, position->x - dx, position->z + dz);
        if ((u32)corner.x < 14 && (u32)corner.y < 12 && (cell->x != corner.x || cell->y != corner.y) &&
            (worldmap_zoom1_reveal_mask[corner.y] & (1 << corner.x))) {
            reveal_cell(corner.x, corner.y);
        }
        world_map_grid_cell_at(&corner, grid, position->x + dx, position->z - dz);
        if ((u32)corner.x < 14 && (u32)corner.y < 12 && (cell->x != corner.x || cell->y != corner.y) &&
            (worldmap_zoom1_reveal_mask[corner.y] & (1 << corner.x))) {
            reveal_cell(corner.x, corner.y);
        }
        world_map_grid_cell_at(&corner, grid, position->x - dx, position->z - dz);
        if ((u32)corner.x < 14 && (u32)corner.y < 12 && (cell->x != corner.x || cell->y != corner.y) &&
            (worldmap_zoom1_reveal_mask[corner.y] & (1 << corner.x))) {
            reveal_cell(corner.x, corner.y);
        }
    }
}

/* --- 0x8016E1D8: reveal the map cells under the ship --- */

/*
 * Departure from the decomp: the
 * argument is the ship's position (field_ship_route_update passes &route->position_038), which the
 * decomp took as a u32 and handed on as one, so the host passed world_map_mark_cells_explored the low half
 * of a host pointer (an ASan SEGV at 0x4585EB78 as the world map opened, frame ~34500).
 * It is taken and passed as a pointer. world_map_mark_cells_explored also writes an 8-byte cell {x, y}
 * into its output, where the decomp's local is one u32 (on the console the y lands in
 * the next stack word); the local is the cell.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * When the map flag (event_flag_bits +0x88, bit 2) is set, marks the cells under the
 * position explored (world_map_mark_cells_explored) and returns 1; otherwise returns 0.
 */

/*
 * world_map_reveal_cells_under_ship: reveals the world-map cells under the ship on the map.
 *
 * Game: marks the world map explored where the ship flies (inferred: the explored cells the
 *   Map screen shows).
 * In: position, the ship's position (field_ship_route_update passes &route->position_038); the map flag
 *   event_flag_bits +0x88 bit 2.
 * Out: 1 when the flag is set and the cells were marked, else 0.
 * Side effects: marks the cells under the position explored (world_map_mark_cells_explored).
 * Confirmed: an ASan SEGV at 0x4585EB78 as the world map opened (~34500) came from the
 *   position passed on as a u32 (PR #46; the development notes, "A pointer the decomp
 *   passes as u32 loses its high half on the host").
 */
int world_map_reveal_cells_under_ship(void *position) {
    WorldMapMarkCellsExploredCell output;

    if ((*(u32 *)(((u8 *)&event_flag_bits) + 0x88) & 4) == 0) {
        return 0;
    }

    world_map_mark_cells_explored(&output, position);
    return 1;
}
