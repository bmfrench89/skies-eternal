/*
 * chunk_cpu: drawing chunk models whose vertices the CPU transforms.
 *
 * A chunk model (NjChunkModel, njobject.h) is a list of vertex chunks and a list of
 * strip chunks. These drawers run the vertex chunks through a CPU transform into the
 * vertex buffer (transformed_vertices, set by effect_system_reset) and then walk the strip chunks:
 * material and texture chunks set the render state, strip chunks pick a TEV setup
 * (state.c) and a strip drawer (strips_direct.c) by the vertex format and the strip's
 * flags. A draw is one pass or two by draw_pass (opaque strips, translucent
 * strips, or both), which chunk_draw_layer carries to the walker.
 *
 * There are four drawers, each a vertex pass and a strip walker:
 *   chunk_cpu_draw_model_plain (chunk_cpu_transform_vertices_plain, chunk_cpu_walk_strips_plain)  plain
 *   chunk_cpu_draw_model_effect (chunk_cpu_transform_vertices_effect, chunk_cpu_walk_strips_effect)  effect and event scenes
 *   chunk_cpu_draw_model_lit_bank1 (chunk_cpu_walk_strips_lit_bank1)               lit by the first bank of lights (light.c)
 *   chunk_cpu_draw_model_lit_bank2 (chunk_cpu_walk_strips_lit_bank2)               lit by the second bank
 * and for each an entry point that draws a whole object tree without a motion
 * (chunk_cpu_draw_tree_plain, chunk_cpu_draw_tree_effect, chunk_cpu_draw_tree_lit_bank1, chunk_cpu_draw_tree_lit_bank2), through the tree walk
 * chunk_cpu_walk_tree_without_motion. motion.c's entry points use the same drawers with a motion.
 *
 * With flag 0x100 in chunk_draw_flags a model whose bounding sphere is outside the view
 * is not drawn (cull_test_bounding_sphere).
 *
 * The functions are in retail address order (0x802872D4 to 0x80289390, then
 * 0x8028AA60 to 0x8028AD9C) and still carry their address names. A comment that
 * begins "Override for" says what the port changed from the decomp's source
 * (the development notes).
 */

#include "guest.h"
#include "njobject.h"
#include "render_light.h"
#include "render_drawer.h"
#include "scene_hooks.h"
#include "rock_hooks.h"
#include "look_hooks.h"
#include "render_state.h"
#include "vec3f.h"

typedef float f32;
typedef int s32;
typedef unsigned int u32;
typedef signed short s16;
typedef unsigned char u8;
typedef unsigned short u16;

typedef struct Float4 {
    float x;
    float y;
    float z;
    float w;
} Float4;

/* What a model drawer is: 0 when it drew, -1 when the model was culled. */
typedef s32 (*ModelDrawer)(NjChunkModel *model);

typedef union EffectColor {
    u32 rgba;
    u8 channel[4];
} EffectColor;

extern Float4 scene_diffuse_offset;
extern s32 draw_pass;
extern s32 cull_sphere_own_range;   /* nonzero: cull_test_bounding_sphere culls by its own near and far distances */
extern s32 forced_strip_set_mask;
extern s32 forced_strip_keep_mask;
/* Whether the pass draws any of a model's strips (chunk_scan.c). */
int skies_strips_draw(const s16 *strips);
int skies_part_idle(const s16 *strips);
#define LAYERED_PASS_DRAWS(strips) skies_strips_draw(strips)
/* skies: a lamp's beam, which the real clouds' own pass draws (look_hooks.h). Pass 2 draws no see-through strip. */
#define LIGHT_BEAM(model) (skies_light_beams_on != 0 && draw_pass != 2 && skies_light_beam(model))
#define PART_IDLE(strips) skies_part_idle(strips)

extern s32 chunk_draw_flags;   /* 0x100 cull models outside the view; 0x800 force strip flags */
extern u8 *transformed_vertices;   /* the vertex buffer the CPU transforms fill */
extern DrawerState simple_light1_drawer;
extern DrawerState simple_light2_drawer;
extern char object_tree_saved_matrix[];
extern f32 cull_sphere_own_distances[];
extern s16 *define_chunk_strips[];
extern DrawerState bank1_drawer;
extern DrawerState bank2_drawer;
extern u32 chunk_lit_bank1_vertex_type;
extern s32 transformed_vertex_kind;
extern s32 chunk_draw_layer;
extern s32 chunk_plain_vertex_type;
extern u32 chunk_lit_bank2_vertex_type;
extern s32 strip_environment_mapped;
extern float vertex_weight_scale;
extern s32 bank2_strips_all_translucent;
extern u32 frame_loaded_vertex_count;
extern u32 frame_cpu_vertex_count;
extern s32 open_define_chunks;
extern int motion_tree_scan_enabled;
extern u32 cpu_lit_bank1_first_color;
extern u32 cpu_effect_first_color;
extern u32 cpu_plain_first_color;
extern u32 cpu_lit_bank2_first_color;
extern u32 cpu_lit_bank1_second_color;
extern u32 cpu_lit_bank1_third_color;
extern u32 cpu_effect_second_color;
extern u32 cpu_plain_second_color;
extern u32 cpu_lit_bank2_second_color;

/* The other model drawers (chunk models drawn without a CPU transform). */
extern s32 chunk_gpu_draw_model_simple_light1(NjChunkModel *model);
extern s32 chunk_gpu_draw_model_simple_light2(NjChunkModel *model);
extern s32 chunk_gpu_draw_model_bank1(NjChunkModel *model);
extern s32 chunk_gpu_draw_model_bank2(NjChunkModel *model);

/* matrix.c *
 * Port: the layered passes skip the strip walk and the transform where they draw nothing, as
 * chunk_cpu_draw_model_lit_bank1 does.
 *
 * Game: draws one model of a scene's backdrop or an unlit prop.
 * In: the model's vertex and polygon lists, draw_pass, chunk_draw_flags, the forced strip masks.
 * Out: -1 when culled, else 0.
 * Side effects: fills transformed_vertices and draws the strips the pass selects.
 * Confirmed: the replay suite against main (2026-12-17): RNG, captures and cards the same in all
 *   27 sessions; docs/perf.md, "The Vita branch's speed-ups on Android".
 */
extern void render_matrix_transform_point(const void *matrix, const void *input, void *output);
extern void render_matrix_copy_current_out(void *destination);
extern s32 render_matrix_pop(void);
extern s32 render_matrix_push(void);
extern void render_matrix_current_rotate_axis_angle(f32 *src, f32 angle);
extern void render_matrix_current_rotate_euler(s32 *angles, s32 repeat_z);
extern void render_matrix_current_scale(f32 *src);
extern void render_matrix_current_translate(f32 *src);

extern void material_apply_blend_chunk(u32 value);
extern void material_apply_material_chunk(u32 flags, s16 *values, void *out0, void *out1, void *out2);
extern void material_set_lit_channels(LightBank *bank, s32 type, u32 kind, s32 mode);
extern void fn_8024DA9C(u32 stage, u32 color_operation, u32 alpha_operation, u32 arg3, u32 arg4, u32 arg5);
extern void fn_8024DD6C(u32 value);
extern void render_replace_current_matrix(void *source);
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
extern void view_load_projection_lit_no_model(void);
extern void view_load_screen_texture_matrix(s32 mode);
extern void material_bind_default_texture(void);
extern s32 material_uses_default_texture(void);
extern void material_bind_list_texture(u32 flags, s32 value);
extern void material_set_unlit_channels(s32 code, u32 kind, s32 mode);
extern void chunk_gpu_load_material_simple_light1(u32 flags, s32 unused0, s32 unused1, u32 *second, u32 *first);
extern void vertex_transform_position_normal_pairs(u32 count, f32 *dst, const f32 *src);
extern void strips_direct_vec3(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_16_byte_positions(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_selfnormal_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_packed_uv_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_colour_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_selfnormal_packed_uv_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_selfnormal_colour_16(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_selfnormal_12(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_24(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_28(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_28_second(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_packed_uv_28(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_colour_28(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_packed_uv_28_second(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_colour_28_second(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_stream_uv_12(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_stream_uv_16(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_16_byte_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_stream_uv_colour_16(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_counted_uv_colour_16(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_selfnormal_packed_uv_16_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_selfnormal_colour_16_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_12_byte_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_stream_uv_24(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_stream_uv_28(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_28_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_stream_uv_colour_28(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_counted_uv_colour_28(f32 type, s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_packed_uv_28_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_colour_28_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void strips_direct_normal_24_skipping(s16 *stream, void *context, s32 value, s32 mode);
extern void vertex_transform_points(u32 count, f32 *dst, const f32 *src);
extern void vertex_transform_points_copy(u32 count, f32 *dst, const f32 *src);
extern void vertex_transform_position_normal_records(u32 count, f32 *dst, const f32 *src);
extern void vertex_transform_position_normal_records_copy(u32 count, f32 *dst, const f32 *src);
extern void vertex_transform_packed_points(u32 count, void *output, const void *input);
extern void vertex_transform_weighted(u32 count, f32 *dst, const f32 *src, u32 mode);
extern void chunk_gpu_load_material_simple_light2(u32 flags, s32 unused, s32 ambient, u32 *second, u32 *first);
extern void chunk_gpu_load_material_bank1(u32 flags, s32 unused1, u32 *second, s32 unused2, u32 *first);
extern void chunk_gpu_load_material_bank2(u32 flags, s32 unused1, u32 *second, s32 unused2, u32 *first);
extern void display_list_note_drawn(s32 value);
extern void chunk_scan_note_tree_features(void *state);
extern void skies_intro_logo_drawn(void);
extern s32 skies_intro_logo_model(void* model, void** vlist, void** plist);
extern int skies_real_clouds_enabled(void);
extern void skies_real_clouds_before(float radius); /* real_clouds.cpp */
extern int skies_cel_shade_outlines(void);
extern void skies_cel_shade_model(const void *model);
extern void skies_cel_shade_battle_model(const void *model);
extern void skies_real_clouds_sky_model(int drawing, const float *centre, float radius);
extern int skies_real_clouds_hides(int see_through); /* real_clouds.cpp */
extern void skies_real_clouds_list_model(float radius); /* real_clouds.cpp */
extern void skies_real_clouds_fade_foot(float radius, const u32 *vertices, void *transformed); /* real_clouds.cpp */
extern int skies_weather_here(void);   /* src/features/worldmap/weather.cpp */
extern int skies_weather_only_ours(f32 nearest, f32 far); /* the same: whether the game would not have drawn this far */

s32 chunk_cpu_draw_model_lit_bank1(NjChunkModel *stream);
void chunk_cpu_walk_strips_lit_bank1(s16 *stream, u32 kind, void *context);
s32 chunk_cpu_draw_model_effect(NjChunkModel *state);
u32 chunk_cpu_transform_vertices_effect(u32 *cursor, void *base);
void chunk_cpu_walk_strips_effect(s16 *stream, u32 kind, void *context);
s32 cull_test_bounding_sphere(NjChunkModel *stream);
s32 skies_model_unseen(NjChunkModel *stream);
s32 skies_far_model_drawn(void);
extern int skies_photo_show_everything; /* photo mode (src/features/photo/photo_mode.cpp) */
extern float skies_scene_cull_margin; /* the scene path (src/features/graphics/scene.c) */
extern int skies_scene_never_seen(const float *center, float radius); /* ... and whether the margin is for nothing */
void chunk_cpu_walk_tree_without_motion(NjObject *object_tree, ModelDrawer drawer);
s32 chunk_cpu_draw_model_plain(NjChunkModel *chunk_model);
u32 chunk_cpu_transform_vertices_plain(u32 *cursor, void *base);
void chunk_cpu_walk_strips_plain(s16 *stream, u32 kind, void *context);
s32 chunk_cpu_draw_model_lit_bank2(NjChunkModel *stream);
void chunk_cpu_walk_strips_lit_bank2(s16 *stream, u32 kind, void *context);

/* --- 0x802872D4: draw a tree lit by the first bank of lights --- */

void chunk_cpu_draw_tree_lit_bank1(NjObject* object_tree) {
    u32 flags;

    light_bank1.lit = 1;

    if (motion_tree_scan_enabled != 0 && !(object_tree->flags & 0x10000)) {
        chunk_scan_note_tree_features(object_tree);
    }

    flags = object_tree->flags;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                goto chunk_gpu_draw_model_bank1_call;
            default:
                goto done;
            }
chunk_gpu_draw_model_bank1_call:
            chunk_cpu_walk_tree_without_motion(object_tree, chunk_gpu_draw_model_bank1);
            goto done;
        } else {
            chunk_cpu_walk_tree_without_motion(object_tree, chunk_gpu_draw_model_bank1);
            goto done;
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            goto chunk_cpu_draw_model_lit_bank1_call;
        default:
            goto done;
        }
chunk_cpu_draw_model_lit_bank1_call:
        chunk_cpu_walk_tree_without_motion(object_tree, chunk_cpu_draw_model_lit_bank1);
        goto done;
    } else {
        chunk_cpu_walk_tree_without_motion(object_tree, chunk_cpu_draw_model_lit_bank1);
    }
done:
    return;
}

/* --- 0x802873BC: draw a Ninja chunk model through one of the CPU vertex transforms --- */

/*
 * Override for src/matching/fn_802873BC.c (draw a Ninja chunk model through one of the CPU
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
 *
 * Port: in the layered passes (draw_pass 3 to 6) the strip walk runs only when the pass draws
 * one of the model's strips (skies_strips_draw), and a part with none whose vertices no other
 * part uses is not transformed either (skies_part_idle; both in chunk_scan.c). What is drawn is
 * the same; a character with no see-through strips skips the work of a pass that records nothing.
 *
 * Game: draws one body part or prop of a character or scene model.
 * In: the model's vertex and polygon lists, draw_pass, chunk_draw_flags, the forced strip masks.
 * Out: -1 when culled, else 0.
 * Side effects: fills transformed_vertices and draws the strips the pass selects.
 * Confirmed: the replay suite against main (2026-12-17): RNG, captures and cards the same in all
 *   27 sessions; docs/perf.md, "The Vita branch's speed-ups on Android".
 */

s32 chunk_cpu_draw_model_lit_bank1(NjChunkModel *stream)
{
    u32 result;
    u32 words;
    u32 *cursor;
    u8 *base;
    u32 command;
    u32 count;
    u32 index;
    s16 *entries;
    void *vertices;
    void *strips;
    void *buffer;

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

    if (PART_IDLE((const s16 *)HOST(stream->plist))) {
        return skies_far_model_drawn();
    }
    vertices = HOST(stream->vlist);
    strips = HOST(stream->plist);
    buffer = transformed_vertices;
    if (skies_rocks_on != 0) {
        skies_rock_model(stream, &vertices, &strips, &buffer); /* skies: a rock field's stones (--rocks) */
    }
    base = buffer;
    if (vertices != 0) {
        cursor = vertices;
        while (((command = *cursor) & 0xFF) != 0xFF) {
            words = command >> 16;
            count = cursor[1] >> 16;
            index = cursor[1] & 0xFFFF;
            result = command & 0x7FFF;
            cursor += 2;
            bank1_drawer.count = count;
            bank1_drawer.source = (const f32 *)cursor;
            frame_loaded_vertex_count += count;
            frame_cpu_vertex_count += count;
            switch (command & 0xFF) {
            case 0x29:
                bank1_drawer.destination = (f32 *)(base + index * 24);
                vertex_transform_position_normal_pairs(count, bank1_drawer.destination, (const f32 *)cursor);
                break;
            case 0x2A:
                bank1_drawer.destination = (f32 *)(base + index * 28);
                vertex_transform_position_normal_records_copy(count, bank1_drawer.destination, (const f32 *)cursor);
                break;
            case 0x2C:
                bank1_drawer.destination = (f32 *)(base + index * 24);
                vertex_transform_weighted(count, bank1_drawer.destination, (const f32 *)cursor, result);
                result = 0x29;
                break;
            }
            cursor += words - 1;
        }
        /* An empty list (terminator first) leaves result unset: retail stores
           whatever the register held (recovered retail behaviour). */
        chunk_lit_bank1_vertex_type = result;
    }

    entries = strips;
    if (entries != 0 && LAYERED_PASS_DRAWS(entries) && !LIGHT_BEAM(stream)) {
        int inks = skies_cel_shade_outlines();
        int weather = skies_weather_here();

        if (inks) {
            skies_cel_shade_model(stream); /* skies: the world map's swirl gets no outline (--cel-shade) */
        }
        skies_real_clouds_list_model(stream->radius); /* skies: what the clouds wait for (--real-clouds) */
        if (weather) {
            /* skies: the opening's sky is drawn here, and a storm covers it (--weather) */
            skies_real_clouds_sky_model(1, stream->center, stream->radius);
            if (skies_real_clouds_hides(draw_pass >= 3)) {
                skies_real_clouds_sky_model(0, 0, 0.0f);
                if (inks) {
                    skies_cel_shade_model(0);
                }
                return skies_far_model_drawn();
            }
        }
        view_load_projection_lit_no_model();
        switch (draw_pass) {
        case 1:
            chunk_draw_layer = 0;
            chunk_cpu_walk_strips_lit_bank1(entries, chunk_lit_bank1_vertex_type, base);
            break;
        case 2:
            chunk_draw_layer = 1;
            chunk_cpu_walk_strips_lit_bank1(entries, chunk_lit_bank1_vertex_type, base);
            break;
        case 3:
            chunk_draw_layer = 2;
            chunk_cpu_walk_strips_lit_bank1(entries, chunk_lit_bank1_vertex_type, base);
            break;
        case 4:
            chunk_draw_layer = 3;
            chunk_cpu_walk_strips_lit_bank1(entries, chunk_lit_bank1_vertex_type, base);
            chunk_draw_layer = 4;
            chunk_cpu_walk_strips_lit_bank1(entries, chunk_lit_bank1_vertex_type, base);
            break;
        case 5:
            chunk_draw_layer = 3;
            chunk_cpu_walk_strips_lit_bank1(entries, chunk_lit_bank1_vertex_type, base);
            break;
        case 6:
            chunk_draw_layer = 4;
            chunk_cpu_walk_strips_lit_bank1(entries, chunk_lit_bank1_vertex_type, base);
            break;
        }
        if (weather) {
            skies_real_clouds_sky_model(0, 0, 0.0f);
        }
        if (inks) {
            skies_cel_shade_model(0);
        }
    }
    return skies_far_model_drawn();
}

/* --- 0x80287610: walk a lit model's strip chunks (first bank) --- */

/* Declared without a prototype: retail passes kind/mode unnarrowed, so this unit did not see the u8 definition. */

void chunk_cpu_walk_strips_lit_bank1(s16 *stream, u32 kind, void *context)
{
    u8 selector;
    u16 length;
    s16 value;
    s32 flag;
    s32 update;
    s32 alternate;
    s32 code;
    s32 attr;
    s16 bits;
    u8 op;
    s32 extra;
    s16 count;
    s32 word;
    u32 first;
    u32 second;
    u32 third;

    selector = kind;
    first = cpu_lit_bank1_first_color;
    second = cpu_lit_bank1_second_color;
    third = cpu_lit_bank1_third_color;
    while ((word = *stream++) != 0xFF) {
        op = word & 0xFF;
        code = op;
        if ((s32)op < 8) {
            switch ((s16)code) {
            case 1:
                ((void (*)(void))material_apply_blend_chunk)(); /* retail passes nothing here; the callee takes a value */
                break;
            case 4:
                define_chunk_strips[(s16)((word >> 8) & 0xFF)] = stream;
                open_define_chunks++;
                return;
            case 5:
                chunk_cpu_walk_strips_lit_bank1(define_chunk_strips[(s16)((word >> 8) & 0xFF)], kind, context);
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
            material_apply_material_chunk(word, stream, &first, &third, &second);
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
            bits = (bits >> 8) & 0x2A;
            attr = bits;
            strip_environment_mapped = attr & 0x20;
            alternate = attr & 2;
            /* Vertex-format update mode selected on the ignore-specular bit. Both arms
               choose mode 1 in this walker (the specular choice is made per strip below);
               retail keeps the test as the record-form `rlwinm. r23, r4, 0, 30, 30` at
               0x80287610+0x17C whose cr0 result no branch consumes, and materialises the
               shared constant once (`li r3, 1` +0x168, `mr r24, r3` +0x188). */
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
            switch ((s16)code) {
            case 0x41:
            case 0x42:
                fn_8024DA9C(0, 1, 4, 0x3C, 0, 0x7D);
                fn_8024DD6C(1);
                switch (selector) {
                case 0x29:
                    material_set_lit_channels(&light_bank1, code, kind, update);
                    if (alternate) tev_setup_textured_doubled(flag);
                    else tev_setup_lit_textured_five_stage(flag);
                    chunk_gpu_load_material_bank1(extra | 2, 0, &third, 0, &first);
                    strips_direct_normal_stream_uv_24((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        chunk_gpu_load_material_bank1(extra | 2, 0, &third, 0, &first);
                        material_set_lit_channels(&light_bank1, code, 0x29, update);
                        material_bind_default_texture();
                        tev_setup_dual_sample_lit_textured(flag, 0);
                        strips_direct_normal_stream_uv_colour_28((f32)(s16)code, stream, context, value, 1);
                    } else {
                        material_set_lit_channels(&light_bank1, code, kind, update);
                        if (alternate) tev_setup_textured_doubled(flag);
                        else tev_setup_lit_textured_five_stage(flag);
                        chunk_gpu_load_material_bank1(extra | 4, 0, &third, 0, 0);
                        strips_direct_normal_counted_uv_colour_28((f32)(s16)code, stream, context, value, 1);
                    }
                    break;
                }
                break;
            case 0x40:
                switch (selector) {
                case 0x29:
                    fn_8024DD6C(0);
                    material_set_lit_channels(&light_bank1, code, kind, update);
                    tev_setup_untextured_doubled(flag);
                    chunk_gpu_load_material_bank1(extra | 1, 0, &third, 0, &first);
                    strips_direct_normal_24(stream, context, value, 1);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        chunk_gpu_load_material_bank1(extra | 2, 0, &third, 0, &first);
                        material_set_lit_channels(&light_bank1, code, 0x29, update);
                        material_bind_default_texture();
                        tev_setup_dual_sample_lit(flag);
                        strips_direct_normal_packed_uv_28(stream, context, value, 1);
                    } else {
                        fn_8024DD6C(0);
                        material_set_lit_channels(&light_bank1, code, kind, update);
                        tev_setup_untextured_doubled(flag);
                        chunk_gpu_load_material_bank1(extra | 4, 0, &third, 0, &first);
                        strips_direct_normal_colour_28(stream, context, value, 1);
                    }
                    break;
                }
                break;
            }
            stream += length - 1;
        }
    }
}

/* --- 0x80287B38: draw a tree of an effect or event scene --- */

void chunk_cpu_draw_tree_effect(NjObject* object_tree) {
    u32 flags;

    if (motion_tree_scan_enabled != 0 && !(object_tree->flags & 0x10000)) {
        chunk_scan_note_tree_features(object_tree);
    }

    flags = object_tree->flags;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                goto chunk_gpu_draw_model_simple_light2_call;
            default:
                goto done;
            }
chunk_gpu_draw_model_simple_light2_call:
            chunk_cpu_walk_tree_without_motion(object_tree, chunk_gpu_draw_model_simple_light2);
            goto done;
        } else {
            chunk_cpu_walk_tree_without_motion(object_tree, chunk_gpu_draw_model_simple_light2);
            goto done;
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            goto chunk_cpu_draw_model_effect_call;
        default:
            goto done;
        }
chunk_cpu_draw_model_effect_call:
        chunk_cpu_walk_tree_without_motion(object_tree, chunk_cpu_draw_model_effect);
        goto done;
    } else {
        chunk_cpu_walk_tree_without_motion(object_tree, chunk_cpu_draw_model_effect);
    }
done:
    return;
}

/* --- 0x80287C14: draw one chunk model of an effect or event scene --- */

/*
 * Override for src/matching/fn_80287C14.c (draw one Ninja chunk model through the CPU
 * vertex transform): the model (NJS_CNK_MODEL, model file data) keeps its retail
 * layout, so its vertex and polygon list words at +0x0 and +0x4 hold guest addresses
 * (guest.h; the model relocation model_chunk_apply_pof0 stores them so) and are read through
 * HOST(). Retail falls through without a return value on the normal path, which
 * chunk_cpu_walk_tree_without_motion reads only for objects with flag 0x100; the host returns 0 there
 * (draw the children).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * When flag 0x100 of chunk_draw_flags is set and the model's radius exceeds the
 * threshold, a failed visibility test (cull_test_bounding_sphere) returns -1. Otherwise the vertex
 * list is transformed into the render buffer transformed_vertices (chunk_cpu_transform_vertices_effect, whose result
 * is the vertex kind transformed_vertex_kind), and the polygon list is drawn (chunk_cpu_walk_strips_effect) for
 * the current pass draw_pass with layer selector chunk_draw_layer 0..4 (pass 4 draws
 * layers 3 and 4).
 *
 * The boot intro's logo models are drawn from the lists skies_intro_logo_model gives
 * instead (src/features/logo/intro_logo.cpp, docs/title-logo.md), and skies_intro_logo_drawn
 * restores the scene state those draws change once the model is drawn; every other
 * model is drawn as retail draws it.
 *
 * Game: draws one chunk model of an effect or event scene (the boot intro's flying logo
 *   letters, their light trails and the banner are such models).
 * In: the model's state (its vertex list and polygon list words); the draw pass
 *   draw_pass and layer selector chunk_draw_layer; the effect base transformed_vertices.
 * Out: -1 when culling is on and cull_test_bounding_sphere culls the model, else 0.
 * Side effects: loads the model's vertices (transformed_vertex_kind keeps their kind) and draws its
 *   polygon list. In the layered passes a model with none of the pass's strips is neither
 *   transformed nor walked (skies_part_idle, skies_strips_draw in chunk_scan.c).
 * Confirmed: boot intro captures before and after the Eternal logo cards (2026-11-14,
 *   docs/title-logo.md); the replay suite for the layered-pass skips (2026-12-17, docs/perf.md).
 */

s32 chunk_cpu_draw_model_effect(NjChunkModel* state)
{
    void* entries;
    void* base;
    void* stream;

    if ((chunk_draw_flags & 0x100) && (state->radius > 0.0f)) {
        if (skies_model_unseen(state) != 0) {
            if (skies_scene_parts != 0) {
                skies_scene_part_unseen(); /* skies: it keeps its number in the item (--fps) */
            }
            return -1;
        }
    }

    if (skies_scene_parts != 0) {
        skies_scene_part(state); /* skies: which of the item's draws are this model's (--fps) */
    }

    base = transformed_vertices;
    stream = HOST(state->vlist);
    entries = HOST(state->plist);
    /* skies: the boot intro's logo models draw the Eternal logo's cards instead
     * (src/features/logo/intro_logo.cpp). */
    skies_intro_logo_model(state, &stream, &entries);
    if (skies_rocks_on != 0) {
        skies_rock_model(state, &stream, &entries, &base); /* skies: a rock field's stones (--rocks) */
    }
    if (PART_IDLE((const s16 *)entries)) {
        skies_intro_logo_drawn();
        return skies_far_model_drawn();
    }
    if (stream != 0) {
        transformed_vertex_kind = chunk_cpu_transform_vertices_effect(stream, base);
    }

    if (entries != 0 && LAYERED_PASS_DRAWS(entries) && !LIGHT_BEAM(state)) {
        int inks = skies_cel_shade_outlines();
        int weather = skies_weather_here();

        if (skies_real_clouds_enabled()) {
            skies_real_clouds_before(state->radius); /* skies: a light against the sky (--real-clouds) */
            skies_real_clouds_list_model(state->radius); /* skies: what the clouds wait for */
        }
        if (weather) {
            /* skies: the opening's painted clouds, which a storm covers (--weather) */
            skies_real_clouds_sky_model(1, state->center, state->radius);
            if (skies_real_clouds_hides(draw_pass >= 3)) {
                skies_real_clouds_sky_model(0, 0, 0.0f);
                skies_intro_logo_drawn();
                return skies_far_model_drawn();
            }
        }
        if (inks) {
            skies_cel_shade_battle_model(state); /* skies: a battle's sky gets no outline (--cel-shade) */
        }
        view_load_projection_lit_no_model();
        switch (draw_pass) {
        case 1:
            chunk_draw_layer = 0;
            chunk_cpu_walk_strips_effect(entries, transformed_vertex_kind, base);
            break;
        case 2:
            chunk_draw_layer = 1;
            chunk_cpu_walk_strips_effect(entries, transformed_vertex_kind, base);
            break;
        case 3:
            chunk_draw_layer = 2;
            chunk_cpu_walk_strips_effect(entries, transformed_vertex_kind, base);
            break;
        case 4:
            chunk_draw_layer = 3;
            chunk_cpu_walk_strips_effect(entries, transformed_vertex_kind, base);
            chunk_draw_layer = 4;
            chunk_cpu_walk_strips_effect(entries, transformed_vertex_kind, base);
            break;
        case 5:
            chunk_draw_layer = 3;
            chunk_cpu_walk_strips_effect(entries, transformed_vertex_kind, base);
            break;
        case 6:
            chunk_draw_layer = 4;
            chunk_cpu_walk_strips_effect(entries, transformed_vertex_kind, base);
            break;
        }
        if (weather) {
            skies_real_clouds_sky_model(0, 0, 0.0f);
        }
        if (inks) {
            skies_cel_shade_battle_model(0);
        }
    }
    skies_intro_logo_drawn();
    return skies_far_model_drawn();
}

/* --- 0x80287D98: run a model's vertex chunks through the CPU transform (effect drawer) --- */

/* Runs one vertex-transform command list into the vertex buffer at base and
   returns the mode of the last command. An empty list (terminator first)
   returns result unset (recovered retail behaviour). */
u32 chunk_cpu_transform_vertices_effect(u32 *cursor, void *base)
{
    u8 *vertices = base;
    u32 words;
    u32 command;
    u32 arg;
    u32 result;
    u32 count;
    u32 index;

    while (((command = *cursor) & 0xFF) != 0xFF) {
        words = command >> 16;
        arg = cursor[1];
        count = arg >> 16;
        index = arg & 0xFFFF;
        result = command & 0x7FFF;
        cursor += 2;
        simple_light2_drawer.count = count;
        simple_light2_drawer.source = (const f32 *)cursor;
        frame_loaded_vertex_count += count;
        frame_cpu_vertex_count += count;
        switch (command & 0xFF) {
        case 0x29:
            simple_light2_drawer.destination = (f32 *)(vertices + index * 24);
            vertex_transform_position_normal_pairs(count, simple_light2_drawer.destination, (const f32 *)cursor);
            break;
        case 0x2A:
            simple_light2_drawer.destination = (f32 *)(vertices + index * 28);
            vertex_transform_position_normal_records_copy(count, simple_light2_drawer.destination, (const f32 *)cursor);
            break;
        case 0x2C:
            simple_light2_drawer.destination = (f32 *)(vertices + index * 24);
            vertex_transform_weighted(count, simple_light2_drawer.destination, (const f32 *)cursor, result);
            result = 0x29;
            break;
        case 0x2B:
            simple_light2_drawer.destination = (f32 *)(vertices + index * 28);
            vertex_transform_position_normal_records(count, simple_light2_drawer.destination, (const f32 *)cursor);
            break;
        case 0x22:
            simple_light2_drawer.destination = (f32 *)(vertices + index * 12);
            vertex_transform_packed_points(count, simple_light2_drawer.destination, cursor);
            break;
        case 0x24:
            simple_light2_drawer.destination = (f32 *)(vertices + index * 16);
            vertex_transform_points_copy(count, simple_light2_drawer.destination, (const f32 *)cursor);
            break;
        case 0x23:
            simple_light2_drawer.destination = (f32 *)(vertices + index * 16);
            vertex_transform_points(count, simple_light2_drawer.destination, (const f32 *)cursor);
            break;
        }
        cursor += words - 1;
    }
    return result;
}

/* --- 0x80287F00: walk an effect model's strip chunks --- */

/* Walks a 0xFF-terminated effect display-command stream: state commands, registered sub-streams, colour
 * updates and draw commands dispatched by opcode layer, attribute bits and the kind byte. */
void chunk_cpu_walk_strips_effect(s16 *stream, u32 kind, void *context)
{
    u8 selector;
    u16 length;
    s16 value;
    s32 code;
    s32 flag;
    s32 mode;
    s32 attr;
    s32 plain;
    s32 extra;
    s16 count;
    s32 word;
    u8 op;
    EffectColor first;
    EffectColor second;

    selector = kind;
    first.rgba = cpu_effect_first_color;
    second.rgba = cpu_effect_second_color;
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
                chunk_cpu_walk_strips_effect(define_chunk_strips[(s16)((word >> 8) & 0xFF)], kind, context);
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
            material_apply_material_chunk(word, stream, &first.rgba, 0, &second.rgba);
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
                plain = 0;
            } else if (attr & 2) {
                mode = 2;
                plain = 0;
            } else {
                mode = 1;
                plain = 1;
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
                first.channel[0] = 0xFF;
                first.channel[1] = 0xFF;
                first.channel[2] = 0xFF;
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
                        material_set_unlit_channels(code, kind, mode);
                        if (plain) {
                            tev_setup_textured_plus_second_colour(flag);
                        } else {
                            tev_setup_textured(flag);
                        }
                        chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, &second.rgba, &first.rgba);
                        strips_direct_normal_24_skipping(stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            material_set_unlit_channels(code, 0x29, 0);
                            material_bind_default_texture();
                            tev_setup_dual_sample_textured(flag, 1);
                            strips_direct_normal_packed_uv_28_skipping(stream, context, value, 0);
                        } else {
                            material_set_unlit_channels(code, kind, mode);
                            tev_setup_textured(flag);
                            strips_direct_normal_colour_28_skipping(stream, context, value, 0);
                        }
                        break;
                    case 0x2B:
                        material_set_unlit_channels(code, kind, mode);
                        if (plain) {
                            tev_setup_textured_plus_second_colour(flag);
                        } else {
                            tev_setup_textured(flag);
                        }
                        chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, &second.rgba, &first.rgba);
                        strips_direct_normal_28_skipping(stream, context, value, 0);
                        break;
                    case 0x22:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, &first.rgba);
                        strips_direct_12_byte_skipping(stream, context, value, 0);
                        break;
                    case 0x24:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, &first.rgba);
                        strips_direct_16_byte_skipping(stream, context, value, 0);
                        break;
                    case 0x23:
                        if (material_uses_default_texture() != 0) {
                            material_set_unlit_channels(code, 0x29, 0);
                            material_bind_default_texture();
                            tev_setup_dual_sample_textured(flag, 1);
                            strips_direct_selfnormal_packed_uv_16_skipping(stream, context, value, 0);
                        } else {
                            material_set_unlit_channels(code, kind, mode);
                            tev_setup_textured(flag);
                            strips_direct_selfnormal_colour_16_skipping(stream, context, value, 0);
                        }
                        break;
                    }
                } else {
                    fn_8024DA9C(0, 1, 4, 0x3C, 0, 0x7D);
                    fn_8024DD6C(1);
                    switch (selector) {
                    case 0x29:
                        material_set_unlit_channels(code, kind, mode);
                        if (plain) {
                            tev_setup_textured_plus_second_colour(flag);
                        } else {
                            tev_setup_textured(flag);
                        }
                        chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, &second.rgba, &first.rgba);
                        strips_direct_normal_stream_uv_24((f32)(s16)code, stream, context, value, 0);
                        break;
                    case 0x2B:
                        material_set_unlit_channels(code, kind, mode);
                        if (plain) {
                            tev_setup_textured_plus_second_colour(flag);
                        } else {
                            tev_setup_textured(flag);
                        }
                        chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, &second.rgba, &first.rgba);
                        strips_direct_normal_stream_uv_28((f32)(s16)code, stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            material_set_unlit_channels(code, 0x29, 0);
                            material_bind_default_texture();
                            tev_setup_dual_sample_textured(flag, 0);
                            strips_direct_normal_stream_uv_colour_28((f32)(s16)code, stream, context, value, 0);
                        } else {
                            material_set_unlit_channels(code, kind, mode);
                            tev_setup_textured(flag);
                            strips_direct_normal_counted_uv_colour_28((f32)(s16)code, stream, context, value, 0);
                        }
                        break;
                    case 0x22:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, &first.rgba);
                        strips_direct_stream_uv_12((f32)(s16)code, stream, context, value, 0);
                        break;
                    case 0x24:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, &first.rgba);
                        strips_direct_stream_uv_16((f32)(s16)code, stream, context, value, 0);
                        break;
                    case 0x23:
                        if (material_uses_default_texture() != 0) {
                            material_set_unlit_channels(code, 0x29, 0);
                            material_bind_default_texture();
                            tev_setup_dual_sample_textured(flag, 0);
                            strips_direct_stream_uv_colour_16((f32)(s16)code, stream, context, value, 0);
                        } else {
                            material_set_unlit_channels(code, kind, mode);
                            tev_setup_textured(flag);
                            strips_direct_counted_uv_colour_16((f32)(s16)code, stream, context, value, 0);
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
                        material_set_unlit_channels(code, kind, mode);
                        if (plain) {
                            tev_setup_textured_plus_second_colour(flag);
                        } else {
                            tev_setup_textured(flag);
                        }
                        chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, &second.rgba, &first.rgba);
                        strips_direct_normal_24(stream, context, value, 0);
                        break;
                    case 0x2B:
                        material_set_unlit_channels(code, kind, mode);
                        if (plain) {
                            tev_setup_textured_plus_second_colour(flag);
                        } else {
                            tev_setup_textured(flag);
                        }
                        chunk_gpu_load_material_simple_light2(extra | 0x1001, 0, 0, &second.rgba, &first.rgba);
                        strips_direct_normal_28_second(stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            material_set_unlit_channels(code, 0x29, 0);
                            material_bind_default_texture();
                            tev_setup_dual_sample_textured(flag, 1);
                            strips_direct_normal_packed_uv_28_second(stream, context, value, 0);
                        } else {
                            material_set_unlit_channels(code, kind, mode);
                            tev_setup_textured(flag);
                            strips_direct_normal_colour_28_second(stream, context, value, 0);
                        }
                        break;
                    case 0x22:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, &first.rgba);
                        strips_direct_selfnormal_12(stream, context, value, 0);
                        break;
                    case 0x24:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, &first.rgba);
                        strips_direct_selfnormal_16(stream, context, value, 0);
                        break;
                    case 0x23:
                        if (material_uses_default_texture() != 0) {
                            material_set_unlit_channels(code, 0x29, 0);
                            material_bind_default_texture();
                            tev_setup_dual_sample_textured(flag, 1);
                            strips_direct_selfnormal_packed_uv_16(stream, context, value, 0);
                        } else {
                            material_set_unlit_channels(code, kind, mode);
                            tev_setup_textured(flag);
                            strips_direct_selfnormal_colour_16(stream, context, value, 0);
                        }
                        break;
                    }
                } else {
                    fn_8024DD6C(0);
                    switch (selector) {
                    case 0x29:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_untextured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3001, 0, 0, 0, &first.rgba);
                        strips_direct_normal_24(stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            material_set_unlit_channels(code, 0x29, 0);
                            material_bind_default_texture();
                            tev_setup_dual_sample(flag);
                            strips_direct_normal_packed_uv_28(stream, context, value, 0);
                        } else {
                            material_set_unlit_channels(code, kind, mode);
                            tev_setup_untextured(flag);
                            material_set_unlit_channels(code, kind, 0);
                            strips_direct_normal_colour_28(stream, context, value, 0);
                        }
                        break;
                    case 0x2B:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_untextured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3001, 0, 0, 0, &first.rgba);
                        strips_direct_normal_28(stream, context, value, 0);
                        break;
                    case 0x22:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_untextured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, &first.rgba);
                        strips_direct_vec3(stream, context, value, 0);
                        break;
                    case 0x24:
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_untextured(flag);
                        chunk_gpu_load_material_simple_light2(extra | 0x3003, 0, 0, 0, &first.rgba);
                        strips_direct_16_byte_positions(stream, context, value, 0);
                        break;
                    case 0x23:
                        if (material_uses_default_texture() != 0) {
                            material_set_unlit_channels(code, 0x29, 0);
                            material_bind_default_texture();
                            tev_setup_dual_sample(flag);
                            strips_direct_packed_uv_16(stream, context, value, 0);
                        } else {
                            material_set_unlit_channels(code, kind, mode);
                            tev_setup_untextured(flag);
                            strips_direct_colour_16(stream, context, value, 0);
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

/* --- 0x80288C28: set the cull test's own near and far distances --- */

void cull_set_near_far(u32 value, f32 x, f32 y) {
    cull_sphere_own_range = value;
    if (x > -1.0f) {
        x = -1.0f;
    }
    if (y > -1.0f) {
        y = -1.0f;
    }
    cull_sphere_own_distances[1] = -x;
    cull_sphere_own_distances[0] = -y;
}

/*
 * skies_cull_test_view_sphere (port; the body of cull_test_bounding_sphere below, for a ball
 * already in the view's space).
 * Game: the game culls one model at a time by it; the scene path also asks it whether a whole
 *   item was out of sight (out_of_sight, src/features/graphics/scene.c).
 * In: the ball's centre in the view, its radius.
 * Out: 1 when the ball is wholly outside one side of the view, 0 otherwise.
 * Side effects: none.
 * Confirmed: the random stream and the command stream are the same with the split as before it
 *   (shop, ja-battle, s35-sail, 2026-12-24).
 */
s32 skies_cull_test_view_sphere(const Vec3f *center, f32 radius) {
    Vec3f transformed = *center;
    f32 depth;
    f32 x;
    f32 scale;
    f32 left = view_frustum.left;
    f32 right = view_frustum.right;
    f32 top = view_frustum.top;
    f32 bottom = view_frustum.bottom;

    /* Port: photo mode's tick (src/features/photo/photo_mode.cpp, docs/photo-mode.md) culls
     * nothing, so the scene is whole when its camera turns. Set for that one tick only. */
    if (skies_photo_show_everything) {
        return 0;
    }

    /* Port: the scene path with pictures between ticks keeps what is just out of sight, so a
     * model that comes into view has a tick before to move from. */
    if (skies_scene_cull_margin > 0.0f) {
        f32 across = (right - left) * skies_scene_cull_margin;
        f32 down = (bottom - top) * skies_scene_cull_margin;

        left -= across;
        right += across;
        top -= down;
        bottom += down;
    }

    transformed.z = -transformed.z;

    if (cull_sphere_own_range != 0) {
        if ((transformed.z + radius) <= cull_sphere_own_distances[1]) {
            return 1;
        }
        if ((transformed.z - radius) > cull_sphere_own_distances[0]) {
            return 1;
        }
    } else {
        if ((transformed.z + radius) <= view_frustum.near_distance) {
            return 1;
        }
        if ((transformed.z - radius) > view_frustum.far_distance) {
            return 1;
        }
    }

    depth = transformed.z + radius;
    x = transformed.x;
    scale = projection_state.scale_x;

    if ((scale * (x - radius)) > (right * depth)) {
        return 1;
    }
    if ((scale * (x + radius)) < (left * depth)) {
        return 1;
    }

    scale = -projection_state.scale_y;

    if ((scale * (-transformed.y - radius)) > (bottom * depth)) {
        return 1;
    }

    if ((scale * (-transformed.y + radius)) < (top * depth)) {
        return 1;
    }

    /* Port: of what the margin keeps, on the world map only what can come into view. */
    return skies_scene_cull_margin > 0.0f && skies_scene_never_seen(&center->x, radius);
}

/* --- 0x80288C68: view-frustum cull test for a bounding sphere --- */

s32 cull_test_bounding_sphere(NjChunkModel* stream) {
    Vec3f center;

    render_matrix_transform_point(0, stream->center, &center);
    return skies_cull_test_view_sphere(&center, stream->radius);
}

/* What a model leaves for the next one that does not set its own: the chunk drawers keep a material's colours,
 * and the renderer its blend and its picture. */
extern u32 cpu_effect_first_color, cpu_effect_second_color;
extern u32 cpu_lit_bank1_first_color, cpu_lit_bank1_second_color, cpu_lit_bank1_third_color;
extern u32 cpu_lit_bank2_first_color, cpu_lit_bank2_second_color;
extern u32 cpu_plain_first_color, cpu_plain_second_color;
extern u32 gpu_bank1_first_color, gpu_bank1_second_color, gpu_bank1_third_color;
extern u32 gpu_bank2_first_color, gpu_bank2_second_color;
extern u32 gpu_simple_light1_first_color, gpu_simple_light1_second_color;
extern u32 gpu_simple_light2_first_color, gpu_simple_light2_second_color;
extern void fn_80251A58(int blend_type, int source, int destination, int logic_op); /* GXSetBlendMode */

static u32 *const kept_colours[] = {
    &cpu_effect_first_color, &cpu_effect_second_color, &cpu_lit_bank1_first_color, &cpu_lit_bank1_second_color,
    &cpu_lit_bank1_third_color, &cpu_lit_bank2_first_color, &cpu_lit_bank2_second_color, &cpu_plain_first_color,
    &cpu_plain_second_color, &gpu_bank1_first_color, &gpu_bank1_second_color, &gpu_bank1_third_color,
    &gpu_bank2_first_color, &gpu_bank2_second_color, &gpu_simple_light1_first_color, &gpu_simple_light1_second_color,
    &gpu_simple_light2_first_color, &gpu_simple_light2_second_color,
};
enum { KEPT_COLOURS = sizeof(kept_colours) / sizeof(kept_colours[0]) };
typedef struct LeftBehind {
    u32 colours[KEPT_COLOURS];
    RenderState state;
    u8 texture[SKIES_GX_BOUND_TEXTURE_BYTES];
} LeftBehind;
static LeftBehind left_by_game; /* by the last model the game itself draws */
static LeftBehind left_by_far;  /* by the last model only the longer sight draws */
static int far_model_drawing;   /* such a model is being drawn */
static int far_model_last;      /* ... or was the last one drawn: the next part of it goes on from left_by_far */

static void note_left_behind(LeftBehind *left) {
    s32 i;

    for (i = 0; i < KEPT_COLOURS; i++) {
        left->colours[i] = *kept_colours[i];
    }
    left->state = render_state_current;
    memcpy(left->texture, skies_gx_bound_texture(), sizeof(left->texture));
}

static void put_left_behind(const LeftBehind *left) {
    s32 i;

    for (i = 0; i < KEPT_COLOURS; i++) {
        *kept_colours[i] = left->colours[i];
    }
    render_state_current = left->state;
    fn_80251A58(left->state.blend_type, left->state.source_factor, left->state.destination_factor,
                left->state.logic_op);
    skies_gx_bind_texture(left->texture);
}

/*
 * skies_model_unseen (port; the chunk drawers' cull test).
 * Game: none; the game's test, which culls the world map's land beyond 1,200 units.
 * In: the model.
 * Out: as cull_test_bounding_sphere.
 * Side effects: for a model drawn only because --weather sees farther, keeps what the renderer holds of the
 *   model before it, which skies_far_model_drawn puts back. A model without a material or blend of its own
 *   takes the last one's, so a farther model drawn between two of the game's changed the second: the small
 *   rocks near Crescent Isle glowed pale yellow (Mac, 2026-12-26, 66123dc3). Such far models take each
 *   other's in turn, as the parts of one tree must.
 * Confirmed: not yet run in the game.
 */
s32 skies_model_unseen(NjChunkModel *stream) {
    Vec3f center;

    render_matrix_transform_point(0, stream->center, &center);
    if (skies_cull_test_view_sphere(&center, stream->radius) != 0) {
        return 1;
    }
    far_model_drawing = skies_weather_only_ours(-center.z - stream->radius, view_frustum.far_distance);
    if (far_model_drawing) {
        note_left_behind(&left_by_game);
        if (far_model_last) {
            put_left_behind(&left_by_far);
        }
    }
    far_model_last = far_model_drawing;
    return 0;
}

/* Puts back what skies_model_unseen kept, once its model is drawn. Returns 0, as the drawers do. */
s32 skies_far_model_drawn(void) {
    if (far_model_drawing) {
        far_model_drawing = 0;
        note_left_behind(&left_by_far);
        put_left_behind(&left_by_game);
    }
    return 0;
}

/* --- 0x80288DE4: walk an object tree without a motion, drawing each model --- */

void chunk_cpu_walk_tree_without_motion(NjObject *object_tree, ModelDrawer drawer) {
    u32 flags;
    int callback_result;

    do {
        flags = object_tree->flags;
        callback_result = 0;

        if (flags & 0x800) {
            render_matrix_copy_current_out(object_tree_saved_matrix);
        }

        if ((flags & 7) == 7) {
            if (!(flags & 8)) {
                callback_result = drawer(((void *)skies_host_address(object_tree->model)));
            }

            if (!(flags & 0x10)) {
                if (!(flags & 0x100) || callback_result == 0) {
                    chunk_cpu_walk_tree_without_motion(((NjObject *)skies_host_address(object_tree->child)), drawer);
                }
            }
        } else {
            render_matrix_push();

            if (!(flags & 1)) {
                render_matrix_current_translate(object_tree->pos);
            }

            if (!(flags & 2)) {
                if (flags & 0x1000) {
                    render_replace_current_matrix(object_tree_saved_matrix);
                } else if (flags & 0x400) {
                    render_matrix_current_rotate_axis_angle(object_tree->rot.quat, object_tree->quat_w);
                } else {
                    render_matrix_current_rotate_euler(object_tree->rot.angles, flags & 0x20);
                }
            }

            if (!(flags & 4)) {
                render_matrix_current_scale(object_tree->scale);
            }

            if (!(flags & 8)) {
                callback_result = drawer(((void *)skies_host_address(object_tree->model)));
            }

            if (!(flags & 0x10)) {
                if (!(flags & 0x100) || callback_result == 0) {
                    chunk_cpu_walk_tree_without_motion(((NjObject *)skies_host_address(object_tree->child)), drawer);
                }
            }

            render_matrix_pop();
        }

        object_tree = ((NjObject *)skies_host_address(object_tree->next));
    } while (object_tree != 0);
}

/* --- 0x80288F4C: set vertex_weight_scale --- */

void chunk_cpu_set_word_7ed8(float value) {
    vertex_weight_scale = value;
}

/* --- 0x80288F54: set the four values of scene_diffuse_offset --- */

void chunk_cpu_set_four_values(Float4* value) {
    scene_diffuse_offset.x = value->x;
    scene_diffuse_offset.y = value->y;
    scene_diffuse_offset.z = value->z;
    scene_diffuse_offset.w = value->w;
}

/* --- 0x80288F7C: set the strip flags to force --- */

void chunk_cpu_set_forced_strip_flags(s32 identifier, s32 set_mask) {
    forced_strip_keep_mask = identifier;
    forced_strip_set_mask = set_mask;
}

/* --- 0x80288F88: set the drawers' control flags --- */

void chunk_cpu_set_control_flags(s32 draw_flags) {
    chunk_draw_flags = draw_flags;
}

/* --- 0x80288F90: effect system reset --- */

/*
 * Override for src/matching/fn_80288F90.c (effect system reset): the effect
 * buffer is a host pointer. Retail takes it as an s32 and stores it in
 * transformed_vertices, which every other unit reads as a pointer.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Records the buffer, clears the effect counters and resets the effect color
 * vector scene_diffuse_offset to (255, 0, 0, 0).
 */

void effect_system_reset(void *buffer)
{
    Float4 *vector = &scene_diffuse_offset;

    transformed_vertices = buffer;
    chunk_draw_flags = 0;
    forced_strip_keep_mask = -1;
    forced_strip_set_mask = 0;
    vector->x = 255.0f;
    vector->y = 0.0f;
    vector->z = 0.0f;
    vector->w = 0.0f;
}

/* --- 0x80288FC8: draw a tree with the plain drawer --- */

void chunk_cpu_draw_tree_plain(NjObject* object_tree) {
    u32 flags;

    if (motion_tree_scan_enabled != 0 && !(object_tree->flags & 0x10000)) {
        chunk_scan_note_tree_features(object_tree);
    }

    flags = object_tree->flags;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                goto chunk_gpu_draw_model_simple_light1_call;
            default:
                goto done;
            }
chunk_gpu_draw_model_simple_light1_call:
            chunk_cpu_walk_tree_without_motion(object_tree, chunk_gpu_draw_model_simple_light1);
            goto done;
        } else {
            chunk_cpu_walk_tree_without_motion(object_tree, chunk_gpu_draw_model_simple_light1);
            goto done;
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            goto chunk_cpu_draw_model_plain_call;
        default:
            goto done;
        }
chunk_cpu_draw_model_plain_call:
        chunk_cpu_walk_tree_without_motion(object_tree, chunk_cpu_draw_model_plain);
        goto done;
    } else {
        chunk_cpu_walk_tree_without_motion(object_tree, chunk_cpu_draw_model_plain);
    }
done:
    return;
}

/* --- 0x802890A4: draw a Ninja chunk model through the plain CPU vertex transform --- */

/*
 * Override for src/matching/fn_802890A4.c (draw a Ninja chunk model through the
 * plain CPU vertex transform): the model (NJS_CNK_MODEL, model file data) keeps its
 * retail 0x18-byte layout, so its vertex and polygon list words at +0x0 and +0x4 hold
 * guest addresses (the POF0 relocation model_chunk_apply_pof0 stores them so), read through
 * HOST(); the decomp's pointers moved the radius the visibility test reads.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * With clipping on (chunk_draw_flags 0x100) and a radius above lbl_8034CF3C, returns -1
 * when cull_test_bounding_sphere culls the model. Otherwise transforms the vertex list into the
 * render buffer transformed_vertices (chunk_cpu_transform_vertices_plain) and draws the polygon list (chunk_cpu_walk_strips_plain)
 * with the layer selector of the current pass draw_pass.
 *
 * Among these models are the scene's backdrops: the world map's sky dome and sea of
 * cloud, the fields' stacked sky and cloud layers (docs/real-clouds.md). Port: a model
 * whose bounding sphere holds the camera is a backdrop (skies_real_clouds_sky_model,
 * src/features/graphics/real_clouds.cpp): with --real-clouds it goes to the far plane,
 * and with --cel-shade's outlines it is marked so the ink leaves it alone; nothing the
 * game does changes.
 */

s32 chunk_cpu_draw_model_plain(NjChunkModel* chunk_model) {
    void* entries;
    void* base;

    if ((chunk_draw_flags & 0x100) && (chunk_model->radius > 0.0f)) {
        if (skies_model_unseen(chunk_model) != 0) {
            if (skies_scene_parts != 0) {
                skies_scene_part_unseen(); /* skies: it keeps its number in the item (--fps) */
            }
            return -1;
        }
    }

    if (skies_scene_parts != 0) {
        skies_scene_part(chunk_model); /* skies: which of the item's draws are this model's (--fps) */
    }

    if (PART_IDLE((const s16 *)HOST(chunk_model->plist))) {
        return skies_far_model_drawn();
    }
    base = transformed_vertices;
    if (chunk_model->vlist != 0) {
        chunk_plain_vertex_type = chunk_cpu_transform_vertices_plain(HOST(chunk_model->vlist), base);
        skies_real_clouds_fade_foot(chunk_model->radius, HOST(chunk_model->vlist), base); /* skies: land over our clouds (--real-clouds) */
    }

    entries = HOST(chunk_model->plist);
    if (entries != 0 && LAYERED_PASS_DRAWS(entries) && !LIGHT_BEAM(chunk_model)) {
        if (skies_real_clouds_enabled() || skies_cel_shade_outlines()) {
            skies_real_clouds_sky_model(1, chunk_model->center, chunk_model->radius); /* skies: backdrops (--real-clouds, --cel-shade) */
            if (skies_real_clouds_hides(draw_pass >= 3)) { /* skies: painted cloud over a storm (--weather) */
                skies_real_clouds_sky_model(0, 0, 0.0f);
                return skies_far_model_drawn();
            }
        }
        view_load_projection_lit_no_model();
        switch (draw_pass) {
        case 1:
            chunk_draw_layer = 0;
            chunk_cpu_walk_strips_plain(entries, chunk_plain_vertex_type, base);
            break;
        case 2:
            chunk_draw_layer = 1;
            chunk_cpu_walk_strips_plain(entries, chunk_plain_vertex_type, base);
            break;
        case 3:
            chunk_draw_layer = 2;
            chunk_cpu_walk_strips_plain(entries, chunk_plain_vertex_type, base);
            break;
        case 4:
            chunk_draw_layer = 3;
            chunk_cpu_walk_strips_plain(entries, chunk_plain_vertex_type, base);
            chunk_draw_layer = 4;
            chunk_cpu_walk_strips_plain(entries, chunk_plain_vertex_type, base);
            break;
        case 5:
            chunk_draw_layer = 3;
            chunk_cpu_walk_strips_plain(entries, chunk_plain_vertex_type, base);
            break;
        case 6:
            chunk_draw_layer = 4;
            chunk_cpu_walk_strips_plain(entries, chunk_plain_vertex_type, base);
            break;
        }
        if (skies_real_clouds_enabled() || skies_cel_shade_outlines()) {
            skies_real_clouds_sky_model(0, 0, 0.0f);
        }
    }

    return skies_far_model_drawn();
}

/* --- 0x80289228: run a model's vertex chunks through the CPU transform (plain drawer) --- */

/* Runs one vertex-transform command list into the vertex buffer at base and
   returns the mode of the last command. An empty list (terminator first)
   returns result unset (recovered retail behaviour). */
u32 chunk_cpu_transform_vertices_plain(u32 *cursor, void *base)
{
    u8 *vertices = base;
    u32 words;
    u32 command;
    u32 arg;
    u32 result;
    u32 count;
    u32 index;

    while (((command = *cursor) & 0xFF) != 0xFF) {
        words = command >> 16;
        arg = cursor[1];
        count = arg >> 16;
        index = arg & 0xFFFF;
        result = command & 0x7FFF;
        cursor += 2;
        simple_light1_drawer.count = count;
        simple_light1_drawer.source = (const f32 *)cursor;
        frame_loaded_vertex_count += count;
        frame_cpu_vertex_count += count;
        switch (command & 0xFF) {
        case 0x29:
            simple_light1_drawer.destination = (f32 *)(vertices + index * 24);
            vertex_transform_position_normal_pairs(count, simple_light1_drawer.destination, (const f32 *)cursor);
            break;
        case 0x2A:
            simple_light1_drawer.destination = (f32 *)(vertices + index * 28);
            vertex_transform_position_normal_records_copy(count, simple_light1_drawer.destination, (const f32 *)cursor);
            break;
        case 0x2C:
            simple_light1_drawer.destination = (f32 *)(vertices + index * 24);
            vertex_transform_weighted(count, simple_light1_drawer.destination, (const f32 *)cursor, result);
            result = 0x29;
            break;
        case 0x2B:
            simple_light1_drawer.destination = (f32 *)(vertices + index * 28);
            vertex_transform_position_normal_records(count, simple_light1_drawer.destination, (const f32 *)cursor);
            break;
        case 0x22:
            simple_light1_drawer.destination = (f32 *)(vertices + index * 12);
            vertex_transform_packed_points(count, simple_light1_drawer.destination, cursor);
            break;
        case 0x24:
            simple_light1_drawer.destination = (f32 *)(vertices + index * 16);
            vertex_transform_points_copy(count, simple_light1_drawer.destination, (const f32 *)cursor);
            break;
        case 0x23:
            simple_light1_drawer.destination = (f32 *)(vertices + index * 16);
            vertex_transform_points(count, simple_light1_drawer.destination, (const f32 *)cursor);
            break;
        }
        cursor += words - 1;
    }
    return result;
}

/* --- 0x80289390: walk a plain model's strip chunks --- */

void chunk_cpu_walk_strips_plain(s16 *stream, u32 kind, void *context)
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
    first = cpu_plain_first_color;
    second = cpu_plain_second_color;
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
                chunk_cpu_walk_strips_plain(define_chunk_strips[(s16)((word >> 8) & 0xFF)], kind, context);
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
                    chunk_gpu_load_material_simple_light1(0x1002, 0, 0, &second, &first);
                    strips_direct_normal_stream_uv_24((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x2B:
                    material_set_unlit_channels(code, kind, mode);
                    if (single != 0) {
                        tev_setup_textured_plus_second_colour(flag);
                    } else {
                        tev_setup_textured(flag);
                    }
                    chunk_gpu_load_material_simple_light1(0x1002, 0, 0, &second, &first);
                    strips_direct_normal_stream_uv_28((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 0);
                        strips_direct_normal_stream_uv_colour_28((f32)(s16)code, stream, context, value, 1);
                    } else {
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        strips_direct_normal_counted_uv_colour_28((f32)(s16)code, stream, context, value, 1);
                    }
                    break;
                case 0x22:
                    material_set_unlit_channels(code, kind, 0);
                    tev_setup_textured(flag);
                    chunk_gpu_load_material_simple_light1(0x3412, 0, 0, &second, &first);
                    strips_direct_stream_uv_12((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x24:
                    material_set_unlit_channels(code, kind, mode);
                    tev_setup_textured(flag);
                    chunk_gpu_load_material_simple_light1(0x3412, 0, 0, &second, &first);
                    strips_direct_stream_uv_16((f32)(s16)code, stream, context, value, 1);
                    break;
                case 0x23:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample_textured(flag, 0);
                        strips_direct_stream_uv_colour_16((f32)(s16)code, stream, context, value, 1);
                    } else {
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_textured(flag);
                        strips_direct_counted_uv_colour_16((f32)(s16)code, stream, context, value, 1);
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
                    chunk_gpu_load_material_simple_light1(0x3001, 0, 0, 0, &first);
                    tev_setup_untextured(flag);
                    strips_direct_normal_24(stream, context, value, 1);
                    break;
                case 0x2A:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample(flag);
                        strips_direct_normal_packed_uv_28(stream, context, value, 1);
                    } else {
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_untextured(flag);
                        strips_direct_normal_colour_28(stream, context, value, 1);
                    }
                    break;
                case 0x2B:
                    material_set_unlit_channels(code, kind, mode);
                    chunk_gpu_load_material_simple_light1(0x3001, 0, 0, 0, &first);
                    tev_setup_untextured(flag);
                    strips_direct_normal_28(stream, context, value, 1);
                    break;
                case 0x22:
                    material_set_unlit_channels(code, kind, mode);
                    chunk_gpu_load_material_simple_light1(0x3413, 0, 0, 0, &first);
                    tev_setup_untextured(flag);
                    strips_direct_vec3(stream, context, value, 1);
                    break;
                case 0x24:
                    material_set_unlit_channels(code, kind, mode);
                    chunk_gpu_load_material_simple_light1(0x3413, 0, 0, 0, &first);
                    tev_setup_untextured(flag);
                    strips_direct_16_byte_positions(stream, context, value, 1);
                    break;
                case 0x23:
                    if (material_uses_default_texture() != 0) {
                        material_set_unlit_channels(code, 0x29, 0);
                        material_bind_default_texture();
                        tev_setup_dual_sample(flag);
                        strips_direct_packed_uv_16(stream, context, value, 1);
                    } else {
                        material_set_unlit_channels(code, kind, mode);
                        tev_setup_untextured(flag);
                        strips_direct_colour_16(stream, context, value, 1);
                    }
                    break;
                }
                break;
            }
            stream += length - 1;
        }
    }
}

/* --- 0x8028AA60: draw a tree lit by the second bank of lights --- */

void chunk_cpu_draw_tree_lit_bank2(NjObject* object_tree) {
    u32 flags;

    light_bank2.lit = 1;

    if (motion_tree_scan_enabled != 0 && !(object_tree->flags & 0x10000)) {
        chunk_scan_note_tree_features(object_tree);
    }

    flags = object_tree->flags;
    if (flags & 0x4000) {
        if (flags & 0x8000) {
            switch (draw_pass) {
            case 1:
            case 2:
                goto chunk_gpu_draw_model_bank2_call;
            default:
                goto done;
            }
chunk_gpu_draw_model_bank2_call:
            chunk_cpu_walk_tree_without_motion(object_tree, chunk_gpu_draw_model_bank2);
            goto done;
        } else {
            chunk_cpu_walk_tree_without_motion(object_tree, chunk_gpu_draw_model_bank2);
            goto done;
        }
    } else if (flags & 0x8000) {
        switch (draw_pass) {
        case 1:
        case 2:
            goto chunk_cpu_draw_model_lit_bank2_call;
        default:
            goto done;
        }
chunk_cpu_draw_model_lit_bank2_call:
        chunk_cpu_walk_tree_without_motion(object_tree, chunk_cpu_draw_model_lit_bank2);
        goto done;
    } else {
        chunk_cpu_walk_tree_without_motion(object_tree, chunk_cpu_draw_model_lit_bank2);
    }
done:
    return;
}

/* --- 0x8028AB48: draw a Ninja chunk model through one of the CPU vertex transforms --- */

/*
 * Override for src/matching/fn_8028AB48.c (draw a Ninja chunk model through one of the CPU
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
 *
 * Port: in the layered passes (draw_pass 3 to 6) the strip walk runs only when the pass draws
 * one of the model's strips (skies_strips_draw), and a part with none whose vertices no other
 * part uses is not transformed either (skies_part_idle; both in chunk_scan.c). What is drawn is
 * the same; a character with no see-through strips skips the work of a pass that records nothing.
 *
 * Game: draws one body part or prop of a character or scene model.
 * In: the model's vertex and polygon lists, draw_pass, chunk_draw_flags, the forced strip masks.
 * Out: -1 when culled, else 0.
 * Side effects: fills transformed_vertices and draws the strips the pass selects.
 * Confirmed: the replay suite against main (2026-12-17): RNG, captures and cards the same in all
 *   27 sessions; docs/perf.md, "The Vita branch's speed-ups on Android".
 */

s32 chunk_cpu_draw_model_lit_bank2(NjChunkModel *stream)
{
    u32 result;
    u32 words;
    u32 *cursor;
    u8 *base;
    u32 command;
    u32 count;
    u32 index;
    s16 *entries;
    void *vertices;
    void *strips;
    void *buffer;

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

    if (PART_IDLE((const s16 *)HOST(stream->plist))) {
        return skies_far_model_drawn();
    }
    vertices = HOST(stream->vlist);
    strips = HOST(stream->plist);
    buffer = transformed_vertices;
    if (skies_rocks_on != 0) {
        skies_rock_model(stream, &vertices, &strips, &buffer); /* skies: a rock field's stones (--rocks) */
    }
    base = buffer;
    if (vertices != 0) {
        cursor = vertices;
        while (((command = *cursor) & 0xFF) != 0xFF) {
            words = command >> 16;
            count = cursor[1] >> 16;
            index = cursor[1] & 0xFFFF;
            result = command & 0x7FFF;
            cursor += 2;
            bank2_drawer.count = count;
            bank2_drawer.source = (const f32 *)cursor;
            frame_loaded_vertex_count += count;
            frame_cpu_vertex_count += count;
            switch (command & 0xFF) {
            case 0x29:
                bank2_drawer.destination = (f32 *)(base + index * 24);
                vertex_transform_position_normal_pairs(count, bank2_drawer.destination, (const f32 *)cursor);
                break;
            case 0x2A:
                bank2_drawer.destination = (f32 *)(base + index * 28);
                vertex_transform_position_normal_records_copy(count, bank2_drawer.destination, (const f32 *)cursor);
                break;
            case 0x2C:
                bank2_drawer.destination = (f32 *)(base + index * 24);
                vertex_transform_weighted(count, bank2_drawer.destination, (const f32 *)cursor, result);
                result = 0x29;
                break;
            }
            cursor += words - 1;
        }
        /* An empty list (terminator first) leaves result unset: retail stores
           whatever the register held (recovered retail behaviour). */
        chunk_lit_bank2_vertex_type = result;
    }

    entries = strips;
    if (entries != 0 && LAYERED_PASS_DRAWS(entries) && !LIGHT_BEAM(stream)) {
        view_load_projection_lit_no_model();
        switch (draw_pass) {
        case 1:
            chunk_draw_layer = 0;
            chunk_cpu_walk_strips_lit_bank2(entries, chunk_lit_bank2_vertex_type, base);
            break;
        case 2:
            chunk_draw_layer = 1;
            chunk_cpu_walk_strips_lit_bank2(entries, chunk_lit_bank2_vertex_type, base);
            break;
        case 3:
            chunk_draw_layer = 2;
            chunk_cpu_walk_strips_lit_bank2(entries, chunk_lit_bank2_vertex_type, base);
            break;
        case 4:
            chunk_draw_layer = 3;
            chunk_cpu_walk_strips_lit_bank2(entries, chunk_lit_bank2_vertex_type, base);
            chunk_draw_layer = 4;
            chunk_cpu_walk_strips_lit_bank2(entries, chunk_lit_bank2_vertex_type, base);
            break;
        case 5:
            chunk_draw_layer = 3;
            chunk_cpu_walk_strips_lit_bank2(entries, chunk_lit_bank2_vertex_type, base);
            break;
        case 6:
            chunk_draw_layer = 4;
            chunk_cpu_walk_strips_lit_bank2(entries, chunk_lit_bank2_vertex_type, base);
            break;
        }
    }
    return skies_far_model_drawn();
}

/* --- 0x8028AD9C: walk a lit model's strip chunks (second bank) --- */

void chunk_cpu_walk_strips_lit_bank2(s16 *stream, u32 kind, void *context)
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
    first = cpu_lit_bank2_first_color;
    second = cpu_lit_bank2_second_color;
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
                chunk_cpu_walk_strips_lit_bank2(define_chunk_strips[(s16)((word >> 8) & 0xFF)], kind, context);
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
                chunk_gpu_load_material_bank2(extra | 1, 0, &second, 0, &first);
                break;
            case 0x2A:
                chunk_gpu_load_material_bank2(extra | 4, 0, &second, 0, 0);
                break;
            }
            switch ((s16)code) {
            case 0x41:
            case 0x42:
                if (attr & 0x40) {
                    fn_8024DA9C(0, 0, 1, 0x1E, 0, 0x7D);
                    switch (selector) {
                    case 0x29:
                        fn_8024DD6C(1);
                        if (attr & 2) {
                            tev_setup_textured_doubled(flag);
                        } else {
                            tev_setup_lit_textured_five_stage(flag);
                        }
                        strips_direct_normal_24_skipping(stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            chunk_gpu_load_material_bank2(extra | 2, 0, &second, 0, &first);
                            material_set_lit_channels(&light_bank2, code, 0x29, 1);
                            material_bind_default_texture();
                            tev_setup_dual_sample_lit_textured(flag, 1);
                            strips_direct_normal_packed_uv_28_skipping(stream, context, value, 0);
                        } else {
                            fn_8024DD6C(1);
                            if (attr & 2) {
                                tev_setup_textured_doubled(flag);
                            } else {
                                tev_setup_lit_textured_five_stage(flag);
                            }
                            strips_direct_normal_colour_28_skipping(stream, context, value, 0);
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
                        strips_direct_normal_stream_uv_24((f32)(s16)code, stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            chunk_gpu_load_material_bank2(extra | 2, 0, &second, 0, &first);
                            material_set_lit_channels(&light_bank2, code, 0x29, 1);
                            material_bind_default_texture();
                            tev_setup_dual_sample_lit_textured(flag, 0);
                            strips_direct_normal_stream_uv_colour_28((f32)(s16)code, stream, context, value, 0);
                        } else {
                            fn_8024DD6C(1);
                            if (attr & 2) {
                                tev_setup_textured_doubled(flag);
                            } else {
                                tev_setup_lit_textured_five_stage(flag);
                            }
                            strips_direct_normal_counted_uv_colour_28((f32)(s16)code, stream, context, value, 0);
                        }
                        break;
                    }
                }
                break;
            case 0x40:
                if (attr & 0x40) {
                    fn_8024DA9C(0, 0, 1, 0x1E, 0, 0x7D);
                    switch (selector) {
                    case 0x29:
                        fn_8024DD6C(1);
                        if (attr & 2) {
                            tev_setup_textured_doubled(flag);
                        } else {
                            tev_setup_lit_textured_five_stage(flag);
                        }
                        strips_direct_normal_24(stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            chunk_gpu_load_material_bank2(extra | 2, 0, &second, 0, &first);
                            material_set_lit_channels(&light_bank2, code, 0x29, 1);
                            material_bind_default_texture();
                            tev_setup_dual_sample_lit_textured(flag, 1);
                            strips_direct_normal_packed_uv_28_second(stream, context, value, 0);
                        } else {
                            fn_8024DD6C(1);
                            if (attr & 2) {
                                tev_setup_textured_doubled(flag);
                            } else {
                                tev_setup_lit_textured_five_stage(flag);
                            }
                            strips_direct_normal_colour_28_second(stream, context, value, 0);
                        }
                        break;
                    }
                } else {
                    switch (selector) {
                    case 0x29:
                        fn_8024DD6C(0);
                        tev_setup_untextured_doubled(flag);
                        strips_direct_normal_24(stream, context, value, 0);
                        break;
                    case 0x2A:
                        if (material_uses_default_texture() != 0) {
                            chunk_gpu_load_material_bank2(extra | 2, 0, &second, 0, &first);
                            material_set_lit_channels(&light_bank2, code, 0x29, 1);
                            material_bind_default_texture();
                            tev_setup_dual_sample_lit(flag);
                            strips_direct_normal_packed_uv_28(stream, context, value, 0);
                        } else {
                            fn_8024DD6C(0);
                            tev_setup_untextured_doubled(flag);
                            strips_direct_normal_colour_28(stream, context, value, 0);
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
