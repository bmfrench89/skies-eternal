/*
 * fade: the fade overlay and the idle dimmer.
 *
 * The fade overlay is a full-screen quad in one colour (fade_colour) whose level
 * the fade task fade_task moves towards 0 (fade_start_from_black, a fade from black) or 1
 * (fade_start_to_black, a fade to black) and queues each step; fade_clear_now and fade_set_black_now
 * set it at once. Up to four overlay quads are queued a frame (fade_queue_overlay_quad, the
 * records fade_quads) and fade_flush_quads draws them. The idle dimmer (idle_dimmer_task,
 * main modes 6 and 7) darkens the screen after a time with no input.
 * fade_reset_to_black resets the system to full black and makes the fade task.
 */

typedef signed int s32;
typedef signed short s16;
typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;

#include "pad_record.h"
#include "coloured_vertex.h"

typedef struct FadeRecord {
    f32 opacity;
    u32 color;
    f32 depth;
} FadeRecord;

typedef struct FadeTask {
    char pad_00[0x18];
    u8 flags_18;
} FadeTask;

extern ColouredVertex fade_quad_vertices[];
extern FadeRecord fade_quads[4];
extern f32 idle_dimmer_rate;
extern f32 idle_dimmer_level;
extern s32 fade_task_kill_requested;
extern s32 idle_dimmer_frames;
extern s32 fade_quad_count;
extern s32 idle_dimmed;
extern s32 idle_dimmer_disabled;
extern s32 fade_overlay_shown;
extern s32 screen_fading;
extern u32 fade_colour;
extern f32 fade_level;
extern f32 fade_steps;
extern s32 fade_toward_black;
extern s32 active_pad_index;
extern void *task_layer0;
extern s32 main_mode;

extern void draw_context_copy_current(void *state);
extern void draw_context_pop(int arg);
extern int draw_context_push(const void *state);
extern f32 screen_depth_map_range(f32 depth);
extern void *task_create_after_parent(void *parent, void (*callback)(void));
extern void primitive_coloured_strip_2d(ColouredVertex *vertices, int count, int blend);

void idle_dimmer_reset_counter(void);
void idle_dimmer_task(void);
void fade_flush_quads(void);
void fade_queue_overlay_quad(f32 opacity, f32 depth);
void fade_task(FadeTask *object);
void fade_start_from_black(f32 value);
void fade_start_to_black(f32 value);
void fade_clear_now(void);
void fade_set_black_now(void);
void fade_request_step_flag(void);
void fade_discard_overlay_quads(void);
void fade_restart(void);
void fade_restart_with_idle_dimmer(void);
void fade_reset_to_black(void);

/* --- 0x801CB738: reset the idle dimmer's frame counter --- */

/*
 * Resets the idle-dim frame counter used by idle_dimmer_task.
 */
void idle_dimmer_reset_counter(void) {
    idle_dimmer_frames = 0;
}

/* --- 0x801CB744: the idle dimmer task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * Idle screen-dim task (spawned by fade_restart_with_idle_dimmer in modes 6/7): after 9000
 * updates without pad input it raises a black overlay level up to 0.7,
 * and lowers it again on input; it queues the overlay quad for fade_flush_quads.
 *
 * Game: darkens the screen after about 150 seconds with no input on the field and in
 *       battle, and brightens it again at the first input.
 * In: nothing; reads the active pad's record (pad_record_table[active_pad_index]: held
 *     buttons and both sticks), idle_dimmer_disabled and fade_toward_black.
 * Out: nothing.
 * Side effects: idle_dimmer_frames, the dim level idle_dimmer_level, idle_dimmed; queues one
 *     fade_quads entry while the level is above zero.
 * Confirmed: read from the decomp. The port's copy read the pad record
 *     through a view whose first member was a pointer, so on the 64-bit host it took the
 *     held and not-held words as one 8-byte value (never zero, since not_held is ~held)
 *     and the sticks 4 bytes late: the dimmer never dimmed. It now reads PadRecord, as
 *     retail does; read from code, not yet seen in a run.
 */
void idle_dimmer_task(void) {
    PadRecord *state;
    f32 max;
    f32 zero;
    f32 value;

    /* idle_dimmer_disabled: dimmer disabled. idle_dimmed: dimmed flag. */
    if (idle_dimmer_disabled == 0) {
        state = pad_record_table[active_pad_index];
        /* Any pad input while no fade to black runs (fade_toward_black == 0). */
        if ((state->held != 0 ||
             state->stick_x != 0 ||
             state->stick_y != 0 ||
             state->substick_x != 0 ||
             state->substick_y != 0) &&
            fade_toward_black == 0) {
            idle_dimmer_frames = 0;
            value = idle_dimmer_level;
            zero = 0.0f;
            if (value > zero) {
                value = value - (2.0f * (1.0f / idle_dimmer_rate));
                idle_dimmer_level = value;
                if (value < zero) {
                    idle_dimmer_level = zero;
                }
            }
            idle_dimmed = 0;
        } else {
            idle_dimmer_frames++;
            /* 9000 updates (150 s if run at 60 Hz); lbl_8034BCF0 = 0.7f cap. */
            if (idle_dimmer_frames >= 9000) {
                value = idle_dimmer_level;
                max = 0.7f;
                if (value < max) {
                    value += 1.0f / idle_dimmer_rate;
                    idle_dimmer_level = value;
                    if (value > max) {
                        idle_dimmer_level = max;
                    }
                }
                idle_dimmed = 1;
                idle_dimmer_frames = 9000;
            } else {
                value = idle_dimmer_level;
                zero = 0.0f;
                if (value > zero) {
                    value = value - (2.0f * (1.0f / idle_dimmer_rate));
                    idle_dimmer_level = value;
                    if (value < zero) {
                        idle_dimmer_level = zero;
                    }
                }
                idle_dimmed = 0;
            }
        }

        value = idle_dimmer_level;
        /* Queue {level, overlay colour, depth -1.0f} for fade_flush_quads. */
        if (value > 0.0f && fade_quad_count < 4) {
            s32 index = fade_quad_count;

            fade_quads[index].opacity = value;
            fade_quads[index].color = fade_colour;
            fade_quads[index].depth = -1.0f;
            fade_quad_count = index + 1;
        }
    } else {
        idle_dimmed = 0;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801CB8E0: fade quads flush --- */

/*
 * Whole-function asm in the decomp, written from its C reference.
 * porting rules: "Assembly-owned replacement boundaries" (fade_flush_quads) (see
 * the development notes).
 *
 * When fade records are queued (fade_quads, {opacity, colour, depth}, count
 * fade_quad_count), pushes a copy of the current render state with bits 0x1400 of its
 * first word cleared and words +0x1C/+0x20/+0x24 set to 8/6/0, then for each record
 * with a non-zero opacity gives the four vertices of fade_quad_vertices the depth's z and
 * the colour, adds the alpha (0xFF, unblended, at opacity 1.0; else 255 * opacity,
 * blended) and draws the quad. Pops the render state and empties the queue.
 *
 * Retail converts the alpha through the GQR2 u8 fast cast (psq_st), which saturates
 * to 0..255 and truncates toward zero, as below.
 */

static u8 to_u8(f32 value)
{
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u8)value;
}

/*
 * fade_flush_quads: flushes the queued full-screen fade quads.
 *
 * Game: draws the screen fades (to and from black, or a colour) queued this frame; e.g.
 *   the almost transparent fade quad (alpha 8) drawn over the captured frame before a
 *   battle's shatter.
 * In: none. Reads the fade records fade_quads ({opacity, colour, depth}), the count
 *   fade_quad_count and the quad fade_quad_vertices.
 * Out: nothing.
 * Side effects: pushes and pops a render state (bits 0x1400 cleared, +0x1C/+0x20/+0x24 =
 *   8/6/0), draws one quad per record with non-zero opacity (alpha 0xFF unblended at 1.0,
 *   else 255 * opacity saturated), empties the queue.
 * Confirmed: C reference (an asm-owned unit; milestone 2 plan
 *   5.1); seen in the Blackbeard shatter trace under lldb (PR #93;
 *   the development notes "A black frame before the shatter").
 */
void fade_flush_quads(void)
{
    s32 count = fade_quad_count;

    if (count > 0) {
        u32 state[10];
        FadeRecord *record = fade_quads;

        draw_context_copy_current(state);
        state[0] &= ~0x1400u;
        state[7] = 8;
        state[8] = 6;
        state[9] = 0;
        draw_context_push(state);
        for (; count > 0; count--, record++) {
            u32 color;
            u32 alpha;
            int blend;
            f32 z;
            int i;

            if (0.0f == record->opacity) {
                continue;
            }
            color = record->color & 0x00FFFFFF;
            z = screen_depth_map_range(record->depth);
            for (i = 0; i < 4; i++) {
                fade_quad_vertices[i].position.z = z;
                fade_quad_vertices[i].color = color;
            }
            if (1.0f == record->opacity) {
                alpha = 0xFF000000u;
                blend = 0;
            } else {
                alpha = (u32)to_u8(255.0f * record->opacity) << 24;
                blend = 1;
            }
            for (i = 0; i < 4; i++) {
                fade_quad_vertices[i].color |= alpha;
            }
            primitive_coloured_strip_2d(fade_quad_vertices, 4, blend);
        }
        draw_context_pop(0);
    }
    fade_quad_count = 0;
}

/* --- 0x801CBA60: queue an overlay quad --- */

/* Queues an overlay quad (up to four entries in fade_quads) with the given
   opacity and depth in the current overlay colour fade_colour. */
void fade_queue_overlay_quad(f32 opacity, f32 depth) {
    int index;
    u32 color;

    if (fade_quad_count >= 4) {
        return;
    }
    index = fade_quad_count;
    color = fade_colour;
    fade_quads[index].opacity = opacity;
    fade_quads[index].color = color;
    fade_quads[index].depth = depth;
    fade_quad_count = index + 1;
}

/* --- 0x801CBA98: the fade task --- */

void fade_task(FadeTask *object)
{
    f32 span = fade_steps - 1.0f;
    f32 opacity;
    s32 count;

    if (span <= 0.0f) {
        span = 1.0f;
    }
    screen_fading = 1;
    fade_overlay_shown = 1;
    if (fade_toward_black == 1) {
        fade_level += 1.0f / span;
        if (fade_level >= 1.0f) {
            screen_fading = 0;
            fade_level = 1.0f;
            fade_steps = 30.0f;
        }
    } else {
        fade_level -= 1.0f / span;
        if (fade_level <= 0.0f) {
            fade_overlay_shown = 0;
            screen_fading = 0;
            fade_level = 0.0f;
            fade_steps = 30.0f;
        }
    }
    count = fade_quad_count;
    opacity = fade_level;
    if (count < 4) {
        fade_quads[count].opacity = opacity;
        fade_quads[count].color = fade_colour;
        fade_quads[count].depth = -1.0f;
        fade_quad_count = count + 1;
    }
    if (fade_task_kill_requested == 1) {
        object->flags_18 |= 0x40;
    }
}

/* --- 0x801CBB9C: start a fade from black --- */

/*
 * Starts a fade from black: the fade task fade_task lowers the overlay
 * level to 0 over about duration - 1 steps.
 */
void fade_start_from_black(f32 value) {
    fade_steps = value;
    fade_toward_black = 0;
}

/* --- 0x801CBBAC: start a fade to black --- */

/*
 * Starts a fade to black: the fade task fade_task raises the overlay
 * level to 1.0 over about duration - 1 steps.
 */
void fade_start_to_black(f32 value) {
    fade_steps = value;
    fade_toward_black = 1;
}

/* --- 0x801CBBBC: clear the fade overlay at once --- */

/*
 * Clears the fade overlay immediately: direction 0, level 0.0 and both
 * fade flags (screen_fading in progress, fade_overlay_shown active) cleared.
 */
void fade_clear_now(void) {
    f32 value = 0.0f;
    s32 zero = 0;

    fade_toward_black = zero;
    fade_level = value;
    screen_fading = zero;
    fade_overlay_shown = zero;
}

/* --- 0x801CBBD8: set the fade overlay to full black at once --- */

/*
 * Sets the fade overlay to full black immediately: direction 1, level
 * 1.0, not in progress, overlay active.
 */
void fade_set_black_now(void) {
    f32 value = 1.0f;

    fade_toward_black = 1;
    fade_level = value;
    screen_fading = 0;
    fade_overlay_shown = 1;
}

/* --- 0x801CBBF8: ask the fade task to flag its task object every step --- */

/*
 * Requests that the fade task fade_task set flag 0x40 on its task
 * object every step (cleared again by fade_reset_to_black).
 */
void fade_request_step_flag(void) {
    fade_task_kill_requested = 1;
}

/* --- 0x801CBC04: discard the queued overlay quads --- */

/*
 * Discards the queued overlay quads (queue fade_quads).
 */
void fade_discard_overlay_quads(void) {
    fade_quad_count = 0;
}

/* --- 0x801CBC10: restart the fade system --- */

/*
 * Restarts the fade system (fade_reset_to_black: full black, new fade task).
 */
void fade_restart(void) {
    fade_reset_to_black();
}

/* --- 0x801CBC30: restart the fade system and, in main modes 6 and 7, the idle dimmer --- */

/*
 * Restarts the fade system; in main modes 6 and 7 it first resets the
 * idle dimmer and spawns its task idle_dimmer_task.
 */
void fade_restart_with_idle_dimmer(void) {
    if (main_mode == 6 || main_mode == 7) {
        s32 zero = 0;

        idle_dimmer_disabled = zero;
        idle_dimmer_frames = zero;
        idle_dimmer_level = 0.0f;
        /* Level 0.0f; the dim rate is 30.0f. */
        idle_dimmer_rate = 30.0f;
        task_create_after_parent(task_layer0, idle_dimmer_task);
    }

    fade_reset_to_black();
}

/* --- 0x801CBC90: reset the fade system to full black and make its task --- */

static const f32 screen_width = 640.0f;

static const f32 screen_height = 480.0f;

static const f32 overlay_depth = -1.0f;

static const f32 full_level = 1.0f;

static const f32 default_duration = 30.0f;

static const f32 no_level = 0.0f;

void fade_reset_to_black(void) {
    f32 z;
    f32 state_b;
    f32 state_a;
    u32 color;

    z = screen_depth_map_range(overlay_depth);
    state_b = full_level;
    state_a = default_duration;
    fade_steps = state_a;
    fade_toward_black = 1;
    fade_level = state_b;
    screen_fading = 0;
    fade_task_kill_requested = 0;
    color = 0xFF000000;
    fade_colour = color;
    fade_quad_vertices[0].position.x = no_level;
    fade_quad_vertices[0].position.y = no_level;
    fade_quad_vertices[0].position.z = z;
    fade_quad_vertices[0].color = color;
    fade_quad_vertices[1].position.x = no_level;
    fade_quad_vertices[1].position.y = screen_height;
    fade_quad_vertices[1].position.z = z;
    fade_quad_vertices[1].color = color;
    fade_quad_vertices[2].position.x = screen_width;
    fade_quad_vertices[2].position.y = no_level;
    fade_quad_vertices[2].position.z = z;
    fade_quad_vertices[2].color = color;
    fade_quad_vertices[3].position.x = screen_width;
    fade_quad_vertices[3].position.y = screen_height;
    fade_quad_vertices[3].position.z = z;
    fade_quad_vertices[3].color = color;
    fade_quad_count = 0;
    task_create_after_parent(task_layer0, fade_task);
}
