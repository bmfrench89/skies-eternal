/*
 * chunk_draw: drawing a Ninja chunk model through the render buffer.
 *
 * chunk_draw_model_two_sided draws a model twice, back faces then front, with chunk_draw_model_callback as the
 * model callback of the tree walk; draw_command_stream_walk and draw_command_stream_run walk a draw command
 * stream, chunk_draw_send_strips sends a model's triangle strips to the GPU, and the last
 * three set up lighting for a translucent lit model (channel colours, the
 * two-stage TEV, two lights behind the camera).
 */

#include "guest.h"
#include "look_hooks.h"
#include "scene_hooks.h"
#include "scene_lights.h"

typedef int s32;

typedef float f32;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;

typedef struct {
    GuestPtr unk0;
    GuestPtr unk4;
    char pad8[0xc];
    f32 unk14;
} CallbackRecord;

typedef struct CommandRecord {
    u32 size;
    void *data;
    void *target;
} CommandRecord;

typedef union PPCWGPipe {
    u8 u8;
    u16 u16;
    u32 u32;
    f32 f32;
} PPCWGPipe;

typedef struct ChunkDrawSendStripsVertex {
    f32 x;
    f32 y;
    f32 z;
    u8 pad_0c[0x0C];
    u32 color_18;
} ChunkDrawSendStripsVertex;

typedef struct GXColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} GXColor;

_Static_assert(sizeof(CallbackRecord) == 0x18, "a Ninja chunk model keeps its retail 0x18 bytes");

extern f32 back_light_params[];
extern f32 chunk_draw_view_axis[];
extern SceneLights scene_lights;
extern u32 chunk_draw_back_lights[];
extern CommandRecord draw_command_current;
extern int chunk_draw_vertex_kind;
extern int chunk_draw_face_pass;
extern s32 frame_vertex_count;
extern u32 frame_loaded_vertex_count;
extern u32 frame_cpu_vertex_count;
extern void *transformed_vertices;
extern u32 draw_stream_first_color;
extern u32 draw_stream_second_color;

extern void sprite_ring_allocate(void);
extern void sprite_ring_free(void);
extern void growth_tables_load(void);
extern void fn_8024CD94(u32 attribute, u32 type);
extern void fn_8024D25C(void);
extern void fn_8024D294(u32 format, u32 attribute, u32 count, u32 type, u32 fraction);
extern void fn_8024DA00(u32 attribute, void *base, u8 stride);
extern void fn_8024DA9C(u32 stage, u32 color_operation, u32 alpha_operation, u32 color_input, u32 alpha_input, u32 constant);
extern void fn_8024DD6C(u32 value);
extern void fn_8024E478(int primitive, int format, u16 count);
extern void fn_8024E6DC(u32 mode);
extern void fn_8024F4C0(u32 *light, f32 x, f32 y, f32 z);
extern void fn_8024F4D0(const u32 *light, f32 *out_x, f32 *out_y, f32 *out_z);
extern void fn_8024F4EC(u32 *light, f32 cutoff, u32 spot_func);
extern void fn_8024F67C(u32 *light, f32 ref_dist, f32 ref_brightness, s32 dist_func);
extern void fn_8024F74C(u32 *light, f32 x, f32 y, f32 z);
extern void fn_8024F82C(u32 *light, GXColor color);
extern void fn_8024F838(u32 *light, u32 id);
extern void fn_8024F8B4(s32 channel, GXColor color);
extern void fn_8024F9A8(s32 channel, GXColor color);
extern void fn_8024FA9C(u32 value);
extern void fn_8024FAE0(u32 slot, u32 value, u32 arg2, u32 arg3, u32 arg4, u32 arg5, u32 arg6);
extern void fn_80251138(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4);
extern void fn_8025117C(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4);
extern void fn_802511C0(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
extern void fn_80251228(u32 index, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5);
extern void fn_80251304(u32 stage, u32 selection);
extern void fn_802514C8(u32 comparison_0, u32 reference_0, u32 operation, u32 comparison_1, u32 reference_1);
extern void fn_802515A0(u32 stage, u32 coordinate, u32 texture_map, u32 color_channel);
extern void fn_80251778(u32 value);
extern void fn_80251B38(u32 value);
extern void light_bank1_to_view_space(void);
extern int cull_test_bounding_sphere(struct CullTestBoundingSphereView *object);
extern void chunk_cpu_walk_tree_without_motion(void *, void (*)(void));
extern void light_bank2_to_view_space(void);
extern s32 render_matrix_invert(void *matrix);
extern void render_matrix_current_transform_direction(f32 *source, f32 *destination);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_forget_loaded_state(void);
extern void view_load_projection_lit(void);
extern void material_apply_blend_chunk(u32 command);
extern void material_bind_list_texture(u32 flags, s32 value);
extern void material_apply_material_chunk(u32 flags, s16 *values, u32 *first, u32 *second, void *third);
extern void vertex_transform_position_normal_records_copy(u32, void *, void *);
extern int display_list_current_pass(void);
extern void display_list_note_drawn(s32 value);

void chunk_draw_empty_teardown(void);
void chunk_draw_free_ring(void);
void chunk_draw_make_ring(void);
void chunk_draw_model_two_sided(void *arg);
int chunk_draw_model_callback(CallbackRecord *arg);
int draw_command_stream_walk(u32 *cursor, char *base);
void draw_command_stream_run(s16 *stream, int kind_wide, void *context, s32 mode);
void chunk_draw_send_strips(s16 *stream, ChunkDrawSendStripsVertex *vertices, s32 count, f32 *normal);
void chunk_draw_lighting_colours(GXColor *material, u8 *ambient);
void chunk_draw_setup_translucent_tev(int tev_mode);
void chunk_draw_lights_behind_camera(void);

/* --- 0x80230F24: empty teardown hook --- */

/* Empty teardown hook called from the field teardown field_mode_teardown. */
void chunk_draw_empty_teardown(void) {
}

/* --- 0x80230F28: free the record ring --- */

/* Free the 0x20-byte record ring sprite_ring (sprite_ring_free). */
void chunk_draw_free_ring(void) {
    sprite_ring_free();
}

/* --- 0x80230F48: load the growth tables and make the record ring --- */

void chunk_draw_make_ring(void) {
    growth_tables_load();
    sprite_ring_allocate();
}

/* --- 0x80230F6C: draw a model twice, back then front faces --- */

/* Draw a model hierarchy twice with the default lights; chunk_draw_face_pass
 * flips the per-strip cull choice in chunk_draw_send_strips, so each pass draws one
 * face orientation. */
void chunk_draw_model_two_sided(void *arg) {
    chunk_draw_lights_behind_camera();
    chunk_draw_face_pass = 0;
    chunk_cpu_walk_tree_without_motion(arg, chunk_draw_model_callback);
    chunk_draw_face_pass = 1;
    chunk_cpu_walk_tree_without_motion(arg, chunk_draw_model_callback);
    render_forget_loaded_state();
}

/* --- 0x80230FCC: draw a Ninja chunk model through the render buffer, the model callback of chunk_draw_model_two_sided's tree walk --- */

/*
 * Departure from the decomp: the model
 * (NJS_CNK_MODEL, model file data) keeps its retail 0x18-byte layout, so its vertex and
 * polygon list words at +0x0 and +0x4 hold guest addresses (the POF0 relocation
 * model_chunk_apply_pof0 stores them so), read through HOST(); the decomp's pointers read the two
 * words as one and moved the radius the visibility test reads to host +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * With a positive radius returns -1 when cull_test_bounding_sphere culls the model. Otherwise walks
 * the vertex list into the render buffer transformed_vertices (draw_command_stream_walk) and draws the
 * polygon list (draw_command_stream_run) for render modes 2 (kind 0) and 3/4 (kind 1).
 */

/* A Ninja chunk model (NJS_CNK_MODEL, model file data): vertex and polygon list words
 * as guest addresses, then the centre and the radius. */

struct CullTestBoundingSphereView;

int chunk_draw_model_callback(CallbackRecord *arg) {
    void *base;
    void *payload;
    int mode;

    if (arg->unk14 > 0.0f && cull_test_bounding_sphere((struct CullTestBoundingSphereView *)arg) != 0) {
        if (skies_scene_parts != 0) {
            skies_scene_part_unseen(); /* skies: it keeps its number in the item (--fps) */
        }
        return -1;
    }

    if (skies_scene_parts != 0) {
        skies_scene_part(arg); /* skies: which of the item's draws are this model's (--fps) */
    }

    base = transformed_vertices;
    if (arg->unk0 != 0) {
        chunk_draw_vertex_kind = draw_command_stream_walk(HOST(arg->unk0), base);
    }

    payload = HOST(arg->unk4);
    if (payload != 0) {
        view_load_projection_lit();
        mode = display_list_current_pass();
        switch (mode) {
        case 2:
            draw_command_stream_run(payload, chunk_draw_vertex_kind, draw_command_current.data, 0);
            break;
        case 3:
        case 4:
            draw_command_stream_run(payload, chunk_draw_vertex_kind, draw_command_current.data, 1);
            break;
        }
    }

    return 0;
}

/* --- 0x8023109C: walk a draw command stream --- */

/*
 * Departure from the decomp: the
 * current-command record draw_command_current is {u32 size; command data pointer; 0x2A target
 * pointer} with host pointers (config/data_layouts.json; chunk_draw_model_callback reads the data
 * pointer as element 1 of a `void *[]`), so the pointers are stored whole at their
 * host places (+0x08, +0x10), where the decomp cast them to u32 into 4-byte slots.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Walks the command stream until the 0xFF terminator, adds each command's size (high
 * half of its second word) to frame_loaded_vertex_count and frame_cpu_vertex_count, publishes the size and
 * data pointer, and for 0x2A commands the target record (base + offset * 0x1C),
 * dispatched through vertex_transform_position_normal_records_copy. Returns the last command's masked type.
 */

int draw_command_stream_walk(u32 *cursor, char *base) {
    CommandRecord *record;
    u32 stride;
    u32 result;

    record = &draw_command_current;
    while ((cursor[0] & 0xFF) != 0xFF) {
        u32 header;
        u32 value;
        u32 size;
        u32 offset;

        header = cursor[0];
        value = cursor[1];
        cursor += 2;
        size = value >> 16;
        frame_loaded_vertex_count += size;
        stride = header >> 16;
        offset = value & 0xFFFF;
        record->size = size;
        result = header & 0x7FFF;
        record->data = cursor;
        frame_cpu_vertex_count += size;

        if ((int)(header & 0xFF) == 0x2A) {
            record->target = base + offset * 0x1C;
            vertex_transform_position_normal_records_copy(size, record->target, cursor);
        }

        cursor += stride - 1;
    }

    return result;
}

/* --- 0x8023114C: run a draw command stream --- */

void draw_command_stream_run(s16 *stream, int kind_wide, void *context, s32 mode)
{ char kind = (char)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 first;
    u32 second;
    f32 matrix[4];
    s32 op;
    s16 type;
    s32 count;
    u16 length;
    s32 value;
    s32 selector;

    first = draw_stream_first_color;
    second = draw_stream_second_color;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_invert(0);
    render_matrix_current_transform_direction(chunk_draw_view_axis, matrix);
    render_matrix_pop();
    selector = kind;
    while ((op = *stream++) != 0xFF) {
        type = op & 0xFF;
        if (type < 8) {
            switch (type) {
            case 1:
                material_apply_blend_chunk(op);
                break;
            case 4:
                return;
            case 2:
            case 3:
            case 5:
            case 6:
            case 7:
                break;
            }
        } else if (type < 0x10) {
            material_bind_list_texture(op, *stream++);
            if ((*stream & 0x18) != 0) {
                stream += 8;
            }
        } else if (type < 0x40) {
            count = *stream++;
            material_apply_material_chunk(op, stream, &first, &second, 0);
            stream += count;
        } else {
            value = stream[1];
            length = *(u16 *)stream;
            stream += 2;
            if ((op & 0x800) == 0) {
                if (mode != 0) {
                    stream += length - 1;
                    continue;
                }
            } else if (mode != 1) {
                stream += length - 1;
                continue;
            }
            display_list_note_drawn(1);
            if (selector == '*' && type == 0x41) {
                fn_8024FA9C(2);
                fn_8024FAE0(4, 0, 0, 1, 0, 2, 2);
                fn_8024FAE0(1, 1, 0, 0, 0xC0, 2, 2);
                fn_8024FAE0(3, 1, 0, 0, 0xC0, 2, 1);
                chunk_draw_lighting_colours(&first, &second);
                chunk_draw_setup_translucent_tev(mode);
                chunk_draw_send_strips(stream, context, value, matrix);
            }
            stream += length - 1;
        }
    }
}

/* --- 0x80231360: send a model's triangle strips to the GPU --- */

/* skies: GXWGFifo is skies_fifo_*() */

static inline void GXPosition3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32((float)(x));
    skies_fifo_f32((float)(y));
    skies_fifo_f32((float)(z));
}

static inline void GXNormal3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32((float)(x));
    skies_fifo_f32((float)(y));
    skies_fifo_f32((float)(z));
}

static inline void GXColor1u32(u32 color)
{
    skies_fifo_u32((unsigned int)(color));
}

static inline void GXTexCoord1x16(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((unsigned short)(index));
}

/* The tint on these models' vertex colour (look_hooks.h): white, no change, unless
 * --day-night sets it. */
unsigned int skies_lit_model_tint = 0xFFFFFF;

/* An RGBA8 vertex colour (0xRRGGBBAA) times a 0xRRGGBB tint, alpha kept. */
static u32 tinted(u32 color, u32 tint)
{
    u32 out = color & 0xFF;
    int shift;

    for (shift = 24; shift >= 8; shift -= 8) {
        u32 c = (color >> shift) & 0xFF;
        u32 t = (tint >> (shift - 8)) & 0xFF;
        out |= ((c * t + 127) / 255) << shift;
    }
    return out;
}

/*
 * chunk_draw_send_strips: send a translucent lit model's triangle strips to the GPU.
 *
 * Game: draws the world map's storm walls (fldStorm1, through chunk_draw_model_two_sided's two passes),
 *   and whatever else is drawn with render flag 0x400000.
 * In: the strip stream (a length per strip, negative for the other face, then vertex
 *   indices), the render buffer's vertices (position, colour at +0x18), the strip count
 *   (low 14 bits; bits 14-15 the extra words per index), one normal for every vertex;
 *   chunk_draw_face_pass, which face this pass draws; skies_lit_model_tint.
 * Out: nothing.
 * Side effects: sets the vertex format (position, normal, RGBA8 colour, a 16-bit
 *   texture index), the cull mode per strip, and sends each strip; adds the vertex count
 *   to frame_vertex_count. The colour is the vertex's (0xFFFFFF00 at a wall's edge, 0xFFFFFFFF
 *   inside), which chunk_draw_setup_translucent_tev's second TEV stage multiplies with the texture.
 *   Departure from retail (--day-night, the development notes, "Step 2
 *   results"): with skies_lit_model_tint other than white, the colour's RGB is
 *   multiplied by it; alpha is kept.
 * Confirmed: the cloud walls draw and match Dolphin's vertices and UVs in traces (PR #68;
 *   the development notes, "A host stand-in that reads an SDK object must read the
 *   layout of whoever filled it"); in Dolphin (2026-11-15) the walls' vertex colours are
 *   0xFFFFFF00 and 0xFFFFFFFF (docs/game/world-map.md, "How a wall fades"); in the port
 *   (2026-11-15) a tint set by --day-night darkened the walls at night ("Step 2 results").
 */
void chunk_draw_send_strips(s16 *stream, ChunkDrawSendStripsVertex *vertices, s32 count, f32 *normal)
{
    u32 tint = skies_lit_model_tint;
    ChunkDrawSendStripsVertex *vertex;
    s32 extra;
    s32 total;
    s16 length;
    s32 front;
    u16 index;

    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(11, 1);
    fn_8024CD94(13, 3);
    extra = (count >> 14) & 3;
    count &= 0x3FFF;
    fn_8024D294(7, 9, 1, 4, 0);
    fn_8024D294(7, 10, 0, 4, 0);
    fn_8024D294(7, 11, 1, 5, 0);
    fn_8024D294(7, 13, 1, 3, 8);
    total = 0;
    do {
        length = *stream++;
        if (length < 0) {
            length = -length;
            front = chunk_draw_face_pass;
        } else {
            front = !chunk_draw_face_pass;
        }
        if (front) {
            fn_8024E6DC(1);
        } else {
            fn_8024E6DC(2);
        }
        total += length;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, 7, length);
        index = 0;
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                u32 color = vertex->color_18;

                if (tint != 0xFFFFFF) {
                    color = tinted(color, tint); /* skies: --day-night (look_hooks.h) */
                }
                GXPosition3f32(x, y, z);
                GXNormal3f32(normal[0], normal[1], normal[2]);
                GXColor1u32(color);
            }
            GXTexCoord1x16(index++);
        } while (--length);
    } while (--count);
    frame_vertex_count += total;
}

/* --- 0x8023152C: model lighting channel colours --- */

/*
 * Whole-function asm in the decomp, written from its C reference and the
 * arithmetic of the asm. Retail passes each GXColor to the SDK setters as a pointer
 * to a stack copy (the PowerPC EABI's struct-by-value); the host's bridge
 * (src/sdk/bridge_generated.c) takes GXColor by value, so the copies are passed
 * as values. Both arguments are byte arrays (r, g, b, a), as material_apply_material_chunk writes
 * them; the lighting block `scene_lights` keeps its retail layout.
 * porting rules: "Assembly-owned replacement boundaries" (chunk_draw_lighting_colours) (see
 * the development notes).
 *
 * Sets the material colour of channels GX_COLOR0A0 (4) and GX_COLOR1A1 (5) to
 * `*material`. When the block's enable word (+0x54) is 1, each ambient byte r, g, b
 * becomes min(byte * scale, 255) with the scales at +0x6C/+0x70/+0x74 (single
 * precision; no lower clamp), else 0; alpha is 0. The ambient colour of both
 * channels is then set to it. Retail converts through the GQR2 u8 fast casts
 * (psq_l/psq_st): the load is exact, the store truncates toward zero and saturates
 * to 0..255 (which also handles a negative scale), as below.
 */

static u8 u8sat(f32 value)
{
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u8)value;
}

void chunk_draw_lighting_colours(GXColor *material, u8 *ambient)
{
    GXColor color;
    f32 r;
    f32 g;
    f32 b;

    color = *material;
    fn_8024F9A8(4, color);
    color = *material;
    fn_8024F9A8(5, color);

    if (scene_lights.enable == 1) {
        r = (f32)ambient[0] * scene_lights.scale;
        g = (f32)ambient[1] * scene_lights.scale_70;
        b = (f32)ambient[2] * scene_lights.scale_74;
        if (r > 255.0f) {
            r = 255.0f;
        }
        if (g > 255.0f) {
            g = 255.0f;
        }
        if (b > 255.0f) {
            b = 255.0f;
        }
        color.r = u8sat(r);
        color.g = u8sat(g);
        color.b = u8sat(b);
    } else {
        color.b = 0;
        color.g = 0;
        color.r = 0;
    }
    color.a = 0;

    fn_8024F8B4(4, color);
    fn_8024F8B4(5, color);
}

/* --- 0x80231688: two-stage TEV setup for a translucent lit model --- */

void chunk_draw_setup_translucent_tev(int tev_mode) {
    fn_8024DD6C(1);
    fn_8024DA9C(0, 1, 4, 60, 0, 125);
    fn_80251778(2);
    fn_802515A0(0, 0, 0, 5);
    fn_80251304(0, 0);
    fn_80251138(0, 15, 14, 8, 15);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    fn_8025117C(0, 7, 4, 5, 7);
    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_802515A0(1, 0xff, 0xff, 4);
    fn_80251138(1, 15, 0, 10, 15);
    fn_802511C0(1, 0, 0, 0, 1, 0);
    fn_8025117C(1, 7, 0, 5, 7);
    fn_80251228(1, 0, 0, 0, 1, 0);

    if (tev_mode == 1) {
        fn_80251B38(0);
        fn_802514C8(4, 0, 0, 7, 0);
    } else {
        fn_80251B38(1);
        fn_802514C8(7, 0, 0, 7, 0);
    }
}

/* --- 0x8023182C: two lights behind the camera --- */

void chunk_draw_lights_behind_camera(void)
{
    GXColor color = {0xFF, 0xFF, 0xFF, 0xFF};
    f32 x;
    f32 y;
    f32 z;
    u32 *light;
    f32 *params;

    fn_8024F82C(chunk_draw_back_lights, color);
    fn_8024F74C(chunk_draw_back_lights, 0.0f, 0.0f, back_light_params[0]);
    fn_8024F4EC(chunk_draw_back_lights, 0.0f, 0);
    fn_8024F67C(chunk_draw_back_lights, back_light_params[1], back_light_params[2], 3);
    fn_8024F4D0(chunk_draw_back_lights, &x, &y, &z);
    x /= back_light_params[3];
    y /= back_light_params[3];
    z /= back_light_params[3];
    fn_8024F4C0(chunk_draw_back_lights, x, y, z);
    fn_8024F838(chunk_draw_back_lights, 0x80);

    light = chunk_draw_back_lights + 0x10;
    params = back_light_params + 4;
    fn_8024F82C(light, color);
    fn_8024F74C(light, 0.0f, 0.0f, params[0]);
    fn_8024F4EC(light, 0.0f, 0);
    fn_8024F67C(light, params[1], params[2], 3);
    fn_8024F4D0(light, &x, &y, &z);
    x /= params[3];
    y /= params[3];
    z /= params[3];
    fn_8024F4C0(light, x, y, z);
    fn_8024F838(light, 0x40);
}
