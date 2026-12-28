/*
 * sprite: the two drawers under the 2D layer. sprite_draw_record draws a sprite record (a
 * position, a scale, an angle, a texture list and a frame of its frame table;
 * sprite.h) as a textured quad; sprite_draw_polygon draws a polygon of up to four corners,
 * flat or textured (fades, flashes, window backgrounds). Both fill a static vertex
 * buffer and hand it to the renderer's strip drawers (engine/render/primitives.c),
 * in the 640x480 screen space.
 *
 * The functions are in retail address order (0x80005D98 to 0x8000610C) and still
 * carry their address names. Both were hand-written assembly in retail; a comment
 * that begins "Override for" says how the port's C was written
 * (the development notes).
 */

#include <math.h>

#include "scene_hooks.h"
#include "sprite.h" /* also s16, u8, s32, u32, f32 */

/* A vertex of the textured strip (primitive_textured_strip_2d). */
typedef struct SpriteVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} SpriteVertex;

/* A vertex of the flat strip (primitive_coloured_strip_2d). */
typedef struct FlatVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 color;
} FlatVertex;

/* A polygon as its callers build it (host pointers). */
typedef struct SpritePolygon {
    f32 *positions;     /* {x, y} per corner */
    u32 *colours;
    s16 *coordinates;   /* {u, v} per corner, in 1/255ths; read only when textured */
} SpritePolygon;

/* Set by sprite_group_emit_to_ring_logo around the title logo sprite (docs/title-logo.md). */
extern int skies_sprite_title_logo;
extern int skies_title_logo_ready(void);
extern float skies_title_logo_scale(void);
extern float skies_title_logo_shift(void);
extern void skies_title_logo_bind(void);
/* Set by the title's New Game+ line around its "+" (docs/new-game-plus.md). */
extern int skies_sprite_new_game_plus;
extern void skies_new_game_plus_bind(void);
extern void skies_intro_logo_rebind(void);
extern int skies_intro_logo_flat_quad(void);
extern int skies_intro_logo_own_quad(void);

extern const u32 polygon_corner_order_a[4];   /* the corner order of a polygon wound one way */
extern const u32 polygon_corner_order_b[4];   /* and the other */
extern FlatVertex coloured_strip_vertices[4];
extern SpriteVertex sprite_vertices[4];
extern f32 scene_diffuse_offset[];         /* the material colour */

extern void primitive_coloured_strip_2d(const FlatVertex *vertices, s32 count, s32 enabled);
extern void primitive_textured_strip_2d(const SpriteVertex *vertices, s32 count, s32 enabled);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern s32 render_texture_bind_current_list(s32 index);
extern s32 render_texture_select_list(void *resource);

/* --- 0x80005D98: draw a sprite record as a textured quad --- */

/*
 * Override for src/matching/fn_80005D98.c (draw one sprite-ring record as a textured
 * quad), whole-function asm, written from its C reference
 * and the arithmetic of the asm. The record is the host layout its C callers build,
 * with the texture list at +0x18 and the frame table at +0x20 (sprite.h).
 * porting rules: "Assembly-owned replacement boundaries" (sprite_draw_record) (see
 * the development notes).
 *
 * With f = &sprite->frames[frame], the corners are (-half_w, -half_h),
 * (w * scale_x - half_w, -half_h), (w * scale_x - half_w, h * scale_y - half_h) and
 * (-half_w, h * scale_y - half_h): the pivot uses the unscaled half size. With
 * `mode` bit 0 each corner is rotated by the record's s16-unit angle as
 * x' = cos * x - sin * y, y' = sin * x + cos * y, each a fused multiply-add over the
 * single-rounded second product (fmsubs/fmadds). Texture coordinates are
 * min(f->uv / 255, 1): the frame builders store 256 * uv, so retail overscans them by
 * 256/255 and clamps at 1, which the host keeps. The colour is white, or with bit 1
 * the material colour scene_diffuse_offset packed as u8sat(255 * c) bytes, c[0] on top. The
 * vertices (corners 0, 3, 1, 2 with uv (u0,v0) (u0,v1) (u1,v0) (u1,v1)) are moved by
 * (x, y), get z = `depth`, go to the static buffer sprite_vertices and are drawn with
 * the record's texture list and the frame's key, blended when bit 5 is set.
 *
 * Retail reads the frame's halfwords through the GQR5 s16 fast cast (psq_l), an
 * exact conversion, and packs the colour through the GQR2 u8 fast cast (psq_st),
 * which truncates toward zero and saturates to 0..255, as below.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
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

static f32 texcoord(int value_wide)
{
    s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 result = (f32)value / 255.0f;

    if (result >= 1.0f) {
        result = 1.0f;
    }
    return result;
}

/*
 * sprite_draw_record: draws one sprite-ring record as a textured quad.
 *
 * Game: every 2D sprite the sprite-group emitters draw (sprite_group_emit_to_ring .. sprite_group_emit_to_ring_logo,
 *   sprite_group_draw_through_ring): menu art, HUD panels and the title-path screens.
 * In: the host sprite record (sprite.h: position, scales, angle, texture list +0x18, frame
 *   table +0x20); the frame index; mode (bit 0 rotate, bit 1 material colour, bit 5 blend);
 *   depth.
 * Out: nothing.
 * Side effects: writes four vertices into the static buffer sprite_vertices and draws them with
 *   the record's texture list and the frame's key; the colour is white or the material colour
 *   scene_diffuse_offset.
 *   Host: for the title logo sprite (skies_sprite_title_logo, set by sprite_group_emit_to_ring_logo) it draws
 *   the Eternal logo over the whole texture instead, scaled about the frame's centre by
 *   skies_title_logo_scale and moved sideways by skies_title_logo_shift, so "Eternal"
 *   sits over "Press Start" (docs/title-logo.md). For the title's New Game+ line it draws
 *   the port's own "+" (skies_sprite_new_game_plus, docs/new-game-plus.md).
 * Confirmed: written from the decomp's C reference and the asm; the
 *   title path it was written for plays as in Dolphin, compared frame by frame
 *   (the development notes).
 */
void sprite_draw_record(void *sprite, s32 frame, s32 mode, f32 depth)
{
    SpriteRecord *record = sprite;
    SpriteFrame *f = &record->frames_1C[frame];
    f32 corner_x[4];
    f32 corner_y[4];
    f32 left = -1.0f * (f32)f->half_w_04;
    f32 top = -1.0f * (f32)f->half_h_06;
    f32 right = (f32)f->w_00 * record->scale_x_0C - (f32)f->half_w_04;
    f32 bottom = (f32)f->h_02 * record->scale_y_10 - (f32)f->half_h_06;
    f32 u0, v0, u1, v1;
    u32 color;
    static const int order[4] = {0, 3, 1, 2};
    int i;

    corner_x[0] = left;
    corner_y[0] = top;
    corner_x[1] = right;
    corner_y[1] = top;
    corner_x[2] = right;
    corner_y[2] = bottom;
    corner_x[3] = left;
    corner_y[3] = bottom;

    if (mode & 1) {
        f32 sine = angle_sine_16bit(record->angle_14);
        f32 cosine = angle_cosine_16bit(record->angle_14);

        for (i = 0; i < 4; i++) {
            f32 x = corner_x[i];
            f32 y = corner_y[i];

            corner_x[i] = __builtin_fmaf(cosine, x, -(sine * y));
            corner_y[i] = __builtin_fmaf(sine, x, cosine * y);
        }
    }

    int eternal_logo = skies_sprite_title_logo && skies_title_logo_ready();

    if (eternal_logo) {
        /* The Eternal logo fills the sprite's frame (the whole texture), shrunk about the
         * frame's centre: drawn at the Legends logo's full size it crowds the title. */
        f32 scale = skies_title_logo_scale();
        f32 centre_x = (corner_x[0] + corner_x[2]) * 0.5f;
        f32 centre_y = (corner_y[0] + corner_y[2]) * 0.5f;

        for (i = 0; i < 4; i++) {
            corner_x[i] = centre_x + (corner_x[i] - centre_x) * scale;
            corner_y[i] = centre_y + (corner_y[i] - centre_y) * scale;
        }
        /* The art's middle isn't its word "Eternal", which should sit over "Press Start". */
        f32 shift = skies_title_logo_shift() * (corner_x[2] - corner_x[0]);

        for (i = 0; i < 4; i++) {
            corner_x[i] += shift;
        }
    }
    if (eternal_logo || skies_sprite_new_game_plus) {
        u0 = 0.0f;
        v0 = 0.0f;
        u1 = 1.0f;
        v1 = 1.0f;
    } else {
        u0 = texcoord(f->u0_08);
        v0 = texcoord(f->v0_0A);
        u1 = texcoord(f->u1_0C);
        v1 = texcoord(f->v1_0E);
    }

    if (mode & 2) {
        color = (u32)to_u8(scene_diffuse_offset[0] * 255.0f) << 24;
        color |= (u32)to_u8(scene_diffuse_offset[1] * 255.0f) << 16;
        color |= (u32)to_u8(scene_diffuse_offset[2] * 255.0f) << 8;
        color |= (u32)to_u8(scene_diffuse_offset[3] * 255.0f);
    } else {
        color = 0xFFFFFFFFu;
    }

    for (i = 0; i < 4; i++) {
        SpriteVertex *vertex = &sprite_vertices[i];

        vertex->x = corner_x[order[i]] + record->x_00;
        vertex->y = corner_y[order[i]] + record->y_04;
        vertex->z = depth;
        vertex->u = (i < 2) ? u0 : u1;
        vertex->v = (i & 1) ? v1 : v0;
        vertex->color = color;
    }

    render_texture_select_list(record->texture_18);
    render_texture_bind_current_list(f->key_10);
    if (eternal_logo) {
        /* port: the scene keeps the texture the game bound, not this one (decision 0054). */
        skies_scene_at_once(1);
        skies_title_logo_bind();
    } else if (skies_sprite_new_game_plus) {
        skies_scene_at_once(1);
        skies_new_game_plus_bind();
    }
    primitive_textured_strip_2d(sprite_vertices, 4, (mode >> 5) & 1);
    if (eternal_logo || skies_sprite_new_game_plus) {
        skies_scene_at_once(0);
    }
}

/* --- 0x8000610C: draw a flat or textured 2D polygon --- */

/*
 * Override for src/matching/fn_8000610C.c (draw a flat or textured polygon of up to
 * four vertices), whole-function asm, written from its C reference in
 * the decompiled source and the arithmetic of the asm. The polygon is the host
 * descriptor its C callers build (effect_draw_polygon_2d from effect_quad_draw_fullscreen's stack descriptor):
 * three host pointers, to the {f32 x, y} positions, the u32 colours and the {s16 u,
 * v} texture coordinates, where retail has three 4-byte words.
 * porting rules: "Assembly-owned replacement boundaries".
 *
 * Returns for more than four vertices. The edges p1 - p0 and p2 - p1 are normalised
 * (a zero length leaves an edge as it is); when the 2D cross product
 * e0.x * e1.y - e0.y * e1.x (one fmsubs over the single-rounded second product) is
 * positive the vertices go in the order of polygon_corner_order_a ({0, 3, 1, 2}), otherwise of
 * polygon_corner_order_b ({0, 1, 3, 2}). Each of the `count` ordered vertices becomes
 * {x, y, depth, u / 255, v / 255, colour} in the static buffer sprite_vertices, drawn by
 * primitive_textured_strip_2d, or {x, y, depth, colour} in coloured_strip_vertices, drawn by primitive_coloured_strip_2d. Retail
 * reads the texture coordinates through the GQR5 s16 fast cast (psq_l), an exact
 * conversion.
 *
 * Game: draws a 2D effect polygon (fades, flashes, the boot intro's flat logo and its
 *   white flash).
 * In: the polygon (positions, colours, texture coordinates), its vertex count (up to
 *   4), whether it is textured, and its depth.
 * Out: nothing.
 * Side effects: fills sprite_vertices or coloured_strip_vertices and draws it; a textured polygon of
 *   the boot intro's logo gets the Eternal art loaded first (skies_intro_logo_rebind,
 *   since effect_draw_polygon_2d binds the game's texture after effect_quad_draw_fullscreen chose ours),
 *   and its flat logo draws as a 5-vertex strip, the last corner repeated, so --fps
 *   doesn't pair it with the flash quad (skies_intro_logo_flat_quad).
 * Confirmed: boot intro captures before and after (2026-11-14, docs/title-logo.md).
 */

void sprite_draw_polygon(SpritePolygon *polygon, s32 count, s32 textured, f32 depth)
{
    u32 order_a[4];
    u32 order_b[4];
    f32 edges[2][2];
    const u32 *order;
    const f32 *p;
    f32 length;
    s32 i;

    for (i = 0; i < 4; i++) {
        order_a[i] = polygon_corner_order_a[i];
        order_b[i] = polygon_corner_order_b[i];
    }
    if (count > 4) {
        return;
    }

    p = polygon->positions;
    for (i = 0; i < 2; i++) {
        edges[i][0] = p[2] - p[0];
        edges[i][1] = p[3] - p[1];
        length = math_signed_sqrt(edges[i][0] * edges[i][0] + edges[i][1] * edges[i][1]);
        if (0.0f != length) {
            edges[i][0] = edges[i][0] / length;
            edges[i][1] = edges[i][1] / length;
        }
        p += 2;
    }
    order = __builtin_fmaf(edges[0][0], edges[1][1], -(edges[0][1] * edges[1][0])) > 0.0f
                ? order_a
                : order_b;

    if (textured != 0) {
        for (i = 0; i < count; i++) {
            u32 k = order[i];
            SpriteVertex *vertex = &sprite_vertices[i];

            vertex->x = polygon->positions[k * 2];
            vertex->y = polygon->positions[k * 2 + 1];
            vertex->z = depth;
            vertex->u = (f32)polygon->coordinates[k * 2] / 255.0f;
            vertex->v = (f32)polygon->coordinates[k * 2 + 1] / 255.0f;
            vertex->color = polygon->colours[k];
        }
        /* skies: the boot intro's logo quads draw the Eternal art (src/features/logo/intro_logo.cpp). */
        const int own = skies_intro_logo_own_quad();
        if (own) {
            /* port: the scene keeps the texture the game bound, not this one (decision 0054). */
            skies_scene_at_once(1);
            skies_intro_logo_rebind();
        }
        if (count == 4 && skies_intro_logo_flat_quad()) {
            /* skies: --fps: the intro's flat logo draws as a 5-vertex strip, its last
             * corner again (an empty triangle), so it never pairs with the flash quad
             * (skies_intro_logo_flat_quad, docs/title-logo.md). */
            SpriteVertex strip[5];

            for (i = 0; i < 4; i++) {
                strip[i] = sprite_vertices[i];
            }
            strip[4] = sprite_vertices[3];
            primitive_textured_strip_2d(strip, 5, 1);
        } else {
            primitive_textured_strip_2d(sprite_vertices, count, 1);
        }
        if (own) {
            skies_scene_at_once(0);
        }
    } else {
        for (i = 0; i < count; i++) {
            u32 k = order[i];
            FlatVertex *vertex = &coloured_strip_vertices[i];

            vertex->x = polygon->positions[k * 2];
            vertex->y = polygon->positions[k * 2 + 1];
            vertex->z = depth;
            vertex->color = polygon->colours[k];
        }
        primitive_coloured_strip_2d(coloured_strip_vertices, count, 1);
    }
}
