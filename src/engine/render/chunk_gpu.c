/*
 * chunk_gpu: drawing chunk models whose vertices the hardware transforms.
 *
 * The counterpart of chunk_cpu.c: the same model format (NjChunkModel, njobject.h)
 * and the same shape of drawer, a vertex pass and a strip walker, but the vertex pass
 * only notes where each vertex chunk is, and the strips are drawn indexed
 * (strips_indexed.c) with the current matrix loaded into the hardware. Lighting is
 * the hardware's: each drawer loads lights before its lit strips.
 *
 * There are four drawers:
 *   chunk_gpu_draw_model_simple_light1 (walker chunk_gpu_walk_strips_simple_light1, lights chunk_gpu_load_material_simple_light1)  its own simple light (simple_light1_drawer)
 *   chunk_gpu_draw_model_simple_light2 (walker chunk_gpu_walk_strips_simple_light2, lights chunk_gpu_load_material_simple_light2)  its own simple light (simple_light2_drawer)
 *   chunk_gpu_draw_model_bank1 (walker chunk_gpu_walk_strips_bank1, lights chunk_gpu_load_material_bank1)  the first bank of lights (light.c)
 *   chunk_gpu_draw_model_bank2 (walker chunk_gpu_walk_strips_bank2, lights chunk_gpu_load_material_bank2)  the second bank
 * motion.c's and chunk_cpu.c's entry points choose between these and the CPU drawers
 * by a tree's flag 0x4000.
 *
 * A simple light is a direction, a colour, an intensity and an ambient level
 * (DrawerState, render_drawer.h), set by the three small functions after each of the
 * first two drawers and loaded into two hardware lights. The bank drawers load the
 * bank's eight lights into hardware lights the first time a draw uses the bank after
 * light.c updated it (LightBank.lit).
 *
 * The functions are in retail address order (0x802A1160 to 0x802A210C, then
 * 0x802A6184 to 0x802A88C0) and still carry their address names. A comment that
 * begins "Override for" says what the port changed from the decomp's source
 * (the development notes).
 */

#include "guest.h"
#include "njobject.h"
#include "render_light.h"
#include "render_drawer.h"
#include "scene_hooks.h"

typedef float f32;
typedef int s32;
typedef unsigned int u32;
typedef signed short s16;
typedef unsigned char u8;
typedef unsigned short u16;

typedef struct GXColor {
    u8 r, g, b, a;
} GXColor;

/* A hardware light, as the SDK's light calls fill it. */
typedef struct GXLightObj {
    u32 words[16];
} GXLightObj;

extern DrawerState simple_light1_drawer;
extern DrawerState simple_light2_drawer;
extern DrawerState bank1_drawer;
extern DrawerState bank2_drawer;
extern GXLightObj light_bank1_objects[8];   /* the hardware lights of the first bank */
extern GXLightObj light_bank2_objects[8];   /* and of the second */
extern GXLightObj simple_light1_gx_light0, simple_light1_gx_light1; /* the two hardware lights of chunk_gpu_draw_model_simple_light1's simple light */
extern GXLightObj simple_light2_gx_light0, simple_light2_gx_light1; /* and of chunk_gpu_draw_model_simple_light2's */
extern s32 draw_pass;
extern s32 forced_strip_set_mask;
extern s32 forced_strip_keep_mask;
extern s32 chunk_draw_flags;             /* the drawers' control flags (chunk_cpu.c) */
extern s16 *define_chunk_strips[];
extern s32 chunk_draw_layer;
extern s32 strip_environment_mapped;
extern s32 bank2_strips_all_translucent;
extern u32 frame_loaded_vertex_count;
extern u8 *transformed_vertices;
extern s32 open_define_chunks;
extern u32 chunk_gpu_light1_vertex_kind;
extern u32 chunk_gpu_light2_vertex_kind;
extern u32 chunk_gpu_bank1_vertex_kind;
extern u32 chunk_gpu_bank2_vertex_kind;
extern u32 gpu_simple_light1_first_color;
extern u32 gpu_simple_light2_first_color;
extern u32 gpu_bank1_first_color;
extern u32 gpu_bank2_first_color;
extern u32 gpu_simple_light1_second_color;
extern u32 gpu_simple_light2_second_color;
extern u32 gpu_bank1_third_color;
extern u32 gpu_bank1_second_color;
extern u32 gpu_bank2_second_color;

/* The SDK's light and channel colour calls. */
extern void fn_8024F4A4(GXLightObj *, float, float, float, float, float, float);
extern void fn_8024F4EC(GXLightObj *, float, u32);
extern void fn_8024F67C(GXLightObj *, float, float, s32);
extern void fn_8024F74C(GXLightObj *, f32 x, f32 y, f32 z);
extern void fn_8024F75C(GXLightObj *, f32 x, f32 y, f32 z);
extern void fn_8024F82C(GXLightObj *, GXColor);
extern void fn_8024F838(GXLightObj *, u32);
extern void fn_8024F8B4(s32, GXColor);
extern void fn_8024F9A8(s32, GXColor);

extern s32 skies_model_unseen(NjChunkModel *model); /* chunk_cpu.c: the cull test, and what a model only --weather draws leaves behind */
extern s32 skies_far_model_drawn(void);
extern void view_load_screen_texture_matrix(s32 mode);
extern s32 material_uses_default_texture(void);
extern void material_apply_blend_chunk(u32 value);
extern void material_bind_list_texture(u32 flags, u32 index);
extern void material_apply_material_chunk(u32 flags, s16 *values, void *out0, void *out1, void *out2);
extern void material_set_lit_channels(LightBank *bank, s32 type, u32 kind, s32 mode);
extern void fn_8024DA9C(u32 stage, u32 color_operation, u32 alpha_operation, u32 arg3, u32 arg4, u32 arg5);
extern void fn_8024DD6C(u32 value);
extern void tev_setup_lit_textured_five_stage(s32 flag);
extern void tev_setup_dual_sample_lit(s32 flag);
extern void tev_setup_untextured_doubled(s32 flag);
extern void tev_setup_dual_sample(s32 flag);
extern void tev_setup_untextured(s32 flag);
extern void tev_setup_textured_plus_second_colour(s32 flag);
extern void tev_setup_dual_sample_lit_textured(s32 flag, s32 mode);
extern void tev_setup_textured_doubled(s32 flag);
extern void tev_setup_dual_sample_textured(s32 flag, s32 mode);
extern void tev_setup_textured(s32 flag);
extern void view_load_projection_lit(void);
extern void material_bind_default_texture(void);
extern void material_set_unlit_channels(s32 code, u32 kind, s32 mode);
extern void strips_indexed_normal_stream_uv_24(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_stream_uv_packed_uv_28(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_colour_stream_uv_28(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_stream_uv_12(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_stream_uv_packed_uv_16(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_colour_stream_uv_16(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_stream_uv_16(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_stream_uv_28(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_24(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_xyz_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_packed_uv_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_colour_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_xyz_12(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_28_first(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_packed_uv_28(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_colour_28(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_24_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_selfnormal_12_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_selfnormal_16_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_selfnormal_packed_uv_16_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_selfnormal_colour_16_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_28_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_packed_uv_28_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_colour_28_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_selfnormal_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_selfnormal_packed_uv_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_colour_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_selfnormal_12(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_28(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_packed_uv_28_second(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_indexed_normal_colour_28_second(s16 *stream, void *context, s32 value, s32 mode);
extern void display_list_note_drawn(s32 value);

void chunk_gpu_walk_strips_simple_light1(s16 *stream, u32 kind, void *context);
void chunk_gpu_load_material_simple_light1(u32 flags, u32 unused0, u32 unused1, const GXColor *tint, const GXColor *material);
void chunk_gpu_walk_strips_simple_light2(s16 *stream, u32 kind, void *context);
void chunk_gpu_load_material_simple_light2(u32 flags, u32 unused, const GXColor *ambient, const GXColor *tint, const GXColor *material);
void chunk_gpu_walk_strips_bank1(s16 *stream, u32 kind, void *context);
void chunk_gpu_load_material_bank1(u32 flags, s32 unused1, const GXColor *ambient, s32 unused2, const GXColor *material);
void chunk_gpu_walk_strips_bank2(s16 *stream, u32 kind, void *context);
void chunk_gpu_load_material_bank2(u32 flags, s32 unused1, const GXColor *ambient, s32 unused2, const GXColor *material);

/* -(f32)value: retail narrows each component through a double parameter before the negation. */
static inline f32 negate_narrowed(double value)
{
    return -(f32)value;
}

/* --- 0x802A1160: draw a chunk model with the hardware transform and the first simple light --- */

/*
 * Override for src/matching/fn_802A1160.c (draw a Ninja chunk model through one of the CPU
 * vertex transforms): the model (NJS_CNK_MODEL, model file data) keeps its retail
 * 0x18-byte layout, so its vertex and polygon list words at +0x0 and +0x4 hold guest
 * addresses (the POF0 relocation model_chunk_apply_pof0 stores them so), read through HOST();
 * the decomp's pointers moved the radius the visibility test reads.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * With clipping on (chunk_draw_flags 0x100) and a positive radius, returns -1 when
 * cull_test_bounding_sphere culls the model. Otherwise transforms each vertex chunk into the render
 * buffer transformed_vertices and draws the polygon list, as chunk_cpu_draw_model_effect does, with this
 * variant's vertex transforms.
 */

/* Runs one effect stream whose command list publishes 4-byte table entries
   from the shared buffer: optional visibility test, command-list walk, then
   display-list draw for the current pass. An empty list (terminator first)
   stores result unset (recovered retail behaviour). */
s32 chunk_gpu_draw_model_simple_light1(NjChunkModel *stream)
{
    u32 count;
    u32 words;
    u32 *cursor;
    u8 *base;
    u32 *table;
    u32 header;
    u32 arg;
    u32 result;
    s16 *entries;

    if ((chunk_draw_flags & 0x100) && stream->radius > 0.0f) {
        if (skies_model_unseen(stream) != 0) {
            if (skies_scene_parts != 0) {
                skies_scene_part_unseen(); /* skies: it keeps its number in the item (--fps) */
            }
            return -1;
        }
    }

    if (skies_scene_parts != 0) {
        skies_scene_part(stream); /* skies: which of the item's draws are this model's (--fps) */
    }

    base = transformed_vertices;
    if (stream->vlist != 0) {
        cursor = (u32 *)HOST(stream->vlist);
        table = (u32 *)base;
        while (((header = *cursor) & 0xFF) != 0xFF) {
            words = header >> 16;
            arg = cursor[1];
            cursor += 2;
            count = arg >> 16;
            simple_light1_drawer.count = count;
            frame_loaded_vertex_count += count;
            result = header & 0x7FFF;
            simple_light1_drawer.source = (const f32 *)cursor;
            simple_light1_drawer.destination = (f32 *)(table + (arg & 0xFFFF));
            cursor += words - 1;
        }
        chunk_gpu_light1_vertex_kind = result;
    }

    entries = (s16 *)HOST(stream->plist);
    if (entries != 0) {
        view_load_projection_lit();
        switch (draw_pass) {
        case 1:
            chunk_draw_layer = 0;
            chunk_gpu_walk_strips_simple_light1(entries, chunk_gpu_light1_vertex_kind, (void *)simple_light1_drawer.source);
            break;
        case 2:
            chunk_draw_layer = 1;
            chunk_gpu_walk_strips_simple_light1(entries, chunk_gpu_light1_vertex_kind, (void *)simple_light1_drawer.source);
            break;
        case 3:
            chunk_draw_layer = 2;
            chunk_gpu_walk_strips_simple_light1(entries, chunk_gpu_light1_vertex_kind, (void *)simple_light1_drawer.source);
            break;
        case 4:
            chunk_draw_layer = 3;
            chunk_gpu_walk_strips_simple_light1(entries, chunk_gpu_light1_vertex_kind, (void *)simple_light1_drawer.source);
            chunk_draw_layer = 4;
            chunk_gpu_walk_strips_simple_light1(entries, chunk_gpu_light1_vertex_kind, (void *)simple_light1_drawer.source);
            break;
        case 5:
            chunk_draw_layer = 3;
            chunk_gpu_walk_strips_simple_light1(entries, chunk_gpu_light1_vertex_kind, (void *)simple_light1_drawer.source);
            break;
        case 6:
            chunk_draw_layer = 4;
            chunk_gpu_walk_strips_simple_light1(entries, chunk_gpu_light1_vertex_kind, (void *)simple_light1_drawer.source);
            break;
        }
    }
    return skies_far_model_drawn();
}

/* --- 0x802A1374: walk a model's strip chunks (first simple-light drawer) --- */

void chunk_gpu_walk_strips_simple_light1(s16 *stream, u32 kind, void *context)
{
    u8 selector;
    u16 length;
    s16 value;
    s32 code;
    s32 flag;
    s32 mode;
    s32 single;
    s32 attr;
    s16 bits;
    u8 op;
    s16 count;
    s32 word;
    u32 first;
    u32 second;

    selector = kind;
    first = gpu_simple_light1_first_color;
    second = gpu_simple_light1_second_color;
    while ((word = *stream++) != 0xFF) {
        op = word & 0xFF;
        code = op;
        if ((s32)op < 8) {
            switch ((s16)code) {
            case 1:
                material_apply_blend_chunk(word);
                break;
            case 4:
                define_chunk_strips[(s16)((word >> 8) & 0xFF)] = stream;
                open_define_chunks++;
                return;
            case 5:
                chunk_gpu_walk_strips_simple_light1(define_chunk_strips[(s16)((word >> 8) & 0xFF)], kind, context);
                open_define_chunks--;
                break;
            }
        } else if ((s16)code < 0x10) {
            material_bind_list_texture(word, *stream++);
            if ((*stream & 0x18) != 0) {
                stream += 8;
            }
        } else if ((s16)code < 0x40) {
            count = *stream++;
            material_apply_material_chunk(word, stream, &first, 0, &second);
            stream += count;
        } else {
            value = stream[1];
            length = *(u16 *)stream;
            stream += 2;
            if (chunk_draw_flags & 0x800) {
                word = (s16)(word & forced_strip_keep_mask);
                word = (s16)(word | forced_strip_set_mask);
            }
            bits = word;
            bits >>= 8;
            bits &= 0x2A;
            attr = bits;
            strip_environment_mapped = attr & 0x20;
            if (attr & 2) {
                mode = 2;
                single = 0;
            } else {
                mode = 1;
                single = 1;
            }
            if (attr & 8) {
                flag = 1;
                if (chunk_draw_layer == 1) {
                    stream += length - 1;
                    continue;
                }
            } else {
                flag = 0;
                switch (chunk_draw_layer) {
                case 2:
                case 3:
                case 4:
                    stream += length - 1;
                    continue;
                }
            }
            display_list_note_drawn(1);
            switch ((s16)code) {
            case 0x41:
            case 0x42:
                fn_8024DA9C(0, 1, 4, 0x3C, 0, 0x7D);
                fn_8024DD6C(1);
                switch (selector) {
                case 0x29:
                    material_set_unlit_channels(code, kind, mode);
                    if (single != 0) {
                        tev_setup_textured_plus_second_colour(flag);
                    } else {
                        tev_setup_textured(flag);
                    }
                    chunk_gpu_load_material_simple_light1(0x1002, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    strips_indexed_normal_stream_uv_24((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x2B:
                    material_set_unlit_channels(code, kind, mode);
                    if (single != 0) {
                        tev_setup_textured_plus_second_colour(flag);
                    } else {
                        tev_setup_textured(flag);
                    }
                    chunk_gpu_load_material_simple_light1(0x1002, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    strips_indexed_normal_stream_uv_28((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 0);
                        strips_indexed_normal_stream_uv_packed_uv_28((f32)(s16)code, stream, context, value, 1);
                    } else {
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        strips_indexed_normal_colour_stream_uv_28((f32)(s16)code, stream, context, value, 1);
                    }
                    break;
                case 0x22:
                    material_set_unlit_channels(code, kind, 0);
                    chunk_gpu_load_material_simple_light1(0x3412, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    tev_setup_textured(flag);
                    strips_indexed_stream_uv_12((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x24:
                    material_set_unlit_channels(code, kind, mode);
                    tev_setup_textured(flag);
                    chunk_gpu_load_material_simple_light1(0x3412, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    strips_indexed_stream_uv_16((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x23:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 0);
                        strips_indexed_stream_uv_packed_uv_16((f32)(s16)code, stream, context, value, 1);
                    } else {
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        strips_indexed_colour_stream_uv_16((f32)(s16)code, stream, context, value, 1);
                    }
                    break;
                }
                break;
            case 0x40:
                fn_8024DD6C(0);
                if (mode != 0) {
                    mode = 2;
                }
                switch (selector) {
                case 0x29:
                    material_set_unlit_channels(code, kind, mode);
                    tev_setup_untextured(flag);
                    chunk_gpu_load_material_simple_light1(0x3001, 0, 0, 0, (const GXColor *)&first);
                    strips_indexed_normal_24(stream, context, value, 1);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample(flag);
                        strips_indexed_normal_packed_uv_28(stream, context, value, 1);
                    } else {
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_untextured(flag);
                        strips_indexed_normal_colour_28(stream, context, value, 1);
                    }
                    break;
                case 0x2B:
                    material_set_unlit_channels(code, kind, mode);
                    tev_setup_untextured(flag);
                    chunk_gpu_load_material_simple_light1(0x3001, 0, 0, 0, (const GXColor *)&first);
                    strips_indexed_normal_28_first(stream, context, value, 1);
                    break;
                case 0x22:
                    material_set_unlit_channels(code, kind, mode);
                    tev_setup_untextured(flag);
                    chunk_gpu_load_material_simple_light1(0x3003, 0, 0, 0, (const GXColor *)&first);
                    strips_indexed_xyz_12(stream, context, value, 1);
                    break;
                case 0x24:
                    material_set_unlit_channels(code, kind, mode);
                    tev_setup_untextured(flag);
                    chunk_gpu_load_material_simple_light1(0x3003, 0, 0, 0, (const GXColor *)&first);
                    strips_indexed_xyz_16(stream, context, value, 1);
                    break;
                case 0x23:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample(flag);
                        strips_indexed_packed_uv_16(stream, context, value, 1);
                    } else {
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_untextured(flag);
                        strips_indexed_colour_16(stream, context, value, 1);
                    }
                    break;
                }
                break;
            }
            stream += length - 1;
        }
    }
}

/* --- 0x802A1B54: load the material colour and the simple light for a strip (first drawer) --- */

void chunk_gpu_load_material_simple_light1(u32 flags, u32 unused0, u32 unused1, const GXColor *tint,
                 const GXColor *material)
{
    GXColor color, material_color;
    float factor;
    float
        alpha; /* Undefined retail alpha, separate from the initialized RGB channels. */
    float red, green, blue;
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    /* Material mode is encoded in the low halfword of the command. */
    switch ((unsigned short)flags & 15)
    {
    case 1:
        material_color.a = material->a;
        material_color.r = material->r;
        material_color.g = material->g;
        material_color.b = material->b;
        break;
    case 2:
        material_color.a = material->a;
        material_color.r = 255;
        material_color.g = 255;
        material_color.b = 255;
        break;
    case 3:
        return;
    case 4:
        return;
    /* Retail leaves material_color undefined for other material modes. */
    default:
        break;
    }
    fn_8024F9A8(4, material_color);
    /* Other factor modes deliberately retain retail's uninitialized value. */
    switch (flags & 0xF0)
    {
    case 0:
        factor = -simple_light1_drawer.negative_gain;
        break;
    case 0x10:
        factor = 0.0f;
        break;
    }
    red = 255.0f * simple_light1_drawer.red * factor;
    if (red > 255.0f)
        red = 255.0f;
    green = 255.0f * simple_light1_drawer.green * factor;
    if (green > 255.0f)
        green = 255.0f;
    blue = 255.0f * simple_light1_drawer.blue * factor;
    if (blue > 255.0f)
        blue = 255.0f;
    /* Retail leaves alpha uninitialized before the tinted path. */
    color.r = (u8)red;
    color.g = (u8)green;
    color.b = (u8)blue;
    color.a = 255;
    fn_8024F82C(&simple_light1_gx_light1, color);
    switch (flags & 0xF000)
    {
    case 0x1000:
        red *= ((float)tint->r * factor);
        if (red > 255.0f)
            red = 255.0f;
        green *= ((float)tint->g * factor);
        if (green > 255.0f)
            green = 255.0f;
        blue *= ((float)tint->b * factor);
        if (blue > 255.0f)
            blue = 255.0f;
        alpha *= ((float)tint->a * factor);
        if (alpha > 255.0f)
            alpha = 255.0f;
        color.r = (u8)red;
        color.g = (u8)green;
        color.b = (u8)blue;
        color.a = (u8)alpha;
        fn_8024F82C(&simple_light1_gx_light0, color);
        fn_8024F4A4(&simple_light1_gx_light0, 0.0f, 0.0f, 1.0f,
                    50.0f, 0.0f, -49.0f);
        fn_8024F838(&simple_light1_gx_light0, 2);
        break;
    case 0x2000:
        fn_8024F82C(&simple_light1_gx_light0, color);
        fn_8024F4A4(&simple_light1_gx_light0, 0.0f, 0.0f, 1.0f,
                    50.0f, 0.0f, -49.0f);
        fn_8024F838(&simple_light1_gx_light0, 2);
        break;
    case 0x3000:
        color.r = 0;
        color.g = 0;
        color.b = 0;
        color.a = 255;
        fn_8024F82C(&simple_light1_gx_light0, color);
        fn_8024F4A4(&simple_light1_gx_light0, 0.0f, 0.0f, 1.0f,
                    50.0f, 0.0f, -49.0f);
        fn_8024F838(&simple_light1_gx_light0, 2);
        break;
    }
    switch (flags & 0xF00)
    {
    case 0:
    {
        float ambient_factor;
        ambient_factor = simple_light1_drawer.ambient_gain;
        red = 255.0f * simple_light1_drawer.red * ambient_factor;
        if (red > 255.0f)
            red = 255.0f;
        green = 255.0f * simple_light1_drawer.green * ambient_factor;
        if (green > 255.0f)
            green = 255.0f;
        blue = 255.0f * simple_light1_drawer.blue * ambient_factor;
        if (blue > 255.0f)
            blue = 255.0f;
        color.r = (u8)red;
        color.g = (u8)green;
        color.b = (u8)blue;
        color.a = 255;
        fn_8024F8B4(4, color);
        color.r = 0;
        color.g = 0;
        color.b = 0;
        color.a = 255;
        fn_8024F8B4(5, color);
        break;
    }
    case 0x400:
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = 255;
        fn_8024F8B4(4, color);
        color.r = 255;
        color.g = 255;
        color.b = 255;
        color.a = 255;
        fn_8024F8B4(5, color);
        break;
    }
    fn_8024F838(&simple_light1_gx_light1, 1);
}

/* --- 0x802A20DC: set the first simple light's colour, and its intensity and ambient level --- */

void simple_light1_set_colour(f32 x, f32 y, f32 z) {
    simple_light1_drawer.red = x;
    simple_light1_drawer.green = y;
    simple_light1_drawer.blue = z;
}

/* --- 0x802A20F4: set the first simple light's intensity and ambient level --- */

/*
 * simple_light1_set_gains: set the first simple light's intensity and ambient level.
 *
 * Game: stores the negated first float as the light's gain and the second as its ambient gain in
 *   simple_light1_drawer. The scene light calls it with a light's pair.
 * In: two floats.
 * Out: none.
 * Side effects: writes simple_light1_drawer.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void simple_light1_set_gains(f32 x, f32 y) {
    simple_light1_drawer.negative_gain = -x;
    simple_light1_drawer.ambient_gain = y;
}

/* --- 0x802A210C: set the first simple light's direction --- */

/* The direction components pass through a double parameter before the
 * negation (retail narrows each component with frsp before fneg). */

void simple_light1_set_direction(f32 x, f32 y, f32 z)
{
    simple_light1_drawer.direction[0] = x;
    simple_light1_drawer.direction[1] = y;
    simple_light1_drawer.direction[2] = z;
    fn_8024F74C(&simple_light1_gx_light1, 1048576.0f * negate_narrowed(x), 1048576.0f * negate_narrowed(y), 1048576.0f * negate_narrowed(z));
    fn_8024F75C(&simple_light1_gx_light0, x, y, z);
}

/* --- 0x802A6184: draw a chunk model with the hardware transform and the second simple light --- */

/*
 * Override for src/matching/fn_802A6184.c (draw one Ninja chunk model from its own
 * vertex arrays): the model (NJS_CNK_MODEL, model file data) keeps its retail layout,
 * so its vertex and polygon list words hold guest addresses (guest.h; the model
 * relocation model_chunk_apply_pof0 stores them so) and are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Retail reaches this only for objects whose flags carry 0x4000, which chunk_scan_note_tree_features
 * sets behind a gate no retail code opens (src/formats/model_data.c). It walks the
 * vertex list's headers, publishing each chunk's count, data and destination in
 * simple_light2_drawer and the last chunk's kind in chunk_gpu_light2_vertex_kind, then draws the polygon list
 * (chunk_gpu_walk_strips_simple_light2) with the last chunk's data as GX arrays for the current pass.
 */

/* Runs one effect stream whose command list publishes 4-byte table entries
   from the shared buffer: optional visibility test, command-list walk, then
   display-list draw for the current pass. An empty list (terminator first)
   stores result unset (recovered retail behaviour). */
s32 chunk_gpu_draw_model_simple_light2(NjChunkModel *stream)
{
    u32 count;
    u32 words;
    u32 *cursor;
    u8 *base;
    u32 *table;
    u32 header;
    u32 arg;
    u32 result;
    s16 *entries;

    if ((chunk_draw_flags & 0x100) && stream->radius > 0.0f) {
        if (skies_model_unseen(stream) != 0) {
            if (skies_scene_parts != 0) {
                skies_scene_part_unseen(); /* skies: it keeps its number in the item (--fps) */
            }
            return -1;
        }
    }

    if (skies_scene_parts != 0) {
        skies_scene_part(stream); /* skies: which of the item's draws are this model's (--fps) */
    }

    base = transformed_vertices;
    if (stream->vlist != 0) {
        cursor = (u32 *)HOST(stream->vlist);
        table = (u32 *)base;
        while (((header = *cursor) & 0xFF) != 0xFF) {
            words = header >> 16;
            arg = cursor[1];
            cursor += 2;
            count = arg >> 16;
            frame_loaded_vertex_count += count;
            simple_light2_drawer.count = count;
            result = header & 0x7FFF;
            simple_light2_drawer.source = (const f32 *)cursor;
            simple_light2_drawer.destination = (f32 *)(table + (arg & 0xFFFF));
            cursor += words - 1;
        }
        chunk_gpu_light2_vertex_kind = result;
    }

    entries = (s16 *)HOST(stream->plist);
    if (entries != 0) {
        view_load_projection_lit();
        switch (draw_pass) {
        case 1:
            chunk_draw_layer = 0;
            chunk_gpu_walk_strips_simple_light2(entries, chunk_gpu_light2_vertex_kind, (void *)simple_light2_drawer.source);
            break;
        case 2:
            chunk_draw_layer = 1;
            chunk_gpu_walk_strips_simple_light2(entries, chunk_gpu_light2_vertex_kind, (void *)simple_light2_drawer.source);
            break;
        case 3:
            chunk_draw_layer = 2;
            chunk_gpu_walk_strips_simple_light2(entries, chunk_gpu_light2_vertex_kind, (void *)simple_light2_drawer.source);
            break;
        case 4:
            chunk_draw_layer = 3;
            chunk_gpu_walk_strips_simple_light2(entries, chunk_gpu_light2_vertex_kind, (void *)simple_light2_drawer.source);
            chunk_draw_layer = 4;
            chunk_gpu_walk_strips_simple_light2(entries, chunk_gpu_light2_vertex_kind, (void *)simple_light2_drawer.source);
            break;
        case 5:
            chunk_draw_layer = 3;
            chunk_gpu_walk_strips_simple_light2(entries, chunk_gpu_light2_vertex_kind, (void *)simple_light2_drawer.source);
            break;
        case 6:
            chunk_draw_layer = 4;
            chunk_gpu_walk_strips_simple_light2(entries, chunk_gpu_light2_vertex_kind, (void *)simple_light2_drawer.source);
            break;
        }
    }
    return skies_far_model_drawn() | 1;
}

/* --- 0x802A6398: walk a model's strip chunks (second simple-light drawer) --- */

void chunk_gpu_walk_strips_simple_light2(s16 *stream, u32 kind, void *context)
{
    u32 selector;
    s32 attr;
    u16 length;
    s16 value;
    s32 code;
    s32 flag;
    s32 mode;
    s32 single;
    u8 op;
    s16 count;
    s32 word;
    u32 extra;
    u32 first;
    u32 second;

    selector = kind & 0xFF;
    first = gpu_simple_light2_first_color;
    second = gpu_simple_light2_second_color;
    while ((word = *stream++) != 0xFF) {
        op = word & 0xFF;
        code = op;
        if ((s32)op < 8) {
            switch ((s16)code) {
            case 1:
                material_apply_blend_chunk(word);
                break;
            case 4:
                define_chunk_strips[(s16)((word >> 8) & 0xFF)] = stream;
                open_define_chunks++;
                return;
            case 5:
                chunk_gpu_walk_strips_simple_light2(define_chunk_strips[(s16)((word >> 8) & 0xFF)], kind, context);
                open_define_chunks--;
                break;
            }
        } else if ((s16)code < 0x10) {
            material_bind_list_texture(word, *stream++);
            if ((*stream & 0x18) != 0) {
                stream += 8;
            }
        } else if ((s16)code < 0x40) {
            count = *stream++;
            material_apply_material_chunk(word, stream, &first, 0, &second);
            stream += count;
        } else {
            value = stream[1];
            length = *(u16 *)stream;
            stream += 2;
            if (chunk_draw_flags & 0x800) {
                word = (s16)(word & forced_strip_keep_mask);
                word = (s16)(word | forced_strip_set_mask);
            }
            attr = (s16)(word >> 8);
            strip_environment_mapped = attr & 0x20;
            if (attr & 1) {
                mode = 0;
                single = 0;
            } else if (attr & 2) {
                mode = 2;
                single = 0;
            } else {
                mode = 1;
                single = 1;
            }
            if (attr & 8) {
                flag = 1;
                if (chunk_draw_layer == 1) {
                    stream += length - 1;
                    continue;
                }
            } else {
                flag = 0;
                switch (chunk_draw_layer) {
                case 2:
                case 3:
                case 4:
                    stream += length - 1;
                    continue;
                }
            }
            if (chunk_draw_flags & 0x200) {
                ((u8 *)&first)[0] = 0xFF;
                ((u8 *)&first)[1] = 0xFF;
                ((u8 *)&first)[2] = 0xFF;
            }
            extra = 0;
            if (attr & 4) {
                extra = 0x300;
            }
            display_list_note_drawn(1);
            switch ((s16)code) {
            case 0x41:
            case 0x42:
                if (attr & 0x40) {
                    view_load_screen_texture_matrix(0);
                    fn_8024DA9C(0, 0, 1, 0x1E, 0, 0x7D);
                    fn_8024DD6C(1);
                    switch (selector) {
                case 0x29:
                    chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    if (single != 0) {
                        tev_setup_textured_plus_second_colour(flag);
                    } else {
                        tev_setup_textured(flag);
                    }
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_normal_24_skipping(stream, context, value, 0);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 1);
                        strips_indexed_normal_packed_uv_28_skipping(stream, context, value, 0);
                    } else {
                        material_set_unlit_channels(code, kind, 0);
                        tev_setup_textured(flag);
                        strips_indexed_normal_colour_28_skipping(stream, context, value, 0);
                    }
                    break;
                case 0x2B:
                    chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    if (single != 0) {
                        tev_setup_textured_plus_second_colour(flag);
                    } else {
                        tev_setup_textured(flag);
                    }
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_normal_28_skipping(stream, context, value, 0);
                    break;
                case 0x22:
                    chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_textured(flag);
                    material_set_unlit_channels(code, kind, 0);
                    strips_indexed_selfnormal_12_skipping(stream, context, value, 0);
                    break;
                case 0x24:
                    chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_textured(flag);
                    material_set_unlit_channels(code, kind, 0);
                    strips_indexed_selfnormal_16_skipping(stream, context, value, 0);
                    break;
                case 0x23:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 1);
                        strips_indexed_selfnormal_packed_uv_16_skipping(stream, context, value, 0);
                    } else {
                        material_set_unlit_channels(code, kind, 0);
                        tev_setup_textured(flag);
                        strips_indexed_selfnormal_colour_16_skipping(stream, context, value, 0);
                    }
                    break;
                    }
                } else {
                    fn_8024DA9C(0, 1, 4, 0x3C, 0, 0x7D);
                    fn_8024DD6C(1);
                    switch (selector) {
                case 0x29:
                    chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    if (single != 0) {
                        tev_setup_textured_plus_second_colour(flag);
                    } else {
                        tev_setup_textured(flag);
                    }
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_normal_stream_uv_24((f32)(s16)code, stream, context, value, 0);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 0);
                        strips_indexed_normal_stream_uv_packed_uv_28((f32)(s16)code, stream, context, value, 0);
                    } else {
                        material_set_unlit_channels(code, kind, 0);
                        tev_setup_textured(flag);
                        strips_indexed_normal_colour_stream_uv_28((f32)(s16)code, stream, context, value, 0);
                    }
                    break;
                case 0x2B:
                    chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    if (single != 0) {
                        tev_setup_textured_plus_second_colour(flag);
                    } else {
                        tev_setup_textured(flag);
                    }
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_normal_stream_uv_28((f32)(s16)code, stream, context, value, 0);
                    break;
                case 0x22:
                    chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_textured(flag);
                    material_set_unlit_channels(code, kind, 0);
                    strips_indexed_stream_uv_12((f32)(s16)code, stream, context, value, 0);
                    break;
                case 0x24:
                    chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_textured(flag);
                    material_set_unlit_channels(code, kind, 0);
                    strips_indexed_stream_uv_16((f32)(s16)code, stream, context, value, 0);
                    break;
                case 0x23:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 0);
                        strips_indexed_stream_uv_packed_uv_16((f32)(s16)code, stream, context, value, 0);
                    } else {
                        material_set_unlit_channels(code, kind, 0);
                        tev_setup_textured(flag);
                        strips_indexed_colour_stream_uv_16((f32)(s16)code, stream, context, value, 0);
                    }
                    break;
                    }
                }
                break;
            case 0x40:
                if (attr & 0x40) {
                    view_load_screen_texture_matrix(0);
                    fn_8024DA9C(0, 0, 1, 0x1E, 0, 0x7D);
                    fn_8024DD6C(1);
                    switch (selector) {
                case 0x29:
                    chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    if (single != 0) {
                        tev_setup_textured_plus_second_colour(flag);
                    } else {
                        tev_setup_textured(flag);
                    }
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_normal_24(stream, context, value, 0);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 1);
                        strips_indexed_normal_packed_uv_28_second(stream, context, value, 0);
                    } else {
                        material_set_unlit_channels(code, kind, 0);
                        tev_setup_textured(flag);
                        strips_indexed_normal_colour_28_second(stream, context, value, 0);
                    }
                    break;
                case 0x2B:
                    chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, (const GXColor *)&second, (const GXColor *)&first);
                    if (single != 0) {
                        tev_setup_textured_plus_second_colour(flag);
                    } else {
                        tev_setup_textured(flag);
                    }
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_normal_28(stream, context, value, 0);
                    break;
                case 0x22:
                    chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_textured(flag);
                    material_set_unlit_channels(code, kind, 0);
                    strips_indexed_selfnormal_12(stream, context, value, 0);
                    break;
                case 0x24:
                    chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_textured(flag);
                    material_set_unlit_channels(code, kind, 0);
                    strips_indexed_selfnormal_16(stream, context, value, 0);
                    break;
                case 0x23:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 1);
                        strips_indexed_selfnormal_packed_uv_16(stream, context, value, 0);
                    } else {
                        material_set_unlit_channels(code, kind, 0);
                        tev_setup_textured(flag);
                        strips_indexed_normal_colour_16(stream, context, value, 0);
                    }
                    break;
                    }
                } else {
                    fn_8024DD6C(0);
                    switch (selector) {
                case 0x29:
                    chunk_gpu_load_material_simple_light2(extra | 0x3001, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_untextured(flag);
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_normal_24(stream, context, value, 0);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample(flag);
                        strips_indexed_normal_packed_uv_28(stream, context, value, 0);
                    } else {
                        material_set_unlit_channels(code, kind, 0);
                        tev_setup_untextured(flag);
                        strips_indexed_normal_colour_28(stream, context, value, 0);
                    }
                    break;
                case 0x2B:
                    chunk_gpu_load_material_simple_light2(extra | 0x3001, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_untextured(flag);
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_normal_28_first(stream, context, value, 0);
                    break;
                case 0x22:
                    chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_untextured(flag);
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_xyz_12(stream, context, value, 0);
                    break;
                case 0x24:
                    chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, (const GXColor *)&first);
                    tev_setup_untextured(flag);
                    material_set_unlit_channels(code, kind, mode);
                    strips_indexed_xyz_16(stream, context, value, 0);
                    break;
                case 0x23:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample(flag);
                        strips_indexed_packed_uv_16(stream, context, value, 0);
                    } else {
                        material_set_unlit_channels(code, kind, 0);
                        tev_setup_untextured(flag);
                        strips_indexed_colour_16(stream, context, value, 0);
                    }
                    break;
                    }
                }
                break;
            }
            stream += length - 1;
        }
    }
}

/* --- 0x802A70B0: load the material colour and the simple light for a strip (second drawer) --- */

void chunk_gpu_load_material_simple_light2(u32 flags,u32 unused,const GXColor *ambient,const GXColor *tint,const GXColor *material)
{
    GXColor color,material_color;
    float factor,alpha,red,green,blue;
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    switch((unsigned short)flags & 15) {
    case 1:
        material_color.a=material->a;
        material_color.r=material->r;
        material_color.g=material->g;
        material_color.b=material->b;
        break;
    case 2:
        material_color.a=material->a;
        material_color.r=255;
        material_color.g=255;
        material_color.b=255;
        break;
    case 3: return;
    case 4: return;
    default: break;
    }
    fn_8024F9A8(4,material_color);
    factor=-simple_light2_drawer.negative_gain;
    red=255.0f*simple_light2_drawer.red*factor;
    if(red>255.0f)red=255.0f;
    green=255.0f*simple_light2_drawer.green*factor;
    if(green>255.0f)green=255.0f;
    blue=255.0f*simple_light2_drawer.blue*factor;
    alpha=255.0f;
    if(blue>255.0f)blue=255.0f;
    color.r=(u8)red;color.g=(u8)green;color.b=(u8)blue;color.a=255;
    fn_8024F82C(&simple_light2_gx_light1,color);
    switch(flags & 0xF000) {
    case 0x1000:
        red*=((float)tint->r*factor);
        if(red>255.0f)red=255.0f;
        green*=((float)tint->g*factor);
        if(green>255.0f)green=255.0f;
        blue*=((float)tint->b*factor);
        if(blue>255.0f)blue=255.0f;
        alpha*=((float)tint->a*factor);
        if(alpha>255.0f)alpha=255.0f;
        color.r=(u8)red;color.g=(u8)green;color.b=(u8)blue;color.a=(u8)alpha;
        fn_8024F82C(&simple_light2_gx_light0,color);
        fn_8024F4A4(&simple_light2_gx_light0,0.0f,0.0f,1.0f,50.0f,0.0f,-49.0f);
        fn_8024F838(&simple_light2_gx_light0,2);
        break;
    case 0x2000:
        fn_8024F82C(&simple_light2_gx_light0,color);
        fn_8024F4A4(&simple_light2_gx_light0,0.0f,0.0f,1.0f,50.0f,0.0f,-49.0f);
        fn_8024F838(&simple_light2_gx_light0,2);
        break;
    }
    switch(flags & 0xF00) {
    case 0x100:
        color.r=ambient->r;color.g=ambient->g;color.b=ambient->b;color.a=ambient->a;
        break;
    case 0x300:
        color.r=0;color.g=0;color.b=0;color.a=255;
        break;
    case 0x200:
    default: {
        float ambient_factor;
        ambient_factor=simple_light2_drawer.ambient_gain;
        red=255.0f*simple_light2_drawer.red*ambient_factor;
        if(red>255.0f)red=255.0f;
        green=255.0f*simple_light2_drawer.green*ambient_factor;
        if(green>255.0f)green=255.0f;
        blue=255.0f*simple_light2_drawer.blue*ambient_factor;
        if(blue>255.0f)blue=255.0f;
        color.r=(u8)red;color.g=(u8)green;color.b=(u8)blue;color.a=255;
        break;
    }
    }
    fn_8024F8B4(4,color);
    color.r=0;color.g=0;color.b=0;color.a=255;
    fn_8024F8B4(5,color);
    fn_8024F838(&simple_light2_gx_light1,1);
}

/* --- 0x802A7598: set the second simple light's colour, and its intensity and ambient level --- */

void simple_light2_set_colour(f32 x, f32 y, f32 z) {
    simple_light2_drawer.red = x;
    simple_light2_drawer.green = y;
    simple_light2_drawer.blue = z;
}

/* --- 0x802A75B0: set the second simple light's intensity and ambient level --- */

/*
 * simple_light2_set_gains: set the second simple light's intensity and ambient level.
 *
 * Game: stores the negated first float as the light's gain and the second as its ambient gain in
 *   simple_light2_drawer.
 * In: two floats.
 * Out: none.
 * Side effects: writes simple_light2_drawer.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void simple_light2_set_gains(f32 x, f32 y) {
    simple_light2_drawer.negative_gain = -x;
    simple_light2_drawer.ambient_gain = y;
}

/* --- 0x802A75C8: set the second simple light's direction --- */

/* The direction components pass through a double parameter before the
 * negation (retail narrows each component with frsp before fneg). */

void simple_light2_set_direction(f32 x, f32 y, f32 z)
{
    simple_light2_drawer.direction[0] = x;
    simple_light2_drawer.direction[1] = y;
    simple_light2_drawer.direction[2] = z;
    fn_8024F74C(&simple_light2_gx_light1, 1048576.0f * negate_narrowed(x), 1048576.0f * negate_narrowed(y), 1048576.0f * negate_narrowed(z));
    fn_8024F75C(&simple_light2_gx_light0, x, y, z);
}

/* --- 0x802A7680: draw a chunk model with the hardware transform, lit by the first bank --- */

/*
 * Override for src/matching/fn_802A7680.c (draw a Ninja chunk model through one of the CPU
 * vertex transforms): the model (NJS_CNK_MODEL, model file data) keeps its retail
 * 0x18-byte layout, so its vertex and polygon list words at +0x0 and +0x4 hold guest
 * addresses (the POF0 relocation model_chunk_apply_pof0 stores them so), read through HOST();
 * the decomp's pointers moved the radius the visibility test reads.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * With clipping on (chunk_draw_flags 0x100) and a positive radius, returns -1 when
 * cull_test_bounding_sphere culls the model. Otherwise transforms each vertex chunk into the render
 * buffer transformed_vertices and draws the polygon list, as chunk_cpu_draw_model_effect does, with this
 * variant's vertex transforms.
 */

/* Runs one effect stream whose command list publishes 4-byte table entries
   from the shared buffer: optional visibility test, command-list walk, then
   display-list draw for the current pass. An empty list (terminator first)
   stores result unset (recovered retail behaviour). */
s32 chunk_gpu_draw_model_bank1(NjChunkModel *stream)
{
    u32 count;
    u32 words;
    u32 *cursor;
    u8 *base;
    u32 *table;
    u32 header;
    u32 arg;
    u32 result;
    s16 *entries;

    if ((chunk_draw_flags & 0x100) && stream->radius > 0.0f) {
        if (skies_model_unseen(stream) != 0) {
            if (skies_scene_parts != 0) {
                skies_scene_part_unseen(); /* skies: it keeps its number in the item (--fps) */
            }
            return -1;
        }
    }

    if (skies_scene_parts != 0) {
        skies_scene_part(stream); /* skies: which of the item's draws are this model's (--fps) */
    }

    base = transformed_vertices;
    if (stream->vlist != 0) {
        cursor = (u32 *)HOST(stream->vlist);
        table = (u32 *)base;
        while (((header = *cursor) & 0xFF) != 0xFF) {
            words = header >> 16;
            arg = cursor[1];
            cursor += 2;
            count = arg >> 16;
            bank1_drawer.count = count;
            frame_loaded_vertex_count += count;
            result = header & 0x7FFF;
            bank1_drawer.source = (const f32 *)cursor;
            bank1_drawer.destination = (f32 *)(table + (arg & 0xFFFF));
            cursor += words - 1;
        }
        chunk_gpu_bank1_vertex_kind = result;
    }

    entries = (s16 *)HOST(stream->plist);
    if (entries != 0) {
        view_load_projection_lit();
        switch (draw_pass) {
        case 1:
            chunk_draw_layer = 0;
            chunk_gpu_walk_strips_bank1(entries, chunk_gpu_bank1_vertex_kind, (void *)bank1_drawer.source);
            break;
        case 2:
            chunk_draw_layer = 1;
            chunk_gpu_walk_strips_bank1(entries, chunk_gpu_bank1_vertex_kind, (void *)bank1_drawer.source);
            break;
        case 3:
            chunk_draw_layer = 2;
            chunk_gpu_walk_strips_bank1(entries, chunk_gpu_bank1_vertex_kind, (void *)bank1_drawer.source);
            break;
        case 4:
            chunk_draw_layer = 3;
            chunk_gpu_walk_strips_bank1(entries, chunk_gpu_bank1_vertex_kind, (void *)bank1_drawer.source);
            chunk_draw_layer = 4;
            chunk_gpu_walk_strips_bank1(entries, chunk_gpu_bank1_vertex_kind, (void *)bank1_drawer.source);
            break;
        case 5:
            chunk_draw_layer = 3;
            chunk_gpu_walk_strips_bank1(entries, chunk_gpu_bank1_vertex_kind, (void *)bank1_drawer.source);
            break;
        case 6:
            chunk_draw_layer = 4;
            chunk_gpu_walk_strips_bank1(entries, chunk_gpu_bank1_vertex_kind, (void *)bank1_drawer.source);
            break;
        }
    }
    return skies_far_model_drawn();
}

/* --- 0x802A7894: walk a model's strip chunks (first bank drawer) --- */

/* Declared without a prototype: retail passes kind/mode unnarrowed, so this unit did not see the u8 definition. */

/* Ninja chunk polygon-list walker (vertex kinds 0x29/0x2A, three cached material
   words). Walks the s16 chunk stream until the 0xFF end chunk: bits chunks (1: blend
   setup, 4: cache this list in a slot and return, 5: draw a cached list by recursion),
   tiny texture-id chunks (8..0xF), material chunks (0x10..0x3F) and strip chunks
   (0x40..0x42). Each chunk header is one s16 word: the type in the low byte and the
   strip flags in the high byte. */
void chunk_gpu_walk_strips_bank1(s16 *stream, u32 kind, void *context)
{
    u8 selector;
    s32 alternate;
    u16 length;
    s16 value;
    s32 code;
    s32 flag;
    s32 update;
    s16 attr;
    s32 bits;
    u8 op;
    s16 count;
    s32 extra;
    s16 word;
    u32 first;
    u32 third;
    u32 second;

    selector = kind;
    first = gpu_bank1_first_color;
    third = gpu_bank1_third_color;
    second = gpu_bank1_second_color;
    while ((word = *stream++) != 0xFF) {
        op = word & 0xFF;
        code = op;
        if ((s32)op < 8) {
            switch ((s16)code) {
            case 1:
                material_apply_blend_chunk(word);
                break;
            case 4:
                define_chunk_strips[(s16)((word >> 8) & 0xFF)] = stream;
                open_define_chunks++;
                return;
            case 5:
                chunk_gpu_walk_strips_bank1(define_chunk_strips[(s16)((word >> 8) & 0xFF)], kind, context);
                open_define_chunks--;
                break;
            }
        } else if ((s16)code < 0x10) {
            material_bind_list_texture(word, *stream++);
            if ((*stream & 0x18) != 0) {
                stream += 8;
            }
        } else if ((s16)code < 0x40) {
            count = *stream++;
            material_apply_material_chunk(word, stream, &first, &second, &third);
            stream += count;
        } else {
            value = stream[1];
            length = *(u16 *)stream;
            stream += 2;
            if (chunk_draw_flags & 0x800) {
                word = (s16)(word & forced_strip_keep_mask);
                word = (s16)(word | forced_strip_set_mask);
            }
            bits = word;
            bits >>= 8;
            bits &= 0x2A;
            attr = bits;
            strip_environment_mapped = attr & 0x20;
            alternate = attr & 2;
            /* Vertex-format update mode selected on the ignore-specular bit. Both arms
               choose mode 1 in this walker (the specular choice is made per strip below);
               retail keeps the test as the record-form `rlwinm. r30, r4, 0, 30, 30` at
               0x802A7894+0x17C whose cr0 result no branch consumes, and materialises the
               shared constant once (`li r3, 1` +0x168, `mr r25, r3` +0x188). */
            if (alternate) {
                update = 1;
            } else {
                update = 1;
            }
            if (attr & 8) {
                flag = 1;
                if (chunk_draw_layer == 1) {
                    stream += length - 1;
                    continue;
                }
            } else {
                flag = 0;
                switch (chunk_draw_layer) {
                case 2:
                case 3:
                case 4:
                    stream += length - 1;
                    continue;
                }
            }
            extra = 0;
            if (attr & 4) {
                extra = 0x300;
            }
            display_list_note_drawn(1);
            material_set_lit_channels(&light_bank1, code, kind, update);
            switch ((s16)code) {
            case 0x41:
            case 0x42:
                fn_8024DA9C(0, 1, 4, 0x3C, 0, 0x7D);
                fn_8024DD6C(1);
                switch (selector) {
                case 0x29:
                    if (alternate != 0) {
                        tev_setup_textured_doubled(flag);
                    } else {
                        tev_setup_lit_textured_five_stage(flag);
                    }
                    chunk_gpu_load_material_bank1(extra | 2, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                    strips_indexed_normal_stream_uv_24((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        chunk_gpu_load_material_bank1(extra | 2, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                        material_set_lit_channels(&light_bank1, code, 0x29, update);
                        material_bind_default_texture();
                        tev_setup_dual_sample_lit_textured(flag, 0);
                        strips_indexed_normal_stream_uv_packed_uv_28((f32)(s16)code, stream, context, value, 1);
                    } else {
                        chunk_gpu_load_material_bank1(extra | 4, 0, (const GXColor *)&second, 0, 0);
                        if (alternate != 0) {
                            tev_setup_textured_doubled(flag);
                        } else {
                            tev_setup_lit_textured_five_stage(flag);
                        }
                        strips_indexed_normal_colour_stream_uv_28((f32)(s16)code, stream, context, value, 1);
                    }
                    break;
                }
                break;
            case 0x40:
                switch (selector) {
                case 0x29:
                    fn_8024DD6C(0);
                    tev_setup_untextured_doubled(flag);
                    chunk_gpu_load_material_bank1(extra | 1, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                    strips_indexed_normal_24(stream, context, value, 1);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        chunk_gpu_load_material_bank1(extra | 2, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                        material_set_lit_channels(&light_bank1, code, 0x29, update);
                        material_bind_default_texture();
                        tev_setup_dual_sample_lit(flag);
                        strips_indexed_normal_packed_uv_28(stream, context, value, 1);
                    } else {
                        fn_8024DD6C(0);
                        tev_setup_untextured_doubled(flag);
                        chunk_gpu_load_material_bank1(extra | 4, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                        strips_indexed_normal_colour_28(stream, context, value, 1);
                    }
                    break;
                }
                break;
            }
            stream += length - 1;
        }
    }
}

/* --- 0x802A7D74: load the material and ambient colours and the first bank's lights --- */

void chunk_gpu_load_material_bank1(u32 flags, s32 unused1, const GXColor *ambient, s32 unused2, const GXColor *material)
{
    GXColor ambientColor;
    GXColor materialColor;
    Light *state;
    GXLightObj *light;
    s32 i;
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    switch (flags & 0xF) {
    case 1:
        materialColor.a = material->a;
        materialColor.r = material->r;
        materialColor.g = material->g;
        materialColor.b = material->b;
        fn_8024F9A8(4,materialColor);
        break;
    case 2:
        materialColor.a = material->a;
        materialColor.r = 255;
        materialColor.g = 255;
        materialColor.b = 255;
        fn_8024F9A8(4,materialColor);
        break;
    case 4: default: break;
    }
    switch (flags & 0xF00) {
    case 0x100:
        ambientColor.r = ambient->r;
        ambientColor.g = ambient->g;
        ambientColor.b = ambient->b;
        ambientColor.a = ambient->a;
        break;
    case 0x300:
        ambientColor.r = 0;
        ambientColor.g = 0;
        ambientColor.b = 0;
        ambientColor.a = 255;
        break;
    case 0x200:
    default:
        ambientColor.r = ((u32)ambient->r * light_bank1.ambient[0]) >> 8;
        ambientColor.g = ((u32)ambient->g * light_bank1.ambient[1]) >> 8;
        ambientColor.b = ((u32)ambient->b * light_bank1.ambient[2]) >> 8;
        ambientColor.a = 255;
        break;
    }
    fn_8024F8B4(4,ambientColor);
    if (light_bank1.lit != 0) {
        light_bank1.lit = 0;
        for (i = 0; i < 8; i++) {
            state = &light_bank1.lights[i];
            light = &light_bank1_objects[i];
            if (state->id != 0) {
                fn_8024F82C(light,*(GXColor *)state->color);
                fn_8024F74C(light,state->view_position.x,state->view_position.y,state->view_position.z);
                fn_8024F67C(light,state->rate,state->default_rate,state->enabled);
                fn_8024F4EC(light,state->value,state->inactive);
                fn_8024F838(light,state->id);
            }
        }
    }
}

/* --- 0x802A7FA0: draw a chunk model with the hardware transform, lit by the second bank --- */

/*
 * Override for src/matching/fn_802A7FA0.c (draw a Ninja chunk model through one of the CPU
 * vertex transforms): the model (NJS_CNK_MODEL, model file data) keeps its retail
 * 0x18-byte layout, so its vertex and polygon list words at +0x0 and +0x4 hold guest
 * addresses (the POF0 relocation model_chunk_apply_pof0 stores them so), read through HOST();
 * the decomp's pointers moved the radius the visibility test reads.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * With clipping on (chunk_draw_flags 0x100) and a positive radius, returns -1 when
 * cull_test_bounding_sphere culls the model. Otherwise transforms each vertex chunk into the render
 * buffer transformed_vertices and draws the polygon list, as chunk_cpu_draw_model_effect does, with this
 * variant's vertex transforms.
 */

/* Runs one effect stream whose command list publishes 4-byte table entries
   from the shared buffer: optional visibility test, command-list walk, then
   display-list draw for the current pass. An empty list (terminator first)
   stores result unset (recovered retail behaviour). */
s32 chunk_gpu_draw_model_bank2(NjChunkModel *stream)
{
    u32 count;
    u32 words;
    u32 *cursor;
    u8 *base;
    u32 *table;
    u32 header;
    u32 arg;
    u32 result;
    s16 *entries;

    if ((chunk_draw_flags & 0x100) && stream->radius > 0.0f) {
        if (skies_model_unseen(stream) != 0) {
            if (skies_scene_parts != 0) {
                skies_scene_part_unseen(); /* skies: it keeps its number in the item (--fps) */
            }
            return -1;
        }
    }

    if (skies_scene_parts != 0) {
        skies_scene_part(stream); /* skies: which of the item's draws are this model's (--fps) */
    }

    base = transformed_vertices;
    if (stream->vlist != 0) {
        cursor = (u32 *)HOST(stream->vlist);
        table = (u32 *)base;
        while (((header = *cursor) & 0xFF) != 0xFF) {
            words = header >> 16;
            arg = cursor[1];
            cursor += 2;
            count = arg >> 16;
            frame_loaded_vertex_count += count;
            bank2_drawer.count = count;
            result = header & 0x7FFF;
            bank2_drawer.source = (const f32 *)cursor;
            bank2_drawer.destination = (f32 *)(table + (arg & 0xFFFF));
            cursor += words - 1;
        }
        chunk_gpu_bank2_vertex_kind = result;
    }

    entries = (s16 *)HOST(stream->plist);
    if (entries != 0) {
        view_load_projection_lit();
        switch (draw_pass) {
        case 1:
            chunk_draw_layer = 0;
            chunk_gpu_walk_strips_bank2(entries, chunk_gpu_bank2_vertex_kind, (void *)bank2_drawer.source);
            break;
        case 2:
            chunk_draw_layer = 1;
            chunk_gpu_walk_strips_bank2(entries, chunk_gpu_bank2_vertex_kind, (void *)bank2_drawer.source);
            break;
        case 3:
            chunk_draw_layer = 2;
            chunk_gpu_walk_strips_bank2(entries, chunk_gpu_bank2_vertex_kind, (void *)bank2_drawer.source);
            break;
        case 4:
            chunk_draw_layer = 3;
            chunk_gpu_walk_strips_bank2(entries, chunk_gpu_bank2_vertex_kind, (void *)bank2_drawer.source);
            chunk_draw_layer = 4;
            chunk_gpu_walk_strips_bank2(entries, chunk_gpu_bank2_vertex_kind, (void *)bank2_drawer.source);
            break;
        case 5:
            chunk_draw_layer = 3;
            chunk_gpu_walk_strips_bank2(entries, chunk_gpu_bank2_vertex_kind, (void *)bank2_drawer.source);
            break;
        case 6:
            chunk_draw_layer = 4;
            chunk_gpu_walk_strips_bank2(entries, chunk_gpu_bank2_vertex_kind, (void *)bank2_drawer.source);
            break;
        }
    }
    return skies_far_model_drawn();
}

/* --- 0x802A81B4: walk a model's strip chunks (second bank drawer) --- */

void chunk_gpu_walk_strips_bank2(s16 *stream, u32 kind, void *context)
{
    u8 selector;
    u16 length;
    s16 value;
    s32 flag;
    s32 attr;
    s16 bits;
    s32 code;
    u8 op;
    s32 extra;
    s16 count;
    s32 word;
    u32 first;
    u32 second;

    selector = kind;
    first = gpu_bank2_first_color;
    second = gpu_bank2_second_color;
    while ((word = *stream++) != 0xFF) {
        op = word & 0xFF;
        code = op;
        if ((s32)op < 8) {
            switch ((s16)code) {
            case 1:
                material_apply_blend_chunk(word);
                break;
            case 4:
                define_chunk_strips[(s16)((word >> 8) & 0xFF)] = stream;
                open_define_chunks++;
                return;
            case 5:
                chunk_gpu_walk_strips_bank2(define_chunk_strips[(s16)((word >> 8) & 0xFF)], kind, context);
                open_define_chunks--;
                break;
            }
        } else if ((s16)code < 0x10) {
            material_bind_list_texture(word, *stream++);
            if ((*stream & 0x18) != 0) {
                stream += 8;
            }
        } else if ((s16)code < 0x40) {
            count = *stream++;
            material_apply_material_chunk(word, stream, &first, &second, 0);
            stream += count;
        } else {
            value = stream[1];
            length = *(u16 *)stream;
            stream += 2;
            if (chunk_draw_flags & 0x800) {
                word = (s16)(word & forced_strip_keep_mask);
                word = (s16)(word | forced_strip_set_mask);
            }
            bits = word;
            bits >>= 8;
            if (bank2_strips_all_translucent != 0) {
                bits |= 8;
            }
            attr = bits;
            if (attr & 8) {
                flag = 1;
                if (chunk_draw_layer == 1) {
                    stream += length - 1;
                    continue;
                }
            } else {
                flag = 0;
                switch (chunk_draw_layer) {
                case 2:
                case 3:
                case 4:
                    stream += length - 1;
                    continue;
                }
            }
            extra = 0;
            if (attr & 4) {
                extra = 0x300;
            }
            display_list_note_drawn(1);
            material_set_lit_channels(&light_bank2, code, kind, 1);
            switch (selector) {
            case 0x29:
                chunk_gpu_load_material_bank2(extra | 1, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                break;
            case 0x2A:
                chunk_gpu_load_material_bank2(extra | 4, 0, (const GXColor *)&second, 0, 0);
                break;
            }
            switch ((s16)code) {
            case 0x41:
            case 0x42:
                if (attr & 0x40) {
                    view_load_screen_texture_matrix(0);
                    fn_8024DA9C(0, 0, 1, 0x1E, 0, 0x7D);
                    switch (selector) {
                    case 0x29:
                        fn_8024DD6C(1);
                        if (attr & 2) {
                            tev_setup_textured_doubled(flag);
                        } else {
                            tev_setup_lit_textured_five_stage(flag);
                        }
                        strips_indexed_normal_24_skipping(stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            chunk_gpu_load_material_bank2(extra | 2, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                            material_set_lit_channels(&light_bank2, code, 0x29, 1);
                            material_bind_default_texture();
                            tev_setup_dual_sample_lit_textured(flag, 1);
                            strips_indexed_normal_packed_uv_28_skipping(stream, context, value, 0);
                        } else {
                            fn_8024DD6C(1);
                            if (attr & 2) {
                                tev_setup_textured_doubled(flag);
                            } else {
                                tev_setup_lit_textured_five_stage(flag);
                            }
                            strips_indexed_normal_colour_28_skipping(stream, context, value, 0);
                        }
                        break;
                    }
                } else {
                    fn_8024DA9C(0, 1, 4, 0x3C, 0, 0x7D);
                    switch (selector) {
                    case 0x29:
                        fn_8024DD6C(1);
                        if (attr & 2) {
                            tev_setup_textured_doubled(flag);
                        } else {
                            tev_setup_lit_textured_five_stage(flag);
                        }
                        strips_indexed_normal_stream_uv_24((f32)(s16)code, stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            chunk_gpu_load_material_bank2(extra | 2, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                            material_set_lit_channels(&light_bank2, code, 0x29, 1);
                            material_bind_default_texture();
                            tev_setup_dual_sample_lit_textured(flag, 0);
                            strips_indexed_normal_stream_uv_packed_uv_28((f32)(s16)code, stream, context, value, 0);
                        } else {
                            fn_8024DD6C(1);
                            if (attr & 2) {
                                tev_setup_textured_doubled(flag);
                            } else {
                                tev_setup_lit_textured_five_stage(flag);
                            }
                            strips_indexed_normal_colour_stream_uv_28((f32)(s16)code, stream, context, value, 0);
                        }
                        break;
                    }
                }
                break;
            case 0x40:
                if (attr & 0x40) {
                    view_load_screen_texture_matrix(0);
                    fn_8024DA9C(0, 0, 1, 0x1E, 0, 0x7D);
                    switch (selector) {
                    case 0x29:
                        fn_8024DD6C(1);
                        if (attr & 2) {
                            tev_setup_textured_doubled(flag);
                        } else {
                            tev_setup_lit_textured_five_stage(flag);
                        }
                        strips_indexed_normal_24(stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            chunk_gpu_load_material_bank2(extra | 2, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                            material_set_lit_channels(&light_bank2, code, 0x29, 1);
                            material_bind_default_texture();
                            tev_setup_dual_sample_lit_textured(flag, 1);
                            strips_indexed_normal_packed_uv_28_second(stream, context, value, 0);
                        } else {
                            fn_8024DD6C(1);
                            if (attr & 2) {
                                tev_setup_textured_doubled(flag);
                            } else {
                                tev_setup_lit_textured_five_stage(flag);
                            }
                            strips_indexed_normal_colour_28_second(stream, context, value, 0);
                        }
                        break;
                    }
                } else {
                    switch (selector) {
                    case 0x29:
                        fn_8024DD6C(0);
                        tev_setup_untextured_doubled(flag);
                        strips_indexed_normal_24(stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            chunk_gpu_load_material_bank2(extra | 2, 0, (const GXColor *)&second, 0, (const GXColor *)&first);
                            material_set_lit_channels(&light_bank2, code, 0x29, 1);
                            material_bind_default_texture();
                            tev_setup_dual_sample_lit(flag);
                            strips_indexed_normal_packed_uv_28(stream, context, value, 0);
                        } else {
                            fn_8024DD6C(0);
                            tev_setup_untextured_doubled(flag);
                            strips_indexed_normal_colour_28(stream, context, value, 0);
                        }
                        break;
                    }
                }
                break;
            }
            stream += length - 1;
        }
    }
}

/* --- 0x802A88C0: load the material and ambient colours and the second bank's lights --- */

void chunk_gpu_load_material_bank2(u32 flags, s32 unused1, const GXColor *ambient, s32 unused2, const GXColor *material)
{
    GXColor ambientColor;
    GXColor materialColor;
    Light *state;
    GXLightObj *light;
    s32 i;
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    switch (flags & 15) {
    case 1:
        materialColor.a = material->a;
        materialColor.r = material->r;
        materialColor.g = material->g;
        materialColor.b = material->b;
        fn_8024F9A8(4,materialColor);
        break;
    case 2:
        materialColor.a = material->a;
        materialColor.r = 255;
        materialColor.g = 255;
        materialColor.b = 255;
        fn_8024F9A8(4,materialColor);
        break;
    case 4: default: break;
    }
    if (light_bank2.lit != 0) {
        light_bank2.lit = 0;
        for (i = 0; i < 8; i++) {
            state = &light_bank2.lights[i];
            light = &light_bank2_objects[i];
            if (state->id != 0) {
                fn_8024F82C(light,*(GXColor *)state->color);
                fn_8024F74C(light,state->view_position.x,state->view_position.y,state->view_position.z);
                fn_8024F67C(light,state->rate,state->default_rate,state->enabled);
                fn_8024F4EC(light,state->value,state->inactive);
                fn_8024F838(light,state->id);
            }
        }
    }
    switch (flags & 0xF00) {
    case 0x100:
        ambientColor.r = ambient->r;
        ambientColor.g = ambient->g;
        ambientColor.b = ambient->b;
        ambientColor.a = ambient->a;
        break;
    case 0x300:
        ambientColor.r = 0;
        ambientColor.g = 0;
        ambientColor.b = 0;
        ambientColor.a = 255;
        break;
    case 0x200:
    default:
        ambientColor.r = ((u32)ambient->r * light_bank2.ambient[0]) >> 8;
        ambientColor.g = ((u32)ambient->g * light_bank2.ambient[1]) >> 8;
        ambientColor.b = ((u32)ambient->b * light_bank2.ambient[2]) >> 8;
        ambientColor.a = 255;
        break;
    }
    fn_8024F8B4(4,ambientColor);
}
