/*
 * primitives: lines, strips and a sprite rectangle, drawn straight from vertex arrays.
 *
 * What menus, the message window, the HUD and effects draw with. Each kind comes in
 * two forms. The 2D form takes screen coordinates: view_load_screen_projection loads the screen
 * projection, and each vertex's z is mapped into the depth range by depth_2d_scale and
 * depth_2d_offset. The 3D form (view_load_projection) goes through the current matrix and takes z
 * as it is. A "begin" picks the render preset (4 coloured, 0 textured, 5 lines) with
 * the caller's blending switch; colours arrive as 0xAARRGGBB and are sent as RGBA.
 *
 * sprite_rect_blend (the sprite rectangle's blending switch) is laid out as a pointer;
 * primitive_apply_pipeline_preset takes the switch as a number, so sprite_rect_draw calls it through a cast
 * until that global's layout is settled.
 *
 * The functions are in retail address order (0x80289B70 to 0x8028A8C0, then 0x80290ED4
 * to 0x80291428) and still carry their address names.
 */

#include "vec3f.h"
#include "scene_hooks.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

typedef struct GXColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} GXColor;

typedef struct ColoredVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 color;            /* 0xAARRGGBB */
} ColoredVertex;

typedef struct TexturedVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 s;
    f32 t;
    u32 color;            /* 0xAARRGGBB */
} TexturedVertex;

typedef struct SpriteRect {
    f32 x0, y0;
    f32 x1, y1;
    f32 u0, v0;
    f32 u1, v1;
} SpriteRect;

extern f32 depth_2d_scale;              /* 2D depth: scale */
extern f32 depth_2d_offset;              /* 2D depth: offset */
extern GXColor primitive_line_colour;          /* the line colour */
/* The sprite rectangle: 1 for one colour, else two; its colours; its blending switch. */
extern s32 sprite_rect_one_colour;
extern s32 loaded_projection; /* 0: the screen's (view.c) */
extern u32 sprite_rect_second_colour;
extern u32 sprite_rect_colour;
extern void *sprite_rect_blend;

extern void fn_8024E478(int primitive, int format, u16 count);
extern void fn_8024E5F0(int width, int tex_offsets);
extern void fn_8024F9A8(int channel, GXColor color);
extern void primitive_apply_pipeline_preset(s32 preset, s32 enabled);
extern void view_load_projection(void);
extern void view_load_screen_projection(void);
extern s32 render_texture_bind_current_list(s32 index);

static inline void GXPosition3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32((float)(x));
    skies_fifo_f32((float)(y));
    skies_fifo_f32((float)(z));
}

static inline void GXColor1u32(u32 color)
{
    skies_fifo_u32((unsigned int)(color));
}

static inline void GXTexCoord2f32(f32 s, f32 t)
{
    skies_fifo_f32((float)(s));
    skies_fifo_f32((float)(t));
}
typedef int s32;

/* --- 0x80289B70: draw lines from 2D points at one depth --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* skies: GXWGFifo is skies_fifo_*() */

/* Line list from packed (x, y) pairs; every vertex takes the same depth,
 * mapped through the current depth scale and offset. */
void primitive_draw_lines_2d(const f32 *points, s32 count, f32 depth)
{
    s32 lines;
    s32 i;

    lines = count >> 1;
    view_load_screen_projection();
    fn_8024E478(0xA8, 0, count);
    depth = depth * depth_2d_scale + depth_2d_offset;
    for (i = 0; i < lines; i++) {
        GXPosition3f32(points[0], points[1], depth);
        GXPosition3f32(points[2], points[3], depth);
        points += 4;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80289EC8: draw lines from 3D points --- */

/* skies: GXWGFifo is skies_fifo_*() */

/* Emit `count` points as `count / 2` independent line segments. */
void primitive_draw_lines_3d(const Vec3f *points, s32 count)
{
    s32 lines;
    s32 i;

    lines = count >> 1;
    view_load_projection();
    fn_8024E478(0xA8, 0, count);
    for (i = 0; i < lines; i++) {
        GXPosition3f32(points[0].x, points[0].y, points[0].z);
        GXPosition3f32(points[1].x, points[1].y, points[1].z);
        points += 2;
    }
}

/* --- 0x8028A054: end 2D lines (empty) --- */

void primitive_end_lines_2d(void) {
}

/* --- 0x8028A058: set up line drawing: colour, blending, width --- */

/* Cached material colour of the line-drawing state. */

void fn_8024F9A8(int channel, GXColor color); /* GXSetChanMatColor */
void fn_8024E5F0(int width, int tex_offsets); /* GXSetLineWidth */

/*
 * Line-drawing state setup: applies render preset 5 with the caller's enabled flag, unpacks the
 * 0xAARRGGBB colour into the cached GXColor and sets it as the GX_COLOR0A0 material colour, then
 * sets the GX line width (1/6-pixel units) to 12 * (0.16 + width) with no texture offset.
 */
void primitive_setup_lines(u32 color, int enabled, f32 width)
{
    primitive_apply_pipeline_preset(5, enabled);

    primitive_line_colour.a = color >> 24;
    primitive_line_colour.r = color >> 16;
    primitive_line_colour.g = color >> 8;
    primitive_line_colour.b = color;
    fn_8024F9A8(4, primitive_line_colour);

    fn_8024E5F0((int)(12.0f * (0.16f + width)), 0);
}

/* --- 0x8028A0F4: draw a coloured strip, 2D --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* skies: GXWGFifo is skies_fifo_*() */

/* Emits `count` coloured vertices as a GX triangle strip (0x98) through vertex
   format 0. Depth is remapped with the global scale/offset pair and each
   colour word is rotated left by 8 bits before it is written. */
void primitive_draw_coloured_strip_2d(ColoredVertex *vertex, int count)
{
    int index;

    fn_8024E478(0x98, 0, count);
    for (index = 0; index < count; index++) {
        GXPosition3f32(vertex->x, vertex->y, vertex->z * depth_2d_scale + depth_2d_offset);
        GXColor1u32(__rlwinm(vertex->color, 8, 0, 31));
        vertex++;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8028A268: end a coloured 2D strip (empty) --- */

void primitive_end_coloured_strip_2d(void) {
}

/* --- 0x8028A26C: begin a coloured 2D strip --- */

void primitive_begin_coloured_strip_2d(s32 enabled) {
    view_load_screen_projection();
    primitive_apply_pipeline_preset(4, enabled);
}

/* --- 0x8028A2A4: end a coloured 3D strip (empty) --- */

/* Port: under the 2.0 scene path (SKIES_SCENE, src/features/graphics/scene.c, decision 0054) a
 * run of coloured 3D strips, from its begin to its end, is handed to the scene, which draws it
 * later through these same functions with the path held off. Off by default, when the hooks
 * change nothing. */

void primitive_end_coloured_strip_3d(void) {
    if (skies_scene_live != 0) {
        skies_scene_run_end(); /* port: the scene has the run's strips (decision 0054) */
    }
}

/* --- 0x8028A2A8: draw a coloured strip, 3D --- */

/* skies: GXWGFifo is skies_fifo_*() */

/* Submit `count` coloured vertices as a triangle strip (GX primitive 0x98). Colours are stored
 * RGBA and rotated to ARGB for the FIFO. */
void primitive_draw_coloured_strip_3d(const ColoredVertex *vertices, s32 count)
{
    s32 i;

    if (skies_scene_live != 0 && skies_scene_run_strip(vertices, count) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    fn_8024E478(0x98, 0, count);
    for (i = 0; i < count; i++) {
        GXPosition3f32(vertices->x, vertices->y, vertices->z);
        GXColor1u32(__rlwinm(vertices->color, 8, 0, 31));
        vertices++;
    }
}

/* --- 0x8028A3E0: begin a coloured 3D strip --- */

void primitive_begin_coloured_strip_3d(s32 enabled) {
    view_load_projection();
    primitive_apply_pipeline_preset(4, enabled);
    if (skies_scene_live != 0) {
        skies_scene_run_begin(enabled, __builtin_return_address(0)); /* port: decision 0054 */
    }
}

/* --- 0x8028A418: begin and draw a coloured strip, 3D --- */

/* skies: GXWGFifo is skies_fifo_*() */

/* Select render preset 4, then submit `count` coloured vertices as a
 * triangle strip. Colours are stored RGBA and rotated to ARGB for the FIFO. */
void primitive_coloured_strip_3d(const ColoredVertex *vertices, s32 count, s32 enabled)
{
    s32 i;

    if (skies_scene_live != 0 &&
        skies_scene_take_coloured(vertices, count, enabled, __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    view_load_projection();
    primitive_apply_pipeline_preset(4, enabled);
    fn_8024E478(0x98, 0, count);
    for (i = 0; i < count; i++) {
        GXPosition3f32(vertices->x, vertices->y, vertices->z);
        GXColor1u32(__rlwinm(vertices->color, 8, 0, 31));
        vertices++;
    }
}

/* --- 0x8028A56C: draw a textured strip, 2D --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* skies: GXWGFifo is skies_fifo_*() */

/* Submit `count` coloured, textured vertices as a triangle strip; z is mapped
 * through the current depth scale and offset. */
void primitive_draw_textured_strip_2d(const TexturedVertex *vertices, s32 count)
{
    s32 i;

    fn_8024E478(0x98, 0, count);
    for (i = 0; i < count; i++) {
        GXPosition3f32(vertices->x, vertices->y, vertices->z * depth_2d_scale + depth_2d_offset);
        GXColor1u32(__rlwinm(vertices->color, 8, 0, 31));
        GXTexCoord2f32(vertices->s, vertices->t);
        vertices++;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8028A6B8: end a textured 2D strip (empty) --- */

void primitive_end_textured_strip_2d(void) {
}

/* --- 0x8028A6BC: begin a textured 2D strip --- */

void primitive_begin_textured_strip_2d(s32 enabled) {
    view_load_screen_projection();
    primitive_apply_pipeline_preset(0, enabled);
}

/* --- 0x8028A6F4: end a textured 3D strip (empty) --- */

void primitive_end_textured_strip_3d(void) {
}

/* --- 0x8028A6F8: draw a textured strip, 3D --- */

/* skies: GXWGFifo is skies_fifo_*() */

/* Emits `count` textured, coloured vertices as a GX triangle strip (0x98)
   through vertex format 0: position, colour rotated left by 8 bits, then
   the texture coordinate. */
void primitive_draw_textured_strip_3d(TexturedVertex *vertex, int count)
{
    int index;

    fn_8024E478(0x98, 0, count);
    for (index = 0; index < count; index++) {
        GXPosition3f32(vertex->x, vertex->y, vertex->z);
        GXColor1u32(__rlwinm(vertex->color, 8, 0, 31));
        GXTexCoord2f32(vertex->s, vertex->t);
        vertex++;
    }
}

/* --- 0x8028A888: begin a textured 3D strip --- */

void primitive_begin_textured_strip_3d(s32 enabled) {
    view_load_projection();
    primitive_apply_pipeline_preset(0, enabled);
}

/* --- 0x8028A8C0: begin and draw a textured strip, 3D --- */

/* skies: GXWGFifo is skies_fifo_*() */

/* Select render preset 0, then submit `count` coloured, textured vertices
 * as a triangle strip. */
void primitive_textured_strip_3d(const TexturedVertex *vertices, s32 count, s32 enabled)
{
    s32 i;

    if (skies_scene_live != 0 &&
        skies_scene_take_textured(3, vertices, count, enabled, __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    primitive_apply_pipeline_preset(0, enabled);
    view_load_projection();
    fn_8024E478(0x98, 0, count);
    for (i = 0; i < count; i++) {
        GXPosition3f32(vertices->x, vertices->y, vertices->z);
        GXColor1u32(__rlwinm(vertices->color, 8, 0, 31));
        GXTexCoord2f32(vertices->s, vertices->t);
        vertices++;
    }
}

/* --- 0x80290ED4: begin and draw a coloured strip, 2D --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* skies: GXWGFifo is skies_fifo_*() */

/* Select render preset 4, then submit `count` coloured vertices as a
 * triangle strip with z mapped through the current depth scale and offset. */
void primitive_coloured_strip_2d(const ColoredVertex *vertices, s32 count, s32 enabled)
{
    s32 i;

    if (skies_scene_live != 0 &&
        skies_scene_take_coloured_2d(vertices, count, enabled, __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    view_load_screen_projection();
    primitive_apply_pipeline_preset(4, enabled);
    fn_8024E478(0x98, 0, count);
    for (i = 0; i < count; i++) {
        GXPosition3f32(vertices->x, vertices->y, vertices->z * depth_2d_scale + depth_2d_offset);
        GXColor1u32(__rlwinm(vertices->color, 8, 0, 31));
        vertices++;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80291064: begin and draw a textured strip, 2D --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* skies: GXWGFifo is skies_fifo_*() */

/* Select render preset 0, then submit `count` coloured, textured vertices as
 * a triangle strip with z mapped through the current depth scale and offset. */
void primitive_textured_strip_2d(const TexturedVertex *vertices, s32 count, s32 enabled)
{
    s32 i;

    if (skies_scene_live != 0 &&
        skies_scene_take_textured(2, vertices, count, enabled, __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    view_load_screen_projection();
    primitive_apply_pipeline_preset(0, enabled);
    fn_8024E478(0x98, 0, count);
    for (i = 0; i < count; i++) {
        GXPosition3f32(vertices->x, vertices->y, vertices->z * depth_2d_scale + depth_2d_offset);
        GXColor1u32(__rlwinm(vertices->color, 8, 0, 31));
        GXTexCoord2f32(vertices->s, vertices->t);
        vertices++;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802911CC: draw a sprite rectangle with the current sprite colours --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* skies: GXWGFifo is skies_fifo_*() */

void sprite_rect_draw(SpriteRect *rect, f32 z)
{
    f32 u0, v0, u1, v1;
    f32 x0, y0, x1, y1;
    u32 color;
    u32 second;

    if (skies_scene_live != 0) {
        if (skies_scene_take_rect(rect, z, __builtin_return_address(0)) != 0) {
            return; /* port: the scene draws it (decision 0054) */
        }
        if (loaded_projection != 0) {
            view_load_screen_projection(); /* what waited was drawn since sprite_rect_begin */
        }
    }
    z = z * depth_2d_scale + depth_2d_offset;
    x0 = rect->x0;
    y0 = rect->y0;
    x1 = rect->x1;
    y1 = rect->y1;
    u0 = rect->u0;
    v0 = rect->v0;
    u1 = rect->u1;
    v1 = rect->v1;
    if (sprite_rect_one_colour == 1) {
        ((void (*)(s32, void *))primitive_apply_pipeline_preset)(0, sprite_rect_blend);
        fn_8024E478(0x80, 0, 4);
        GXPosition3f32(x0, y0, z);
        color = sprite_rect_colour;
        GXColor1u32(color);
        GXTexCoord2f32(u0, v0);
        GXPosition3f32(x0, y1, z);
        GXColor1u32(color);
        GXTexCoord2f32(u0, v1);
        GXPosition3f32(x1, y1, z);
        GXColor1u32(color);
        GXTexCoord2f32(u1, v1);
        GXPosition3f32(x1, y0, z);
        GXColor1u32(color);
        GXTexCoord2f32(u1, v0);
    } else {
        ((void (*)(s32, void *))primitive_apply_pipeline_preset)(1, sprite_rect_blend);
        fn_8024E478(0x80, 0, 4);
        GXPosition3f32(x0, y0, z);
        color = sprite_rect_colour;
        GXColor1u32(color);
        second = sprite_rect_second_colour;
        GXColor1u32(second);
        GXTexCoord2f32(u0, v0);
        GXPosition3f32(x0, y1, z);
        GXColor1u32(color);
        GXColor1u32(second);
        GXTexCoord2f32(u0, v1);
        GXPosition3f32(x1, y1, z);
        GXColor1u32(color);
        GXColor1u32(second);
        GXTexCoord2f32(u1, v1);
        GXPosition3f32(x1, y0, z);
        GXColor1u32(color);
        GXColor1u32(second);
        GXTexCoord2f32(u1, v0);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802913D4: give the sprite rectangle one colour --- */

/* Records an 8-bit-rotated value and raises the mode flag, like the tail of
   sprite_rect_bind_texture_and_colour. */
void sprite_rect_set_colour(u32 value) {
    sprite_rect_colour = __rlwinm(value, 8, 0, 31);
    sprite_rect_one_colour = 1;
}

/* --- 0x802913E8: bind a texture and give the sprite rectangle one colour --- */

void sprite_rect_bind_texture_and_colour(s32 value, u32 sentinel) {
    render_texture_bind_current_list(value);
    sprite_rect_colour = __rlwinm(sentinel, 8, 0, 31);
    sprite_rect_one_colour = 1;
}

/* --- 0x80291424: (empty) --- */

void sprite_rect_empty_stub(void) {
}

/* --- 0x80291428: begin sprite rectangles: screen coordinates and the blending switch --- */

void sprite_rect_begin(s32 value) {
    view_load_screen_projection();
    *(s32 *)&sprite_rect_blend = value; /* stored as a number in a slot laid out as a pointer (see the file comment) */
}
