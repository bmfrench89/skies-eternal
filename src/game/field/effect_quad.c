/*
 * effect_quad: the four-vertex effect quad object.
 */

#include "effect_quad.h"
#include "scene_hooks.h"
#include "vec3f.h"

typedef unsigned int u32;

typedef signed int s32;
typedef unsigned char u8;
typedef float f32;
typedef signed short s16;

typedef struct TexturedRectDraw2dVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} TexturedRectDraw2dVertex;

typedef struct ModelDrawPosedPlainArgs {
    void *field_00;
    void *field_04;
    float field_08;
    float field_0C;
    float field_10;
    int field_14;
    int field_18;
    int field_1C;
    float field_20;
    float field_24;
    float field_28;
} ModelDrawPosedPlainArgs;

typedef struct EffectQuadDrawRender {
    void *texture_00;
    u8 pad_04[0x50];
    Vec3f *positions_54;
    u32 *colors_58;
    s16 *coords_5C;
    s32 count_60;
    f32 translate_x_64;
    f32 translate_y_68;
    f32 translate_z_6C;
    u32 value_70;
    u32 value_74;
    u32 value_78;
    f32 scale_x_7C;
    f32 scale_y_80;
    f32 scale_z_84;
} EffectQuadDrawRender;

typedef struct EffectQuadDrawVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 s;
    f32 t;
    u32 color;
} EffectQuadDrawVertex;

typedef struct Vec3i {
    s32 x;
    s32 y;
    s32 z;
} Vec3i;

typedef struct GridCellStepsPosition {
    f32 x_00;
    u8 pad_04[4];
    f32 z_08;
} GridCellStepsPosition;

typedef struct GridCellStepsState {
    s32 x_00;
    u8 pad_04[4];
    s32 z_08;
} GridCellStepsState;

extern int battle_results_done;

extern double __fabs(double value);
extern void battle_results_run_frame(void);
extern void battle_results_allocate(void);
extern f32 screen_depth_map_range(f32 value);
extern void texcoord_translate_tree(void *object, int first, int second, int mode);
extern void camera_face_matrix_all(void *matrix, s32 x, s32 y, s32 z);
extern s32 fn_8025C6C4(const void *left, const void *right, u32 count);
extern void light_bank1_to_view_space(void);
extern void chunk_cpu_draw_tree_lit_bank1(void *value);
extern void chunk_cpu_draw_tree_plain(void *value);
extern void primitive_textured_strip_3d(void *vertices, s32 count, s32 matrix_id);
extern void light_bank2_to_view_space(void);
extern void primitive_textured_strip_2d(TexturedRectDraw2dVertex *vertices, int count, int mode);
extern float math_signed_sqrt(double value);
extern void render_matrix_rotate_zyx(int index, int x, int y, int z);
extern void render_matrix_scale(int index, float x, float y, float z);
extern void render_matrix_translate(int index, float x, float y, float z);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_texture_bind_by_key(void *resource);
extern s32 render_texture_bind_current_list(s32 index);
extern void render_texture_select_list(void *value);

void vector_set_length(EffectQuadVec* vector, float length);
s32 table_find_fixed_width(const void *base, const void *value, s32 count, s32 width);
s32 decimal_digit_count(s32 value);
s32 decimal_digit_at(s32 value, s32 digits);
void textured_rect_draw_2d(void *resource, u32 color, f32 x, f32 y, f32 depth, f32 width, f32 height, f32 u, f32 v, f32 du, f32 dv);
void bytes_clear(u8 *destination, u32 size);
f32 world_wrapped_distance_falloff(s32 column, s32 row, f32 x, f32 y);
void model_draw_posed_plain(ModelDrawPosedPlainArgs *args);
void model_draw_posed_lit(ModelDrawPosedPlainArgs *args);
void effect_quad_draw(s32 mode, EffectQuadDrawRender *render);
void effect_quad_init(EffectQuad *quad);
void texcoord_scroll_tree(void *object, int first_wide, int second_wide);
void grid_cell_centre(const Vec3f *input, Vec3f *output);
void world_cell_centre_position(const Vec3i* input, Vec3f* output);
s32 grid_cell_steps(GridCellStepsPosition *position, GridCellStepsState *state);
void world_position_to_cell(const Vec3f *input, Vec3i *output);
int battle_results_run_and_poll(void);
void battle_results_begin(void);

/* --- 0x8009009C: rescale a vector to a length --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * vector_set_length: rescale a vector to a length.
 *
 * Game: scales the vector to the length; a zero vector becomes (length, 0, 0).
 * In: vector, length.
 * Out: none.
 * Side effects: writes the vector.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void vector_set_length(EffectQuadVec* vector, float length) {
    float scale;

    if (0.0f == vector->x && 0.0f == vector->y &&
        0.0f == vector->z) {
        vector->x = length;
    } else {
        scale = length / math_signed_sqrt(vector->y * vector->y +
                                     vector->x * vector->x +
                                     vector->z * vector->z);
        vector->x *= scale;
        vector->y *= scale;
        vector->z *= scale;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8009014C: find a value in a table of 1, 2 or 4 byte entries --- */

/*
 * table_find_fixed_width: find a value in a table of 1, 2 or 4 byte entries.
 *
 * Game: compares each entry with the value bytewise.
 * In: table, value pointer, count, width.
 * Out: the index, or -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 table_find_fixed_width(const void *base, const void *value, s32 count, s32 width)
{
    s32 index;
    const u8 *current;

    switch (width) {
    case 1:
        current = (const u8 *)base;
        for (index = 0; index < count; index++) {
            if (fn_8025C6C4(current, value, 1) == 0) {
                return index;
            }
            current += 1;
        }
        break;
    case 2:
        current = (const u8 *)base;
        for (index = 0; index < count; index++) {
            if (fn_8025C6C4(current, value, 2) == 0) {
                return index;
            }
            current += 2;
        }
        break;
    case 4:
        current = (const u8 *)base;
        for (index = 0; index < count; index++) {
            if (fn_8025C6C4(current, value, 4) == 0) {
                return index;
            }
            current += 4;
        }
        break;
    }

    return -1;
}

/* --- 0x80090278: number of decimal digits of a value --- */

/*
 * decimal_digit_count: number of decimal digits of a value.
 *
 * Game: divides by ten until nothing is left, up to 14 digits.
 * In: the value.
 * Out: the count; 0 past 14.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 decimal_digit_count(s32 value)
{
    s32 i;

    for (i = 1; i < 15; i++) {
        value /= 10;
        if (value == 0) {
            return i;
        }
    }

    return 0;
}

/* --- 0x80090378: one decimal digit of a value --- */

static inline s32 decimal_digit_at_body(s32 value, s32 digits)
{
    s32 i;
    s32 divisor;

    divisor = 1;
    i = 0;

    while (i < digits - 1) {
        divisor *= 10;
        i++;
    }
    value = value / divisor;
    value = value % 10;
    return value;
}

/*
 * decimal_digit_at: one decimal digit of a value.
 *
 * Game: digit 1 is the ones, 2 the tens and so on.
 * In: value, place.
 * Out: the digit.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 decimal_digit_at(s32 value, s32 digits)
{
    return decimal_digit_at_body(value, digits);
}

/* --- 0x80090404: draw a textured rectangle on screen --- */

/*
 * textured_rect_draw_2d: draw a textured rectangle on screen.
 *
 * Game: builds four vertices from position, size, depth, texture origin and extent and one colour,
 *   binds the texture and draws the strip.
 * In: texture key, colour, x, y, depth, width, height, u, v, du, dv.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void textured_rect_draw_2d(void *resource, u32 color, f32 x, f32 y, f32 depth,
                 f32 width, f32 height, f32 u, f32 v, f32 du, f32 dv)
{
    TexturedRectDraw2dVertex vertices[4];

    vertices[0].x = x;
    vertices[0].y = y;
    vertices[1].x = x + width;
    vertices[1].y = y;
    vertices[2].x = x;
    vertices[2].y = y + height;
    vertices[3].x = x + width;
    vertices[3].y = y + height;

    depth = screen_depth_map_range(depth);

    vertices[3].z = depth;
    vertices[2].z = depth;
    vertices[1].z = depth;
    vertices[0].z = depth;

    vertices[0].u = u;
    vertices[0].v = v;
    vertices[1].u = u + du;
    vertices[1].v = v;
    vertices[2].u = u;
    vertices[2].v = v + dv;
    vertices[3].u = u + du;
    vertices[3].v = v + dv;

    vertices[3].color = color;
    vertices[2].color = color;
    vertices[1].color = color;
    vertices[0].color = color;

    render_texture_bind_by_key(resource);
    primitive_textured_strip_2d(vertices, 4, 1);
}

/* --- 0x80090518: zero a run of bytes --- */

/*
 * bytes_clear: zero a run of bytes.
 *
 * Game: a byte loop.
 * In: pointer, size.
 * Out: none.
 * Side effects: writes the bytes.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void bytes_clear(u8 *destination, u32 size)
{
    u32 i;

    for (i = 0; i < size; i++) {
        *destination++ = 0;
    }
}

/* --- 0x80090598: falloff with distance on the wrapping world map --- */

#pragma STDC FP_CONTRACT ON /* skies: on */

static inline f32 cell_offset(f32 position, s32 cell)
{
    f32 offset = position - (f32)cell;

    if (offset < 0.0f) {
        offset = -offset;
    }
    return offset;
}

static inline f32 wrapped_offset(f32 offset, f32 period)
{
    if (offset < period - offset) {
        return offset;
    }
    return period - offset;
}

/*
 * world_wrapped_distance_falloff: falloff with distance on the wrapping world map.
 *
 * Game: the distance from a point to a position on the world map, each axis taken the shorter way
 *   round the 16800 by 14400 world, as 1000000 / (1 + distance) squared. The sky colour, fog,
 *   cloud and light changers weight their regions with it.
 * In: column, row (the region's position), x, y.
 * Out: the weight.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 world_wrapped_distance_falloff(s32 column, s32 row, f32 x, f32 y)
{
    f32 dx;
    f32 dy;
    f32 distance;

    dx = cell_offset(x, column);
    dy = cell_offset(y, row);
    dx = wrapped_offset(dx, 16800.0f);
    dy = wrapped_offset(dy, 14400.0f);
    distance = math_signed_sqrt(dx * dx + dy * dy);
    distance = 1.0f + distance;
    return 1000000.0f / (distance * distance);
}

/* --- 0x80090664: draw a model at a position, rotation and scale --- */

/*
 * model_draw_posed_plain: draw a model at a position, rotation and scale.
 *
 * Game: selects the texture list, pushes the matrix, moves the lights to view space, applies the
 *   pose and draws the chunk tree unlit.
 * In: the record: textures, model, position, rotation, scale.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void model_draw_posed_plain(ModelDrawPosedPlainArgs *args)
{
    render_texture_select_list(args->field_00);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_translate(0, args->field_08, args->field_0C, args->field_10);
    render_matrix_rotate_zyx(0, args->field_14, args->field_18, args->field_1C);
    render_matrix_scale(0, args->field_20, args->field_24, args->field_28);
    if (skies_scene_live == 0 ||
        skies_scene_take_chunks(args->field_04, SKIES_SCENE_CHUNKS_PLAIN, __builtin_return_address(0)) == 0) {
        chunk_cpu_draw_tree_plain(args->field_04); /* port: else the scene draws it (decision 0054) */
    }
    render_matrix_pop();
}

/* --- 0x800906E8: draw a lit model at a position, rotation and scale --- */

/*
 * model_draw_posed_lit: draw a lit model at a position, rotation and scale.
 *
 * Game: as model_draw_posed_plain, drawn with light bank 1.
 * In: the record: textures, model, position, rotation, scale.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void model_draw_posed_lit(ModelDrawPosedPlainArgs *args)
{
    render_texture_select_list(args->field_00);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_translate(0, args->field_08, args->field_0C, args->field_10);
    render_matrix_rotate_zyx(0, args->field_14, args->field_18, args->field_1C);
    render_matrix_scale(0, args->field_20, args->field_24, args->field_28);
    if (skies_scene_live == 0 ||
        skies_scene_take_chunks(args->field_04, SKIES_SCENE_CHUNKS_LIT, __builtin_return_address(0)) == 0) {
        chunk_cpu_draw_tree_lit_bank1(args->field_04); /* port: else the scene draws it (decision 0054) */
    }
    render_matrix_pop();
}

/* --- 0x8009076C: draw effect_quad_init's effect quad --- */

/* The 4-vertex quad object initialised by effect_quad_init. */

/* Builds four vertices in the order 0, 3, 1, 2 from the render's positions,
   s16 texture coordinates (scaled by 1/255) and packed colours, binds the
   texture, sets up the draw, applies the translation, either
   camera_face_matrix_all(0, 0, 0, 0) (mode 0) or render_matrix_rotate_zyx with the render's two
   words, and the scale, then
   draws the four vertices. */
void effect_quad_draw(s32 mode, EffectQuadDrawRender *render)
{
    u32 order[4] = {0, 3, 1, 2};
    EffectQuadDrawVertex vertices[4];
    s32 i;
    EffectQuadDrawVertex *vertex;

    vertex = vertices;
    for (i = 0; i < 4; i++) {
        u32 index = order[i];

        vertex->x = render->positions_54[index].x;
        vertex->y = render->positions_54[index].y;
        vertex->z = render->positions_54[index].z;
        vertex->s = 0.003921569f * render->coords_5C[index * 2];
        vertex->t = 0.003921569f * render->coords_5C[index * 2 + 1];
        vertex->color = render->colors_58[index];
        vertex++;
    }
    render_texture_select_list(render->texture_00);
    render_texture_bind_current_list(0);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_translate(0, render->translate_x_64, render->translate_y_68, render->translate_z_6C);
    if (mode == 0) {
        camera_face_matrix_all(0, 0, 0, 0);
    } else {
        render_matrix_rotate_zyx(0, render->value_74, render->value_74, render->value_78);
    }
    render_matrix_scale(0, render->scale_x_7C, render->scale_y_80, render->scale_z_84);
    primitive_textured_strip_3d(vertices, 4, 1);
    render_matrix_pop();
}

/* --- 0x8009090C: initialise an effect quad --- */

/*
 * Departure from the decomp: the quad is a
 * host record whose texture list (+0x00) is an 8-byte host pointer, as effect_quad_draw,
 * which draws it, and the creators that store the texture after this call
 * (field_ripple_task, fld_moon2_task) declare it (effect_quad.h). The decomp's view gave that
 * word 4 bytes, so it put the inline vertices at host +0x04 and pointed the vertex
 * pointer there: the creator's 8-byte texture store then overwrote vertex 0's x with
 * the pointer's high half, which effect_quad_draw drew. Here the inline arrays start at
 * host +0x08, past the pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Clears the rotation words, sets a unit scale, points the vertex, colour and
 * coordinate pointers at the quad's own arrays with a count of 4, and fills them with
 * the unit square (-1 .. 1 in x and y at z 0), texture coordinates 0 .. 0x100 and
 * opaque white.
 */

void effect_quad_init(EffectQuad *quad) {
    quad->rotation_70 = 0;
    quad->rotation_74 = 0;
    quad->rotation_78 = 0;
    quad->scale_7C.x = 1.0f;
    quad->scale_7C.y = 1.0f;
    quad->scale_7C.z = 1.0f;
    quad->positions_54 = quad->positions_04;
    quad->colors_58 = quad->colors_34;
    quad->coords_5C = quad->coords_44;
    quad->count_60 = 4;
    quad->positions_54[0].x = -1.0f;
    quad->positions_54[0].y = -1.0f;
    quad->positions_54[1].x = 1.0f;
    quad->positions_54[1].y = -1.0f;
    quad->positions_54[2].x = 1.0f;
    quad->positions_54[2].y = 1.0f;
    quad->positions_54[3].x = -1.0f;
    quad->positions_54[3].y = 1.0f;
    quad->coords_5C[0].s = 0;
    quad->coords_5C[0].t = 0;
    quad->coords_5C[1].s = 0x100;
    quad->coords_5C[1].t = 0;
    quad->coords_5C[2].s = 0x100;
    quad->coords_5C[2].t = 0x100;
    quad->coords_5C[3].s = 0;
    quad->coords_5C[3].t = 0x100;
    quad->positions_54[0].z = 0.0f;
    quad->colors_58[0] = 0xFFFFFFFF;
    quad->positions_54[1].z = 0.0f;
    quad->colors_58[1] = 0xFFFFFFFF;
    quad->positions_54[2].z = 0.0f;
    quad->colors_58[2] = 0xFFFFFFFF;
    quad->positions_54[3].z = 0.0f;
    quad->colors_58[3] = 0xFFFFFFFF;
}

/* --- 0x80090A20: scroll a model's texture coordinates --- */

/*
 * texcoord_scroll_tree: scroll a model's texture coordinates.
 *
 * Game: calls texcoord_translate_tree with the mode that fits which of the two steps are nonzero
 *   (u only, v only, both); nothing when both are 0.
 * In: model, u step, v step.
 * Out: none.
 * Side effects: rewrites the texture coordinates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void texcoord_scroll_tree(void *object, int first_wide, int second_wide)
{ s16 first = (s16)first_wide; s16 second = (s16)second_wide; /* skies: narrowed on entry, as on PowerPC */
    if (first != 0 && second != 0) {
        texcoord_translate_tree(object, first, second, 2);
    } else if (first != 0) {
        texcoord_translate_tree(object, first, second, 0);
    } else if (second != 0) {
        texcoord_translate_tree(object, first, second, 1);
    }
}

/* --- 0x80090A7C: centre of a 2400-unit grid cell --- */

void grid_cell_centre(const Vec3f *input, Vec3f *output)
{
    s32 column;
    s32 row;

    column = (s32)((8400.0f - input->x) / 2400.0f);
    row = (s32)((7200.0f - input->z) / 2400.0f);
    output->x = 8400.0f + ((f32)(s32)(-(2400.0f * (f32)column)) - 1200.0f);
    output->y = 0.0f;
    output->z = 7200.0f + ((f32)(s32)(-(2400.0f * (f32)row)) - 1200.0f);
}

/* --- 0x80090B68: world position of a world map cell's centre --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * world_cell_centre_position: world position of a world map cell's centre.
 *
 * Game: x and z from the cell's column and row (2400 units a cell, counted down from the map's far
 *   corner); y 0.
 * In: cell, output position.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_cell_centre_position(const Vec3i* input, Vec3f* output)
{
    output->x =
        8400.0f + 2400.0f * -(f32)input->x - 1200.0f;
    output->y = 0.0f;
    output->z =
        7200.0f + 2400.0f * -(f32)input->z - 1200.0f;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80090BE4: grid cell steps of a position --- */

s32 grid_cell_steps(GridCellStepsPosition *position, GridCellStepsState *state)
{
    s32 x;
    s32 z;
    f32 absolute;

    x = state->x_00 - (s32)((8400.0f - position->x_00) / 2400.0f);
    z = (s32)((7200.0f - position->z_08) / 2400.0f);
    state->x_00 = x;

    if (state->x_00 <= -6) {
        state->x_00 = 1;
    } else if (state->x_00 >= 6) {
        state->x_00 = -1;
    }

    state->z_08 -= z;
    if (state->z_08 <= -5) {
        state->z_08 = 1;
    } else if (state->z_08 >= 5) {
        state->z_08 = -1;
    }

    if (state->x_00 == 0 && state->z_08 == 0) {
        return 0x43;
    }

    absolute = __fabs((f32)state->x_00);
    if (absolute <= 1.0f) {
        absolute = __fabs((f32)state->z_08);
        if (absolute <= 1.0f) {
            return 0x41;
        }
    }

    return 0x4E;
}

/* --- 0x80090D20: world map cell of a world position --- */

/*
 * world_position_to_cell: world map cell of a world position.
 *
 * Game: the inverse of world_cell_centre_position, truncating.
 * In: position, output cell.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_position_to_cell(const Vec3f *input, Vec3i *output)
{
    output->x = (s32)((8400.0f - input->x) / 2400.0f);
    output->y = 0;
    output->z = (s32)((7200.0f - input->z) / 2400.0f);
}

/* --- 0x80090D78: run the battle results screen for a frame --- */

/*
 * battle_results_run_and_poll: run the battle results screen for a frame.
 *
 * Game: calls battle_results_run_frame and reports whether the screen has finished.
 * In: none.
 * Out: the done flag (battle_results_done).
 * Side effects: as battle_results_run_frame.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int battle_results_run_and_poll(void) {
    battle_results_run_frame();
    return battle_results_done;
}

/* --- 0x80090D9C: start the battle results screen --- */

/*
 * battle_results_begin: start the battle results screen.
 *
 * Game: forwards to battle_results_allocate.
 * In: none.
 * Out: none.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_begin(void) {
    battle_results_allocate();
}
