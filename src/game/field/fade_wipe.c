/*
 * fade_wipe: Eff_FadeWipe, the data actor and Eff_ScreenFX1.
 */

#include <stdarg.h>
#include <stdio.h>
#include "guest.h"
#include "screen_fx.h"
#include "render_state.h"
#include "vec3f.h"
#include "field_actor.h"
#include "field_puzzle_message_block.h"
#include "coloured_vertex.h"
#include "widescreen_pin.h" /* skies_widescreen_margin */

typedef signed int s32;

typedef float f32;
typedef signed short s16;
typedef unsigned char u8;
typedef unsigned int u32;
typedef signed char s8;
typedef int s32;
typedef unsigned short u16;
typedef double f64;

typedef struct BsplinePoint2dVec2f {
    f32 x;
    f32 y;
} BsplinePoint2dVec2f;

typedef struct FadeWipeBuildParamsView {
    f32 depth_00;
    u32 fog_04;
    u32 width_08;
    u32 height_0C;
    u32 clip_10;
    s32 left_14;
    s32 top_18;
} FadeWipeBuildParamsView;

typedef struct FadeWipeBuildParamsFrame {
    u8 pad_00[0x24];
    u32 enabled_24;
    u32 mode_28;
    u32 blend_2C;
    s32 first_30;
    s32 second_34;
    FadeWipeBuildParamsView view_38;
} FadeWipeBuildParamsFrame;

typedef struct FadeWipeBuildParamsLink {
    u8 pad_00[0x10];
    unsigned int frame_10 /* guest address: FadeWipeBuildParamsFrame * */;
} FadeWipeBuildParamsLink;

typedef struct FadeWipeBuildParamsParams {
    u32 flags_00;
    s32 field_04;
    s32 first_08;
    s32 second_0C;
    f32 x_10;
    f32 width_14;
    f32 height_18;
    f32 far_1C;
    f32 depth_20;
    s16 left_24;
    s16 top_26;
    f32 field_28;
    f32 field_2C;
    f32 screen_width_30;
    f32 screen_height_34;
} FadeWipeBuildParamsParams;

typedef struct FadeWipeTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 timer_1B;
    u8 pad_1C[0x24 - 0x1C];
    FieldActor *owner_24;
} FadeWipeTaskTask;

typedef struct FadeWipeTaskNode {
    u8 pad_00[0x24];
    FieldPuzzleMessageBlock *data_24;
} FadeWipeTaskNode;

typedef struct FadeWipeTaskSub {
    u8 pad_000[0x1A0];
    s32 field_1A0;
} FadeWipeTaskSub;

typedef struct FadeWipeResetQuadRecord {
    u8 pad_00[0x20];
    f32 field_20;
    u8 pad_24[0x14];
    f32 field_38;
    f32 field_3C;
    f32 field_40;
    f32 field_44;
    f32 field_48;
    u32 field_4C;
    f32 field_50;
    f32 field_54;
    f32 field_58;
    f32 field_5C;
    f32 field_60;
    u32 field_64;
    f32 field_68;
    f32 field_6C;
    f32 field_70;
    f32 field_74;
    f32 field_78;
    u32 field_7C;
    f32 field_80;
    f32 field_84;
    f32 field_88;
    f32 field_8C;
    f32 field_90;
    u32 field_94;
} FadeWipeResetQuadRecord;

typedef struct FadeWipeUpdateBoundsData {
    u32 flags_00;
    s32 width_04;
    u8 pad_08[4];
    s32 height_0C;
    u8 resource_10[0x18];
    f32 field_28;
    f32 field_2C;
    f32 field_30;
    f32 field_34;
    f32 field_38;
    f32 field_3C;
    u8 pad_40[0x10];
    f32 field_50;
    f32 field_54;
    u8 pad_58[0x10];
    f32 field_68;
    f32 field_6C;
    u8 pad_70[0x10];
    f32 field_80;
    f32 field_84;
} FadeWipeUpdateBoundsData;

typedef struct FadeWipeDrawData {
    u32 flags_00;
    s32 frame_04;
    s32 timer_08;
    s32 limit_0C;
    u8 resource_10[0x14];
    s16 width_24;
    s16 height_26;
    u8 pad_28[0x10];
    u8 vertices_38[0x14];
    u32 color_4C;
    u8 pad_50[0x14];
    u32 color_64;
    u8 pad_68[0x14];
    u32 color_7C;
    u8 pad_80[0x14];
    u32 color_94;
} FadeWipeDrawData;

typedef struct FadeWipeDrawOwner {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    FadeWipeDrawData *data_24;
} FadeWipeDrawOwner;

typedef struct FadeWipeDrawContext {
    u32 words[10];
} FadeWipeDrawContext;

typedef struct FadeWipeDrawStepObj {
    char pad_00[0x18];
    u8 flags_18;
} FadeWipeDrawStepObj;

typedef struct LightLocusBuildParamsInput {
    u8 pad_00[0x24];
    u32 resource_24;
    u32 resource_28;
    f32 vec_2C[3];
    u32 flag_38;
    u32 flag_3C;
    u32 flag_40;
    s32 value_44;
    s32 value_48;
    s32 value_4C;
    s32 value_50;
    s32 value_54;
    s32 value_58;
    s32 value_5C;
    s32 value_60;
    s32 value_64;
    s32 value_68;
    s32 value_6C;
    s32 value_70;
    u32 flag_74;
    f32 value_78;
    u32 flag_7C;
} LightLocusBuildParamsInput;

typedef struct LightLocusBuildParamsHolder {
    u8 pad_00[0x10];
    unsigned int input_10 /* guest address: LightLocusBuildParamsInput * */;
} LightLocusBuildParamsHolder;

typedef struct LightLocusBuildParamsOwner {
    u8 pad_000[0x17A];
    u16 value_17A;
    u8 pad_17C[0x1C8 - 0x17C];
    unsigned int holder_1C8 /* guest address: LightLocusBuildParamsHolder * */;
    u8 pad_1CC[0x1DC - 0x1CC];
    s32 value_1DC;
} LightLocusBuildParamsOwner;

typedef struct LightLocusBuildParamsOutput {
    u32 flags_00;
    u16 value_04;
    u16 value_06;
    u16 value_08;
    u16 value_0A;
    u8 value_0C;
    u8 value_0D;
    u8 value_0E;
    u8 value_0F;
    u8 value_10;
    u8 value_11;
    u8 value_12;
    u8 value_13;
    f32 value_14;
} LightLocusBuildParamsOutput;

typedef struct Mtx44 { f32 m[4][4]; } Mtx44;

typedef struct TrailData {
    u32 flags_00;
    u16 width_04;
    u16 point_count_06;
    s16 context_07_08;
    s16 context_08_0a;
    u8 start_a_0c, start_r_0d, start_g_0e, start_b_0f;
    u8 end_a_10, end_r_11, end_g_12, end_b_13;
    f32 depth_14;
    Vec3f *position_18;
    BsplinePoint2dVec2f current_1c;
    BsplinePoint2dVec2f *points_24;
    Vec3f *world_points_28;
    f32 previous_length_2c;
} TrailData;

typedef struct QuadStrip {
    BsplinePoint2dVec2f *points;
    u32 *colors;
} QuadStrip;

typedef struct Task { u8 pad_00[0x19]; u8 state_19; } Task;

typedef struct ActiveSub {
    u8 pad_000[4];
    unsigned int task_004 /* guest address: Task * */;
    u8 pad_008[0x1a0 - 8];
    s32 mode_1a0;
} ActiveSub;

typedef struct LightLocusTaskOwner LightLocusTaskOwner;
typedef struct LightLocusTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 timer_1B;
    u8 pad_1C[0x24 - 0x1C];
    LightLocusTaskOwner *owner_24;
} LightLocusTaskTask;

typedef struct LightLocusTaskClock {
    u32 frame_00;
} LightLocusTaskClock;

typedef struct LightLocusTaskClockHolder {
    u8 pad_00[0x10];
    GuestPtr clock_10;
} LightLocusTaskClockHolder;

typedef struct LightLocusTaskSub {
    u8 pad_000[0x1A0];
    u32 field_1A0;
} LightLocusTaskSub;

typedef struct LightLocusTaskData {
    u32 flags_00;
    u16 value_04;
    u16 value_06;
    u16 value_08;
    u16 value_0A;
    u8 value_0C;
    u8 value_0D;
    u8 value_0E;
    u8 value_0F;
    u8 value_10;
    u8 value_11;
    u8 value_12;
    u8 value_13;
    float value_14;
    void *position_18;
    float current_1C[2];
    void *field_24;
    void *field_28;
    float previous_length_2C;
} LightLocusTaskData;

typedef struct LightLocusTaskOwner {
    u8 pad_000[0x1C8];
    GuestPtr clock_holder_1C8;
    u8 pad_1CC[0x1D8 - 0x1CC];
    GuestPtr sub_1D8;
    u8 pad_1DC[0x1FA - 0x1DC];
    s8 byte_1FA;
    u8 pad_1FB[0x25C - 0x1FB];
    GuestPtr data_25C;
    u8 pad_260[0x26C - 0x260];
    u8 byte_26C;
} LightLocusTaskOwner;

typedef ScreenFxRecord ScreenEffectSnapshotParamsData;

typedef struct ScreenEffectSnapshotParamsClock {
    u8 pad_00[0x24];
    u32 frame_24;
    u32 frame_28;
    u32 count_2C;
    float scale_30;
    float scale_34;
    u32 flag_38;
    u32 flag_3C;
    u32 color_40;
    u32 color_44;
    u32 color_48;
    u32 color_4C;
    u32 flag_50;
    u32 value_54;
    u32 value_58;
    u32 flag_5C;
} ScreenEffectSnapshotParamsClock;

typedef struct ScreenEffectSnapshotParamsOwner {
    u8 pad_000[0x1C8];
    GuestPtr clock_holder_1C8;
} ScreenEffectSnapshotParamsOwner;

typedef struct ScreenFx1HandlerOwner ScreenFx1HandlerOwner;
typedef struct ScreenFx1HandlerTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 timer_1B;
    u8 pad_1C[0x24 - 0x1C];
    ScreenFx1HandlerOwner *owner_24;
} ScreenFx1HandlerTask;

typedef struct ScreenFx1HandlerClockHolder {
    u8 pad_00[0x10];
    unsigned int clock_10 /* guest address: LightLocusTaskClock * */;
} ScreenFx1HandlerClockHolder;

typedef struct ScreenFx1HandlerOwner {
    u8 pad_000[0x1C8];
    unsigned int clock_holder_1C8 /* guest address: ScreenFx1HandlerClockHolder * */;
    u8 pad_1CC[0x1D8 - 0x1CC];
    unsigned int sub_1D8 /* guest address: LightLocusTaskSub * */;
    u8 pad_1DC[0x1FA - 0x1DC];
    s8 byte_1FA;
    u8 pad_1FB[0x25C - 0x1FB];
    unsigned int data_25C /* guest address: ScreenFx1HandlerData * */;
    u8 pad_260[0x264 - 0x260];
    unsigned int node_264 /* guest address: ScreenFx1HandlerNode * */;
    u8 pad_268[0x26C - 0x268];
    u8 byte_26C;
} ScreenFx1HandlerOwner;

typedef struct ScreenFx1HandlerData {
    u32 field_00;
    u32 field_04;
    u8 pad_08[0x90 - 0x08];
} ScreenFx1HandlerData;

typedef struct ScreenFx1HandlerNode {
    u8 pad_00[0x24];
    ScreenFx1HandlerData *data_24;
    ScreenFx1HandlerOwner *owner_28;
    ScreenFx1HandlerTask *task_2C;
} ScreenFx1HandlerNode;

typedef struct ScreenFx1OverlayStepVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} ScreenFx1OverlayStepVertex;

typedef struct ScreenFx1OverlayStepSource {
    u8 pad_00[0x19];
    u8 kind_19;
} ScreenFx1OverlayStepSource;

typedef struct ScreenFx1OverlayStepOwner {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    ScreenEffectSnapshotParamsData *data_24;
    u8 pad_28[0x04];
    ScreenFx1OverlayStepSource *source_2C;
} ScreenFx1OverlayStepOwner;

typedef struct ScreenFx1DrawCaptureVertex {
    float x, y, z, u, v;
    u32 color;
} ScreenFx1DrawCaptureVertex;

typedef struct ScreenFx1DrawCaptureTask {
    unsigned char fields_00[0x24];
    ScreenEffectSnapshotParamsData *data;
} ScreenFx1DrawCaptureTask;

typedef struct FieldQuadsSortAndDrawVertex {
    Vec3f position;
    u8 pad_0C[8];
    u32 color_14;
} FieldQuadsSortAndDrawVertex;

typedef struct FieldQuadsSortAndDrawEntry {
    FieldQuadsSortAndDrawVertex vertices[4];
    void *source_60;
} FieldQuadsSortAndDrawEntry;

_Static_assert(__builtin_offsetof(LightLocusTaskTask, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(LightLocusTaskTask, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(LightLocusTaskData, position_18) == 0x18, "trail position at +0x18 (light_locus_draw_trail)");
_Static_assert(__builtin_offsetof(LightLocusTaskData, field_24) == 0x28, "trail points at host +0x28 (light_locus_draw_trail points_24)");
_Static_assert(__builtin_offsetof(LightLocusTaskData, field_28) == 0x30, "trail world points at host +0x30 (light_locus_draw_trail world_points_28)");
_Static_assert(sizeof(LightLocusTaskData) == 0x40, "the trail data is 0x40 host bytes (retail 0x30)");
_Static_assert(__builtin_offsetof(LightLocusTaskOwner, clock_holder_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(LightLocusTaskOwner, sub_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(LightLocusTaskOwner, data_25C) == 0x25C, "actor trail data slot is retail +0x25C");
_Static_assert(__builtin_offsetof(LightLocusTaskOwner, byte_26C) == 0x26C, "actor busy byte is retail +0x26C");
_Static_assert(__builtin_offsetof(struct LightLocusTaskClockHolder, clock_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(struct ScreenEffectSnapshotParamsOwner, clock_holder_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(struct ScreenEffectSnapshotParamsOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScreenFx1OverlayStepOwner, data_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ScreenFx1OverlayStepOwner, source_2C) == 0x38, "task slot 2 is host +0x38 (task.h)");
_Static_assert(__builtin_offsetof(ScreenFx1DrawCaptureTask, data) == 0x28, "task slot 0 is host +0x28 (task.h)");

extern s16 snapshot_grid_sizes[];
extern ColouredVertex field_quad_vertices[];
extern u8 field_quad_sort_swap[];
extern void *fade_wipe_node;
extern s32 fade_wipe_drawing;
extern FieldQuadsSortAndDrawEntry *streak_quads;
extern s32 streak_quad_count;
extern void *task_layer6;
extern const f32 text_draw_depth;
extern const char debug_line_separators[];

extern void effect_blend_mode_apply(FadeWipeDrawContext *context, s32 mode, u8 *value);
extern f32 bspline_basis(f32 position, s32 index, s32 degree, void *knots, void *weights);
extern s32 script_actor_step(FieldActor *owner);
extern void script_handler_install(FieldActor *owner, s32 id, void (*callback)(void));
extern void actor_script_state_free(FieldActor *owner);
extern s32 actor_script_state_create(LightLocusTaskTask *task);
extern FieldActor *actor_script_target(FieldActor *owner);
extern void *actor_find_by_id(u16 value);
extern void pose_link_end(void *model);
extern void pose_link_start(void *resource, u32 value0, u32 value1, f32 *vector, f32 *converted);
extern s32 draw_context_pop(s32 mode);
extern void draw_context_push(FadeWipeDrawContext *context);
extern void draw_context_init_default(FadeWipeDrawContext *context);
extern f32 screen_depth_map_range(f32 depth);
extern void viewport_unproject_point(Vec3f *out, f32 x, f32 y, f32 z);
extern void arena_free_list0(void *resource);
extern FieldPuzzleMessageBlock *arena_allocate_counted_list0(s32 heap, s32 size);
extern FadeWipeTaskNode *task_create_payload_after_parent(void *allocator, void *callback, s32 size);
extern void capture_copy_frame(void);
extern void *texture_cache_create_empty(int, int, int, int);
extern int texture_cache_next_serial(void);
extern void fn_8024E020(void);
extern void fn_8024E228(u16 x, u16 y, u32 *out);
extern s32 fn_8025A1A4(f32 value);
extern char *fn_8025EDDC(char *string, const char *delimiters);
extern void light_bank1_to_view_space(void);
extern void primitive_coloured_strip_3d(void *buffer, s32 count, s32 mode);
extern void primitive_textured_strip_3d(void *entries, s32 count, s32 mode);
extern void light_bank2_to_view_space(void);
extern void debug_text_set_glyph_size(s32 value);
extern void primitive_coloured_strip_2d(ColouredVertex *vertices, s32 count, s32 mode);
extern void primitive_textured_strip_2d(void *vertices, s32 count, s32 mode);
extern f32 math_signed_sqrt(f64 value);
extern void render_matrix_transform_direction(Mtx44 *matrix, const Vec3f *input, Vec3f *output);
extern void render_matrix_copy_current_out(Mtx44 *matrix);
extern void render_matrix_get_translation(Mtx44 *matrix, Vec3f *output);
extern void render_matrix_project_to_screen(void *camera, const Vec3f *input, BsplinePoint2dVec2f *output);
extern void render_matrix_set_identity(s32 matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_set_blend_side(s32 index, s32 value);
extern void render_set_texture_filter(s32 mode);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void render_texture_release_list(ScreenFxList *list);
extern void render_texture_upload_texels(int, void *, int);
extern void render_texture_fill_name(void *, void *, int, u32);
extern void render_texture_fill_descriptor(void *, void *, int, int, int);
extern void render_texture_bind_by_key(void *resource);
extern void render_texture_invalidate_entry(int);
extern void render_texture_select_list(void *);
extern void render_texture_twiddle_16bit(void *, void *, int);
extern void *memcpy(void *destination, const void *source, u32 size);
extern void *memset(void *destination, int value, unsigned int size);
extern char *strchr(const char *string, int character);

void bspline_point_2d(BsplinePoint2dVec2f *points, s32 count, void *knots, BsplinePoint2dVec2f *out, f32 t);
void bspline_value_1d(f32 *points, s32 count, s32 order, f32 *out, f32 t);
int debug_format_lines(int unused0, const char *format, ...);
void diagnostic_print_disabled(int unused0, ...);
int fade_wipe_callback13_stub(void);
int fade_wipe_callback0_stub(void);
s32 fade_wipe_build_params(FieldActor *object, FadeWipeBuildParamsParams *params);
void fade_wipe_task(FadeWipeTaskTask *task);
void fade_wipe_reset_quad(FadeWipeResetQuadRecord *record);
void fade_wipe_update_bounds(FadeWipeUpdateBoundsData *data);
void fade_wipe_draw(void);
void fade_wipe_draw_step(FadeWipeDrawStepObj *obj);
void fade_wipe_clear_globals(void);
int light_locus_callback13_stub(void);
void light_locus_build_params(LightLocusBuildParamsOwner *owner, LightLocusBuildParamsOutput *out);
s32 light_locus_draw_trail(FieldActor *owner, s32 unused);
void light_locus_task(LightLocusTaskTask *task);
void screen_effect_snapshot_params(ScreenEffectSnapshotParamsOwner *owner, ScreenEffectSnapshotParamsData *data);
int screen_fx1_callback13_stub(void);
void screen_fx1_handler(ScreenFx1HandlerTask *task);
int screen_fx1_callback0_stub(void);
void screen_fx1_overlay_step(ScreenFx1OverlayStepOwner *owner);
void screen_fx1_capture(ScreenEffectSnapshotParamsData *texture);
void screen_fx1_draw_capture(ScreenFx1DrawCaptureTask *task);
void field_quads_sort_and_draw(void);

/* --- 0x8011AEE4: evaluate a 2D B-spline --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * bspline_point_2d: evaluate a 2D B-spline.
 *
 * Game: weights the control points by the basis function bspline_basis at t; the ends return the
 *   first and last points. Needs more than three points.
 * In: points, count, knots, out, t (0 to 1).
 * Out: none.
 * Side effects: writes out.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void bspline_point_2d(BsplinePoint2dVec2f *points, s32 count, void *knots, BsplinePoint2dVec2f *out, f32 t)
{
    f32 position;
    f32 sum_x;
    f32 sum_y;
    s32 index;
    s32 last;
    void *table;
    s32 i;
    BsplinePoint2dVec2f *cursor;

    table = knots;
    out->x = 0.0f;
    out->y = 0.0f;
    if (count > 3) {
        position = (f32)(count - 2) * t;
        if (t <= 0.0f) {
            *out = points[0];
        } else if (t >= 1.0f) {
            index = count - 1;
            *out = points[index];
        } else {
            sum_x = 0.0f;
            cursor = points;
            sum_y = 0.0f;
            last = count - 1;
            for (i = 0; i <= last; i++, cursor++) {
                f32 weight = bspline_basis(position, i, count - 1, table, table);
                sum_x += cursor->x * weight;
                sum_y += cursor->y * weight;
            }
            out->x = sum_x;
            out->y = sum_y;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8011B024: evaluate a 1D B-spline --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * bspline_value_1d: evaluate a 1D B-spline.
 *
 * Game: the scalar sibling of bspline_point_2d.
 * In: points, count, order, out, t (0 to 1).
 * Out: none.
 * Side effects: writes out.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void bspline_value_1d(f32 *points, s32 count, s32 order, f32 *out, f32 t)
{
    f32 position;
    f32 sum;
    s32 index;
    s32 last;
    s32 first;
    s32 i;
    f32 *cursor;

    first = order;
    if (count > 3) {
        position = (f32)(count - 2) * t;
        if (t <= 0.0f) {
            *out = points[0];
        } else if (t >= 1.0f) {
            index = count - 1;
            *out = points[index];
        } else {
            sum = 0.0f;
            cursor = points;
            last = count - 1;
            for (i = 0; i <= last; i++, cursor++) {
                sum += *cursor * ((f32 (*)(f32, s32, s32, s32, s32))bspline_basis)(position, i, count - 1, order, first);
            }
            *out = sum;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8011B128: format a debug message and split it into lines --- */

/*
 * Departure from the decomp: CodeWarrior varargs (__builtin_va_info)
 * replaced by <stdarg.h>; behaviour otherwise as the decomp unit.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Formats a debug line, then splits it on debug_line_separators with strtok, cutting each line
 * at its carriage return. The split text is not used; retail returns the length.
 */

/*
 * debug_format_lines: format a debug message and split it into lines.
 *
 * Game: formats into a 256-byte buffer and cuts each line at its carriage return; nothing reads
 *   the result but the length.
 * In: unused0 (unused), format, arguments.
 * Out: the formatted length, 0 for an empty format.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int debug_format_lines(int unused0, const char *format, ...)
{
    char buffer[256];
    va_list arguments;
    int result;
    char *line;
    char *carriage_return;

    (void)unused0;
    if (format == 0 || format[0] == '\0') {
        return 0;
    }

    va_start(arguments, format);
    /* Retail's vsprintf is unbounded; the host truncates at the buffer instead. */
    result = vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);

    for (line = fn_8025EDDC(buffer, debug_line_separators); line != 0; line = fn_8025EDDC(0, debug_line_separators)) {
        carriage_return = strchr(line, '\r');
        if (carriage_return != 0) {
            *carriage_return = '\0';
        }
    }
    return result;
}

/* --- 0x8011B238: disabled diagnostic print --- */

/* Disabled diagnostic print: variadic no-op. ship_pad_vibration_task_step calls it with a
   colour word, a "%s : Line %d" format, "rdt_vibrate.c" and a line number. */
void diagnostic_print_disabled(int unused0, ...) {
}

/* --- 0x8011B288: "Eff_FadeWipe" (fade_wipe_task) route callback 13 stub --- */

/* "Eff_FadeWipe" (fade_wipe_task) route callback 13 stub; script_handler_install stores
   route 13 in the slot-47 hook that actor_morph_step calls. Always returns 1. */
int fade_wipe_callback13_stub(void) {
    return 1;
}

/* --- 0x8011B290: "Eff_FadeWipe" (fade_wipe_task) route callback 0 stub --- */

/* "Eff_FadeWipe" (fade_wipe_task) route callback 0 stub. Always returns 1. */
int fade_wipe_callback0_stub(void) {
    return 1;
}

/* --- 0x8011B298: build a screen wipe's parameters --- */

/* Retail passes params twice and the view block into this call: `addi r5, r3, 0x38`
 * (0x8011B38C) stays live in r5 into `bl fade_wipe_reset_quad` with r4 = params, and the view
 * fields are read through it (`lwz 0x8..0x18(r5)`). The accepted callee reads only r3.
 * Standing allowance (caller-side extra arguments). */

/*
 * fade_wipe_build_params: build a screen wipe's parameters.
 *
 * Game: reads the wipe's settings from the object's resource frame (fade on, the horizontal and
 *   vertical slide directions, the two times, depth, fog, clip window) into the task's record and
 *   sets its quad up (fade_wipe_reset_quad).
 * In: object, params.
 * Out: 1.
 * Side effects: writes params.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 fade_wipe_build_params(FieldActor *object, FadeWipeBuildParamsParams *params)
{
    FadeWipeBuildParamsFrame *frame;
    u32 mode;
    u32 blend;
    FadeWipeBuildParamsView *view;

    params->field_04 = 0;
    params->field_28 = 0.0f;
    params->field_2C = 0.0f;
    params->screen_width_30 = 640.0f;
    params->screen_height_34 = 480.0f;
    frame = ((FadeWipeBuildParamsFrame *)skies_host_address(((FadeWipeBuildParamsLink *)skies_host_address(object->input))->frame_10));
    params->flags_00 = 0x80000000;
    if (frame->enabled_24 != 0) {
        params->flags_00 |= 1;
    }
    mode = frame->mode_28;
    if (mode != 0) {
        params->flags_00 |= 0x10000u;
    }
    switch (mode) {
    case 1:
        params->flags_00 |= 0x1000000u;
        break;
    case 2:
        params->flags_00 |= 0x2000000u;
        break;
    }
    blend = frame->blend_2C;
    if (blend != 0) {
        params->flags_00 |= 0x10000u;
    }
    switch (blend) {
    case 1:
        params->flags_00 |= 0x4000000u;
        break;
    case 2:
        params->flags_00 |= 0x8000000u;
        break;
    }
    params->first_08 = frame->first_30;
    params->second_0C = frame->second_34;
    view = &frame->view_38;
    params->depth_20 = view->depth_00;
    if (view->fog_04 != 0) {
        params->flags_00 |= 0x200;
    }
    params->x_10 = 0.0f;
    params->width_14 = (f32)view->width_08;
    params->height_18 = (f32)view->height_0C;
    params->far_1C = 100.0f;
    if (view->clip_10 != 0) {
        params->flags_00 |= 0x100;
    }
    params->left_24 = view->left_14;
    params->top_26 = view->top_18;
    ((void (*)(FadeWipeBuildParamsParams *, FadeWipeBuildParamsParams *, FadeWipeBuildParamsView *))fade_wipe_reset_quad)(params, params, view);
    return 1;
}

/* --- 0x8011B448: the 0x98-byte data actor's task --- */

/*
 * Departure from the decomp: the
 * actor keeps its retail layout (decision 0009), so its script state (+0x1D8) and
 * data block (+0x25C) slots hold guest addresses (guest.h); the task header is the
 * host one, which the decomp's view (owner at slot 0, +0x28) already matches.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009.
 */

void fade_wipe_task(FadeWipeTaskTask *task) {
    FieldActor *owner;
    FieldPuzzleMessageBlock *data;
    FadeWipeTaskNode *node;
    s32 state;

    owner = task->owner_24;
    data = (FieldPuzzleMessageBlock *)HOST(owner->slots_25C);

    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xFF;
    }

    state = task->state_19;
    if (state == 4) {
        return;
    }
    if (state < 4) {
        if (state == 1) {
            goto state_1;
        }
        if (state >= 1) {
            goto state_2_dispatch;
        }
        if (state >= 0) {
            goto state_0;
        }
        goto done;

state_2_dispatch:
        if (state >= 3) {
            goto done;
        }
        goto state_2;
    } else {
        if (state == 0xFF) {
            goto state_ff;
        }
        if (state >= 0xFF) {
            return;
        }
        return;
    }

state_0:
        task->timer_1B = 0xFA;
        owner->marker_26C = 1;
        data = arena_allocate_counted_list0(1, 0x98);
        memset(data, 0, 0x98);
        owner->slots_25C = GUEST(data);
        owner->pending = 0;
        actor_script_state_create(task);
        script_handler_install(owner, 0, fade_wipe_callback0_stub);
        script_handler_install(owner, 0x0D, fade_wipe_callback13_stub);
        ((FadeWipeTaskSub *)HOST(owner->node_1D8))->field_1A0 = 0;
        task->state_19 = 1;
        goto done;
state_1:
        script_actor_step(owner);
        if (owner->active == 1) {
            memset(data, 0, 0x98);
            owner->active = 0;
        }
        goto done;
state_2:
        if (owner->pending == 1) {
            if (fade_wipe_build_params(owner, data) == 0) {
                goto done;
            }
            node = task_create_payload_after_parent(task_layer6, fade_wipe_draw_step, 0x28);
            if (node != 0) {
                fade_wipe_drawing = 1;
                node->data_24 = data;
            }
            owner->pending = 0;
        }
        script_actor_step(owner);
        goto done;
state_ff:
        if (owner->slots_25C != 0) {
            arena_free_list0(HOST(owner->slots_25C));
            owner->slots_25C = 0;
        }
        actor_script_state_free(owner);
        task->flags_18 |= 0x40;
        fade_wipe_node = 0;
        fade_wipe_drawing = 0;
done:
    ;
}

/* --- 0x8011B624: set a screen wipe's quad to the whole screen --- */

/*
 * fade_wipe_reset_quad: set a screen wipe's quad to the whole screen.
 *
 * Game: gives the four vertices the screen's corners (projection_state +0x28/+0x2C), the depth, white
 *   colour and full texture coordinates.
 * In: record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fade_wipe_reset_quad(FadeWipeResetQuadRecord *record) {
    f32 scale_x = projection_state.width;
    f32 value_x = scale_x * 0.0009765625f;
    f32 value_y = projection_state.height * 0.001953125f;

    record->field_20 = text_draw_depth + record->field_20;
    record->field_38 = 0.0f;
    record->field_3C = 0.0f;
    record->field_40 = record->field_20;
    record->field_44 = 0.0f;
    record->field_48 = 0.0f;
    record->field_4C = (u32)-1;
    record->field_50 = 0.0f;
    record->field_54 = projection_state.height;
    record->field_58 = record->field_20;
    record->field_5C = 0.0f;
    record->field_60 = value_y;
    record->field_64 = (u32)-1;
    record->field_68 = projection_state.width;
    record->field_6C = 0.0f;
    record->field_70 = record->field_20;
    record->field_74 = value_x;
    record->field_78 = 0.0f;
    record->field_7C = (u32)-1;
    record->field_80 = projection_state.width;
    record->field_84 = projection_state.height;
    record->field_88 = record->field_20;
    record->field_8C = value_x;
    record->field_90 = value_y;
    record->field_94 = (u32)-1;
}

/* --- 0x8011B6E0: slide a screen wipe's quad --- */

/*
 * fade_wipe_update_bounds: slide a screen wipe's quad.
 *
 * Game: moves the quad off screen by the fraction of time gone (through a B-spline when flag 0x200
 *   is set), left or right and up or down by the direction flags.
 * In: data.
 * Out: none.
 * Side effects: writes the quad's corners.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fade_wipe_update_bounds(FadeWipeUpdateBoundsData *data) {
    f32 ratio;
    f32 sample;
    f32 scale_x;
    f32 scale_y;

    ratio = (f32)data->width_04 / (f32)data->height_0C;
    if ((data->flags_00 & 0x200) != 0) {
        bspline_value_1d(data->resource_10, 4, 3, &sample, ratio);
        ratio = 0.01f * sample;
    }

    scale_x = 640.0f * ratio;
    scale_y = 480.0f * ratio;

    if ((data->flags_00 & 0x01000000) != 0) {
        data->field_28 = -scale_x;
        data->field_30 = 640.0f - scale_x;
    } else if ((data->flags_00 & 0x02000000) != 0) {
        data->field_28 = scale_x;
        data->field_30 = 640.0f + scale_x;
    }

    if ((data->flags_00 & 0x04000000) != 0) {
        data->field_2C = -scale_y;
        data->field_34 = 480.0f - scale_y;
    } else if ((data->flags_00 & 0x08000000) != 0) {
        data->field_2C = scale_y;
        data->field_34 = 480.0f + scale_y;
    }

    data->field_38 = data->field_50 = data->field_28;
    data->field_3C = data->field_6C = data->field_2C;
    data->field_68 = data->field_80 = data->field_30;
    data->field_54 = data->field_84 = data->field_34;
}

/* --- 0x8011B820: draw the screen wipe --- */

/*
 * fade_wipe_draw: draw the screen wipe.
 *
 * Game: the wipe shows the frame captured when it began (capture_copy_frame) as a quad over the
 *   new scene: held for its delay, then faded out and slid away over its length, after which the
 *   task ends.
 * In: none.
 * Out: none.
 * Side effects: draws the quad; clears fade_wipe_drawing and fade_wipe_node and sets the task's flag 0x40
 *   at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fade_wipe_draw(void) {
    FadeWipeDrawOwner *owner;
    FadeWipeDrawData *data;
    FadeWipeDrawContext context_active;
    FadeWipeDrawContext context_terminal;
    f32 sample;
    f32 ratio;
    u32 color;
    u32 alpha;
    s32 timer;
    s32 frame;

    if (fade_wipe_drawing != 0) {
        if ((*(FadeWipeDrawOwner * *)&fade_wipe_node) == 0) {
            return;
        }

        render_set_blend_side(0, 8);
        render_set_blend_side(1, 6);
        owner = (*(FadeWipeDrawOwner * *)&fade_wipe_node);
        data = owner->data_24;

        if ((data->flags_00 & 0x80000000) != 0) {
            capture_copy_frame();
            data->flags_00 = (data->flags_00 << 1) >> 1;
        }

        timer = data->timer_08;
        data->timer_08 = timer - 1;
        if (timer > 0) {
            if ((data->flags_00 & 0x100) != 0) {
                draw_context_init_default(&context_active);
                context_active.words[7] = data->width_24;
                context_active.words[8] = data->height_26;
                draw_context_push(&context_active);
            }

            render_texture_bind_by_key((void *)0x1869E);
            primitive_textured_strip_2d((u8 *)data + 0x38, 4, 1);

            if ((data->flags_00 & 0x100) != 0) {
                draw_context_pop(0);
            }
            return;
        }

        if ((data->flags_00 & 1) != 0) {
            ratio = (f32)data->frame_04 / (f32)data->limit_0C;
            color = data->color_4C & 0x00FFFFFF;
            if ((data->flags_00 & 0x200) != 0) {
                bspline_value_1d(data->resource_10, 4, 3, &sample, ratio);
                ratio = 0.01f * (100.0f - sample);
                alpha = (u32)fn_8025A1A4(255.0f * ratio) << 24;
            } else {
                alpha = (u32)fn_8025A1A4(255.0f *
                                         (1.0f - ratio)) << 24;
            }
            color |= alpha;
            data->color_94 = color;
            data->color_7C = color;
            data->color_64 = color;
            data->color_4C = color;
        }

        if ((data->flags_00 & 0x10000) != 0) {
            fade_wipe_update_bounds(data);
        }

        if ((data->flags_00 & 0x100) != 0) {
            draw_context_init_default(&context_terminal);
            context_terminal.words[7] = data->width_24;
            context_terminal.words[8] = data->height_26;
            draw_context_push(&context_terminal);
        }

        render_texture_bind_by_key((void *)0x1869E);
        /* skies: --widescreen: sliding away, the quad no longer spans the screen, and the frame it
         * shows went back to the 4:3 middle: it keeps the wide frame's width (docs/widescreen.md). */
        skies_widescreen_backdrop(1);
        primitive_textured_strip_2d((u8 *)data + 0x38, 4, 1);
        skies_widescreen_backdrop(0);

        if ((data->flags_00 & 0x100) != 0) {
            draw_context_pop(0);
        }

        frame = data->frame_04;
        data->frame_04 = frame + 1;
        if (frame >= data->limit_0C) {
            fade_wipe_drawing = 0;
            (*(FadeWipeDrawOwner * *)&fade_wipe_node) = 0;
            owner->flags_18 |= 0x40;
        }
        return;
    }

    owner = (*(FadeWipeDrawOwner * *)&fade_wipe_node);
    if (owner != 0) {
        fade_wipe_drawing = 0;
        (*(FadeWipeDrawOwner * *)&fade_wipe_node) = 0;
        owner->flags_18 |= 0x40;
    }
}

/* --- 0x8011BAA4: per-frame callback of the Eff_FadeWipe draw task (created by fade_wipe_task) --- */

/* Per-frame callback of the Eff_FadeWipe draw task (created by fade_wipe_task):
   publishes the task as the payload fade_wipe_draw draws and retires it on a
   kill request. */
void fade_wipe_draw_step(FadeWipeDrawStepObj *obj) {
    (*(FadeWipeDrawStepObj * *)&fade_wipe_node) = obj; /* active fade-wipe task */
    if ((obj->flags_18 & 0x20) != 0) { /* kill requested */
        fade_wipe_drawing = 0; /* renderer inactive */
        (*(FadeWipeDrawStepObj * *)&fade_wipe_node) = 0;
        obj->flags_18 |= 0x40; /* task finished */
    }
}

/* --- 0x8011BAD0: clear the fade-wipe draw globals --- */

/*
 * Departure from the decomp: the
 * active fade-wipe task fade_wipe_node is a pointer global (fade_wipe_draw, fade_wipe_draw_step and
 * src/game/field/fade_wipe_task declare it a pointer; host layout), so it is cleared as a
 * pointer instead of through the low half of an int.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Boot-time clear of the fade-wipe renderer state (active task pointer and active
 * flag); called from game_boot.
 */

void fade_wipe_clear_globals(void) {
    fade_wipe_node = 0;
    fade_wipe_drawing = 0;
}

/* --- 0x8011BAE0: "Eff_LightLocus" (light_locus_task) route callback 13 stub --- */

/* "Eff_LightLocus" (light_locus_task) route callback 13 stub. Always returns 1. */
int light_locus_callback13_stub(void) {
    return 1;
}

/* --- 0x8011BAE8: read a light trail's settings and link it to its actor --- */

/*
 * light_locus_build_params: read a light trail's settings and link it to its actor.
 *
 * Game: copies the trail's flags, width, point count, the two colours and its depth from the
 *   resource into the record, and starts a pose link from the actor to the joint the resource
 *   names.
 * In: owner, out.
 * Out: none.
 * Side effects: writes out; pose_link_start.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void light_locus_build_params(LightLocusBuildParamsOwner *owner, LightLocusBuildParamsOutput *out) {
    s16 addend;
    f32 scale;
    f32 vector[3];
    f32 converted[3];
    LightLocusBuildParamsInput *input;
    void *resource;

    addend = owner->value_1DC;
    out->flags_00 = 0;
    if (((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->flag_38 != 0)
        out->flags_00 |= 1;
    if (((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->flag_3C != 0)
        out->flags_00 |= 2;
    if (((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->flag_40 != 0)
        out->flags_00 |= 0x10;
    if (((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->flag_74 != 0)
        out->flags_00 |= 0x20;
    if (((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->flag_7C != 0)
        out->flags_00 |= 0x40;
    out->flags_00 |= 0x100;

    out->value_04 = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_4C;
    out->value_06 = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_50;
    if (out->value_06 == 0)
        out->value_06 = 1;
    out->value_08 = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_44;
    scale = 0.005493164f;
    out->value_0A = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_48;
    out->value_0C = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_60;
    out->value_0D = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_54;
    out->value_0E = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_58;
    out->value_0F = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_5C;
    out->value_10 = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_70;
    out->value_11 = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_64;
    out->value_12 = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_68;
    out->value_13 = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_6C;
    out->value_14 = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10))->value_78;

    input = ((LightLocusBuildParamsInput *)skies_host_address(((LightLocusBuildParamsHolder *)skies_host_address(owner->holder_1C8))->input_10));
    vector[0] = input->vec_2C[0];
    vector[1] = input->vec_2C[1];
    vector[2] = input->vec_2C[2];
    converted[0] = scale * (f32)(s32)input->flag_38;
    converted[1] = scale * (f32)(s32)input->flag_3C;
    converted[2] = scale * (f32)(s32)input->flag_40;

    resource = actor_find_by_id((u16)(owner->value_17A + addend));
    pose_link_start(resource, input->resource_24, input->resource_28,
                vector, converted);
}

/* --- 0x8011BD5C: draw a light trail --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline void add_velocity(Vec3f *a, const Vec3f *b)
{
    a->x += b->x;
    a->y += b->y;
    a->z += b->z;
}

static inline void set_vertex(ColouredVertex *vertex, const QuadStrip *strip, s32 index, f32 z)
{
    vertex->position.x = strip->points[index].x;
    vertex->position.y = strip->points[index].y;
    vertex->position.z = z;
    vertex->color = fn_8025A1A4((f32)strip->colors[index]);
}

/* skies: whether a quad on the screen reaches past the 4:3 area's sides (--widescreen only). */
static inline int past_sides(const BsplinePoint2dVec2f *quad)
{
    s32 i;

    if (skies_widescreen_margin() <= 0.0f) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (quad[i].x < 0.0f || quad[i].x > 640.0f) {
            return 1;
        }
    }
    return 0;
}

static inline f32 view_depth(f32 z)
{
    return -(z / (view_frustum.near_distance + view_frustum.far_distance)) * (view_frustum.near_distance + view_frustum.far_distance);
}

/*
 * light_locus_draw_trail: draw a light trail.
 *
 * Game: keeps the last screen positions of a point on an actor and draws them as a ribbon that
 *   narrows and blends from the start colour to the end colour; flags choose perspective width,
 *   per-point depth and a clip window. When the owner's task is in state 1 it frees the trail
 *   instead.
 * In: owner, unused.
 * Out: 1 when drawn, 0 when skipped or freed.
 * Side effects: shifts the point history, queues the quads, may free the buffers and end the pose
 *   link.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 light_locus_draw_trail(FieldActor *owner, s32 unused)
{
    FadeWipeDrawContext context;
    Mtx44 view;
    Mtx44 draw_view;
    ColouredVertex vertices[4];
    BsplinePoint2dVec2f quad[4];
    Vec3f translation;
    Vec3f transformed;
    u32 colors[4];
    Vec3f offset;
    Vec3f projected;
    QuadStrip strip;
    s32 i;
    TrailData *data;
    u8 start_a, start_r, start_g, start_b;
    u8 end_a, end_r, end_g, end_b;
    ActiveSub *sub;
    BsplinePoint2dVec2f *second;
    BsplinePoint2dVec2f *first;
    FieldActor *active;
    f32 start_width;
    f32 neg_width;
    f32 delta_g, delta_r, delta_b, delta_a;
    f32 width;
    f32 depth;

    active = actor_script_target(owner);
    sub = ((ActiveSub *)skies_host_address(active->node_1D8));
    data = ((TrailData *)skies_host_address(owner->slots_25C));
    if (((Task *)skies_host_address(sub->task_004))->state_19 == 1) {
        if (data != 0 && (data->flags_00 & 0x100) != 0) {
            if (data->points_24 != 0) {
                arena_free_list0(data->points_24);
                data->points_24 = 0;
            }
            if (data->world_points_28 != 0) {
                arena_free_list0(data->world_points_28);
                data->world_points_28 = 0;
            }
            data->flags_00 &= 0xFFFFFEFF;
            pose_link_end(actor_find_by_id(owner->id_17A + owner->cleanup_gate));
        }
        return 0;
    }

    if ((data->flags_00 & 0x200) != 0) {
        data->flags_00 &= 0xFFFFFDFF;
        return 0;
    }
    if (data->point_count_06 == 0 || data->width_04 == 0) {
        return 0;
    }

    data->position_18 = &active->position;
    add_velocity(data->position_18, &active->offset);

    render_matrix_copy_current_out(&view);
    render_matrix_transform_direction(&view, data->position_18, &transformed);
    render_matrix_get_translation(&view, &translation);
    transformed.x += translation.x;
    transformed.y += translation.y;
    transformed.z += translation.z;
    depth = transformed.z;
    if (depth < 0.0f) {
        return 0;
    }
    render_matrix_project_to_screen(0, data->position_18, &data->current_1c);

    if ((data->flags_00 & 0x400) == 0) {
        for (i = 0; i < data->point_count_06; i++) {
            data->points_24[i] = data->current_1c;
            data->world_points_28[i] = *data->position_18;
        }
        data->flags_00 |= 0x400;
    }

    for (i = data->point_count_06 - 1; i > 0; i--) {
        data->points_24[i] = data->points_24[i - 1];
        data->world_points_28[i] = data->world_points_28[i - 1];
    }
    data->points_24[0] = data->current_1c;
    data->world_points_28[0] = *data->position_18;

    if ((data->flags_00 & 0x10) != 0) {
        draw_context_init_default(&context);
        context.words[7] = data->context_07_08;
        context.words[8] = data->context_08_0a;
        draw_context_push(&context);
    }

    render_matrix_copy_current_out(&draw_view);
    strip.points = quad;
    strip.colors = colors;
    start_a = data->start_a_0c;
    start_r = data->start_r_0d;
    start_g = data->start_g_0e;
    start_b = data->start_b_0f;
    end_a = data->end_a_10;
    end_r = data->end_r_11;
    end_g = data->end_g_12;
    end_b = data->end_b_13;

    if ((data->flags_00 & 0x40) != 0) {
        depth = depth / (view_frustum.near_distance + view_frustum.far_distance) * (view_frustum.near_distance + view_frustum.far_distance);
        width = 0.1f * (projection_state.distance * ((f32)data->width_04 * (1.0f / depth)));
    } else {
        width = (f32)data->width_04;
    }

    neg_width = -width;
    delta_g = (f32)end_g - (f32)start_g;
    delta_r = (f32)end_r - (f32)start_r;
    delta_b = (f32)end_b - (f32)start_b;
    delta_a = (f32)end_a - (f32)start_a;

    for (i = 0; i < data->point_count_06 - 1; i++) {
        f32 length;
        f32 fraction;
        f32 normal_y;
        f32 normal_x;
        f32 end_width;
        f32 end_side_y;
        f32 end_side_x;
        f32 depth;
        u8 r, g, b, a;

        first = &data->points_24[i];
        second = &data->points_24[i + 1];
        {
            f32 dx = second->x - first->x;
            f32 dy = second->y - first->y;
            length = math_signed_sqrt(dx * dx + dy * dy);
        }
        normal_y = (second->y - first->y) / length;
        normal_x = (second->x - first->x) / length;

        if (i != 0 && 0.0f != data->previous_length_2c) {
            quad[0] = quad[3];
            quad[1] = quad[2];
            colors[0] = colors[3];
            colors[1] = colors[2];
        } else {
            f32 start_side_y;
            f32 start_side_x;

            start_width = width + neg_width * ((f32)i / (f32)data->point_count_06);
            start_side_y = normal_y * start_width;
            start_side_x = normal_x * start_width;
            quad[0].x = first->x + start_side_y;
            quad[0].y = first->y - start_side_x;
            quad[1].x = first->x - start_side_y;
            quad[1].y = first->y + start_side_x;
            fraction = (f32)(i + 1) / (f32)data->point_count_06;
            g = (f32)start_g + fraction * delta_g;
            r = (f32)start_r + fraction * delta_r;
            b = (f32)start_b + fraction * delta_b;
            a = (f32)start_a + fraction * delta_a;
            colors[0] = ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | a;
            colors[1] = colors[0];
        }

        data->previous_length_2c = length;
        end_width = width + neg_width * ((f32)(i + 1) / (f32)data->point_count_06);
        end_side_y = normal_y * end_width;
        end_side_x = normal_x * end_width;
        quad[2].x = second->x - end_side_y;
        quad[2].y = second->y + end_side_x;
        quad[3].x = second->x + end_side_y;
        quad[3].y = second->y - end_side_x;
        fraction = (f32)(i + 1) / (f32)data->point_count_06;
        g = (f32)start_g + fraction * delta_g;
        r = (f32)start_r + fraction * delta_r;
        b = (f32)start_b + fraction * delta_b;
        a = (f32)start_a + fraction * delta_a;
        colors[2] = ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | a;
        colors[3] = colors[2];

        if (sub->mode_1a0 != 1) {
            if ((data->flags_00 & 0x20) != 0) {
                render_matrix_transform_direction(&draw_view, &data->world_points_28[i], &projected);
                render_matrix_get_translation(&draw_view, &offset);
                projected.z += offset.z;
                depth = view_depth(projected.z);
            } else {
                depth = data->depth_14;
            }

            if ((data->flags_00 & 1) != 0) {
                s32 order[4] = { 0, 3, 1, 2 };

                depth = screen_depth_map_range(depth);
                set_vertex(&vertices[0], &strip, order[0], depth);
                set_vertex(&vertices[1], &strip, order[1], depth);
                set_vertex(&vertices[2], &strip, order[2], depth);
                set_vertex(&vertices[3], &strip, order[3], depth);
                /* skies: --widescreen: a piece of the trail past the 4:3 area is not cut there */
                if (past_sides(quad)) {
                    const int pin = skies_widescreen_pin(SKIES_PIN_STAY);

                    primitive_coloured_strip_2d(vertices, 4, 1);
                    skies_widescreen_pin(pin);
                } else {
                    primitive_coloured_strip_2d(vertices, 4, 1);
                }
            }
        }
    }

    if ((data->flags_00 & 0x10) != 0) {
        draw_context_pop(0);
    }
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8011C858: screen trail task callback --- */

/*
 * Departure from the decomp: the task's
 * actor (its 0x270-byte payload, task slot 0 at host +0x28 as task.h has it) keeps its
 * retail layout, and its trail data slot (+0x25C) is a guest address. The trail data
 * is a host record that only this unit, light_locus_build_params and light_locus_draw_trail read. Its retail
 * size is 0x30, which holds the three pointers (+0x18, +0x24, +0x28) at 4 bytes each;
 * on a 64-bit host light_locus_draw_trail's view (and this one's) puts them at +0x18, +0x28 and
 * +0x30 and ends at 0x40, so the store at +0x30 and light_locus_draw_trail's world points and
 * previous length ran past the 0x30-byte block. So it is allocated at sizeof (0x40).
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0009 (task header and actor layout) and Decision
 * 0010 (private payloads).
 *
 * State 0 marks the actor busy and, once the record's clock has reached frame 0x1F
 * (state 4 waits for it), allocates the trail data, creates the script state and
 * installs light_locus_callback13_stub for slot 13. State 1 runs the script. State 2 fills the data
 * from the record on a +0x1FA request (light_locus_build_params) and allocates the screen and world
 * point arrays, runs the script and, when idle, draws the trail (light_locus_draw_trail). State 3
 * frees the arrays, the data and the script state.
 */

void light_locus_task(LightLocusTaskTask *task) {
    LightLocusTaskOwner *owner;
    LightLocusTaskData *data;
    s32 state;

    owner = task->owner_24;
    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xFF;
    }

    state = task->state_19;
    if (state == 3) {
        goto state_3;
    }
    if (state >= 3) {
        goto state_high;
    }
    if (state == 1) {
        goto state_1;
    }
    if (state >= 1) {
        goto state_2;
    }
    if (state >= 0) {
        goto state_0;
    }
    goto done;

state_high:
    if (state == 0xFE) {
        goto done;
    }
    if (state >= 0xFE) {
        goto done;
    }
    if (state >= 5) {
        goto done;
    }

state_4:
    if (owner != 0) {
        if (((LightLocusTaskClock *)HOST(((LightLocusTaskClockHolder *)HOST(owner->clock_holder_1C8))->clock_10))->frame_00 >= 0x1FU) {
            task->state_19 = 0;
        }
    }
    goto done;

state_0:
    task->timer_1B = 0xFA;
    owner->byte_26C = 1;
    if (((LightLocusTaskClock *)HOST(((LightLocusTaskClockHolder *)HOST(owner->clock_holder_1C8))->clock_10))->frame_00 < 0x1FU) {
        task->state_19 = 4;
        goto done;
    }
    data = arena_allocate_counted_list0(1, sizeof(LightLocusTaskData));
    data->field_24 = 0;
    data->field_28 = 0;
    owner->data_25C = GUEST(data);
    owner->byte_1FA = 0;
    actor_script_state_create(task);
    script_handler_install(owner, 0x0D, light_locus_callback13_stub);
    ((LightLocusTaskSub *)HOST(owner->sub_1D8))->field_1A0 = 0;
    task->state_19 = 1;
    goto done;

state_1:
    script_actor_step(owner);
    goto done;

state_2:
    data = HOST(owner->data_25C);
    if (owner->byte_1FA == 1) {
        light_locus_build_params(owner, data);
        owner->byte_1FA = 0;
        data->field_24 = arena_allocate_counted_list0(1, data->value_06 << 3);
        data->field_28 = arena_allocate_counted_list0(1, data->value_06 * 12);
        data->flags_00 |= 0x200;
    }
    if (script_actor_step(owner) == 0) {
        light_locus_draw_trail(owner, 0);
    }
    goto done;

state_3:
    data = HOST(owner->data_25C);
    if (data != 0) {
        if (data->field_24 != 0) {
            arena_free_list0(data->field_24);
            data->field_24 = 0;
        }
        if (data->field_28 != 0) {
            arena_free_list0(data->field_28);
            data->field_28 = 0;
        }
        if (owner->data_25C != 0) {
            arena_free_list0(HOST(owner->data_25C));
            owner->data_25C = 0;
        }
    }
    actor_script_state_free(owner);
    goto done;

done:
    ;
}

/* --- 0x8011CA68: snapshot a screen-effect actor's field record parameters into its 0x90-byte render record --- */

#define CLOCK(owner) ((ScreenEffectSnapshotParamsClock *)HOST(((LightLocusTaskClockHolder *)HOST((owner)->clock_holder_1C8))->clock_10))

/*
 * Departure from the decomp: the owner (a 0x270-byte actor
 * payload) keeps its retail layout (decision 0009), so its field record slot (+0x1C8)
 * holds a guest address (guest.h), and so does the record's parameter list (+0x10,
 * retail layout in the field data file), read here as the clock. The 0x90-byte render
 * record keeps its retail layout (screen_fx.h): the decomp's 8-byte buffer words moved
 * the draw mode and value to +0x94 and +0x98, past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

/* The field record's parameter list: actor +0x1C8, then record +0x10. */

void screen_effect_snapshot_params(ScreenEffectSnapshotParamsOwner *owner, ScreenEffectSnapshotParamsData *data)
{
    float one;
    ScreenEffectSnapshotParamsClock *clock;
    u8 value_4C;
    u8 value_40;
    u8 value_44;
    u8 value_48;

    one = -1.0f;
    data->frame_08 = CLOCK(owner)->frame_24;
    data->scale_14 = one / CLOCK(owner)->scale_30;
    data->scale_18 = one / CLOCK(owner)->scale_34;

    clock = CLOCK(owner);
    value_4C = (u8)clock->color_4C;
    value_40 = (u8)clock->color_40;
    value_44 = (u8)clock->color_44;
    value_48 = (u8)clock->color_48;
    if (value_4C == 0xFF) {
        data->mode_88 = 0;
    } else if (value_4C == 0) {
        data->mode_88 = 0;
    } else {
        data->mode_88 = 1;
    }
    data->color_20 = ((u32)value_40 << 24) | ((u32)value_44 << 16) |
                     ((u32)value_48 << 8) | value_4C;
    data->value_1C = (u16)CLOCK(owner)->value_54;
    data->value_1E = (s16)CLOCK(owner)->value_58;
    data->value_8C = 2.0f;
    data->width_0C = (s16)CLOCK(owner)->frame_28;
    data->height_0E = (s16)CLOCK(owner)->count_2C;

    if ((s16)data->width_0C > 10) {
        data->width_0C = 10;
    }
    data->width_0C = snapshot_grid_sizes[data->width_0C];
    if (data->height_0E > 9) {
        data->height_0E = 9;
    }
    data->height_0E = snapshot_grid_sizes[data->height_0E];
    data->count_10 = (data->width_0C * data->height_0E) << 1;
    data->flags_00 = 0;

    if (CLOCK(owner)->flag_38 != 0 &&
        data->height_0E == data->width_0C) {
        data->flags_00 |= 1;
    }
    if (CLOCK(owner)->flag_50 != 0) {
        data->flags_00 |= 2;
    }
    if (CLOCK(owner)->flag_3C != 0) {
        data->flags_00 |= 4;
    }
    if (CLOCK(owner)->flag_5C != 0) {
        data->flags_00 |= 8;
    }
    data->previous_28 = 0;
    data->buffer_24 = 0;
}

/* --- 0x8011CC6C: "Eff_ScreenFX1" (screen_fx1_handler) route callback 13 stub --- */

/* "Eff_ScreenFX1" (screen_fx1_handler) route callback 13 stub. Always returns 1. */
int screen_fx1_callback13_stub(void) {
    return 1;
}

/* --- 0x8011CC74: "Eff_ScreenFX1" handler (route-script table lbl_802E2888, entry 122) --- */

/* "Eff_ScreenFX1" handler (route-script table lbl_802E2888, entry 122):
   waits for owner clock frame 0x17, allocates the 0x90-byte render record,
   starts the full-screen overlay draw task screen_fx1_overlay_step when the owner's
   latch is set, and frees everything in state 0xFF. */
void screen_fx1_handler(ScreenFx1HandlerTask *task) {
    ScreenFx1HandlerOwner *owner;
    ScreenFx1HandlerData *data;
    ScreenFx1HandlerNode *node;
    s32 state;

    owner = task->owner_24;
    data = ((ScreenFx1HandlerData *)skies_host_address(owner->data_25C));

    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xFF;
    }

    state = task->state_19;
    switch (state) {
    case 4: /* wait for the owner clock */
        if (owner != 0) {
            if (((LightLocusTaskClock *)skies_host_address(((ScreenFx1HandlerClockHolder *)skies_host_address(owner->clock_holder_1C8))->clock_10))->frame_00 >= 0x17U) {
                task->state_19 = 0;
            }
        }
        break;
    case 0:
        task->timer_1B = 0xFA;
        owner->byte_26C = 1;
        if (((LightLocusTaskClock *)skies_host_address(((ScreenFx1HandlerClockHolder *)skies_host_address(owner->clock_holder_1C8))->clock_10))->frame_00 < 0x17U) { /* too early: wait in state 4 */
            task->state_19 = 4;
            break;
        }
        owner->data_25C = skies_guest_address(arena_allocate_counted_list0(1, 0x90)); /* result not null-checked */
        owner->byte_1FA = 0;
        actor_script_state_create(task); /* script task record init */
        script_handler_install(owner, 0, screen_fx1_callback0_stub);
        script_handler_install(owner, 0x0D, screen_fx1_callback13_stub); /* route 13 -> slot-47 hook */
        ((LightLocusTaskSub *)skies_host_address(owner->sub_1D8))->field_1A0 = 0;
        task->state_19 = 1;
        break;
    case 1:
        script_actor_step(owner);
        break;
    case 2: /* state 2 is entered externally */
        if (owner->byte_1FA == 1) {
            screen_effect_snapshot_params(owner, data); /* snapshot the clock into the record */
            node = task_create_payload_after_parent(task_layer6, screen_fx1_overlay_step, 0x30); /* overlay draw task */
            if (node == 0) {
                node = 0;
            } else {
                node->data_24 = data;
                node->owner_28 = task->owner_24;
                node->task_2C = task;
            }
            owner->node_264 = skies_guest_address(node);
            data->field_04 = 0;
            owner->byte_1FA = 0;
        }
        script_actor_step(owner);
        break;
    case 3:
        break;
    case 0xFE:
        break;
    case 0xFF: /* teardown */
        if (owner->data_25C != 0) {
            arena_free_list0(((ScreenFx1HandlerData *)skies_host_address(owner->data_25C)));
            owner->data_25C = 0;
        }
        actor_script_state_free(owner);
        task->flags_18 |= 0x40;
        break;
    default:
        break;
    }
}

/* --- 0x8011CE64: "Eff_ScreenFX1" (screen_fx1_handler) route callback 0 stub --- */

/* "Eff_ScreenFX1" (screen_fx1_handler) route callback 0 stub. Always returns 1. */
int screen_fx1_callback0_stub(void) {
    return 1;
}

/* --- 0x8011CE6C: the "Eff_ScreenFX1" overlay task step and teardown --- */

/*
 * Departure from the decomp: the 0x90-byte render record keeps its retail layout (screen_fx.h), so its
 * two texel buffers are guest addresses, freed through HOST(), and the texture list
 * released at +0x3C is the retail-layout list screen_fx1_draw_capture builds. The decomp's view
 * read the buffers as 8-byte pointers at +0x28 and +0x30. The owner is the overlay
 * task, whose slots 0 and 2 the decomp's view already puts at host +0x28 and +0x38
 * (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Unless the task is flagged for removal: while the effect's script task is in state
 * 2, copies the frame (capture_copy_frame), draws it as a 640 x 480 quad at the record's
 * depth (+0x14) and, in the record's state 0, runs the capture (screen_fx1_draw_capture);
 * otherwise, in states 0 and 1, frees the texel buffers, releases the texture list,
 * and flags the task for removal.
 */

void screen_fx1_overlay_step(ScreenFx1OverlayStepOwner *owner) {
    ScreenFx1OverlayStepVertex vertices[4];
    FadeWipeDrawContext context;
    u8 value = 0xFF;
    ScreenEffectSnapshotParamsData *data;
    f32 depth;

    if ((owner->flags_18 & 0x20) != 0) {
        owner->flags_18 |= 0x40;
    } else {
        data = owner->data_24;
        debug_text_set_glyph_size(0xC);
        if (owner->source_2C->kind_19 == 2) {
            capture_copy_frame();
            draw_context_init_default(&context);
            effect_blend_mode_apply(&context, 0, &value);
            draw_context_push(&context);

            depth = data->scale_14;
            vertices[0].x = vertices[1].x = 0.0f;
            vertices[2].x = vertices[3].x = 640.0f;
            vertices[0].y = vertices[2].y = 0.0f;
            vertices[1].y = vertices[3].y = 480.0f;
            vertices[0].z = vertices[1].z = vertices[2].z = vertices[3].z = depth;
            vertices[0].u = vertices[1].u = 0.0f;
            vertices[2].u = vertices[3].u = 0.625f;
            vertices[0].v = vertices[2].v = 0.0f;
            vertices[1].v = vertices[3].v = 0.9375f;
            vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = 0xFFFFFFFF;

            render_set_texture_filter(0);
            render_texture_bind_by_key((void *)0x1869E);
            primitive_textured_strip_2d(vertices, 4, 0);
            render_set_texture_filter(0x2000);
            draw_context_pop(0);

            switch (data->frame_08) {
            case 0:
                screen_fx1_draw_capture(owner);
                break;
            case 1:
            case 2:
                break;
            }
        } else {
            switch (data->frame_08) {
            case 0:
            case 1:
                if (data->buffer_24 != 0) {
                    arena_free_list0(HOST(data->buffer_24));
                    data->buffer_24 = 0;
                }
                if (data->previous_28 != 0) {
                    arena_free_list0(HOST(data->previous_28));
                    data->previous_28 = 0;
                }
                render_texture_release_list(&owner->data_24->list_3C);
                break;
            }
            owner->flags_18 |= 0x40;
        }
    }
}

/* --- 0x8011D02C: capture the framebuffer into the "Eff_ScreenFX1" texture --- */

/*
 * Departure from the decomp: the 0x90-byte render record keeps its retail layout
 * (screen_fx.h), so its texel buffer (+0x24) holds a guest address (guest.h); the
 * decomp's view read an 8-byte pointer at +0x28. Its grey path (flag 8) built each
 * texel from a colour retail never assigns; it samples the framebuffer as the colour
 * path does (porting rules: "Retail bugs the port must handle", screen_fx1_capture).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Samples the 640 x 480 framebuffer at the centre of each texel (GXPeekARGB) into the
 * texture's RGB5A3 texels: opaque 1RRRRRGGGGGBBBBB when the alpha is full, else
 * 0AAARRRRGGGGBBBB with halved channels; with flag 8, an opaque grey of the colour.
 */

static inline s32 halve(s32 c)
{
    return c >> 1;
}

static inline u32 convert_pixel(u32 pixel)
{
    s32 green;
    u16 red7;
    u16 green7;
    u32 blue7;
    u32 alpha7;
    u32 value;
    red7 = halve((pixel >> 16) & 0xFF);
    blue7 = (pixel >> 1) & 0x7F;
    alpha7 = pixel >> 25;
    green = halve((pixel >> 8) & 0xFF);
    green7 = green;
    value = ((red7 << 4) & 0x700) | (green & 0xF0) | ((pixel >> 5) & 7) | ((pixel >> 18) & 0x3000);
    if (alpha7 >= 0xE0) {
        value = ((red7 << 7) & 0x7C00) | ((green7 << 2) & 0x3E0) | ((blue7 >> 3) & 0x1F) | 0x8000;
    }
    return value;
}

void screen_fx1_capture(ScreenEffectSnapshotParamsData *texture)
{
    s32 row;
    s32 col;
    u16 *dst;
    s32 width;
    s32 height;
    f32 x;
    f32 step_x;
    f32 step_y;
    f32 y;
    s32 colour;

    height = texture->height_0E;
    width = texture->width_0C;
    step_x = 640.0f / (f32)width;
    step_y = 480.0f / (f32)height;
    dst = HOST(texture->buffer_24);
    y = (f32)(0.5 * step_y);

    if (texture->flags_00 & 8) {
        for (row = 0; row < height; row++) {
            x = (f32)(0.5 * step_x);
            for (col = 0; col < width; col++) {
                u32 pixel;
                u16 grey;
                /* skies: retail builds the grey from a colour it never assigns; sample
                 * the framebuffer as the colour path does. */
                fn_8024E228(x, y, &pixel);
                colour = convert_pixel(pixel);
                grey = (((colour >> 10) & 0x1F) + ((colour >> 5) & 0x1F) + (colour & 0x1F)) / 3;
                *dst++ = 0x8000 | (grey << 10) | (grey << 5) | grey;
                x += step_x;
            }
            y += step_y;
        }
        return;
    } else {
        for (row = 0; row < height; row++) {
            x = (f32)(0.5 * step_x);
            for (col = 0; col < width; col++, dst++) {
                u32 pixel;
                u32 value;
                fn_8024E228(x, y, &pixel);
                value = convert_pixel(pixel);
                x += step_x;

                *dst = value;
            }
            y += step_y;
        }
    }
}

/* --- 0x8011D2D8: build and draw the "Eff_ScreenFX1" capture texture --- */

/*
 * Departure from the decomp: the 0x90-byte render record keeps its retail layout (screen_fx.h). The
 * decomp's view gave it 8-byte pointers (0xA0 bytes, past the block), stored the
 * texture list as {host pointer, count}, so the texture cache took the pointer's low
 * word as the entries' guest address and its high word as the count (the crash after
 * Antonio's battle, in render_texture_invalidate_entry), and truncated the cache record texture_cache_create_empty
 * returns into the name record. Here the texel buffers, the list's entries word and
 * the name record's +0x08 word hold guest addresses (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * First call: allocates the texels (and, with flag 1, the previous frame's), creates
 * the texture (texture_cache_next_serial, render_texture_fill_descriptor, render_texture_fill_name, texture_cache_create_empty) and points the
 * record's one-entry list at its name record. Later calls: selects the list,
 * invalidates the cached texture, captures the frame (screen_fx1_capture), blends the
 * previous frame in with flag 1, uploads the texels and draws them as a 640 x 480
 * quad at the record's depth (+0x18) in its colour and mode, with the render context
 * of flag 2 and the blend mode of flag 4.
 */

void screen_fx1_draw_capture(ScreenFx1DrawCaptureTask *task)
{
    ScreenFx1DrawCaptureVertex vertices[4];
    FadeWipeDrawContext context;
    ScreenEffectSnapshotParamsData *data = task->data;
    if ((data->status_04 & 1) == 0) {
        if ((data->buffer_24 = GUEST(((void * (*)(int, int))arena_allocate_counted_list0)(1, data->height_0E * data->width_0C * 2))) == 0)
            return;
        if ((data->flags_00 & 1) != 0) {
            if ((data->previous_28 = GUEST(((void * (*)(int, int))arena_allocate_counted_list0)(1, data->height_0E * data->width_0C * 2))) == 0) {
                if (data->buffer_24 != 0) {
                    arena_free_list0(HOST(data->buffer_24));
                    data->buffer_24 = 0;
                }
                return;
            }
        }
        data->resource_2C = texture_cache_next_serial();
        render_texture_fill_descriptor(data->descriptor_44, HOST(data->buffer_24), 5, data->width_0C, data->height_0E);
        render_texture_fill_name(data->registration_30, data->descriptor_44, data->resource_2C, 0x40800000);
        data->registration_30[2] = GUEST(texture_cache_create_empty(data->resource_2C, 5, data->width_0C, data->height_0E));
        data->list_3C.entries_00 = GUEST(data->registration_30);
        data->list_3C.count_04 = 1;
        data->status_04 |= 1;
    } else {
        render_texture_select_list(&data->list_3C);
        render_texture_invalidate_entry(0);
        fn_8024E020();
        screen_fx1_capture(data);
        if ((data->flags_00 & 1) != 0) {
            render_texture_twiddle_16bit(HOST(data->previous_28), HOST(data->buffer_24), data->width_0C);
            render_texture_upload_texels(0, HOST(data->buffer_24), 0);
        } else {
            render_texture_upload_texels(0, HOST(data->buffer_24), 0);
        }
        draw_context_init_default(&context);
        if ((data->flags_00 & 2) != 0) {
            context.words[7] = 8;
            context.words[8] = 10;
            draw_context_push(&context);
        }
        if ((data->flags_00 & 4) != 0)
            render_set_texture_filter(0x2000);
        else
            render_set_texture_filter(0);
        vertices[0].x = vertices[1].x = 0.0f;
        vertices[2].x = vertices[3].x = 640.0f;
        vertices[0].y = vertices[2].y = 0.0f;
        vertices[1].y = vertices[3].y = 480.0f;
        vertices[0].z = vertices[1].z = vertices[2].z = vertices[3].z = data->scale_18;
        vertices[0].u = vertices[1].u = 0.0f;
        vertices[2].u = vertices[3].u = 1.0f;
        vertices[0].v = vertices[2].v = 0.0f;
        vertices[1].v = vertices[3].v = 1.0f;
        vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = data->color_20;
        ((void (*)(int))render_texture_bind_by_key)(data->resource_2C);
        primitive_textured_strip_2d(vertices, 4, data->mode_88);
        if ((data->flags_00 & 2) != 0)
            draw_context_pop(0);
        if ((data->flags_00 & 4) == 0)
            render_set_texture_filter(0x2000);
    }
}

/* --- 0x8011D548: sort and draw the queued field quads --- */

/*
 * field_quads_sort_and_draw: sort and draw the queued field quads.
 *
 * Game: unprojects the queued quads (streak_quads, count streak_quad_count), sorts them by depth and
 *   draws each textured or coloured, then empties the queue.
 * In: none.
 * Out: none.
 * Side effects: draws; clears the count.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_quads_sort_and_draw(void)
{
    s32 i;
    s32 j;
    FieldQuadsSortAndDrawEntry *entry;
    FieldQuadsSortAndDrawEntry *second;
    Vec3f out;

    if (streak_quad_count == 0 || streak_quads == 0) {
        return;
    }
    entry = streak_quads;
    for (i = 0; i < streak_quad_count; i++) {
        for (j = 0; j < 4; j++) {
            viewport_unproject_point(&out, entry->vertices[j].position.x, entry->vertices[j].position.y, entry->vertices[j].position.z);
            entry->vertices[j].position.x = out.x;
            entry->vertices[j].position.y = out.y;
            entry->vertices[j].position.z = out.z;
        }
        entry++;
    }
    if (streak_quad_count >= 2) {
        for (i = 0; i < streak_quad_count - 1; i++) {
            for (j = streak_quad_count - 1; j >= i + 1; j--) {
                if (i != j) {
                    entry = &streak_quads[i];
                    second = &streak_quads[j];

                    if (entry->vertices[0].position.z > second->vertices[0].position.z) {
                        memcpy(field_quad_sort_swap, entry, sizeof(FieldQuadsSortAndDrawEntry));
                        memcpy(entry, second, sizeof(FieldQuadsSortAndDrawEntry));
                        memcpy(second, field_quad_sort_swap, sizeof(FieldQuadsSortAndDrawEntry));
                    }
                }
            }
        }
    }
    render_set_blend_side(0, 8);
    render_set_blend_side(1, 6);
    render_set_depth_test(0, 7, 1);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    entry = streak_quads;
    for (i = 0; i < streak_quad_count; i++) {
        if (entry->source_60 != 0) {
            render_texture_bind_by_key(entry->source_60);
            primitive_textured_strip_3d(entry, 4, 1);
        } else {
            for (j = 0; j < 4; j++) {
                field_quad_vertices[j].position.x = entry->vertices[j].position.x;
                field_quad_vertices[j].position.y = entry->vertices[j].position.y;
                field_quad_vertices[j].position.z = entry->vertices[j].position.z;
                field_quad_vertices[j].color = entry->vertices[j].color_14;
            }
            primitive_coloured_strip_3d(field_quad_vertices, 4, 1);
        }
        entry++;
    }
    render_matrix_pop();
    render_set_depth_test(1, 3, 1);
    streak_quad_count = 0;
}
