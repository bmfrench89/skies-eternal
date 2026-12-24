/*
 * camera_angle_panel: the camera-angle panel: its task, channels and targets..
 */

#include "panel_task.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */

typedef signed char s8;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;

typedef struct CameraAnglePanelDisplayItem {
    u8 pad_00[0x14];
    f32 x_14;
    f32 y_18;
} CameraAnglePanelDisplayItem;

typedef struct CameraAnglePanelDisplayArg {
    CameraAnglePanelDisplayItem *list;
    f32 x;
    f32 y;
    u32 flags;
    u32 mode;
    f32 scale_x;
    f32 scale_y;
} CameraAnglePanelDisplayArg;

typedef struct CameraAnglePanelDisplayRecord {
    s8 visible_00;
    u8 pad_01[3];
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x18];
    s32 rise_24;
    u8 pad_28[0x14];
    s32 drop_3C;
} CameraAnglePanelDisplayRecord;

typedef struct CameraAnglePanelDisplayOwner {
    u8 pad_00[0x24];
    CameraAnglePanelDisplayRecord *record_24;
    CameraAnglePanelDisplayItem **items_28;
} CameraAnglePanelDisplayOwner;

extern unsigned char camera_panel0_group0[];
extern unsigned char camera_panel0_group1[];
extern unsigned char camera_panel0_group2[];
extern unsigned char camera_panel0_group3[];
extern unsigned char camera_panel0_group4[];
extern unsigned char camera_panel1_group0[];
extern unsigned char camera_panel1_group1[];
extern unsigned char camera_panel1_group2[];
extern unsigned char camera_panel1_group3[];
extern unsigned char camera_panel1_group4[];
extern unsigned char camera_panel2_group0[];
extern unsigned char camera_panel2_group1[];
extern unsigned char camera_panel2_group2[];
extern unsigned char camera_panel2_group3[];
extern unsigned char camera_panel2_group4[];
extern unsigned char camera_panel3_group0[];
extern unsigned char camera_panel3_group1[];
extern unsigned char camera_panel3_group2[];
extern unsigned char camera_panel3_group3[];
extern unsigned char camera_panel3_group4[];
extern void *pursuer_ship_marker_texture;
extern s32 pursuer_ship_marker_angle;
extern u8 *camera_angle_panel_node;
extern void *task_layer4;

extern void textured_rect_draw_2d(void *resource, u32 color, f32 x, f32 y, f32 depth, f32 width, f32 height, f32 u, f32 v, f32 du, f32 dv);
extern void sprite_group_draw_slot3(CameraAnglePanelDisplayArg *arg);
extern void sprite_group_draw_slot2(CameraAnglePanelDisplayArg *arg);
extern void sprite_group_draw_slot1(CameraAnglePanelDisplayArg *arg);
extern void sprite_group_draw_slot0(CameraAnglePanelDisplayArg *arg);
extern int camera_angle_panel_step(void);
extern void draw_context_pop(s32 mode);
extern void draw_context_push(void *context);
extern void draw_context_init_default(void *context);
extern void *arena_allocate_tracked(unsigned int size);
extern unsigned char *task_set_task(void *owner, void (*callback)(void));
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);

void camera_angle_panel_display(void);
void camera_angle_panel_task(u8 *self);
void camera_angle_panel_sprite_groups(void);
void camera_angle_panel_request_close(void);
void camera_angle_panel_create_task(int value_wide);
void camera_angle_panel_reset_record(void);
void camera_angle_panel_set_second_channel(unsigned int x, unsigned int y);
void camera_angle_panel_set_first_channel(unsigned int x, unsigned int y);
void camera_angle_panel_set_second_target(unsigned int value);
void camera_angle_panel_set_first_target(unsigned int value);
void camera_angle_panel_set_step_kind(int value_wide);
void camera_angle_panel_set_done(int value_wide);

/* --- 0x8016BF54: display panel, and the bearing icon of a hunting pursuer --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * camera_angle_panel_display: draw the compass panel.
 * Game: the compass at the bottom right while sailing the world map (five sprite
 *   groups), then, when a pursuer is hunting the ship (pursuer_ship_task, field_ship_route_saved_task), a
 *   24 by 24 icon on a ring at the pursuer's bearing.
 * In: the panel's owner camera_angle_panel_node; the published texture pursuer_ship_marker_texture (negative for
 *   none) and bearing pursuer_ship_marker_angle.
 * Out: nothing.
 * Side effects: draws; sets pursuer_ship_marker_texture back to -1, so the icon shows only on frames
 *   a pursuer published it. With --widescreen the panel and icon are drawn at the wide
 *   frame's right side (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from code (2026-11-15; docs/game/world-map.md, "Ships that hunt
 *   you"); the icon has not been watched in a run. The compass and its pin: the
 *   opening replay's first sail (frames 34318-34999) at 4:3, 16:9 and 21:9;
 *   docs/widescreen.md "Edge pinning".
 */
void camera_angle_panel_display(void)
{
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */
    CameraAnglePanelDisplayArg arg;
    u8 context[0x2C];
    CameraAnglePanelDisplayOwner *owner;
    f32 saved_x;
    f32 saved_y;
    s32 i;

    for (i = 0; i < 5; i++) {
        owner = (*(CameraAnglePanelDisplayOwner * *)&camera_angle_panel_node);
        arg.list = owner->items_28[i];
        saved_x = arg.list->x_14;
        saved_y = arg.list->y_18;
        arg.list->x_14 = owner->record_24->x_04 + saved_x;
        arg.list->y_18 = (*(CameraAnglePanelDisplayOwner * *)&camera_angle_panel_node)->record_24->y_08 + (*(CameraAnglePanelDisplayOwner * *)&camera_angle_panel_node)->items_28[i]->y_18;
        arg.x = 0.001f * (f32)i + (-1.3f);
        arg.y = 1.0f;
        arg.flags = 0;
        arg.mode = 0;
        arg.scale_x = 1.0f;
        arg.scale_y = 1.0f;
        switch (i) {
        case 0:
            arg.y = (f32)(*(CameraAnglePanelDisplayOwner * *)&camera_angle_panel_node)->record_24->drop_3C;
            break;
        case 2:
        case 3:
            arg.y = (f32)-(*(CameraAnglePanelDisplayOwner * *)&camera_angle_panel_node)->record_24->rise_24;
            break;
        }
        switch ((*(CameraAnglePanelDisplayOwner * *)&camera_angle_panel_node)->record_24->visible_00) {
        case 0:
            sprite_group_draw_slot0(&arg);
            break;
        case 1:
            sprite_group_draw_slot1(&arg);
            break;
        case 2:
            sprite_group_draw_slot2(&arg);
            break;
        case 3:
            sprite_group_draw_slot3(&arg);
            break;
        }
        arg.list->x_14 = saved_x;
        arg.list->y_18 = saved_y;
    }

    if ((s32)(__UINTPTR_TYPE__)pursuer_ship_marker_texture >= 0) {
        draw_context_init_default(context);
        draw_context_push(context);
        textured_rect_draw_2d(pursuer_ship_marker_texture, 0xFFFFFFFF, 56.0f * angle_cosine_16bit(pursuer_ship_marker_angle) + 557.0f,
                    56.0f * angle_sine_16bit(pursuer_ship_marker_angle) + 373.0f, -1.02f, 24.0f, 24.0f,
                    0.0f, 0.0f, 1.0f, 1.0f);
        draw_context_pop(0);
        pursuer_ship_marker_texture = (void *)-1;
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8016C204: run the camera angle panel --- */

/*
 * camera_angle_panel_task: run the camera angle panel.
 *
 * Game: the task of the camera angle panel: loads its sprite groups, steps it every frame
 *   (camera_angle_panel_step), and on state 0xFF ends and clears camera_angle_panel_node.
 * In: self (the task).
 * Out: none.
 * Side effects: sets task flag 0x40 at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_angle_panel_task(u8 *self) {
    switch (self[0x19]) {
    case 0:
    case 0xFE:
        camera_angle_panel_sprite_groups();
        self[0x19] = 1;
        *(float *)(self + 0x20) = -1.3f;
        break;
    case 1:
        if (camera_angle_panel_step() == 0) {
            self[0x19] = 2;
        }
        break;
    case 2:
        self[0x19] = 0xFF;
        break;
    case 0xFF:
        self[0x18] |= 0x40;
        if (camera_angle_panel_node != 0) {
            camera_angle_panel_node = 0;
        }
        break;
    }
}

/* --- 0x8016C2C0: camera-angle panel sprite groups --- */

/*
 * Departure from the decomp: the camera-angle panel task camera_angle_panel_node has the host header
 * (panel_task.h), so its record is slot 0 at host +0x28, where the decomp read it as
 * eight bytes at raw +0x24, the record pointer's low half and the slot before it; its
 * sprite-group array is slot 1 at host +0x30, where the decomp stored it at raw +0x28,
 * over the record pointer's high half.
 * The group array holds five host pointers, so it is allocated at 5 * sizeof(void *)
 * instead of 0x14.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Allocates the group array and fills it, by the record's variant byte (0..3), with the
 * five sprite groups of that variant in the sky HUD data.
 */

/*
 * camera_angle_panel_sprite_groups: picks the world map camera-angle panel's five sprite groups by its variant.
 *
 * Game: the camera-angle indicator on the world map HUD.
 * In: none; the panel task camera_angle_panel_node (record in slot 0, variant byte 0..3).
 * Out: nothing.
 * Side effects: allocates the five-pointer group array into slot 1 and fills it with that
 *   variant's groups from the sky HUD data.
 * Confirmed: crashed with altitude_panel_sprite_groups as the world map opened (~34300, the same slot fault);
 *   fixed in PR #46.
 */
void camera_angle_panel_sprite_groups(void) {
    ((SkiesTask *)camera_angle_panel_node)->slots[1] = arena_allocate_tracked(5 * sizeof(void *));

    switch ((signed char)(((unsigned char *)PANEL_RECORD(camera_angle_panel_node)))[0]) {
    case 0:
        PANEL_GROUPS(camera_angle_panel_node)[0] = camera_panel0_group0;
        PANEL_GROUPS(camera_angle_panel_node)[1] = camera_panel0_group1;
        PANEL_GROUPS(camera_angle_panel_node)[2] = camera_panel0_group2;
        PANEL_GROUPS(camera_angle_panel_node)[3] = camera_panel0_group3;
        PANEL_GROUPS(camera_angle_panel_node)[4] = camera_panel0_group4;
        break;
    case 1:
        PANEL_GROUPS(camera_angle_panel_node)[0] = camera_panel1_group0;
        PANEL_GROUPS(camera_angle_panel_node)[1] = camera_panel1_group1;
        PANEL_GROUPS(camera_angle_panel_node)[2] = camera_panel1_group2;
        PANEL_GROUPS(camera_angle_panel_node)[3] = camera_panel1_group3;
        PANEL_GROUPS(camera_angle_panel_node)[4] = camera_panel1_group4;
        break;
    case 2:
        PANEL_GROUPS(camera_angle_panel_node)[0] = camera_panel2_group0;
        PANEL_GROUPS(camera_angle_panel_node)[1] = camera_panel2_group1;
        PANEL_GROUPS(camera_angle_panel_node)[2] = camera_panel2_group2;
        PANEL_GROUPS(camera_angle_panel_node)[3] = camera_panel2_group3;
        PANEL_GROUPS(camera_angle_panel_node)[4] = camera_panel2_group4;
        break;
    case 3:
        PANEL_GROUPS(camera_angle_panel_node)[0] = camera_panel3_group0;
        PANEL_GROUPS(camera_angle_panel_node)[1] = camera_panel3_group1;
        PANEL_GROUPS(camera_angle_panel_node)[2] = camera_panel3_group2;
        PANEL_GROUPS(camera_angle_panel_node)[3] = camera_panel3_group3;
        PANEL_GROUPS(camera_angle_panel_node)[4] = camera_panel3_group4;
        break;
    default:
        break;
    }
}

/* --- 0x8016C4B0: requests close of the camera-angle panel task --- */

/*
 * Requests close of the camera-angle panel task: state 2 makes
 * camera_angle_panel_task retire it.
 */
void camera_angle_panel_request_close(void) {
    unsigned char *state = camera_angle_panel_node;

    if (state != 0) {
        state[0x19] = 2;
    }
}

/* --- 0x8016C4C8: create the camera-angle panel task --- */

/*
 * Departure from the decomp: the
 * camera-angle panel task camera_angle_panel_node has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28, where the decomp stored and read it as eight bytes at
 * raw +0x24, the record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Its 8-bit parameter is taken as int and narrowed on entry, as the PowerPC callee did
 * (Decision 0013).
 *
 * Creates the panel task camera_angle_panel_node with a 0x50-byte record (slot 0), resets it
 * (camera_angle_panel_reset_record) and, for variants 0..3, sets both approach channels' thresholds and limits.
 */

/*
 * Creates the camera-angle panel task camera_angle_panel_node with a 0x50-byte
 * record, resets it (camera_angle_panel_reset_record) and, for variants 0..3, sets both
 * integer approach channels' thresholds and limits.
 */
void camera_angle_panel_create_task(int value_wide) {
    signed char value = (signed char)value_wide;
    int checked;

    camera_angle_panel_node = task_set_task(task_layer4, camera_angle_panel_task);
    /* Retail stores into the task before its null check. */
    ((SkiesTask *)camera_angle_panel_node)->slots[0] = arena_allocate_tracked(0x50);
    camera_angle_panel_reset_record();

    if (camera_angle_panel_node != 0) {
        unsigned char *child = ((unsigned char *)PANEL_RECORD(camera_angle_panel_node));
        child[1] = 1;
    }

    if (camera_angle_panel_node != 0) {
        unsigned char *child = ((unsigned char *)PANEL_RECORD(camera_angle_panel_node));
        child[0] = value;
    }

    checked = value;
    switch (checked) {
    case 0:
    case 1:
    case 2:
    case 3:
        break;
    default:
        return;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[9] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[8] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        /* Channel 1 (+0x20..+0x34): threshold 50, limit 360. */
        child[0xc] = 0x168;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0xa] = 0x32;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0xf] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0xe] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        /* Channel 2 (+0x38..+0x4C): threshold 75, limit 700. */
        child[0x12] = 0x2bc;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0x10] = 0x4b;
    }
}

/* --- 0x8016C61C: reset the camera-angle panel record --- */

/*
 * Departure from the decomp: the
 * camera-angle panel task camera_angle_panel_node has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24,
 * the record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Zeroes the record's +0x04/+0x08 and both approach channels (+0x20..+0x4C), then sets
 * the kind and queued kind to 10.
 */

/*
 * Resets the camera-angle panel record: zeroes +0x04/+0x08 and both
 * approach channels (+0x20..+0x4C), then sets kind and queued kind to 10
 * (idle in camera_angle_panel_step).
 */
void camera_angle_panel_reset_record(void) {
    if (camera_angle_panel_node != 0) {
        float value = 0.0f;
        *(float *)(((unsigned char *)PANEL_RECORD(camera_angle_panel_node)) + 4) = value;
        *(float *)(((unsigned char *)PANEL_RECORD(camera_angle_panel_node)) + 8) = value;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[9] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0xa] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0xb] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0xc] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0xd] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[8] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0xf] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0x10] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0x11] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0x12] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0x13] = 0;
    }

    if (camera_angle_panel_node != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(camera_angle_panel_node));
        child[0xe] = 0;
    }

    {
        /* Retail omits the null check for these two byte stores. */
        (((unsigned char *)PANEL_RECORD(camera_angle_panel_node)))[3] = 0xa;
        (((unsigned char *)PANEL_RECORD(camera_angle_panel_node)))[2] = 0xa;
    }
}

/* --- 0x8016C780: set the camera-angle panel's second channel --- */

/*
 * Departure from the decomp: the camera-angle panel task camera_angle_panel_node has the host header
 * (panel_task.h), so its record is slot 0 at host +0x28, where the decomp read it as
 * eight bytes at raw +0x24, the record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores x and y in the record's words 15 and 14 while the panel exists.
 */

/* Sets the camera-angle panel's channel 2 current (+0x3C) and target (+0x38). */
void camera_angle_panel_set_second_channel(unsigned int x, unsigned int y) {
    unsigned char *state = camera_angle_panel_node;

    if (state != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(state));
        child[0xf] = x;
    }

    state = camera_angle_panel_node;
    if (state != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(state));
        child[0xe] = y;
    }
}

/* --- 0x8016C7AC: set the camera-angle panel's first channel --- */

/*
 * Departure from the decomp: the camera-angle panel task camera_angle_panel_node has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24,
 * the record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores x and y in the record's words 9 and 8 while the panel exists.
 */

/* Sets the camera-angle panel's channel 1 current (+0x24) and target (+0x20). */
void camera_angle_panel_set_first_channel(unsigned int x, unsigned int y) {
    unsigned char *state = camera_angle_panel_node;

    if (state != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(state));
        child[9] = x;
    }

    state = camera_angle_panel_node;
    if (state != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(state));
        child[8] = y;
    }
}

/* --- 0x8016C7D8: set the camera-angle panel's second target --- */

/*
 * Departure from the decomp: the camera-angle panel task camera_angle_panel_node has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24,
 * the record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores the value in the record's word 14 while the panel exists.
 */

/* Sets the camera-angle panel's channel 2 target (+0x38). */
void camera_angle_panel_set_second_target(unsigned int value) {
    unsigned char *state = camera_angle_panel_node;

    if (state != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(state));
        child[0xE] = value;
    }
}

/* --- 0x8016C7F0: set the camera-angle panel's first target --- */

/*
 * Departure from the decomp: the camera-angle panel task camera_angle_panel_node has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24,
 * the record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Stores the value in the record's word 8 while the panel exists.
 */

/* Sets the camera-angle panel's channel 1 target (+0x20). */
void camera_angle_panel_set_first_target(unsigned int value) {
    unsigned char *state = camera_angle_panel_node;

    if (state != 0) {
        unsigned int *child = ((unsigned int *)PANEL_RECORD(state));
        child[8] = value;
    }
}

/* --- 0x8016C808: set the camera-angle panel's step kind --- */

/*
 * Departure from the decomp: the
 * camera-angle panel task camera_angle_panel_node has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24,
 * the record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Its 8-bit parameter is taken as int and narrowed on entry, as the PowerPC callee did
 * (Decision 0013).
 *
 * Stores kind 9 in the record's queued kind (+0x03), any other in its kind (+0x02),
 * while the panel exists.
 */

/*
 * Sets the camera-angle panel's step kind: kind 9 is queued in +0x03
 * (taken when camera_angle_panel_step is idle), any other kind goes to +0x02.
 */
void camera_angle_panel_set_step_kind(int value_wide) {
    signed char value = (signed char)value_wide;
    unsigned char *state = camera_angle_panel_node;
    signed char checked = value;

    if (state == 0) {
        return;
    }

    if (checked == 9) {
        unsigned char *child = ((unsigned char *)PANEL_RECORD(state));
        child[3] = value;
        return;
    }

    if (checked == 10) {
        /* Dead: checked is always 10 here, so the default store runs. */
        switch (checked) {
        case 2:
        case 3:
        case 6:
            return;
        default:
        {
            unsigned char *child = ((unsigned char *)PANEL_RECORD(state));
            child[2] = value;
            return;
        }
        }
    }

    {
        unsigned char *child = ((unsigned char *)PANEL_RECORD(state));
        child[2] = value;
    }
}

/* --- 0x8016C870: set the camera-angle panel's done flag --- */

/*
 * Departure from the decomp: the
 * camera-angle panel task camera_angle_panel_node has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28, where the decomp read it as eight bytes at raw +0x24,
 * the record pointer's low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Its 8-bit parameter is taken as int and narrowed on entry, as the PowerPC callee did
 * (Decision 0013).
 *
 * Sets the record's done flag (+0x01) while the panel exists.
 */

/* Sets the camera-angle panel's flag byte (+0x01). */
void camera_angle_panel_set_done(int value_wide) {
    unsigned char value = (unsigned char)value_wide;
    unsigned char *state = camera_angle_panel_node;

    if (state != 0) {
        unsigned char *child = ((unsigned char *)PANEL_RECORD(state));
        child[1] = value;
    }
}
