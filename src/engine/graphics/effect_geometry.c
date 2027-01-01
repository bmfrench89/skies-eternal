/*
 * effect_geometry: effect strips, lines and polygons, drawn now or deferred.
 *
 * Each of the seven takes vertices for one of the renderer's emitters. It works out
 * a depth (the average of the vertices' depth values, or the first with flag
 * 0x00800000) and then either draws at once or, with deferred sorting on and flag
 * 0x1000, records the draw as a display list in the deferred arena (deferred_draw.h)
 * and files it under that depth in a category chosen by the flags, so that
 * deferred_replay_sorted draws it in order with the rest of the frame's transparent geometry.
 *
 *   0x801CC6BC  alternating strip or closed line loop (line_mesh_draw_strip_or_loop)
 *   0x801CCD90  2D effect polygon of up to four vertices (sprite_draw_polygon)
 *   0x801CD118  depth-mapped textured coloured strip (primitive_textured_strip_2d)
 *   0x801CD73C  depth-mapped coloured strip (primitive_coloured_strip_2d)
 *   0x801CDC68  line packet (line_mesh_draw)
 *   0x801CE1A4  coloured strip (primitive_coloured_strip_3d)
 *   0x801CE6D0  textured coloured strip (primitive_textured_strip_3d)
 */

#include <stddef.h>

#include "deferred_draw.h"
#include "look_hooks.h"
#include "scene_hooks.h"

typedef signed short s16;

typedef signed int s32;
typedef signed char s8;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;

typedef struct Vertex12 {
    u8 pad_00[8];
    f32 value_08;
} Vertex12;

typedef struct TextureSet {
    u8 pad_00[4];
    u32 count_04;
} TextureSet;

typedef struct StripGeometry {
    Vertex12 *vertices;
} StripGeometry;

typedef struct Vertex24 {
    u8 pad_00[8];
    f32 value_08;
    u8 pad_0c[12];
} Vertex24;

typedef struct Vertex16 {
    char pad_00[8];
    float field_08;
    char pad_0C[4];
} Vertex16;

typedef struct LinePoint {
    f32 field_00;
    f32 field_04;
    f32 field_08;
} LinePoint;

typedef struct LinePacket {
    LinePoint *vertices;
} LinePacket;

typedef struct Entry16 {
    u8 pad_00[8];
    f32 value_08;
    u8 pad_0C[4];
} Entry16;

extern s32 main_mode;
extern int skies_real_clouds_sky_drawn(void); /* port: src/features/graphics/real_clouds.cpp */
extern void *matrix_stack_top; /* src/engine/render/matrix.c: the matrix in force, 3 rows of 4 */
extern s32 reset_in_progress;

extern void draw_context_choose_layer_path(void);
extern void draw_context_reapply(void);
extern void fn_8024DE18(void);
extern void fn_8024DE74(void);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void material_set_draw_parameters(s32 a, int b, s32 c, s32 d, int e, s32 slot);
extern void material_set_pointer(void *value, s32 flag);
extern void display_list_open_recording(void *destination, u32 length, s32 mode);
extern void display_list_open_first_recording(void *destination, u32 length, s32 mode);
extern void display_list_note_drawn(s32 value);
extern void sprite_draw_polygon(void *input, s32 count, s32 has_texture, f32 value);
extern void primitive_coloured_strip_3d(void *buffer, s32 count, s32 mode);
extern void primitive_textured_strip_3d(void *entries, s32 count, s32 mode);
extern void primitive_coloured_strip_2d(void *vertices, s32 count, s32 resource);
extern void primitive_textured_strip_2d(void *entries, s32 count, s32 mode);
extern void render_texture_bind_current_list(int index);
extern void render_texture_select_list(TextureSet *resource);
extern void material_set_uses_default_texture(s32 value);
extern void line_mesh_draw(LinePacket *packet, s32 count, s32 resource);
extern void line_mesh_draw_strip_or_loop(StripGeometry *geometry, s32 count, u32 mode);

/*
 * skies_strip_waits (port; from effect_draw_coloured_strip and effect_draw_textured_strip).
 * Game: none. The game draws the quads of ribbon trails (effect_quad_draw_world) at once, over the sky it has just drawn. As the
 *   Blackbeard sails off burning (map 33), half of its fire and its smoke is strips drawn at once so, and half is filed by depth.
 * In: the strip's vertices (x, y, z first), under the matrix in force; its blending and flags.
 * Out: 1, and its vertices' mean depth in the view, when it is recorded instead and waits for the real clouds, which would
 *   paint over it with the sky (skies_late_lists_draw).
 * Side effects: marks the list about to be recorded as a waiting one.
 * Confirmed: the ribbons read from the code; none was in sight in a run with the clouds yet. The Blackbeard: the order of draws at
 *   tick 6700 of its scene, and its fire and smoke as without the looks at 6600 to 6800, with the clouds and in a storm (Mac, 2026-12-31).
 */
static int skies_strip_waits(const void *vertices, size_t stride, s32 count, s32 mode, s32 flags, f32 *average) {
    const f32 *view = (const f32 *)matrix_stack_top;
    f32 depth = 0.0f;
    s32 i;

    if (skies_strips_wait >= 2) { /* the Little Jack's map and the fleet's: every see-through strip without depth, however far off */
        const f32 near_by = 100.0f; /* the ship on fire is 200 and more away; what is nearer stays under what the game draws after it */

        if (mode == 0 || view == 0 || (flags & 0x0000C000) != 0x00004000) {
            return 0;
        }
        for (i = 0; i < count; i++) {
            const f32 *at = (const f32 *)((const u8 *)vertices + stride * i);
            depth += view[8] * at[0] + view[9] * at[1] + view[10] * at[2] + view[11];
        }
        if (depth > -near_by * (f32)count) {
            return 0;
        }
        if (skies_strips_wait == 3) {
            f32 corners[4][3];
            s32 r;
            for (i = 0; i < 4; i++) {
                const f32 *at = (const f32 *)((const u8 *)vertices + stride * (i * (count - 1) / 3));
                for (r = 0; r < 3; r++) {
                    corners[i][r] = view[r * 4] * at[0] + view[r * 4 + 1] * at[1] + view[r * 4 + 2] * at[2] + view[r * 4 + 3];
                }
            }
            if (skies_mist_round_camera((const f32(*)[3])corners)) {
                return 0;
            }
        }
        if ((flags & 0x00001000) == 0) {
            if (skies_real_clouds_sky_drawn() == 0) {
                return 0; /* the game's sky comes after it, and over it */
            }
            *average = 1000000.0f; /* the game draws it at once, before those it files */
        }
        skies_list_after_clouds = 1;
        return 1;
    }
    if (skies_strips_wait == 0 || mode == 0 || (flags & SKIES_STRIP_OF_RIBBON) == 0 || (flags & 0x00009000) != 0 ||
        view == 0) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        const f32 *at = (const f32 *)((const u8 *)vertices + stride * i);
        depth += view[8] * at[0] + view[9] * at[1] + view[10] * at[2] + view[11];
    }
    depth /= (f32)count;
    if (depth < -300.0f) { /* a cloud may stand before it */
        return 0;
    }
    *average = depth;
    skies_list_after_clouds = 1;
    return 1;
}

/*
 * Opens a display-list recording at the arena cursor, when the arena has room and
 * deferred sorting is on, and saves the render state for it (draw_context_choose_layer_path).
 */
#define RECORD_DEFERRED(mode)                                                           \
    do {                                                                       \
        if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&            \
            deferred_arena_exists != 0 && deferred_sorting_on != 0) {                         \
            void *buffer;                                                     \
            u32 amount;                                                        \
            amount = deferred_arena_size - deferred_arena_used;                             \
            buffer = deferred_cursor;                                             \
            if (reset_in_progress != 0) {                                           \
                buffer = 0;                                                    \
            }                                                                  \
            if (buffer != 0) {                                                 \
                fn_8024DE18();                                                 \
                if (deferred_list_recorded == 0) {                                       \
                    display_list_open_first_recording(buffer, deferred_arena_size, mode);                   \
                    deferred_list_recorded = 1;                                          \
                } else {                                                       \
                    display_list_open_recording(buffer, amount, mode);                         \
                }                                                              \
                fn_8024DE74();                                                 \
            } else {                                                           \
                display_list_open_first_recording(buffer, amount, mode);                             \
            }                                                                  \
            draw_context_choose_layer_path();                                                     \
        }                                                                      \
    } while (0)

/* The same recording without the test for room; effect_draw_polygon_2d makes it itself. */
#define OPEN_RECORDING(mode)                                                            \
    do {                                                                       \
        void *buffer;                                                          \
        u32 amount;                                                            \
        amount = deferred_arena_size - deferred_arena_used;                                 \
        buffer = deferred_cursor;                                                 \
        if (reset_in_progress != 0) {                                               \
            buffer = 0;                                                        \
        }                                                                      \
        if (buffer != 0) {                                                     \
            fn_8024DE18();                                                     \
            if (deferred_list_recorded == 0) {                                           \
                display_list_open_first_recording(buffer, deferred_arena_size, mode);                       \
                deferred_list_recorded = 1;                                              \
            } else {                                                           \
                display_list_open_recording(buffer, amount, mode);                             \
            }                                                                  \
            fn_8024DE74();                                                     \
        } else {                                                               \
            display_list_open_first_recording(buffer, amount, mode);                                 \
        }                                                                      \
    } while (0)

void effect_draw_strip_or_loop(StripGeometry *geometry, s32 count, u32 mode, s32 flags, TextureSet *resource, int index_wide);
void effect_draw_polygon_2d(void *input, s32 count, s32 has_texture, TextureSet *texture, int texture_index_wide, s32 flags, f32 value);
void effect_draw_depth_textured_strip(TextureSet *resource, int index_wide, Vertex24 *entries, s32 count, s32 mode, s32 flags);
void effect_draw_depth_coloured_strip(Vertex16 *vertices, s32 count, s32 resource, u32 flags);
void effect_submit_line_packet(LinePacket *packet, s32 count, s32 resource, s32 flags);
void effect_draw_coloured_strip(Entry16 *entries, s32 count, s32 mode, s32 flags);
void effect_draw_textured_strip(TextureSet *resource, int index_wide, Vertex24 *entries, s32 count, s32 mode, s32 flags);

/* --- 0x801CC6BC: alternating strip or closed line loop --- */

/* The route state occupies 0x14 bytes; only its first field is read here. */

void effect_draw_strip_or_loop(StripGeometry *geometry, s32 count, u32 mode, s32 flags,
    TextureSet *resource, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 average;
    s32 i;
    s16 selected;
    Vertex12 *entries;

    if (count <= 0) {
        return;
    }
    entries = geometry->vertices;
    if ((flags & 0x00800000) == 0) {
        i = 0;
        average = 0.0f;
        for (; i < count; i++) {
            average += entries->value_08;
            entries++;
        }
        average /= (f32)count;
    } else {
        average = entries[0].value_08;
    }

    if (party_route.number < 500 || party_route.number > 599) {
        flags |= 0x1000;
    }

    if (deferred_sorting_on != 0 && ((flags & 0x00001000) != 0 ||
                                     skies_strip_waits(entries, sizeof(*entries), count, mode, flags, &average))) {
        if ((mode & 0x40) != 0) {
            if ((flags & 0x8000) != 0) {
                RECORD_DEFERRED(3);
                material_set_pointer((void *)0, 1);
                material_set_draw_parameters(6, draw_alpha_threshold, 0, 6, draw_alpha_threshold, 1);
                draw_context_reapply();
                if ((mode & 0x80000000) != 0) {
                    selected = index;
                    if (resource != 0) {
                        render_texture_select_list(resource);
                        if (resource->count_04 <= (u16)index) {
                            selected = resource->count_04 - 1;
                        }
                    }
                    render_texture_bind_current_list(selected);
                }
                line_mesh_draw_strip_or_loop(geometry, count, mode);
                material_set_pointer((void *)0, 1);
                material_set_draw_parameters(4, 0, 0, 7, 0, 1);
                display_list_note_drawn(1);
                if (deferred_nodes_used < 0x400 &&
                    deferred_arena_size > deferred_arena_used &&
                    deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                    deferred_register_list(1, 10000.0f + average);
                }
                display_list_note_drawn(0);
                return;
            } else {
                RECORD_DEFERRED(3);
                if ((flags & 0x00004000) != 0) {
                    render_set_depth_test(1, 3, 0);
                }
                draw_context_reapply();
                if ((mode & 0x80000000) != 0) {
                    selected = index;
                    if (resource != 0) {
                        render_texture_select_list(resource);
                        if (resource->count_04 <= (u16)index) {
                            selected = resource->count_04 - 1;
                        }
                    }
                    render_texture_bind_current_list(selected);
                }
                line_mesh_draw_strip_or_loop(geometry, count, mode);
                render_set_depth_test(1, 3, 1);
                display_list_note_drawn(1);
                if (party_route.number >= 500 && party_route.number <= 599) {
                    if (deferred_nodes_used < 0x400 &&
                        deferred_arena_size > deferred_arena_used &&
                        deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                        deferred_register_list(7, 10000.0f + average);
                    }
                } else {
                    if (deferred_nodes_used < 0x400 &&
                        deferred_arena_size > deferred_arena_used &&
                        deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                        deferred_register_list(8, 10000.0f + average);
                    }
                }
                display_list_note_drawn(0);
                return;

            }
        } else if ((flags & 0x100) != 0) {
            RECORD_DEFERRED(2);
            draw_context_reapply();
            if ((mode & 0x80000000) != 0) {
                selected = index;
                if (resource != 0) {
                    render_texture_select_list(resource);
                    if (resource->count_04 <= (u16)index) {
                        selected = resource->count_04 - 1;
                    }
                }
                render_texture_bind_current_list(selected);
            }
            line_mesh_draw_strip_or_loop(geometry, count, mode);
            display_list_note_drawn(1);
            if (deferred_nodes_used < 0x400 &&
                deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(0, 10000.0f + average);
            }
            display_list_note_drawn(0);
            return;
        } else {
            draw_context_reapply();
            if ((mode & 0x80000000) != 0) {
                selected = index;
                if (resource != 0) {
                    render_texture_select_list(resource);
                    if (resource->count_04 <= (u16)index) {
                        selected = resource->count_04 - 1;
                    }
                }
                render_texture_bind_current_list(selected);
            }
            line_mesh_draw_strip_or_loop(geometry, count, mode);
            return;
        }
    }

    draw_context_reapply();
    if ((mode & 0x80000000) != 0) {
        selected = index;
        if (resource != 0) {
            render_texture_select_list(resource);
            if (resource->count_04 <= (u16)index) {
                selected = resource->count_04 - 1;
            }
        }
        render_texture_bind_current_list(selected);
    }
    line_mesh_draw_strip_or_loop(geometry, count, mode);
}

/* --- 0x801CCD90: 2D effect polygon --- */

void effect_draw_polygon_2d(void *input, s32 count, s32 has_texture,
                 TextureSet *texture, int texture_index_wide,
                 s32 flags, f32 value) { s16 texture_index = (s16)texture_index_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 depth;

    if (count <= 0) {
        return;
    }
    depth = value;

    if ((flags & 0x2000) != 0) {
        material_set_uses_default_texture(1);
    }

    if (deferred_sorting_on != 0 && (flags & 0x1000) != 0) {
        if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&
            deferred_arena_exists != 0 && deferred_sorting_on != 0) {
            s32 is_ta = main_mode == 6 && party_route.number == 0x74 &&
                        party_route.letter == 'a';
            if (is_ta != 0) {
                OPEN_RECORDING(6);
            } else {
                OPEN_RECORDING(4);
            }
            draw_context_choose_layer_path();
        }

        if ((flags & 0x4000) != 0) {
            render_set_depth_test(1, 3, 0);
        }
        draw_context_reapply();
        if (has_texture == 1) {
            if (texture != 0) {
                render_texture_select_list(texture);
                if (texture->count_04 <= (u32)(u16)texture_index) {
                    texture_index = (s16)(texture->count_04 - 1);
                }
            }
            render_texture_bind_current_list(texture_index);
        }
        sprite_draw_polygon(input, count, has_texture, value);
        render_set_depth_test(1, 3, 1);
        display_list_note_drawn(1);

        if (party_route.number >= 0x1F4 && party_route.number <= 0x257) {
            if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(8, 10000.0f + depth);
            }
        } else {
            if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(7, 10000.0f + depth);
            }
        }
        display_list_note_drawn(0);
    } else {
        if ((flags & 0x4000) != 0) {
            render_set_depth_test(1, 3, 0);
        }
        draw_context_reapply();
        if (has_texture == 1) {
            if (texture != 0) {
                render_texture_select_list(texture);
                if (texture->count_04 <= (u32)(u16)texture_index) {
                    texture_index = (s16)(texture->count_04 - 1);
                }
            }
            render_texture_bind_current_list(texture_index);
        }
        sprite_draw_polygon(input, count, has_texture, value);
        render_set_depth_test(1, 3, 1);
    }

    if ((flags & 0x2000) != 0) {
        material_set_uses_default_texture(0);
    }
}

/* --- 0x801CD118: depth-mapped textured coloured strip --- */

void effect_draw_depth_textured_strip(TextureSet *resource, int index_wide,
                 Vertex24 *entries, s32 count, s32 mode, s32 flags) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 average;
    s32 i;

    if (skies_scene_live != 0 &&
        skies_scene_take_strip(SKIES_SCENE_STRIP_DEPTH_TEXTURED, resource, index_wide, entries, count, mode, (int)flags,
                               __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }

    if (count <= 0) {
        return;
    }
    if ((flags & 0x00800000) == 0) {
        average = 0.0f;
        for (i = 0; i < count; i++) {
            average += entries[i].value_08;
        }
        average /= (f32)count;
    } else {
        average = entries[0].value_08;
    }

    if (deferred_sorting_on != 0 && (flags & 0x00001000) != 0) {
        if (mode == 0) {
            if ((flags & 0x00000100) != 0) {
                RECORD_DEFERRED(2);
                draw_context_reapply();
                if (resource != 0) {
                    render_texture_select_list(resource);
                    if (resource->count_04 <= (u16)index) {
                        index = resource->count_04 - 1;
                    }
                }
                render_texture_bind_current_list(index);
                primitive_textured_strip_2d(entries, count, mode);
                display_list_note_drawn(1);
                if (deferred_nodes_used < 0x400 &&
                    deferred_arena_size > deferred_arena_used &&
                    deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                    deferred_register_list(0, 10000.0f + average);
                }
                display_list_note_drawn(0);
                return;
            } else {
                draw_context_reapply();
                if (resource != 0) {
                    render_texture_select_list(resource);
                    if (resource->count_04 <= (u16)index) {
                        index = resource->count_04 - 1;
                    }
                }
                render_texture_bind_current_list(index);
                primitive_textured_strip_2d(entries, count, mode);
                return;
            }
        } else if ((flags & 0x00008000) != 0) {
            RECORD_DEFERRED(3);
            material_set_pointer((void *)0, 1);
            material_set_draw_parameters(6, draw_alpha_threshold, 0, 6, draw_alpha_threshold, 1);
            draw_context_reapply();
            if (resource != 0) {
                render_texture_select_list(resource);
                if (resource->count_04 <= (u16)index) {
                    index = resource->count_04 - 1;
                }
            }
            render_texture_bind_current_list(index);
            primitive_textured_strip_2d(entries, count, mode);
            material_set_pointer((void *)0, 1);
            material_set_draw_parameters(4, 0, 0, 7, 0, 1);
            display_list_note_drawn(1);
            if (deferred_nodes_used < 0x400 &&
                deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(1, 10000.0f + average);
            }
            display_list_note_drawn(0);
            return;
        } else {
            RECORD_DEFERRED(3);
            if ((flags & 0x00004000) != 0) {
                render_set_depth_test(1, 3, 0);
            }
            draw_context_reapply();
            if (resource != 0) {
                render_texture_select_list(resource);
                if (resource->count_04 <= (u16)index) {
                    index = resource->count_04 - 1;
                }
            }
            render_texture_bind_current_list(index);
            primitive_textured_strip_2d(entries, count, mode);
            render_set_depth_test(1, 3, 1);
            display_list_note_drawn(1);
            if (deferred_nodes_used < 0x400 &&
                deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(8, 10000.0f + average);
            }
            display_list_note_drawn(0);
            return;
        }
    }

    draw_context_reapply();
    if (resource != 0) {
        render_texture_select_list(resource);
        if (resource->count_04 <= (u16)index) {
            index = resource->count_04 - 1;
        }
    }
    render_texture_bind_current_list(index);
    primitive_textured_strip_2d(entries, count, mode);
}

/* --- 0x801CD73C: depth-mapped coloured strip --- */

void effect_draw_depth_coloured_strip(Vertex16 *vertices, s32 count, s32 resource, u32 flags) {
    s32 i;
    float average;

    if (skies_scene_live != 0 &&
        skies_scene_take_strip(SKIES_SCENE_STRIP_DEPTH_COLOURED, 0, 0, vertices, count, resource, (int)flags,
                               __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }

    if (count <= 0) {
        return;
    }

    if ((flags & 0x00800000) == 0) {
        i = 0;
        average = 0.0f;
        for (; i < count; i++) {
            average += vertices[i].field_08;
        }
        average /= count;
    } else {
        average = vertices->field_08;
    }

    if (deferred_sorting_on != 0 && (flags & 0x1000) != 0) {
        if (resource == 0) {
            if ((flags & 0x100) != 0) {
                RECORD_DEFERRED(2);

                draw_context_reapply();
                primitive_coloured_strip_2d(vertices, count, resource);
                display_list_note_drawn(1);

                if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&
                    deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                    deferred_register_list(0, 10000.0f + average);
                }
                display_list_note_drawn(0);
            } else {
                draw_context_reapply();
                primitive_coloured_strip_2d(vertices, count, resource);
            }
        } else if ((flags & 0x8000) != 0) {
            RECORD_DEFERRED(3);

            material_set_pointer(0, 1);
            material_set_draw_parameters(6, draw_alpha_threshold, 0, 6, draw_alpha_threshold, 1);
            draw_context_reapply();
            primitive_coloured_strip_2d(vertices, count, resource);
            material_set_pointer(0, 1);
            material_set_draw_parameters(4, 0, 0, 7, 0, 1);
            display_list_note_drawn(1);

            if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(1, 10000.0f + average);
            }
            display_list_note_drawn(0);
        } else {
            RECORD_DEFERRED(3);

            if ((flags & 0x4000) != 0) {
                render_set_depth_test(1, 3, 0);
            }
            draw_context_reapply();
            primitive_coloured_strip_2d(vertices, count, resource);
            render_set_depth_test(1, 3, 1);
            display_list_note_drawn(1);

            if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(8, 10000.0f + average);
            }
            display_list_note_drawn(0);
        }
    } else {
        draw_context_reapply();
        primitive_coloured_strip_2d(vertices, count, resource);
    }
}

/* --- 0x801CDC68: line packet submit (spark trails to the line emitter) --- */

void effect_submit_line_packet(LinePacket *packet, s32 count, s32 resource, s32 flags) {
    s32 i;
    f32 average;

    if (count <= 0) {
        return;
    }

    if ((flags & 0x00800000) == 0) {
        i = 0;
        average = 0.0f;
        for (; i < count; i++) {
            average += packet->vertices[i].field_08;
        }
        average /= count;
    } else {
        average = packet->vertices[0].field_08;
    }

    if (deferred_sorting_on != 0 && (flags & 0x1000) != 0) {
        if ((resource & 0x40) == 0) {
            if ((flags & 0x100) != 0) {
                RECORD_DEFERRED(2);

                draw_context_reapply();
                line_mesh_draw(packet, count, resource);
                display_list_note_drawn(1);

                if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&
                    deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                    deferred_register_list(0, 10000.0f + average);
                }
                display_list_note_drawn(0);
            } else {
                draw_context_reapply();
                line_mesh_draw(packet, count, resource);
            }
        } else if ((flags & 0x8000) != 0) {
            RECORD_DEFERRED(3);

            material_set_pointer((void *)0, 1);
            material_set_draw_parameters(6, draw_alpha_threshold, 0, 6, draw_alpha_threshold, 1);
            draw_context_reapply();
            line_mesh_draw(packet, count, resource);
            material_set_pointer((void *)0, 1);
            material_set_draw_parameters(4, 0, 0, 7, 0, 1);
            display_list_note_drawn(1);

            if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(1, 10000.0f + average);
            }
            display_list_note_drawn(0);
        } else {
            RECORD_DEFERRED(3);

            if ((flags & 0x4000) != 0) {
                render_set_depth_test(1, 3, 0);
            }
            draw_context_reapply();
            line_mesh_draw(packet, count, resource);
            render_set_depth_test(1, 3, 1);
            display_list_note_drawn(1);

            if (deferred_nodes_used < 0x400 && deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(8, 10000.0f + average);
            }
            display_list_note_drawn(0);
        }
    } else {
        draw_context_reapply();
        line_mesh_draw(packet, count, resource);
    }
}

/* --- 0x801CE1A4: coloured strip --- */

void effect_draw_coloured_strip(Entry16 *entries, s32 count, s32 mode, s32 flags) {
    f32 average;
    s32 i;

    if (skies_scene_live != 0 &&
        skies_scene_take_strip(SKIES_SCENE_STRIP_COLOURED, 0, 0, entries, count, mode, (int)flags,
                               __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }

    if (count <= 0) {
        return;
    }
    if ((flags & 0x00800000) == 0) {
        average = 0.0f;
        for (i = 0; i < count; i++) {
            average += entries[i].value_08;
        }
        average /= (f32)count;
    } else {
        average = entries[0].value_08;
    }

    if (deferred_sorting_on != 0 && (flags & 0x00001000) != 0) {
        if (mode == 0) {
            if ((flags & 0x00000100) != 0) {
                void *destination;
                u32 length;

                if (deferred_nodes_used < 0x400) {
                    if (deferred_arena_size > deferred_arena_used &&
                        deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                        length = deferred_arena_size - deferred_arena_used;
                        destination = deferred_cursor;
                        if (reset_in_progress != 0) {
                            destination = (void *)0;
                        }
                        if (destination != 0) {
                            fn_8024DE18();
                            if (deferred_list_recorded == 0) {
                                display_list_open_first_recording(destination, deferred_arena_size, 2);
                                deferred_list_recorded = 1;
                            } else {
                                display_list_open_recording(destination, length, 2);
                            }
                            fn_8024DE74();
                        } else {
                            display_list_open_first_recording(destination, length, 2);
                        }
                        draw_context_choose_layer_path();
                    }
                }
                draw_context_reapply();
                primitive_coloured_strip_3d(entries, count, mode);
                display_list_note_drawn(1);
                if (deferred_nodes_used < 0x400 &&
                    deferred_arena_size > deferred_arena_used &&
                    deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                    deferred_register_list(0, 10000.0f + average);
                }
                display_list_note_drawn(0);
                return;
            } else {
                draw_context_reapply();
                primitive_coloured_strip_3d(entries, count, mode);
                return;
            }
        } else if ((flags & 0x00008000) != 0) {
            void *destination;
            u32 length;

            if (deferred_nodes_used < 0x400) {
                if (deferred_arena_size > deferred_arena_used &&
                    deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                    length = deferred_arena_size - deferred_arena_used;
                    destination = deferred_cursor;
                    if (reset_in_progress != 0) {
                        destination = (void *)0;
                    }
                    if (destination != 0) {
                        fn_8024DE18();
                        if (deferred_list_recorded == 0) {
                            display_list_open_first_recording(destination, deferred_arena_size, 3);
                            deferred_list_recorded = 1;
                        } else {
                            display_list_open_recording(destination, length, 3);
                        }
                        fn_8024DE74();
                    } else {
                        display_list_open_first_recording(destination, length, 3);
                    }
                    draw_context_choose_layer_path();
                }
            }
            material_set_pointer((void *)0, 1);
            material_set_draw_parameters(6, draw_alpha_threshold, 0, 6, draw_alpha_threshold, 1);
            draw_context_reapply();
            primitive_coloured_strip_3d(entries, count, mode);
            material_set_pointer((void *)0, 1);
            material_set_draw_parameters(4, 0, 0, 7, 0, 1);
            display_list_note_drawn(1);
            if (deferred_nodes_used < 0x400 &&
                deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(1, 10000.0f + average);
            }
            display_list_note_drawn(0);
            return;
        } else {
            void *destination;
            u32 length;

            if (deferred_nodes_used < 0x400) {
                if (deferred_arena_size > deferred_arena_used &&
                    deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                    length = deferred_arena_size - deferred_arena_used;
                    destination = deferred_cursor;
                    if (reset_in_progress != 0) {
                        destination = (void *)0;
                    }
                    if (destination != 0) {
                        fn_8024DE18();
                        if (deferred_list_recorded == 0) {
                            display_list_open_first_recording(destination, deferred_arena_size, 3);
                            deferred_list_recorded = 1;
                        } else {
                            display_list_open_recording(destination, length, 3);
                        }
                        fn_8024DE74();
                    } else {
                        display_list_open_first_recording(destination, length, 3);
                    }
                    draw_context_choose_layer_path();
                }
            }
            if ((flags & 0x00004000) != 0) {
                render_set_depth_test(1, 3, 0);
            }
            draw_context_reapply();
            primitive_coloured_strip_3d(entries, count, mode);
            render_set_depth_test(1, 3, 1);
            display_list_note_drawn(1);
            if (deferred_nodes_used < 0x400 &&
                deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(8, 10000.0f + average);
            }
            display_list_note_drawn(0);
            return;
        }
    }

    draw_context_reapply();
    primitive_coloured_strip_3d(entries, count, mode);
}

/* --- 0x801CE6D0: textured coloured strip --- */

/* Port: under the 2.0 scene path (SKIES_SCENE, src/features/graphics/scene.c, decision 0054)
 * the call, with a copy of its vertices, is handed to the scene, which draws it later by
 * calling this function again with the path held off. Off by default, when it changes
 * nothing. */
void effect_draw_textured_strip(TextureSet *resource, int index_wide,
                 Vertex24 *entries, s32 count, s32 mode, s32 flags) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 average;
    s32 i;

    if (skies_scene_live != 0 &&
        skies_scene_take_strip(SKIES_SCENE_STRIP_TEXTURED, resource, index_wide, entries, count, mode, flags,
                               __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }

    if (count <= 0) {
        return;
    }
    if ((flags & 0x00800000) == 0) {
        average = 0.0f;
        for (i = 0; i < count; i++) {
            average += entries[i].value_08;
        }
        average /= (f32)count;
    } else {
        average = entries[0].value_08;
    }

    /* port: skies_strip_waits first, since a strip that is filed anyway may wait too */
    if (deferred_sorting_on != 0 && (skies_strip_waits(entries, sizeof(*entries), count, mode, flags, &average) ||
                                     (flags & 0x00001000) != 0)) {
        if (mode == 0) {
            if ((flags & 0x00000100) != 0) {
                RECORD_DEFERRED(2);
                draw_context_reapply();
                if (resource != 0) {
                    render_texture_select_list(resource);
                    if (resource->count_04 <= (u16)index) {
                        index = resource->count_04 - 1;
                    }
                }
                render_texture_bind_current_list(index);
                primitive_textured_strip_3d(entries, count, mode);
                display_list_note_drawn(1);
                if (deferred_nodes_used < 0x400 &&
                    deferred_arena_size > deferred_arena_used &&
                    deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                    deferred_register_list(0, 10000.0f + average);
                }
                display_list_note_drawn(0);
                return;
            } else {
                draw_context_reapply();
                if (resource != 0) {
                    render_texture_select_list(resource);
                    if (resource->count_04 <= (u16)index) {
                        index = resource->count_04 - 1;
                    }
                }
                render_texture_bind_current_list(index);
                primitive_textured_strip_3d(entries, count, mode);
                return;
            }
        } else if ((flags & 0x00008000) != 0) {
            RECORD_DEFERRED(3);
            material_set_pointer((void *)0, 1);
            material_set_draw_parameters(6, draw_alpha_threshold, 0, 6, draw_alpha_threshold, 1);
            draw_context_reapply();
            if (resource != 0) {
                render_texture_select_list(resource);
                if (resource->count_04 <= (u16)index) {
                    index = resource->count_04 - 1;
                }
            }
            render_texture_bind_current_list(index);
            primitive_textured_strip_3d(entries, count, mode);
            material_set_pointer((void *)0, 1);
            material_set_draw_parameters(4, 0, 0, 7, 0, 1);
            display_list_note_drawn(1);
            if (deferred_nodes_used < 0x400 &&
                deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(1, 10000.0f + average);
            }
            display_list_note_drawn(0);
            return;
        } else {
            RECORD_DEFERRED(3);
            if ((flags & 0x00004000) != 0) {
                render_set_depth_test(1, 3, 0);
            }
            draw_context_reapply();
            if (resource != 0) {
                render_texture_select_list(resource);
                if (resource->count_04 <= (u16)index) {
                    index = resource->count_04 - 1;
                }
            }
            render_texture_bind_current_list(index);
            primitive_textured_strip_3d(entries, count, mode);
            render_set_depth_test(1, 3, 1);
            display_list_note_drawn(1);
            if (deferred_nodes_used < 0x400 &&
                deferred_arena_size > deferred_arena_used &&
                deferred_arena_exists != 0 && deferred_sorting_on != 0) {
                deferred_register_list(8, 10000.0f + average);
            }
            display_list_note_drawn(0);
            return;
        }
    } else {
        s32 state_mask;

        state_mask = flags & 0x00004000;
        if (state_mask != 0) {
            render_set_depth_test(1, 3, 0);
        }
        draw_context_reapply();
        if (resource != 0) {
            render_texture_select_list(resource);
            if (resource->count_04 <= (u16)index) {
                index = resource->count_04 - 1;
            }
        }
        render_texture_bind_current_list(index);
        primitive_textured_strip_3d(entries, count, mode);
        if (state_mask != 0) {
            render_set_depth_test(1, 3, 1);
        }
    }
}
