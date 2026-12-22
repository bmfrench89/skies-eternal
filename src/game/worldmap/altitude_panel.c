/*
 * altitude_panel: the altitude panel shown while sailing: its task, spring, target and step kind..
 */

#include "panel_task.h"

typedef unsigned int u32;
typedef signed char s8;
typedef unsigned char u8;
typedef signed int s32;
typedef float f32;
typedef double f64;

typedef struct {
    char pad_0[0x20];
    float field_20;
    char pad_24[0xc];
    float field_30;
} AltitudePanelSnapSpringChild;

typedef struct {
    char pad_0[0x24];
    AltitudePanelSnapSpringChild *child;
} AltitudePanelSnapSpringState;

typedef struct CameraAnglePanelStepState {
    u8 pad_00;
    s8 done_01;
    s8 kind_02;
    s8 next_03;
    f32 values_04[7];
    s32 target_20;
    s32 current_24;
    s32 threshold_28;
    s32 acceleration_2C;
    s32 limit_30;
    s32 velocity_34;
    s32 target_38;
    s32 current_3C;
    s32 threshold_40;
    s32 acceleration_44;
    s32 limit_48;
    s32 velocity_4C;
} CameraAnglePanelStepState;

typedef struct CameraAnglePanelStepNode {
    u8 pad_00[0x24];
    CameraAnglePanelStepState *state_24;
} CameraAnglePanelStepNode;

extern unsigned char sky_hud_sprite_data[];
extern s32 camera_angle_panel_spin_step;
extern unsigned char *altitude_panel_node;
extern s32 camera_angle_panel_spin_angle;
extern CameraAnglePanelStepNode *camera_angle_panel_node;
extern void *task_layer4;

extern f64 __fabs(f64 value);
extern s32 interpolation_step_two_axis(f32 *interpolation);
extern void interpolation_target_set_six(f32 *interpolation, f32 x, f32 y);
extern void altitude_panel_task_step(void);
extern void camera_angle_panel_display(void);
extern void *arena_allocate_tracked(u32 size);
extern unsigned char *task_set_task(void *owner, void (*callback)(void));

void altitude_panel_sprite_groups(void);
void altitude_panel_request_close(void);
void altitude_panel_create_task(int value_wide);
void altitude_panel_snap_spring(float field_30, float field_20);
void altitude_panel_set_target(float value);
void altitude_panel_set_step_kind(int value_wide);
void altitude_panel_set_done(int value_wide);
s32 camera_angle_panel_step(void);

/* --- 0x8016B4F0: altitude panel sprite groups --- */

/*
 * Departure from the decomp: the panel task has the host header (panel_task.h), so its
 * record is slot 0 at host +0x28 and the group array slot 1 at host +0x30; the decomp
 * stored the array at raw +0x28, over the record pointer's high half, and then read the
 * record through eight bytes at +0x24 (a crash when the world map opens). The array
 * holds three host pointers, so it is allocated at 3 * sizeof(void *) instead of 0x0C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Allocates the array and fills it, by the record's variant byte (0..3), with the
 * three sprite groups of that variant in the sky HUD data after sky_hud_sprite_data.
 */

/*
 * altitude_panel_sprite_groups: picks the world map altitude panel's three sprite groups by its variant.
 *
 * Game: the altitude gauge on the world map HUD.
 * In: none; the panel task altitude_panel_node (its record in slot 0, variant byte 0..3).
 * Out: nothing.
 * Side effects: allocates the three-pointer group array into slot 1 and fills it with that
 *   variant's groups from the sky HUD data after sky_hud_sprite_data.
 * Confirmed: crashed as the world map opened (frame 34300) storing the array over slot 0 and
 *   reading slot 0 at +0x24; fixed in PR #46.
 */
void altitude_panel_sprite_groups(void) {
    unsigned char *base = sky_hud_sprite_data;
    signed char kind;
    void **groups;

    ((SkiesTask *)altitude_panel_node)->slots[1] = arena_allocate_tracked(3 * sizeof(void *));
    kind = *(signed char *)PANEL_RECORD(altitude_panel_node);
    groups = PANEL_GROUPS(altitude_panel_node);

    switch (kind) {
    case 0:
        groups[0] = base + 0x2C0;
        groups[1] = base + 0x310;
        groups[2] = base + 0x360;
        break;
    case 1:
        groups[0] = base + 0x9D4;
        groups[1] = base + 0xA24;
        groups[2] = base + 0xA74;
        break;
    case 2:
        groups[0] = base + 0x173C;
        groups[1] = base + 0x178C;
        groups[2] = base + 0x17DC;
        break;
    case 3:
        groups[0] = base + 0x1C68;
        groups[1] = base + 0x1CB8;
        groups[2] = base + 0x1D08;
        break;
    }
}

/* --- 0x8016B620: requests close of the slide panel task --- */

/*
 * Requests close of the slide panel task: state 2 makes altitude_panel_task_step
 * retire it.
 */
void altitude_panel_request_close(void) {
    unsigned char *state = altitude_panel_node;

    if (state != 0) {
        state[0x19] = 2;
    }
}

/* --- 0x8016B638: create the altitude panel task --- */

/*
 * Departure from the decomp: the panel
 * task has the host header (panel_task.h), so its record is slot 0 at host +0x28,
 * where the decomp stored and read it as eight bytes at raw +0x24, the record pointer's
 * low half and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Its 8-bit parameter is taken as int and narrowed on entry, as the PowerPC callee did
 * (Decision 0013).
 *
 * Creates the panel task altitude_panel_node with a zero-filled 0x48-byte record (slot 0),
 * then sets the spring parameters for the variant (0..2 or 3).
 */

/*
 * Creates the slide (altitude) panel task altitude_panel_node with a zero-filled
 * 0x48-byte record, then sets the spring parameters for the variant
 * (0..2 or 3) chosen by sailing_panels_create_for_ship.
 */
void altitude_panel_create_task(int value_wide) {
    signed char value = (signed char)value_wide;
    int checked;

    altitude_panel_node = task_set_task(task_layer4, altitude_panel_task_step);
    /* Retail stores into the task before its null check. */
    ((SkiesTask *)altitude_panel_node)->slots[0] = arena_allocate_tracked(0x48);

    if (altitude_panel_node != 0) {
        *(float *)(PANEL_RECORD(altitude_panel_node) + 0x04) = 0.0f;
        *(float *)(PANEL_RECORD(altitude_panel_node) + 0x08) = 0.0f;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        *(float *)(child + 0x24) = 0.0f;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        *(float *)(child + 0x28) = 0.0f;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        *(float *)(child + 0x2C) = 0.0f;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        *(float *)(child + 0x30) = 0.0f;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        *(float *)(child + 0x34) = 0.0f;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        *(float *)(child + 0x38) = 0.0f;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        *(float *)(child + 0x3C) = 0.0f;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        *(float *)(child + 0x40) = 0.0f;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        *(float *)(child + 0x44) = 0.0f;
    }

    {
        /* Target +0x20: the variant byte is still 0 here (zero-filled record), so the -75 never applies. */
        float field_20 = 0.0f;

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            int tag = child[0];

            if (tag == 3) {
                field_20 -= 75.0f;
            }

            *(float *)(child + 0x20) = field_20;
        }
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        child[1] = 1;
    }

    if (altitude_panel_node != 0) {
        unsigned char *child = PANEL_RECORD(altitude_panel_node);
        child[0] = value;
    }

    checked = value;
    switch (checked) {
    /* Record: +0x20 target, +0x24 height, +0x28 span, +0x30 current, +0x34 minimum, +0x38 threshold, +0x40 limit. */
    case 0:
    case 1:
    case 2:
        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x30) = 0.0f;
            *(float *)(child + 0x20) = 0.0f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x38) = 0.3f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x40) = 3.0f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x24) = 75.0f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x28) = 150.0f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x2C) = 150.0f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x34) = -150.0f;
        }
        break;
    /* Variant 3: larger scale (162.5/325/400, minimum -325). */
    case 3:
        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x30) = 0.0f;
            *(float *)(child + 0x20) = 0.0f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x38) = 0.3f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x40) = 3.0f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x24) = 162.5f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x28) = 325.0f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x2C) = 400.0f;
        }

        if (altitude_panel_node != 0) {
            unsigned char *child = PANEL_RECORD(altitude_panel_node);
            *(float *)(child + 0x34) = -325.0f;
        }
        break;
    default:
        break;
    }
}

/* --- 0x8016B950: snaps the slide panel's spring --- */

/* Snaps the slide panel's spring: current (+0x30) and target (+0x20). */
void altitude_panel_snap_spring(float field_30, float field_20) {
    AltitudePanelSnapSpringState *state = (*(AltitudePanelSnapSpringState * *)&altitude_panel_node);

    if (state != 0) {
        AltitudePanelSnapSpringChild *child = state->child;

        child->field_30 = field_30;
        child->field_20 = field_20;
    }
}

/* --- 0x8016B96C: set the altitude panel's target --- */

/*
 * Departure from the decomp: the panel
 * task has the host header (panel_task.h), so its record is slot 0 at host +0x28,
 * where the decomp read eight bytes at raw +0x24, the record pointer's low half and the
 * slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets the record's target (+0x20) while the panel exists; variant 3 subtracts 75.0.
 */

/*
 * Sets the slide panel's target (+0x20); variant 3 subtracts 75.0
 * (lbl_8034ABDC).
 */
void altitude_panel_set_target(float value) {
    unsigned char *state = altitude_panel_node;

    if (state != 0) {
        unsigned char *child = PANEL_RECORD(state);
        int tag = child[0];

        if (tag == 3) {
            value -= 75.0f;
        }

        *(float *)(child + 0x20) = value;
    }
}

/* --- 0x8016B998: set the altitude panel's step kind --- */

/*
 * Departure from the decomp: the
 * panel task has the host header (panel_task.h), so its record is slot 0 at host
 * +0x28, where the decomp read eight bytes at raw +0x24, the record pointer's low half
 * and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Its 8-bit parameter is taken as int and narrowed on entry, as the PowerPC callee did
 * (Decision 0013).
 *
 * Sets the record's step kind (+0x02, dispatched by sailing_panel_slide_step) while the panel exists.
 */

/* Sets the slide panel's step kind (+0x02, dispatched by sailing_panel_slide_step). */
void altitude_panel_set_step_kind(int value_wide) {
    unsigned char value = (unsigned char)value_wide;
    unsigned char *state = altitude_panel_node;

    if (state != 0) {
        unsigned char *child = PANEL_RECORD(state);
        child[2] = value;
    }
}

/* --- 0x8016B9B0: set the altitude panel's done flag --- */

/*
 * Departure from the decomp: the
 * panel task has the host header (panel_task.h), so its record is slot 0 at host
 * +0x28, where the decomp read eight bytes at raw +0x24, the record pointer's low half
 * and the slot before it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Its 8-bit parameter is taken as int and narrowed on entry, as the PowerPC callee did
 * (Decision 0013).
 *
 * Sets the record's done flag (+0x01) while the panel exists.
 */

/* Sets the slide panel's done flag (+0x01). */
void altitude_panel_set_done(int value_wide) {
    unsigned char value = (unsigned char)value_wide;
    unsigned char *state = altitude_panel_node;

    if (state != 0) {
        unsigned char *child = PANEL_RECORD(state);
        child[1] = value;
    }
}

/* --- 0x8016B9C8: step the camera angle panel --- */

static inline void set_current(CameraAnglePanelStepNode *node, s32 value)
{
    if (node != 0) {
        node->state_24->current_24 = value;
    }
}

static inline void set_target(CameraAnglePanelStepNode *node, s32 value)
{
    if (node != 0) {
        node->state_24->target_20 = value;
    }
}

/*
 * camera_angle_panel_step: step the camera angle panel.
 *
 * Game: one frame of the world map's camera angle panel (camera_angle_panel_node): by its step kind slides in
 *   (2) or out (3) over the 250 unit travel, waits for the slide (6), shows or hides at once (7,
 *   8), spins the needle freely (9) or takes the next queued kind (10); then eases the two needle
 *   angles toward their targets with an accelerate-and-brake spring, and draws the panel unless
 *   it is hidden.
 * In: none.
 * Out: 1, always.
 * Side effects: writes the panel record; calls camera_angle_panel_display.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 camera_angle_panel_step(void)
{
    CameraAnglePanelStepNode *node;
    CameraAnglePanelStepState *state;
    s32 result;
    s8 direction;

    node = camera_angle_panel_node;
    state = node->state_24;
    switch (state->kind_02) {
    case 2:
        if (node != 0) {
            state->done_01 = 0;
        }
        if (camera_angle_panel_node != 0) {
            camera_angle_panel_node->state_24->values_04[0] = 250.0f;
            camera_angle_panel_node->state_24->values_04[1] = 0.0f;
        }
        if (camera_angle_panel_node != 0) {
            interpolation_target_set_six(camera_angle_panel_node->state_24->values_04, 0.0f, 0.0f);
        }
        if (camera_angle_panel_node != 0) {
            camera_angle_panel_node->state_24->kind_02 = 6;
        }
        break;
    case 3:
        if (node != 0) {
            state->done_01 = 0;
        }
        if (camera_angle_panel_node != 0) {
            camera_angle_panel_node->state_24->values_04[0] = 0.0f;
            camera_angle_panel_node->state_24->values_04[1] = 0.0f;
        }
        if (camera_angle_panel_node != 0) {
            interpolation_target_set_six(camera_angle_panel_node->state_24->values_04, 250.0f, 0.0f);
        }
        if (camera_angle_panel_node != 0) {
            camera_angle_panel_node->state_24->kind_02 = 6;
        }
        break;
    case 6:
        result = interpolation_step_two_axis(state->values_04);
        if (result == 1 && camera_angle_panel_node != 0) {
            camera_angle_panel_node->state_24->kind_02 = 10;
        }
        break;
    case 7:
        if (node != 0) {
            state->done_01 = 0;
        }
        if (camera_angle_panel_node != 0) {
            camera_angle_panel_node->state_24->values_04[0] = 0.0f;
            camera_angle_panel_node->state_24->values_04[1] = 0.0f;
        }
        if (camera_angle_panel_node != 0) {
            camera_angle_panel_node->state_24->kind_02 = 10;
        }
        break;
    case 8:
        if (node != 0) {
            state->done_01 = 1;
        }
        if (camera_angle_panel_node != 0) {
            camera_angle_panel_node->state_24->values_04[0] = 0.0f;
            camera_angle_panel_node->state_24->values_04[1] = 0.0f;
        }
        if (camera_angle_panel_node != 0) {
            camera_angle_panel_node->state_24->kind_02 = 10;
        }
        break;
    case 9:
        camera_angle_panel_spin_angle += camera_angle_panel_spin_step;
        if (camera_angle_panel_spin_angle > 0xFFFF) {
            camera_angle_panel_spin_angle -= 0xFFFF;
        }
        set_current(node, camera_angle_panel_spin_angle);
        set_target(camera_angle_panel_node, camera_angle_panel_spin_angle);
        break;
    case 10:
        if (state->next_03 != 10) {
            state->kind_02 = state->next_03;
            camera_angle_panel_node->state_24->next_03 = 10;
        }
        break;
    case 0:
    case 1:
    case 4:
    case 5:
        break;
    }

    state = camera_angle_panel_node->state_24;
    if ((f32)__fabs((f32)(state->current_24 - state->target_20)) <= (f32)state->threshold_28 &&
        (f32)__fabs((f32)state->velocity_34) <= (f32)state->threshold_28) {
        state->current_24 = state->target_20;
    } else {
        if (state->acceleration_2C + (state->current_24 + state->velocity_34) > state->target_20) {
            direction = -1;
        } else {
            direction = 1;
        }
        state->acceleration_2C = state->threshold_28 * direction;
        state->velocity_34 += state->acceleration_2C;
        if ((f32)__fabs((f32)state->velocity_34) > (f32)state->limit_30) {
            s32 limit = state->limit_30;

            state->velocity_34 = (state->velocity_34 > 0) ? limit : -limit;
        }
        state->current_24 += state->velocity_34;
    }

    state = camera_angle_panel_node->state_24;
    if ((f32)__fabs((f32)(state->current_3C - state->target_38)) <= (f32)state->threshold_40 &&
        (f32)__fabs((f32)state->velocity_4C) <= (f32)state->threshold_40) {
        state->current_3C = state->target_38;
    } else {
        if (state->acceleration_44 + (state->current_3C + state->velocity_4C) > state->target_38) {
            direction = -1;
        } else {
            direction = 1;
        }
        state->acceleration_44 = state->threshold_40 * direction;
        state->velocity_4C += state->acceleration_44;
        if ((f32)__fabs((f32)state->velocity_4C) > (f32)state->limit_48) {
            s32 limit = state->limit_48;

            state->velocity_4C = (state->velocity_4C > 0) ? limit : -limit;
        }
        state->current_3C += state->velocity_4C;
        if ((f32)__fabs((f32)(state->target_38 - state->current_3C)) > 65535.0f) {
            state->current_3C += direction * 0xFFFF;
        }
    }
    if (camera_angle_panel_node->state_24->done_01 == 0) {
        camera_angle_panel_display();
    }
    return 1;
}
