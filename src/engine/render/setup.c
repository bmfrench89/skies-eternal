/*
 * setup: the renderer's start-up, its per-frame bookkeeping and the render state's
 * setters.
 *
 * render_setup_for_screen_size sets the renderer up for a screen size: it takes the width and height
 * from the video mode, centres the projection, sets the screen's bounds (0,0 to
 * width-1,height-1) and the frustum from them, builds the 2D screen projection and its
 * position matrix (y down, origin at the top left, 100 deep), and declares the palette
 * regions and vertex formats. render_reset_state, which it calls first, gives the projection
 * (aspect scales 1, distance lbl_8034D294) and the render state (render_state.h) their
 * defaults.
 *
 * The setters after it are what game code calls between draws: the depth test, blend,
 * wrapping, filter and LOD controls, the clear colour. Those that change how a texture
 * is sampled also forget which texture is bound (current_48 = -1), so the next bind
 * loads it again. The first few functions draw points, plain or as textured squares.
 *
 * The functions are in retail address order (0x8029681C to 0x80297504) and still carry
 * their address names. A comment that begins "Override for" says what the port changed
 * from the decomp's source.
 */

#include "guest.h"
#include "texture_data.h"
#include "render_state.h"
#include "vec3f.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;

typedef float Mtx[3][4];
typedef float Mtx44[4][4];

typedef struct GXColor {
    u8 r, g, b, a;
} GXColor;

typedef struct RendererColorState {
    GXColor color;
    u8 unknown_04[4];
} RendererColorState;

typedef struct TlutRegion {
    u32 words[4];
} TlutRegion;

/* The video mode, as render_setup_for_screen_size reads it. */
typedef struct RenderMode {
    u32 mode;
    u16 width, height;
    u8 unknown08[0x11];
    u8 antialias;
} RenderMode;

extern RendererColorState material_colour;   /* the material colour */
extern GXColor clear_colour;              /* the clear colour */
extern f32 skies_depth_far(f32 far);      /* port: the far plane of the 3D projection's depth (src/features/graphics/real_clouds.cpp) */
/* The 2D screen projection, the 3D projection, and the 2D position and texture matrices (view.c). */
extern Mtx44 projection_2d, model_projection;
extern Mtx position_matrix_2d, projected_texture_matrix;
extern void *matrix_stack_top;                /* the current matrix (matrix.c) */
extern TlutRegion tlut_regions[128];      /* the palette regions */
extern s32 tlut_16_region_count, tlut_256_region_count, tlut_embedded_16_slot, tlut_embedded_256_slot, tlut_external_16_base, tlut_external_256_base, lbl_80347F40;
extern s32 render_depth_buffer_bits, lbl_80347EBC, render_setup_retrace_count;
extern s32 texture_memory_at_setup, render_setup_done, lbl_80347F18, lbl_80347F1C, lbl_80347F20;
extern s32 chunk_draw_flags;
/* What is loaded (view.c). */
extern s32 primitive_preset_enabled, loaded_projection, loaded_position_matrix, primitive_preset_current;
/* The frame's counters and times. */
extern u32 frame_vertex_count, frame_loaded_vertex_count, frame_cpu_vertex_count, render_frame_start_tick, render_frame_end_tick;
extern u32 screen_width_pixels, screen_height_pixels;    /* the screen's width and height */
extern void *texture_heap;                /* the texture heap and its size */
extern u32 texture_heap_size;
extern void (*node_draw_hook)(void *mapped);
extern f32 vertex_weight_scale;
extern f32 depth_2d_scale, depth_2d_offset;    /* 2D depth: scale and offset (primitives.c) */
extern float text_draw_depth, projection_2d_near;  /* the 2D projection's far and near */

extern u32 OSGetTick(void);
extern void *memcpy(void *destination, const void *source, unsigned int length);
extern void GXInitTlutRegion(TlutRegion *, u32, u32);
extern void GXSetMisc(u32, u32);
extern void fn_80238B00(Mtx);
extern void fn_80238B60(Mtx, Mtx, Mtx);
extern void fn_80238FB4(Mtx, float, float, float);
extern void fn_80238FE8(Mtx, float, float, float);
extern void fn_80239270(Mtx44, float, float, float, float, float, float);
extern void fn_8023930C(Mtx44, float, float, float, float, float, float);
extern s32 fn_8023F704(void);
extern void fn_8024E478(int primitive, int format, u16 count);
extern void fn_8024E638(u32 pointSize, u32 texOffset);
extern void fn_8024E680(s32 a, s32 b, s32 c);
extern void fn_8024EEE8(GXColor clear_color, u32 clear_depth);
extern void fn_8024F9A8(s32 channel, GXColor color);
extern void fn_802508AC(void *(*)(s32));
extern void fn_80251A58(u32 type, u32 source, u32 destination, u32 operation);
extern void fn_80251B04(u8 enabled, u32 mode, u8 update);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_reciprocal_sqrt(double value);
extern void render_matrix_transform_point(const void *matrix, const void *input, void *output);
extern s32 render_texture_memory_figures(s32);
extern void render_texture_bind_current_list(s32 target);
extern void *render_texture_record_of_5bc0(s32);
extern void primitive_apply_pipeline_preset(s32 mode, s32 value);
extern void view_load_projection_no_model(void);
extern void view_load_projection(void);
extern void render_reset_vertex_formats(void);
extern void material_setup_default_texture(s32, s32, s32, s32);

static inline void GXPosition3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32((float)(x));
    skies_fifo_f32((float)(y));
    skies_fifo_f32((float)(z));
}

static inline void GXTexCoord2f32(f32 s, f32 t)
{
    skies_fifo_f32((float)(s));
    skies_fifo_f32((float)(t));
}

void render_reset_state(void);

/* --- 0x8029681C: draw points --- */

/* skies: GXWGFifo is skies_fifo_*() */

/* Draws `count` (nonzero) points as single-vertex GX_POINTS primitives. */
void primitive_draw_points(const Vec3f *points, s32 count, f32 size)
{
    fn_8024E638((s32)(12.0f * size), 0);
    do {
        fn_8024E478(0xB8, 0, 1);
        GXPosition3f32(points->x, points->y, points->z);
        points++;
    } while (--count != 0);
}

/* --- 0x802968B8: end points (empty) --- */

void primitive_end_points(void) {
}

/* --- 0x802968BC: begin points or lines in one colour --- */

/*
 * Override for src/matching/fn_802968BC.c (set the material colour from an ARGB
 * word): retail splits the word into the bytes r, g, b, a and passes GXSetChanMatColor
 * (fn_8024F9A8) a pointer to them (the PowerPC EABI's struct-by-value); the host's
 * bridge (src/sdk/bridge_generated.c) takes GXColor by value, where the decomp
 * passed the pointer, so the colour came from the pointer's low bits. The colour is
 * passed by value.
 * Port rule: preserve retail ABI and data assumptions; "Packed color conversion
 * and equality contracts".
 */

/*
 * primitive_begin_points_or_lines: selects render preset 5 and sets the material colour from an ARGB word.
 *
 * Game: the flat colour of draws made under preset 5 (which draws is not recorded).
 * In: the packed ARGB colour.
 * Out: nothing.
 * Side effects: selects render preset 5; GXSetChanMatColor(GX_COLOR0A0) with the colour's
 *   bytes passed by value.
 * Confirmed: read from code; the colour had come from a pointer's low bits on the host
 *   (the development notes, "GXColor goes to the SDK by pointer").
 */
void primitive_begin_points_or_lines(u32 argb) {
    GXColor color;

    color.r = (u8)(argb >> 16);
    color.g = (u8)(argb >> 8);
    color.b = (u8)argb;
    color.a = (u8)(argb >> 24);

    view_load_projection();
    primitive_apply_pipeline_preset(5, 1);

    fn_8024F9A8(4, color);
}

/* --- 0x80296918: draw points as textured squares --- */

/* skies: GXWGFifo is skies_fifo_*() */

void primitive_draw_textured_points(const Vec3f *points, s32 count, f32 first_size, f32 size)
{
    Vec3f transformed;
    f32 left, right, top, bottom, z;

    if (first_size == size) {
        view_load_projection();
        fn_8024E638((s32)(12.0f * size), 5);
        do {
            fn_8024E478(0xB8, 0, 1);
            GXPosition3f32(points->x, points->y, points->z);
            points++;
            GXTexCoord2f32(0.0f, 0.0f);
        } while (--count != 0);
    } else {
        view_load_projection_no_model();
        do {
            render_matrix_transform_point(0, points, &transformed);
            left = transformed.x - size;
            right = transformed.x + size;
            top = transformed.y + size;
            bottom = transformed.y - size;
            z = transformed.z;
            points++;
            fn_8024E478(0x80, 0, 4);
            GXPosition3f32(left, top, z);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(left, bottom, z);
            GXTexCoord2f32(0.0f, 1.0f);
            GXPosition3f32(right, bottom, z);
            GXTexCoord2f32(1.0f, 1.0f);
            GXPosition3f32(right, top, z);
            GXTexCoord2f32(1.0f, 0.0f);
        } while (--count != 0);
    }
}

/* --- 0x80296B34: end textured points --- */

void primitive_end_textured_points(void) {
    fn_8024E680(0, 0, 0);
}

/* --- 0x80296B60: begin textured points: colour and texture --- */

/*
 * Override for src/matching/fn_80296B60.c (set the material colour from an ARGB word
 * and select a texture): retail stores the word's bytes r, g, b, a in the shared
 * colour material_colour and passes GXSetChanMatColor (fn_8024F9A8) a pointer to a copy
 * of them (the PowerPC EABI's struct-by-value); the host's bridge
 * (src/sdk/bridge_generated.c) takes GXColor by value, where the decomp passed the
 * pointer, so the colour came from the pointer's low bits. The bytes are passed by
 * value; material_colour keeps them in memory order, as retail.
 * Port rule: preserve retail ABI and data assumptions; "Packed renderer color:
 * primitive_begin_textured_points"; "Packed color conversion and equality contracts" (see
 * the development notes).
 */

/*
 * primitive_begin_textured_points: sets the material colour from an ARGB word and selects a texture.
 *
 * Game: the tint of textured draws under render preset 2 (which draws is not recorded).
 * In: the texture index; the packed ARGB colour; the preset's state value.
 * Out: nothing.
 * Side effects: stores the colour's bytes (r, g, b, a in memory order) in material_colour;
 *   selects preset 2; GXSetChanMatColor(GX_COLOR0A0) with the stored bytes by value (reread
 *   after primitive_apply_pipeline_preset, as retail); fn_8024E680(0, 0, 1); selects the texture.
 * Confirmed: read from code; the colour had come from a pointer's low bits on the host
 *   (the development notes, "GXColor goes to the SDK by pointer").
 */
void primitive_begin_textured_points(s32 target_index, u32 packed_color, s32 state_value) {
    material_colour.color.a = (u8)(packed_color >> 24);
    material_colour.color.r = (u8)(packed_color >> 16);
    material_colour.color.g = (u8)(packed_color >> 8);
    material_colour.color.b = (u8)packed_color;
    primitive_apply_pipeline_preset(2, state_value);
    fn_8024F9A8(4, material_colour.color);
    fn_8024E680(0, 0, 1);
    render_texture_bind_current_list(target_index);
}

/* --- 0x80296BE4: set the texture LOD controls --- */

void render_set_lod_controls(int bias_clamp_wide, int edge_lod_wide, int anisotropy_wide, f32 lod_bias) { u16 bias_clamp = (u16)bias_clamp_wide; u16 edge_lod = (u16)edge_lod_wide; u16 anisotropy = (u16)anisotropy_wide; /* skies: narrowed on entry, as on PowerPC */
    RenderState *state = &render_state_current;

    state->lod_bias = lod_bias;
    state->bias_clamp = bias_clamp;
    state->edge_lod = edge_lod;
    state->anisotropy = anisotropy;
}

/* --- 0x80296C00: set the clear colour --- */

/* Unpacks a 0xAARRGGBB word into the shared clear colour and applies it with
 * the maximum 24-bit depth. Callers pass two further words that retail ignores. */
void render_set_clear_colour(u32 color, int unused0, int unused1)
{
    u32 alpha = color >> 24;
    u32 original_color = color;

    color = (color >> 16) & 0xFF;
    clear_colour.r = color;
    clear_colour.a = alpha;
    clear_colour.g = original_color >> 8;
    clear_colour.b = original_color;
    fn_8024EEE8(clear_colour, 0x00FFFFFF);
}

/* --- 0x80296C58: set the blend mode --- */

void render_set_blend_mode(int first_wide, int second_wide, int third_wide, int fourth_wide) { u16 first = (u16)first_wide; u16 second = (u16)second_wide; u16 third = (u16)third_wide; u16 fourth = (u16)fourth_wide; /* skies: narrowed on entry, as on PowerPC */
    render_state_current.blend_type = first;
    render_state_current.source_factor = second;
    render_state_current.destination_factor = third;
    render_state_current.logic_op = fourth;
    fn_80251A58(first, second, third, fourth);
}

/* --- 0x80296CAC: set one side of the blend by kind --- */

void render_set_blend_side(s32 side, s32 kind)
{
    s32 table[12] = { 0, 0, 6, 2, 7, 3, 5, 3, 4, 2, 1, 0 };

    render_state_current.blend_type = 1;
    render_state_current.logic_op = 5;
    if (kind == 0) {
        render_state_current.source_factor = 5;
        render_state_current.destination_factor = 4;
    } else if (kind == 1) {
        render_state_current.destination_factor = 5;
        render_state_current.source_factor = 4;
    } else if (side == 0) {
        render_state_current.source_factor = table[kind];
    } else {
        render_state_current.destination_factor = table[kind];
    }
    fn_80251A58(render_state_current.blend_type, render_state_current.source_factor, render_state_current.destination_factor, render_state_current.logic_op);
}

/* --- 0x80296DC8: set mirrored wrapping --- */

void render_set_mirrored_wrap(s32 mode)
{
    RenderState *state = &render_state_current;
    s32 selection = -1;

    state->current_48 = selection;

    switch (mode) {
    case 0:
        state->wrap_s = 1;
        state->wrap_t = 1;
        break;
    case 0x20000:
        state->wrap_t = 2;
        break;
    case 0x40000:
        state->wrap_s = 2;
        break;
    case 0x60000:
        state->wrap_s = 2;
        state->wrap_t = 2;
        break;
    }
}

/* --- 0x80296E4C: set clamped wrapping --- */

void render_set_clamped_wrap(s32 mode)
{
    RenderState *state = &render_state_current;
    s32 selection = -1;

    state->current_48 = selection;

    switch (mode) {
    case 0:
        state->wrap_s = 1;
        state->wrap_t = 1;
        break;
    case 0x8000:
        state->wrap_t = 0;
        break;
    case 0x10000:
        state->wrap_s = 0;
        break;
    case 0x18000:
        state->wrap_s = 0;
        state->wrap_t = 0;
        break;
    }
}

/* --- 0x80296ED4: set the texture filter --- */

void render_set_texture_filter(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    render_state_current.filter = value;
    render_state_current.current_48 = -1;
}

/* --- 0x80296EEC: set the depth test --- */

void render_set_depth_test(s32 enabled, s32 mode, s32 update) {
    RenderState *state = &render_state_current;

    state->z_enable = enabled;
    state->z_function = mode;
    state->z_update = update;
    fn_80251B04(enabled, mode, update);
}

/* --- 0x80296F28: forget what is loaded --- */

void render_forget_loaded_state(void) {
    primitive_preset_current = -1;
    primitive_preset_enabled = -1;
    loaded_projection = 2;
    loaded_position_matrix = 5;
}

/* --- 0x80296F48: note the frame's end time --- */

void render_note_frame_end(void) {
    render_frame_end_tick = OSGetTick();
}

/* --- 0x80296F6C: note the frame's start time and clear the counters --- */

void render_note_frame_start(void) {
    render_frame_start_tick = OSGetTick();
    frame_cpu_vertex_count = 0;
    frame_loaded_vertex_count = 0;
    frame_vertex_count = 0;
}

/* --- 0x80296FA0: reset the renderer's projection and render state --- */

/*
 * Override for src/matching/fn_80296FA0.c (reset the renderer's projection and render
 * state): the render state render_state_current keeps its retail 0x50 bytes
 * (config/data_layouts.json), as most of its units index it, so its texture list word
 * at +0x44 is 4 bytes; a host pointer there would move the bound key and palette
 * words past the object. The current list itself lives beside it as a host pointer
 * (texture_data.h), which is cleared with the word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Resets the projection scales and clip distances, the draw counters and the render
 * state: no texture list, no bound texture or palette (-1), the default blend, alpha,
 * z and filter modes and the LOD values.
 */

void render_reset_state(void)
{
    projection_state.aspect_x = 1.0f;
    projection_state.aspect_y = 1.0f;
    projection_state.aspect = 1.0f;
    projection_state.distance = 500.0f;
    projection_state.scale_x = projection_state.aspect_x * projection_state.distance;
    projection_state.scale_y = -projection_state.scale_x;
    projection_state.inverse_x = 1.0f / projection_state.scale_x;
    projection_state.inverse_y = 1.0f / projection_state.scale_y;
    view_frustum.far_distance = 60000.0f;
    view_frustum.near_distance = 1.0f;
    chunk_draw_flags = 0;
    node_draw_hook = 0;
    vertex_weight_scale = 1.5259022e-5f;
    depth_2d_scale = 1.0f;
    depth_2d_offset = 0.0f;
    render_state_current.list_44 = 0;
    skies_texture_list = 0;
    render_state_current.current_48 = -1;
    render_state_current.palette_4C = -1;
    render_state_current.filter = 0;
    render_state_current.min_filter = 0;
    render_state_current.mag_filter = 1;
    render_state_current.wrap_s = 1;
    render_state_current.wrap_t = 1;
    render_state_current.z_enable = 1;
    render_state_current.z_function = 3;
    render_state_current.z_update = 1;
    render_state_current.scale0C = 1.0f;
    render_state_current.distance10 = 100.0f;
    render_state_current.lod_bias = 0.0f;
    render_state_current.bias_clamp = 0;
    render_state_current.edge_lod = 0;
    render_state_current.anisotropy = 0;
    render_state_current.blend_type = 1;
    render_state_current.source_factor = 4;
    render_state_current.destination_factor = 5;
    render_state_current.logic_op = 5;
    render_state_current.mode2A = 0;
    loaded_projection = 2;
    loaded_position_matrix = 5;
}

/* --- 0x802970A0: set the renderer up for a screen size --- */

/*
 * render_setup_for_screen_size: set the renderer up for a screen size.
 * Game: once at boot, for the 640x480 render mode.
 * In: mode: the render mode (width, height, antialiasing); storage and size: the
 *   renderer's work area.
 * Out: nothing.
 * Side effects: resets the render state (render_reset_state); records the screen size in
 *   projection_state; lays out the TLUT regions; builds the 2D position matrix (position_matrix_2d:
 *   y down, origin at the top left) and the 2D projection (projection_2d, orthographic,
 *   the width and height about the centre), the projected-texture matrix projected_texture_matrix;
 *   centres the projection and sets the frustum's screen bounds to 0 and width - 1
 *   (height - 1), the only place they are set, and the sides from them; then builds the
 *   3D projection model_projection. --widescreen moves those bounds out each frame
 *   (src/features/graphics/widescreen.c).
 * Confirmed: read from code; the bounds by the 2D trace and the widescreen runs
 *   (docs/widescreen.md).
 */
void render_setup_for_screen_size(RenderMode *mode, void *storage, u32 size)
{
    Mtx temporary;
    s32 index, i;
    u32 address;
    float centerY, centerX;
    float halfWidth, halfHeight;
    float left,right,top,bottom,near;
    float edgeRight, edgeLeft, edgeBottom, edgeTop;
    render_reset_state();
    texture_heap = storage;
    texture_heap_size = size;
    texture_memory_at_setup = render_texture_memory_figures(0);
    render_setup_done = 0;
    lbl_80347F18 = 0;
    lbl_80347F1C = 0;
    lbl_80347F20 = 0;
    {
        u32 width = mode->width;
        u32 height;
        screen_width_pixels = width;
        projection_state.width = (float)width;
        height = mode->height;
        screen_height_pixels = height;
        projection_state.height = (float)height;
    }
    render_depth_buffer_bits = mode->antialias ? 16 : 24;
    lbl_80347EBC = 0;
    render_setup_retrace_count = fn_8023F704();
    tlut_16_region_count = 64;
    tlut_256_region_count = 4;
    tlut_embedded_16_slot = 0;
    tlut_embedded_256_slot = 1;
    tlut_external_16_base = 2;
    tlut_external_256_base = 0x42;
    lbl_80347F40 = 0x44;
    index = 0;
    address = 0xC0000;
    GXInitTlutRegion(&tlut_regions[index++],address,1);
    address += 0x2000;
    GXInitTlutRegion(&tlut_regions[index++],address,16);
    address += 0x2000;
    for (i = 0; i < tlut_16_region_count; ++i, ++index) {
        GXInitTlutRegion(&tlut_regions[index],address,1);
        address += 0x200;
    }
    for (i = 0; i < tlut_256_region_count; ++i, ++index) {
        GXInitTlutRegion(&tlut_regions[index],address,16);
        address += 0x2000;
    }
    fn_802508AC(render_texture_record_of_5bc0);
    fn_80238B00(position_matrix_2d);
    fn_80238FE8(temporary,1.0f,-1.0f,1.0f);
    fn_80238B60(position_matrix_2d,temporary,position_matrix_2d);
    projection_2d_near = 0.0f;
    text_draw_depth = 100.0f;
    fn_80238FB4(temporary,-(projection_state.width / 2.0f),-(projection_state.height / 2.0f),-text_draw_depth);
    fn_80238B60(position_matrix_2d,temporary,position_matrix_2d);
    halfWidth = 0.5f * projection_state.width;
    halfHeight = 0.5f * projection_state.height;
    fn_8023930C(projection_2d,halfHeight,-halfHeight,-halfWidth,halfWidth,projection_2d_near,text_draw_depth);
    fn_80238FE8(projected_texture_matrix,0.5f,-0.5f,0.0f);
    fn_80238FB4(temporary,0.5f,0.5f,1.0f);
    fn_80238B60(temporary,projected_texture_matrix,projected_texture_matrix);
    centerX = projection_state.width / 2.0f;
    centerY = projection_state.height / 2.0f;
    projection_state.center_x = centerX;
    projection_state.center_y = centerY;
    view_frustum.bound_left = 0.0f;
    view_frustum.bound_top = 0.0f;
    view_frustum.bound_right = projection_state.width - 1.0f;
    view_frustum.bound_bottom = projection_state.height - 1.0f;
    render_state_current.left = view_frustum.bound_left;
    render_state_current.top = view_frustum.bound_top;
    render_state_current.right = view_frustum.bound_right;
    render_state_current.bottom = view_frustum.bound_bottom;
    edgeRight = view_frustum.bound_right - centerX;
    edgeLeft = view_frustum.bound_left - centerX;
    edgeBottom = view_frustum.bound_bottom - centerY;
    edgeTop = view_frustum.bound_top - centerY;
    view_frustum.right = edgeRight;
    view_frustum.left = edgeLeft;
    view_frustum.bottom = edgeBottom;
    view_frustum.top = edgeTop;
    render_reset_vertex_formats();
    left = view_frustum.left * projection_state.inverse_x;
    right = view_frustum.right * projection_state.inverse_x;
    top = view_frustum.top * projection_state.inverse_y;
    bottom = view_frustum.bottom * projection_state.inverse_y;
    near = view_frustum.near_distance;
    render_setup_done = 1;
    fn_80239270(model_projection,near*top,near*bottom,near*left,near*right,near,skies_depth_far(view_frustum.far_distance));
    material_setup_default_texture(0,0,0,0);
    GXSetMisc(1,8);
}

/* --- 0x8029748C: copy the current matrix out --- */

void render_copy_current_matrix_out(void *destination) {
    memcpy(destination, matrix_stack_top, 0x30);
}

/* --- 0x802974B4: replace the current matrix --- */

void render_replace_current_matrix(const void* source) {
    memcpy(matrix_stack_top, source, 0x30);
}

/* --- 0x802974E0: (empty) --- */

void render_setup_empty_stub(void) {
}

/* --- 0x802974E4: reciprocal square root (math_signed_reciprocal_sqrt) --- */

f32 render_reciprocal_sqrt(double value) {
    return math_signed_reciprocal_sqrt(value);
}

/* --- 0x80297504: sine and cosine of an angle --- */

void angle_sine_and_cosine(s32 angle, f32 *out0, f32 *out1) {
    s32 local_angle = angle;
    f32 *local_out1 = out1;
    f32 *local_out0 = out0;

    *local_out0 = angle_sine_16bit(local_angle);
    *local_out1 = angle_cosine_16bit(local_angle);
}
