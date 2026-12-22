/*
 * draw_context: the draw context stack and the near and far plane stack.
 *
 * A draw context (draw_context.h) is the render state a drawer works under: flags,
 * a texture identifier, a colour, the blend factors. They are kept on a 32-deep
 * stack (draw_context_stack, depth draw_context_depth): a drawer copies the current one
 * (draw_context_copy_current), changes what it needs, pushes it (draw_context_push, which applies it
 * through draw_context_apply, sending the renderer only what differs from the context
 * last applied, draw_context_current), draws, and pops (draw_context_pop). draw_context_fill_defaults fills a
 * context with defaults. The near and far planes have a stack of their own
 * (clip_planes_stack, clip_planes_push and clip_planes_pop). draw_context_reset_stacks resets both.
 */

#include "draw_context.h"

typedef signed int s32;
#include "draw_context.h"

typedef float f32;
#include "draw_context.h"

typedef unsigned int u32;
#include "draw_context.h"

typedef unsigned char u8;

#include "draw_context.h"

typedef struct PlanePair {
    f32 first;
    f32 second;
} PlanePair;

#include "draw_context.h"

typedef struct RouteTask RouteTask;

#include "draw_context.h"

typedef struct ContextColour {
    float x;
    float y;
    float z;
    float w;
} ContextColour;

/* The four colour floats of a context, as the one block the renderer takes. */
#define COLOUR(context) (*(ContextColour *)&(context)->alpha)

extern PlanePair clip_planes_stack[];
extern DrawContext draw_context_current;
extern DrawContext draw_context_stack[];
extern f32 fog_near;
extern f32 fog_far;
extern s32 clip_planes_depth;
extern s32 draw_context_depth;
extern f32 view_far;
extern f32 view_near;
extern s32 field_fog_enabled;
extern u32 forced_strip_set_mask;
extern u32 forced_strip_keep_mask;
extern u32 chunk_draw_flags;

extern void fog_turn_off_twin(void);
extern void fade_layer_apply_fog(void);
extern s32 words_blocks_equal(const void *first, const void *second, u32 size);
extern void words_copy_block(void *destination, const void *source, u32 length);
extern void chunk_cpu_set_four_values(ContextColour *value);
extern void chunk_cpu_set_forced_strip_flags(s32 first, s32 second);
extern void chunk_cpu_set_control_flags(s32 value);
extern void render_set_blend_side(s32 index, s32 value);
extern void view_set_near_far(f32 first, f32 second);
extern void block_copy_words(void *destination, const void *source, int count);

void clip_planes_pop(void);
void clip_planes_push(RouteTask *task);
void clip_planes_set(f32 x, f32 y);
void draw_context_choose_layer_path(void);
void draw_context_reapply(void);
void draw_context_reapply_full(void);
void draw_context_apply(DrawContext *state);
void draw_context_init_mode1(void *record);
void draw_context_fill_defaults(int mode, DrawContext *record);
void draw_context_reset_stacks(void);

/* --- 0x801CA8D8: pop the near and far planes --- */

void clip_planes_pop(void) {
    f32 first;
    f32 second;

    --clip_planes_depth;
    first = clip_planes_stack[clip_planes_depth].first;
    second = clip_planes_stack[clip_planes_depth].second;
    view_near = first;
    view_far = second;
    fog_near = first;
    fog_far = second;
    view_set_near_far(first, second);
}

/* --- 0x801CA92C: push the near and far planes --- */

/*
 * Pushes the current near/far projection plane pair (view_near,
 * view_far) onto the 32-entry stack clip_planes_stack; clip_planes_pop pops it.
 * The task argument is unused and there is no capacity check.
 */
void clip_planes_push(RouteTask *task) {
    s32 index = clip_planes_depth;
    s32 offset = index * 2;
    (void)task;

    ((float *)&clip_planes_stack)[offset] = view_near;
    clip_planes_depth = index + 1;
    ((float *)&clip_planes_stack)[offset + 1] = view_far;
}

/* --- 0x801CA95C: set the near and far planes --- */

void clip_planes_set(f32 x, f32 y) {
    fog_far = y;
    fog_near = x;
    view_set_near_far(x, y);
    view_near = x;
    view_far = y;
}

/* --- 0x801CA9A4: choose the screen-layer path by the current context's last word --- */

/*
 * Selects the screen-layer path from the current render-state stack
 * record: fade_layer_apply_fog when its state and the global enable are both 1,
 * otherwise fog_turn_off_twin.
 */
void draw_context_choose_layer_path(void) {
    if (draw_context_stack[draw_context_depth].fog == 1 && field_fog_enabled == 1) {
        fade_layer_apply_fog();
    } else {
        fog_turn_off_twin();
    }
}

/* --- 0x801CA9F8: apply the current context again --- */

/*
 * Re-applies the current (top) render-state stack record through
 * draw_context_apply.
 */
void draw_context_reapply(void) {
    draw_context_apply(&draw_context_stack[draw_context_depth]);
}

/* --- 0x801CAA2C: apply the applied context again in full --- */

void draw_context_reapply_full(void)
{
    chunk_cpu_set_control_flags(draw_context_current.flags);
    chunk_cpu_set_forced_strip_flags(draw_context_current.identifier, draw_context_current.value);
    render_set_blend_side(0, draw_context_current.blend_source);
    render_set_blend_side(1, draw_context_current.blend_destination);
    chunk_cpu_set_four_values(&COLOUR(&draw_context_current));
    if (draw_context_current.fog == 1 && field_fog_enabled == 1) {
        fade_layer_apply_fog();
    } else {
        fog_turn_off_twin();
    }
}

/* --- 0x801CAAD0: apply a draw context, sending only what has changed --- */

/*
 * draw_context_apply: apply a draw context, sending only what has changed.
 *
 * Game: compares the context with what the renderer last got: sets the control flags and the
 *   forced strip flags when they differ, sets both blend sides, sends the four colour values when
 *   they differ from the applied context draw_context_current, and turns the fog on
 *   (fade_layer_apply_fog) when the context asks for it and field_fog_enabled allows, else off.
 * In: the context.
 * Out: none.
 * Side effects: renderer state; updates draw_context_current.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void draw_context_apply(DrawContext *state)
{
    if ((u32)state->flags != chunk_draw_flags) {
        chunk_cpu_set_control_flags(state->flags);
    }
    if ((u32)state->identifier != forced_strip_keep_mask ||
        (u32)state->value != forced_strip_set_mask) {
        chunk_cpu_set_forced_strip_flags(state->identifier, state->value);
    }
    render_set_blend_side(0, state->blend_source);
    render_set_blend_side(1, state->blend_destination);
    if (words_blocks_equal(&COLOUR(state), &COLOUR(&draw_context_current),
                    sizeof(ContextColour)) != 1) {
        COLOUR(&draw_context_current) = COLOUR(state);
        chunk_cpu_set_four_values(&COLOUR(state));
    }
    if (state->fog != 0 && field_fog_enabled != 0) {
        fade_layer_apply_fog();
        draw_context_current.fog = 1;
    } else {
        fog_turn_off_twin();
        draw_context_current.fog = 0;
    }
}

/* --- 0x801CABE4: copy the current context out --- */

void draw_context_copy_current(void *destination) {
    block_copy_words(destination, &draw_context_stack[draw_context_depth], 10);
}

/* --- 0x801CAC1C: pop a context --- */

int draw_context_pop(DrawContext *destination) {
    if (draw_context_depth > 0) {
        if (destination != 0) {
            block_copy_words(destination, &draw_context_stack[draw_context_depth], 10);
        }
        draw_context_depth--;
        return 1;
    }
    return 0;
}

/* --- 0x801CAC7C: push a context and apply it --- */

int draw_context_push(const DrawContext *source) {
    if (draw_context_depth < 31) {
        draw_context_depth++;
        block_copy_words(&draw_context_stack[draw_context_depth], source, 10);
        draw_context_apply(&draw_context_stack[draw_context_depth]);
        return 1;
    }
    return 0;
}

/* --- 0x801CACEC: initialise a 0x28-byte render-state record in mode 1 --- */

/*
 * Departure from the decomp: the record is a pointer. Retail declares the parameter int (its
 * only caller, field_mode_init, passes field_draw_context as a pointer), which truncates it on a
 * 64-bit host. Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 */

void draw_context_init_mode1(void *record)
{
    draw_context_fill_defaults(1, record);
}

/* --- 0x801CAD14: default render-state record (mode 0) --- */

/*
 * Initialises a 0x28-byte render-state record in mode 0 (flag 0x4).
 */
void draw_context_init_default(void *record) {
    draw_context_fill_defaults(0, record);
}

/* --- 0x801CAD3C: fill a render-state record with defaults --- */

void draw_context_fill_defaults(int mode, DrawContext *record) {
    record->flags = 0x328;
    if (mode == 0) {
        record->flags |= 0x4;
    } else if (mode == 1) {
        record->flags |= 0x800;
    }

    record->identifier = -1;
    record->value = 0;
    record->alpha = 0.0f;
    record->red = 0.0f;
    record->green = 0.0f;
    record->blue = 0.0f;
    record->blend_source = 8;
    record->blend_destination = 6;
    record->fog = 0;
}

/* --- 0x801CADAC: reset both stacks and apply the default context --- */

void draw_context_reset_stacks(void) {
    clip_planes_depth = 0;
    draw_context_depth = 0;
    draw_context_fill_defaults(0, draw_context_stack);
    chunk_cpu_set_control_flags(draw_context_stack[0].flags);
    chunk_cpu_set_forced_strip_flags(draw_context_stack[0].identifier, draw_context_stack[0].value);
    render_set_blend_side(0, draw_context_stack[0].blend_source);
    render_set_blend_side(1, draw_context_stack[0].blend_destination);
    chunk_cpu_set_four_values(&COLOUR(&draw_context_stack[0]));
    if (draw_context_stack[0].fog == 1 && field_fog_enabled == 1) {
        fade_layer_apply_fog();
    } else {
        fog_turn_off_twin();
    }
    words_copy_block(&draw_context_current, draw_context_stack, 0x28);
}
