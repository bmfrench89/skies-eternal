/*
 * screen_filter: a full-screen colour filter. The frame so far is copied out of the
 * frame buffer into a texture and drawn back over the whole screen through a tint
 * (optionally inverted), so everything drawn before it takes the tint. screen_filter_set_buffers
 * gives it its copy buffers; a frame calls screen_filter_clear_and_copy before the scene and
 * screen_filter_apply with the tint after it. With copy format 1 a second copy is kept and
 * the two-copy path (screen_filter_draw_two_copies) is used.
 *
 * The functions are in retail address order (0x802AB460 to 0x802AC2EC) and still
 * carry their address names.
 */

#include "guest.h"
#include "render_state.h"
#include "scene_hooks.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;
typedef float f32;

typedef struct GXColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} GXColor;

extern u32 screen_filter_second_texture[];      /* the texture object of the second copy */
extern u32 screen_filter_first_texture[];      /* the texture object of the first copy */
extern int screen_filter_inverted;        /* nonzero: the tint is inverted */
extern GXColor screen_filter_clear_colour;
extern GXColor screen_filter_tev_colour;
extern GXColor screen_filter_channel_colour;
extern GXColor screen_filter_material_colour;
extern GXColor clear_colour;    /* the clear colour */
extern GXColor screen_filter_tint;    /* the tint */
extern s32 screen_filter_copy_format;        /* the copy format */
extern void *screen_filter_second_buffer;      /* the second copy's buffer */
extern void *screen_filter_first_buffer;      /* the first copy's buffer */

extern void fn_8024CD94(u32 attribute, u32 type);
extern void fn_8024D25C(void);
extern void fn_8024DA9C(u32 stage, u32 color_operation, u32 alpha_operation, u32 color_input, u32 alpha_input, u32 constant);
extern void fn_8024DD6C(u32 value);
extern void fn_8024E0A0(void);
extern void fn_8024E0C4(void);
extern void fn_8024E478(int primitive, int format, u16 count);
extern void fn_8024E6DC(u32 mode);
extern void fn_8024E938(u16 left, u16 top, u16 width, u16 height);
extern void fn_8024EA04(u16 width, u16 height, u32 format, u8 mipmap);
extern void fn_8024EEE8(GXColor clear_color, u32 clear_depth);
extern void fn_8024F2F0(void *destination, u8 clear);
extern void fn_8024F8B4(u32 channel, GXColor color);
extern void fn_8024F9A8(u32 channel, GXColor color);
extern void fn_8024FA9C(u32 value);
extern void fn_8024FAE0(u32 slot, u32 value, u32 arg2, u32 arg3, u32 arg4, u32 arg5, u32 mode);
extern void fn_8024FDD0(void *object, void *image, u16 width, u16 height, u32 format, u32 wrap_s, u32 wrap_t, u8 mipmap);
extern void fn_8025008C(void *object, u32 minimum_filter, u32 magnification_filter, f32 minimum_level, f32 maximum_level,
                        f32 level_bias, u8 bias_clamp, u8 edge_level, u32 maximum_anisotropy);
extern void fn_80250228(void *object, u32 *minimum_filter, u32 *magnification_filter, f32 *minimum_level, f32 *maximum_level,
                        f32 *level_bias, u8 *bias_clamp, u8 *edge_level, u32 *maximum_anisotropy);
extern void fn_802504A4(void *object, u32 texture_map);
extern void fn_80250850(void);
extern void fn_80251138(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4);
extern void fn_8025117C(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4);
extern void fn_802511C0(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
extern void fn_80251228(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
extern void fn_80251290(u32 id, GXColor color);
extern void fn_802513DC(u32 stage, u32 raster_selection, u32 texture_selection);
extern void fn_80251430(u32 stage, u32 coordinate, u32 texture_map, u32 color_channel, u32 enable);
extern void fn_802514C8(u32 comparison_0, u8 reference_0, u32 operation, u32 comparison_1, u8 reference_1);
extern void fn_802515A0(u32 stage, u32 coordinate, u32 texture_map, u32 color_channel);
extern void fn_80251778(u32 value);
extern void fn_80251A58(u32 type, u32 source, u32 destination, u32 operation);
extern void fn_80251B04(u8 enabled, u32 function, u8 update);
extern void fn_80251B38(u32 value);
extern void render_forget_loaded_state(void);
extern void view_load_screen_projection(void);

void screen_filter_draw_one_copy(void);
void screen_filter_draw_two_copies(void);
void skies_gx_break_pass(void); /* src/sdk/gx_copy.cpp */

/* --- 0x802AB460: copy the screen, draw it back tinted, and restore the modes --- */

/* Viewport extent block: width and height at 0x28/0x2C. */

/* Shared render state: saved z-mode (0x00..0x04) and blend mode (0x22..0x28). */

/* Store the 0..1 RGB tint as an opaque byte colour, run the display setup for the
 * current mode, then restore the saved blend and z modes. */
void screen_filter_apply(f32 red, f32 green, f32 blue)
{
    skies_scene_barrier(); /* port: the frame is read: what waits is drawn first (decision 0054) */
    screen_filter_tint.r = 255.0f * red;
    screen_filter_tint.g = 255.0f * green;
    screen_filter_tint.b = 255.0f * blue;
    screen_filter_tint.a = 0xFF;
    fn_8024E938(0, 0, projection_state.width, projection_state.height);
    fn_8024EA04(projection_state.width, projection_state.height, 0x28, 0);
    if (screen_filter_copy_format == 1) {
        fn_8024F2F0(screen_filter_second_buffer, 0);
    } else {
        fn_8024F2F0(screen_filter_second_buffer, 1);
    }
    fn_80251B04(0, 7, 0);
    fn_80251A58(1, 1, 0, 0);
    fn_8024E0A0();
    fn_8024E0C4();
    fn_80250850();
    fn_802504A4(screen_filter_second_texture, 3);
    if (screen_filter_copy_format == 1) {
        screen_filter_draw_two_copies();
    } else {
        screen_filter_draw_one_copy();
    }
    fn_8024EEE8(clear_colour, 0xFFFFFF);
    fn_80251A58(render_state_current.blend_type, render_state_current.source_factor,
                render_state_current.destination_factor, render_state_current.logic_op);
    fn_80251B04(render_state_current.z_enable, render_state_current.z_function,
                render_state_current.z_update);
    render_forget_loaded_state();
}

/* --- 0x802AB608: clear for the filter and take the first copy --- */

/* Draw a flat-coloured quad over the viewport extent (projection_state.width, [11]). */
static inline void draw_clear_quad(GXColor color)
{
    float width;
    view_load_screen_projection();
    fn_8024D25C();
    fn_8024CD94(9,1);
    fn_8024FAE0(4,0,0,0,0,2,2);
    fn_8024FAE0(5,0,0,0,0,2,2);
    fn_8024F8B4(4,color);
    fn_8024F9A8(4,color);
    fn_8024FA9C(1);
    fn_8024DD6C(0);
    fn_80251778(1);
    fn_802515A0(0,255,255,4);
    fn_80251138(0,15,15,15,10);
    fn_802511C0(0,0,0,0,1,0);
    fn_8025117C(0,7,7,7,5);
    fn_80251228(0,0,0,0,1,0);
    fn_8024E6DC(0);
    fn_8024E478(0x80,0,4);
    /* Four screen-space quad corners (x, y, z) written straight to the GX FIFO. */
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    width = projection_state.width;
    skies_fifo_f32((float)(width));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(width));
    skies_fifo_f32((float)(projection_state.height));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(width)); /* Retail uses the width, not the height, for the last corner's y. */
    skies_fifo_f32((float)(0.0f));
}

void screen_filter_clear_and_copy(void)
{
    skies_scene_barrier(); /* port: as in screen_filter_apply */
    fn_80251B38(1);
    fn_802514C8(7,0,0,7,0);
    fn_80251B04(0,0,0);
    fn_8024EEE8(screen_filter_clear_colour,0xFFFFFF);
    fn_8024E938(0,0,projection_state.width,projection_state.height);
    if (screen_filter_copy_format == 1) {
        fn_8024EA04(projection_state.width,projection_state.height,0x28,0);
        fn_8025117C(0,6,7,7,7);
        fn_8024F2F0(screen_filter_first_buffer,0);
        fn_80251B04(1,7,0);
        fn_80251A58(2,1,1,7);
        draw_clear_quad(screen_filter_clear_colour);
    } else {
        fn_8024EA04(projection_state.width,projection_state.height,screen_filter_copy_format,0);
        fn_8024F2F0(screen_filter_first_buffer,1);
    }
    fn_80251B04(1,3,0);
}

/* --- 0x802AB8FC: draw the copy back through the tint (one copy) --- */

/* Copies the RGB channels of src to dst (alpha untouched), inverting them when
 * invert is set. The callers pass the same colour as src and dst; retail's
 * else path still re-stores g and b (the compiler drops only the r self-copy). */
static inline void CopyColorRGB(GXColor *dst, const GXColor *src, int invert) {
    if (invert) {
        dst->r = 255 - src->r;
        dst->g = 255 - src->g;
        dst->b = 255 - src->b;
    } else {
        dst->r = src->r;
        dst->g = src->g;
        dst->b = src->b;
    }
}

void screen_filter_draw_one_copy(void) {
    GXColor color;
    f32 scale;

    view_load_screen_projection();
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(13, 1);
    fn_8024DD6C(1);
    fn_8024DA9C(0, 1, 4, 60, 0, 125);
    fn_802504A4(screen_filter_first_texture, 2);
    fn_8024FA9C(0);
    fn_8024FAE0(4, 0, 0, 0, 0, 2, 2);
    fn_8024FAE0(5, 0, 0, 0, 0, 2, 2);
    fn_80251778(2);
    fn_802515A0(0, 0, 3, 255);
    fn_802515A0(1, 0, 2, 255);
    fn_80251290(1, screen_filter_tev_colour);

    color = screen_filter_tint;
    CopyColorRGB(&color, &color, screen_filter_inverted);
    fn_80251290(2, color);
    fn_80251138(0, 2, 8, 4, 15);
    fn_802511C0(0, 8, 0, 0, 1, 0);
    if (screen_filter_inverted != 0) {
        fn_80251138(1, 8, 15, 0, 15);
    } else {
        fn_80251138(1, 8, 15, 15, 0);
    }
    fn_802511C0(1, 0, 0, 0, 1, 0);
    fn_8024E478(0x80, 0, 4);
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    scale = projection_state.width;
    skies_fifo_f32((float)(scale));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(1.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(scale));
    scale = projection_state.height;
    skies_fifo_f32((float)(scale));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(1.0f));
    skies_fifo_f32((float)(1.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(scale));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(1.0f));
}

/*
 * screen_filter_adreno_break: a workaround for the Odin 3 Portal's Vulkan driver (Adreno 830),
 * called between the filter's OR quad and its tint quad.
 *
 * Game: none (a port addition). Retail draws the three quads back to back.
 * In: none; uses the OR quad's state (texture, TEV, blend), which it leaves as it found it.
 * Out: none.
 * Side effects: ends aurora's EFB render pass (skies_gx_break_pass, no copy), then draws one
 *   full-screen quad with blend ZERO, ONE (it writes back what is there) as the new pass's first
 *   draw, and sets the OR quad's logic-op blend again. Nothing drawn changes: on the Mac the
 *   Glacia save's frames match and the replay suite passes.
 * Why: on the Odin 3, in the pass resumed after the filter's EFB copy, the filter's quads come
 *   out wrong in most frames (the screen goes cyan: 94% of frames on a Glacia save; Vyse's
 *   shadow and the minimap blink). A pass break alone moves the fault to the next draw: after
 *   the OR quad it loses the tint quad (no shadow), after the tint quad the minimap. Break plus
 *   one draw that changes nothing: 0% wrong over two 3000-frame runs, no measurable GPU cost.
 *   the development notes have the case.
 * Confirmed: Odin 3 runs from the Glacia save, scored cell by cell against the Mac (2026-12-18).
 */
static void screen_filter_adreno_break(void) {
    f32 w = projection_state.width;
    f32 h = projection_state.height;

    skies_gx_break_pass();
    fn_80251A58(1, 0, 1, 0);
    fn_8024E478(0x80, 0, 4);
    skies_fifo_f32(0.0f); skies_fifo_f32(0.0f); skies_fifo_f32(0.0f); skies_fifo_f32(0.0f); skies_fifo_f32(0.0f);
    skies_fifo_f32(w); skies_fifo_f32(0.0f); skies_fifo_f32(0.0f); skies_fifo_f32(1.0f); skies_fifo_f32(0.0f);
    skies_fifo_f32(w); skies_fifo_f32(h); skies_fifo_f32(0.0f); skies_fifo_f32(1.0f); skies_fifo_f32(1.0f);
    skies_fifo_f32(0.0f); skies_fifo_f32(h); skies_fifo_f32(0.0f); skies_fifo_f32(0.0f); skies_fifo_f32(1.0f);
    fn_80251A58(2, 1, 1, 7);
}

/* --- 0x802ABB9C: draw the copy back through the tint (two copies) --- */

/* Material and ambient colour of channel 4 (GX_COLOR0A0) set together. */
static inline void SetChannelColor(GXColor color)
{
    fn_8024F8B4(4, color);
    fn_8024F9A8(4, color);
}

void screen_filter_draw_two_copies(void) {
    GXColor tint;
    GXColor register_color;
    GXColor material;
    f32 dimension;

    fn_80251A58(2, 1, 1, 1);
    material = screen_filter_material_colour;
    view_load_screen_projection();
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024FAE0(4, 0, 0, 0, 0, 2, 2);
    fn_8024FAE0(5, 0, 0, 0, 0, 2, 2);
    SetChannelColor(material);
    fn_8024FA9C(1);
    fn_8024DD6C(0);
    fn_80251778(1);
    fn_802515A0(0, 255, 255, 4);
    fn_80251138(0, 15, 15, 15, 10);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    fn_8025117C(0, 7, 7, 7, 5);
    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_8024E6DC(0);
    fn_8024E478(0x80, 0, 4);
    skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f));
    dimension = projection_state.width;
    skies_fifo_f32((float)(dimension)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(dimension)); skies_fifo_f32((float)(projection_state.height)); skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(dimension)); skies_fifo_f32((float)(0.0f));

    view_load_screen_projection();
    fn_802504A4(screen_filter_first_texture, 2);
    fn_8024FA9C(1);
    fn_8024FAE0(4, 0, 0, 0, 0, 2, 2);
    fn_8024FAE0(5, 0, 0, 0, 0, 2, 2);
    fn_8024F8B4(4, screen_filter_channel_colour);
    fn_8024F9A8(4, screen_filter_channel_colour);
    fn_8024DD6C(1);
    fn_8024DA9C(0, 1, 4, 60, 0, 125);
    fn_80251778(1);
    fn_802515A0(0, 0, 2, 4);
    fn_80251138(0, 15, 8, 10, 15);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    fn_8025117C(0, 7, 4, 5, 7);
    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_80251430(0, 0, 1, 2, 3);
    fn_802513DC(0, 0, 0);
    fn_80251B04(0, 7, 0);
    fn_80251A58(2, 1, 1, 7);
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(13, 1);
    fn_8024E6DC(0);
    fn_8024E478(0x80, 0, 4);
    skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f));
    dimension = projection_state.width;
    skies_fifo_f32((float)(dimension)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(1.0f)); skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(dimension));
    dimension = projection_state.height;
    skies_fifo_f32((float)(dimension)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(1.0f)); skies_fifo_f32((float)(1.0f));
    skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(dimension)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(1.0f));
    screen_filter_adreno_break();

    fn_8024FA9C(1);
    fn_80251778(1);
    fn_802515A0(0, 0, 3, 4);
    register_color = screen_filter_tev_colour;
    fn_80251290(1, register_color);
    /* Optionally inverted RGB of the fade tint; alpha is kept. */
    tint = screen_filter_tint;
    CopyColorRGB(&tint, &tint, screen_filter_inverted);
    fn_80251290(2, tint);
    fn_80251138(0, 2, 8, 4, 15);
    fn_802511C0(0, 8, 0, 0, 1, 0);
    if (screen_filter_inverted != 0) {
        fn_80251A58(1, 0, 3, 0);
    } else {
        fn_80251A58(1, 1, 1, 0);
    }
    fn_8024E478(0x80, 0, 4);
    skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f));
    dimension = projection_state.width;
    skies_fifo_f32((float)(dimension)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(1.0f)); skies_fifo_f32((float)(0.0f));
    skies_fifo_f32((float)(dimension));
    dimension = projection_state.height;
    skies_fifo_f32((float)(dimension)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(1.0f)); skies_fifo_f32((float)(1.0f));
    skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(dimension)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(0.0f)); skies_fifo_f32((float)(1.0f));
}

/* --- 0x802AC160: give the filter its two copy buffers and their format --- */

/* Record the two frame-copy buffers and format, then initialise both texture objects
   with nearest (0) min/mag filtering over the viewport extent. */
void screen_filter_set_buffers(void *image, void *second_image, u32 format)
{
    u32 minimum_filter;
    u32 magnification_filter;
    f32 minimum_level;
    f32 maximum_level;
    f32 level_bias;
    u32 maximum_anisotropy;
    u8 bias_clamp;
    u8 edge_level;

    screen_filter_first_buffer = image;
    screen_filter_second_buffer = second_image;
    screen_filter_copy_format = format;
    fn_8024FDD0(screen_filter_second_texture, second_image, projection_state.width, projection_state.height, 1, 0, 0, 0);
    fn_80250228(screen_filter_second_texture, &minimum_filter, &magnification_filter, &minimum_level,
                &maximum_level, &level_bias, &bias_clamp, &edge_level, &maximum_anisotropy);
    minimum_filter = 0;
    magnification_filter = 0;
    fn_8025008C(screen_filter_second_texture, minimum_filter, magnification_filter, minimum_level, maximum_level,
                level_bias, bias_clamp, edge_level, maximum_anisotropy);
    fn_8024FDD0(screen_filter_first_texture, screen_filter_first_buffer, projection_state.width, projection_state.height,
                screen_filter_copy_format, 0, 0, 0);
    fn_80250228(screen_filter_first_texture, &minimum_filter, &magnification_filter, &minimum_level,
                &maximum_level, &level_bias, &bias_clamp, &edge_level, &maximum_anisotropy);
    minimum_filter = 0;
    magnification_filter = 0;
    fn_8025008C(screen_filter_first_texture, minimum_filter, magnification_filter, minimum_level, maximum_level,
                level_bias, bias_clamp, edge_level, maximum_anisotropy);
}

/* --- 0x802AC2EC: choose whether the tint is inverted --- */

void screen_filter_set_inverted(int value) {
    screen_filter_inverted = value;
}
