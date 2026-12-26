/*
 * The renderer's shared state records (engine/render): the render state and the
 * camera's projection. Retail-layout globals in .bss; the
 * sources of engine/render read and write them by field.
 */
#ifndef SKIES_RENDER_STATE_H
#define SKIES_RENDER_STATE_H

#include "guest.h"

/*
 * render_state_current: the render state the game sets and the draw setups read: the depth
 * test, how textures are sampled, the blend, the screen's bounds, and which texture is
 * bound. render_reset_state (setup.c) gives it its defaults.
 */
typedef struct RenderState {
    unsigned short z_enable, z_function, z_update;
    unsigned short bias_clamp, edge_lod, anisotropy;
    float scale0C, distance10, lod_bias;
    unsigned short filter, min_filter, mag_filter;
    unsigned short wrap_s, wrap_t;                /* 0 clamp, 1 repeat, 2 mirror */
    unsigned short blend_type, source_factor, destination_factor, logic_op;
    unsigned short mode2A;                        /* 1: the TEV setups ignore the material's alpha */
    unsigned char unknown2C[8];
    float left, top, right, bottom;               /* the screen's bounds */
    GuestPtr list_44;
    signed int current_48;                        /* the bound slot's key, or -1 */
    unsigned int palette_4C;
} RenderState;

_Static_assert(sizeof(RenderState) == 0x50, "the render state keeps its retail 0x50 bytes");
_Static_assert(__builtin_offsetof(RenderState, blend_type) == 0x22 && __builtin_offsetof(RenderState, left) == 0x34 &&
                   __builtin_offsetof(RenderState, current_48) == 0x48,
               "the render state's fields keep their retail offsets");

/*
 * projection_state: the screen side of the projection. distance is from the eye to the
 * projection plane (set from the field of view and width); scale_x and scale_y are the
 * aspect scales times it (scale_y negated), inverse_x and inverse_y their reciprocals.
 */
typedef struct ProjectionState {
    float scale_x, scale_y, center_x, center_y;
    float inverse_x, inverse_y, distance;
    float aspect_x, aspect_y, aspect, width, height;
} ProjectionState;

/* view_frustum: the frustum. The four bounds are the screen's edges; right, left,
 * bottom and top are those edges relative to the projection's centre. */
typedef struct ClipState {
    float far_distance, near_distance;
    float right, left, bottom, top;
    float bound_left, bound_top, bound_right, bound_bottom;
} ClipState;

extern RenderState render_state_current;
extern ProjectionState projection_state;
extern ClipState view_frustum;

/*
 * skies: a port addition to a draw context's flags (chunk_draw_flags), in a bit the game does not
 * use. The game fades a model by the context's alpha, which it adds to the material's colour, and a
 * corner that has a colour of its own does not use the material's. With this flag such corners fade
 * too (chunk_cpu.c, fade_corner_colours).
 */
#define SKIES_DRAW_FADE_CORNERS 0x00010000u

#endif
