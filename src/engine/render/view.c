/*
 * view: the projection, and loading it for a draw.
 *
 * The camera's projection is kept as two records. ProjectionState (projection_state) is the
 * screen side: the distance to the projection plane (from the field of view and the
 * screen width), the aspect scales, the centre, and the scale products and their
 * inverses. ClipState (view_frustum) is the frustum: near and far, and the screen
 * bounds relative to the centre. Each setter updates its part and rebuilds the 3D
 * projection matrix (model_projection) with the SDK's frustum routine (fn_80239270).
 *
 * The second half loads matrices into the hardware before a draw. Two words remember
 * what is loaded so that a repeat is skipped: loaded_projection for the projection (0 the 2D
 * screen projection, 1 the 3D one, 2 the 3D one rebuilt and not yet loaded) and
 * loaded_position_matrix for the position matrix (0 the 2D one, 1 the current matrix, 2 to 4 the
 * other loaders here, 5 the current matrix changed; matrix.c sets 5).
 *
 * The matrices sit together from projection_2d: the 2D projection, then at +0x40 the 3D
 * projection (model_projection), +0x80 screen_texture_base_matrix, +0xB0 a scratch inverse, +0xE0
 * projected_texture_matrix, and position_matrix_2d, the 2D position matrix. view_load_projection_lit reaches them from
 * the block's base, as retail does.
 *
 * The functions are in retail address order (0x80299188 to 0x802993C8, then 0x8029C8A0
 * to 0x8029CB74) and still carry their address names.
 */

#include "render_state.h"

typedef signed short s16;
typedef signed int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;

typedef f32 Matrix34[3][4];
typedef f32 Matrix44[4][4];

extern unsigned char projection_2d[];
extern f32 model_projection[4][4];
extern Matrix34 screen_texture_base_matrix;
extern unsigned char projected_texture_matrix[];
extern unsigned char position_matrix_2d[];
extern unsigned char identity_matrix[];  /* identity */
extern void *matrix_stack_top;            /* the current matrix (matrix.c) */
extern s32 loaded_projection;
extern s32 loaded_position_matrix;

extern void fn_80238B2C(void *source, void *destination);
extern void fn_80238B60(void *left, void *right, void *out);
extern void fn_80238C2C(void *destination, void *source);
extern void fn_80238C7C(void *source, void *destination);
extern void fn_80239270(f32 matrix[4][4], f32 top, f32 bottom, f32 left, f32 right, f32 near, f32 far);
extern void fn_8023930C(Matrix44 out, f32 top, f32 bottom, f32 left, f32 right, f32 near, f32 far);
extern void fn_8024E6DC(s32 value);
extern void fn_80251F8C(void *state, s32 value);
extern void fn_80252100(void *resource, s32 mode);
extern void fn_80252150(void *resource, s32 mode);
extern void fn_802521A0(s32 mode);
extern void fn_802521D8(void *state, s32 duration, s32 value);
extern f32 render_math_angle_function(s32 angle);
extern void primitive_apply_pipeline_preset(s32 preset, s32 enabled);
/* --cutscene-bars (src/features/graphics/widescreen.c). */
extern const ProjectionState *skies_widescreen_framed(const ProjectionState *camera, ProjectionState *framed);
extern void skies_widescreen_field_of_view(void);
/* One far plane for the world map's depth under the real clouds (src/features/graphics/real_clouds.cpp). The culling keeps the game's. */
extern f32 skies_depth_far(f32 far);
/* How far the world map's things are drawn with --weather (src/features/worldmap/weather.cpp). */
extern f32 skies_weather_far(f32 far);

/* --- 0x80299188: set the near and far planes --- */

static inline f32 scaled(f32 depth, f32 extent, f32 scale)
{
    return depth * (extent * scale);
}

/*
 * Clamps the near/far planes to at most -1, stores the negated planes and builds the projection
 * matrix model_projection from the frustum extents in view_frustum scaled by projection_state.
 * Port (--weather): the world map's 1,200 units become about twice that (skies_weather_far).
 */
void view_set_near_far(f32 near, f32 far)
{
    f32 depth;
    f32 top;
    f32 bottom;
    f32 left;
    f32 right;

    far = skies_weather_far(far);
    if (near > -1.0f) {
        near = -1.0f;
    }
    if (far > -1.0f) {
        far = -1.0f;
    }
    view_frustum.far_distance = -far;
    view_frustum.near_distance = -near;
    depth = -(double)near;
    top = scaled(depth, view_frustum.top, projection_state.inverse_y);
    bottom = scaled(depth, view_frustum.bottom, projection_state.inverse_y);
    left = scaled(depth, view_frustum.left, projection_state.inverse_x);
    right = scaled(depth, view_frustum.right, projection_state.inverse_x);
    fn_80239270(model_projection, top, bottom, left, right, depth, skies_depth_far(-far));
    loaded_projection = 2;
}

/* --- 0x80299238: set the aspect scales --- */

void view_set_aspect_scales(f32 width, f32 height)
{
    projection_state.aspect_y = height;
    projection_state.aspect_x = width;
    projection_state.aspect = height / width;
    projection_state.scale_x = projection_state.aspect_x * projection_state.distance;
    projection_state.scale_y = -(projection_state.aspect_y * projection_state.distance);
    projection_state.inverse_x = 1.0f / projection_state.scale_x;
    projection_state.inverse_y = 1.0f / projection_state.scale_y;
    fn_80239270(model_projection,
                view_frustum.near_distance * (view_frustum.top * projection_state.inverse_y),
                view_frustum.near_distance * (view_frustum.bottom * projection_state.inverse_y),
                view_frustum.near_distance * (view_frustum.left * projection_state.inverse_x),
                view_frustum.near_distance * (view_frustum.right * projection_state.inverse_x),
                view_frustum.near_distance, skies_depth_far(view_frustum.far_distance));
    loaded_projection = 2;
}

/* --- 0x802992F8: set the field of view --- */

void view_set_field_of_view(s32 angle)
{
    projection_state.distance = projection_state.width / (2.0f * render_math_angle_function(angle / 2));
    projection_state.scale_x = projection_state.aspect_x * projection_state.distance;
    projection_state.inverse_x = 1.0f / projection_state.scale_x;
    projection_state.scale_y = -(projection_state.aspect_y * projection_state.distance);
    projection_state.inverse_y = 1.0f / projection_state.scale_y;
    fn_80239270(model_projection,
                view_frustum.near_distance * (view_frustum.top * projection_state.inverse_y),
                view_frustum.near_distance * (view_frustum.bottom * projection_state.inverse_y),
                view_frustum.near_distance * (view_frustum.left * projection_state.inverse_x),
                view_frustum.near_distance * (view_frustum.right * projection_state.inverse_x),
                view_frustum.near_distance, skies_depth_far(view_frustum.far_distance));
    loaded_projection = 2;
    /* Port: --cutscene-bars (src/features/graphics/widescreen.c): a listed cutscene shot
     * is zoomed in from this distance too. */
    skies_widescreen_field_of_view();
}

/* --- 0x802993C8: set the projection's distance and centre --- */

/*
 * view_set_projection_centre: set the projection's distance and centre.
 * Game: every camera's projection change (camera.c hands it camera_projection) and the
 *   renderer's 3D projection with it.
 * In: camera: its distance, center_x and center_y. Reads the aspect scales
 *   (projection_state), the frustum's screen bounds and near and far planes (view_frustum).
 * Out: nothing.
 * Side effects: copies the distance and centre into projection_state and recomputes its
 *   scales and their inverses; sets the frustum's sides (view_frustum right, left,
 *   bottom, top) to the bounds relative to the centre; rebuilds the 3D projection
 *   model_projection from them (fn_80239270) and marks it for loading (loaded_projection = 2).
 *   Given projection_state itself it changes only what follows from the bounds, which is
 *   how --widescreen widens the view (src/features/graphics/widescreen.c).
 *   Port: with --widescreen, a listed cutscene shot's zoom (skies_widescreen_framed) changes
 *   the distance and centre it takes.
 * Confirmed: read from code; the view culling (cull_test_bounding_sphere) takes the same sides.
 */
void view_set_projection_centre(ProjectionState *camera_given)
{
    ProjectionState framed;
    /* Port: --cutscene-bars (src/features/graphics/widescreen.c): a listed cutscene shot
     * is zoomed in, so a wide frame stops where its set does. */
    const ProjectionState *camera = skies_widescreen_framed(camera_given, &framed);

    projection_state.distance = camera->distance;
    projection_state.center_x = camera->center_x;
    projection_state.center_y = camera->center_y;
    projection_state.scale_x = projection_state.aspect_x * projection_state.distance;
    projection_state.scale_y = -(projection_state.aspect_y * projection_state.distance);
    projection_state.inverse_x = 1.0f / projection_state.scale_x;
    projection_state.inverse_y = 1.0f / projection_state.scale_y;
    view_frustum.right = view_frustum.bound_right - projection_state.center_x;
    view_frustum.left = view_frustum.bound_left - projection_state.center_x;
    view_frustum.bottom = view_frustum.bound_bottom - projection_state.center_y;
    view_frustum.top = view_frustum.bound_top - projection_state.center_y;
    fn_80239270(model_projection,
                view_frustum.near_distance * (view_frustum.top * projection_state.inverse_y),
                view_frustum.near_distance * (view_frustum.bottom * projection_state.inverse_y),
                view_frustum.near_distance * (view_frustum.left * projection_state.inverse_x),
                view_frustum.near_distance * (view_frustum.right * projection_state.inverse_x),
                view_frustum.near_distance, skies_depth_far(view_frustum.far_distance));
    loaded_projection = 2;
}

/* --- 0x8029C8A0: load the 3D projection with no model matrix, for lit drawing --- */

void view_load_projection_lit_no_model(void) {
    primitive_apply_pipeline_preset(7, 1);

    if (loaded_projection != 1) {
        fn_80251F8C(model_projection, 0);
        loaded_projection = 1;
    }

    if (loaded_position_matrix != 4) {
        fn_80252100(identity_matrix, 3);
        fn_80252150(identity_matrix, 3);
        fn_802521D8(projected_texture_matrix, 30, 0);
        fn_802521A0(3);
        loaded_position_matrix = 4;
    }
}

/* --- 0x8029C93C: load the 3D projection with no model matrix --- */

void view_load_projection_no_model(void) {
    if (loaded_projection != 1) {
        fn_80251F8C(model_projection, 0);
        loaded_projection = 1;
    }

    if (loaded_position_matrix != 3) {
        fn_80252100(identity_matrix, 6);
        fn_802521A0(6);
        fn_8024E6DC(0);
        loaded_position_matrix = 3;
    }
}

/* --- 0x8029C9B0: load the texture matrix for screen-projected coordinates --- */

void view_load_screen_texture_matrix(s32 mode) {
    Matrix34 matrix;
    Matrix44 projection;
    f32 horizontal;
    f32 vertical;

    switch (mode) {
    case 0:
        break;
    case 1:
        fn_80238B2C(matrix_stack_top, matrix);

        horizontal = 0.5f * projection_state.width;
        vertical = 0.5f * projection_state.height;
        fn_8023930C(projection, vertical, -vertical,
                    -horizontal, horizontal,
                    view_frustum.near_distance, view_frustum.far_distance);

        fn_80238B60(projection, matrix, matrix);
        fn_80238B60(screen_texture_base_matrix, matrix, matrix);
        fn_802521D8(matrix, 30, 1);
        break;
    }
}

/* --- 0x8029CA58: load the 3D projection and the current matrix, for lit drawing --- */

void view_load_projection_lit(void) {
    unsigned char matrix[0x30];
    unsigned char *base = projection_2d;

    primitive_apply_pipeline_preset(7, 1);

    if (loaded_projection != 1) {
        fn_80251F8C(base + 0x40, 0);
        loaded_projection = 1;
    }

    if (loaded_position_matrix != 2) {
        fn_80252100(matrix_stack_top, 3);
        fn_80238C7C(matrix_stack_top, base + 0xB0);
        fn_80238C2C(base + 0xB0, base + 0xB0);
        fn_80252150(base + 0xB0, 3);
        fn_80238B60(base + 0xE0, base + 0xB0, matrix);
        fn_802521D8(matrix, 30, 0);
        fn_802521A0(3);
        loaded_position_matrix = 2;
    }
}

/* --- 0x8029CB1C: load the 3D projection and the current matrix --- */

void view_load_projection(void) {
    fn_80251F8C(model_projection, 0);
    loaded_projection = 1;
    fn_80252100(matrix_stack_top, 3);
    fn_802521A0(3);
    fn_8024E6DC(0);
    loaded_position_matrix = 1;
}

/* --- 0x8029CB74: load the 2D screen projection --- */

void view_load_screen_projection(void) {
    fn_80251F8C(projection_2d, 1);
    loaded_projection = 0;
    fn_80252100(position_matrix_2d, 0);
    fn_802521A0(0);
    fn_8024E6DC(0);
    loaded_position_matrix = 0;
}
