/*
 * effect_lighting: staged effect transitions, sampled ambient and vertex colours, and strip splitting.
 */

#include "float_convert.h"
#include "render_state.h"
#include "guest.h"
#include "scene_hooks.h"
#include "task.h"
#include "vec3f.h"
#include "effect_transition_buffers.h"
#include "effect_transition_draw_context.h"
#include "effect_transition_command_cursor.h"
#include "effect_transition_next_vertex_record.h"
#include "effect_transition_scatter_params.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef double f64;

typedef struct EffectTransitionDriverTableEntry {
    GuestPtr value_00;
    u32 value_04;
} EffectTransitionDriverTableEntry;

typedef struct EffectTransitionDriverOutput {
    unsigned char pad_00[8];
    f32 value_08;
} EffectTransitionDriverOutput;

typedef struct EffectTransitionDriverRecord {
    unsigned char pad_00[8];
    GuestPtr output_08;
    unsigned char pad_0C[0x80];
    f32 x_8C;
    f32 y_90;
    f32 value_94;
    unsigned char pad_98[0x1C];
} EffectTransitionDriverRecord;

typedef struct EffectCommandStreamRunShape {
    u8 pad_00[4];
    u32 first_04;
    u32 second_08;
    u8 pad_0C[4];
    u16 flags_10;
    u16 count_12;
    u8 pad_14[2];
    u8 points_16[1];
} EffectCommandStreamRunShape;

typedef struct EffectCommandStreamRunMesh {
    u32 header_00;
    u8 pad_04[4];
    u8 vertices_08[1];
} EffectCommandStreamRunMesh;

typedef struct EffectCommandStreamRunModel {
    GuestPtr mesh_00;
    GuestPtr shape_04;
} EffectCommandStreamRunModel;

typedef struct EffectCommandStreamRunSource {
    u8 pad_00[4];
    GuestPtr model_04;
    u8 pad_08[0x2C];
} EffectCommandStreamRunSource;

typedef struct EffectCommandStreamRunInstance {
    u16 state_00;
    s16 index_02;
    GuestPtr source_04;
    u8 pad_08[0xA0];
    f32 scale_A8;
    s16 index_AC;
    u8 pad_AE[2];
    f32 speed_B0;
} EffectCommandStreamRunInstance;

typedef struct EffectCommandStreamRunRecord {
    u32 active_00;
    EffectCommandStreamRunSource source_04;
    EffectCommandStreamRunModel model_38;
    u8 pad_40[0x10];
    GuestPtr mesh_50;
    GuestPtr shape_54;
    u8 mesh_data_58[0x94C0];
    u8 shape_data_9518[0x25F0];
    s32 count_BB08;
    GuestPtr instances_BB0C;
    u8 pad_BB10[0x0C];
} EffectCommandStreamRunRecord;

typedef struct EffectCommandStreamRunBatch {
    u8 pad_00[4];
    EffectCommandStreamRunSource source_04;
    EffectCommandStreamRunModel model_38;
    u8 pad_40[0x10];
    GuestPtr mesh_50;
    GuestPtr shape_54;
    u8 mesh_data_58[0xA0];
    u8 shape_data_F8[0x88];
} EffectCommandStreamRunBatch;

typedef struct EffectCommandStreamRunVec2 {
    f32 x;
    f32 y;
    u8 pad_08[0x10];
    f32 scale_18;
} EffectCommandStreamRunVec2;

typedef u8 EffectInstancesAttachSourceRecord[0x180];

typedef u8 EffectInstancesAttachDestinationRecord[0xB4];

typedef struct EffectVertexRecordsBuildSourceRecord {
    f32 values[6];
} EffectVertexRecordsBuildSourceRecord;

typedef struct EffectVertexRecordsBuildSourceHeader {
    u32 header_00;
    u32 count_04;
    EffectVertexRecordsBuildSourceRecord records[];
} EffectVertexRecordsBuildSourceHeader;

typedef struct EffectVertexRecordsBuildSourceContainer {
    GuestPtr header;
} EffectVertexRecordsBuildSourceContainer;

typedef struct EffectVertexRecordsBuildContext {
    u8 pad_00[0x08];
    GuestPtr source_08;
    u8 pad_0C[0xBB10 - 0x0C];
    s32 argument_BB10;
    s32 count_BB14;
    GuestPtr records_BB18;
} EffectVertexRecordsBuildContext;

typedef struct EffectRecordsApplyImpulseVec2 {
    f32 x;
    f32 y;
} EffectRecordsApplyImpulseVec2;

typedef struct EffectRecordsApplyImpulseRecord {
    u16 state_00;
    u8 pad_02[0x0A];
    s32 flag_0C;
    u8 pad_10[4];
    f32 x_14;
    u8 pad_18[4];
    s32 flag_1C;
    u8 pad_20[4];
    f32 y_24;
    u8 pad_28[4];
    s32 flag_2C;
    u8 pad_30[4];
    f32 z_34;
    u8 pad_38[4];
    s32 flag_3C;
    f32 velocity_y_40;
    f32 speed_y_44;
    u8 pad_48[4];
    s32 flag_4C;
    f32 velocity_x_50;
    f32 speed_x_54;
    u8 pad_58[0x34];
    f32 direction_x_8C;
    f32 direction_y_90;
    u8 pad_94[0x20];
} EffectRecordsApplyImpulseRecord;

typedef struct MotionRecord {
    u8 pad00[2];
    s16 accumulator;
    u8 pad04[0x88];
    f32 value8C;
    f32 value90;
    u8 pad94[0x20];
} MotionRecord;

typedef struct {
    s32 enabled_00;
    f32 velocity_04;
    f32 speed_08;
    f32 limit_0C;
} EffectSpringsRandomiseSpring;

typedef struct {
    s32 enabled_00;
    f32 velocity_scale_04;
    f32 velocity_base_08;
    f32 bias_0C;
    f32 limit_10;
    f32 speed_scale_14;
    f32 speed_base_18;
    u8 pad_1C[0x04];
} EffectSpringsRandomiseConfig;

typedef struct {
    s16 active_00;
    u8 pad_02[0x0A];
    EffectSpringsRandomiseSpring springs_0C[8];
    u8 pad_8C[0x28];
} EffectSpringsRandomiseRecord;

typedef struct EffectModelDrawPiecesShape {
    u8 pad_00[0x10];
    u16 flags_10;
} EffectModelDrawPiecesShape;

typedef struct EffectModelDrawPiecesPiece {
    s16 active_00;
    s16 mode_02;
    GuestPtr object_04;
    u8 pad_08[0x84];
    f32 x_8C;
    f32 y_90;
    f32 z_94;
    f32 rotation_98[3];
    f32 scale_A4;
    f32 alpha_A8;
    u8 pad_AC[8];
} EffectModelDrawPiecesPiece;

typedef struct {
    s16 active_00;
    s16 delay_02;
    u8 pad_04[0x08];
    EffectSpringsRandomiseSpring springs_0C[8];
    f32 positions_8C[8];
    u8 pad_AC[0x08];
} EffectSpringsStepRecord;

typedef struct MagnitudeWithSignRecord {
    s16 active;
    s16 delay;
    unsigned char pad_004[0x88];
    f32 velocity_x_8C;
    f32 velocity_y_90;
    f32 height_94;
    unsigned char pad_098[0x14];
    s16 age_AC;
    unsigned char pad_0AE[2];
    f32 growth_B0;
} MagnitudeWithSignRecord;

typedef struct EffectStripsSplitVertex {
    float values[6];
} EffectStripsSplitVertex;

typedef struct EffectStripsSplitContext {
    int active_00;
    char pad_04[0x4C];
    GuestPtr vertex_buffer_50;
    GuestPtr index_buffer_54;
    char pad_58[0x100];
    GuestPtr vertex_cursor_158;
    GuestPtr vertex_base_15C;
    GuestPtr strip_header_160;
    GuestPtr index_cursor_164;
    int vertex_count_168;
    int strip_count_16C;
    int index_count_170;
    s16 winding_174;
    char pad_176[2];
    float average_x_178;
    float average_y_17C;
} EffectStripsSplitContext;

typedef struct EffectStripsSplitModel {
    GuestPtr vertices_00;
    GuestPtr indices_04;
} EffectStripsSplitModel;

typedef struct EffectStripsSplitOwner {
    u32 unknown_00;
    GuestPtr model_04;
} EffectStripsSplitOwner;

typedef struct EffectBatchRecentreContext {
    u8 pad_000[0x15C];
    GuestPtr records_15C;
    u8 pad_160[0x18];
    f32 average_178;
    f32 average_17C;
} EffectBatchRecentreContext;

typedef struct EffectTransitionBuffersAllocateRecord {
    u8 bytes[0xB4];
} EffectTransitionBuffersAllocateRecord;

typedef struct {
    float x, z;
    float color[4];
} ColorSample;

typedef struct {
    u8 unknown_00[0x20];
    ColorSample samples[7];
    int lower, upper;
} BlendResource;

typedef struct FldCloud2LayerRecord {
    u8 pad_00[0x10];
    GuestPtr list_10;
} FldCloud2LayerRecord;

typedef struct FldCloud2LayerHandle {
    u8 pad_00[0x0C];
    GuestPtr model_0C;
} FldCloud2LayerHandle;

typedef struct FldCloud2LayerModel {
    GuestPtr vertices_00;
} FldCloud2LayerModel;

typedef struct FldCloud2LayerObject {
    u8 pad_000[0x2C];
    s32 field_2C;
    u8 pad_030[0x08];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u8 pad_044[0xA0];
    GuestPtr handle_E4;
    u8 pad_0E8[0x18];
    GuestPtr textures_100;
    u8 pad_104[0x72];
    u16 flags_176;
    u8 pad_178[0x50];
    GuestPtr record_1C8;
    u8 pad_1CC[0x80];
    f32 scroll_x_24C;
    f32 scroll_z_250;
    f32 offset_x_254;
    f32 rate_x_258;
} FldCloud2LayerObject;

typedef struct FldColorsky2DomeObject {
    u8 pad_000[0x38];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    s32 rotation_44;
    s32 rotation_48;
    u8 pad_04C[0x98];
    GuestPtr handle_E4;
    u8 pad_0E8[0x18];
    GuestPtr textures_100;
    u8 pad_104[0x72];
    u16 flags_176;
    u8 pad_178[0x50];
    GuestPtr record_1C8;
} FldColorsky2DomeObject;

typedef struct FldColorskyDomeObject {
    u8 pad_000[0x2C];
    s32 field_2C;
    u8 pad_030[0x08];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u8 pad_044[0x0C];
    f32 scale_50[3];
    u8 pad_05C[0x88];
    GuestPtr handle_E4;
    u8 pad_0E8[0x18];
    GuestPtr textures_100;
    u8 pad_104[0x72];
    u16 flags_176;
    u8 pad_178[0x50];
    GuestPtr record_1C8;
} FldColorskyDomeObject;

typedef struct EffectValueTrackStepEntry {
    s32 duration;
    f32 value;
} EffectValueTrackStepEntry;

typedef struct EffectValueTrackStepTable {
    s16 count;
    s16 flags;
} EffectValueTrackStepTable;

typedef struct LightEffectSetAnimRangeRecord {
    s16 second;
    s16 first;
} LightEffectSetAnimRangeRecord;

_Static_assert(sizeof(EffectTransitionDriverRecord) == 0xB4, "records keep their retail 0xB4 bytes");
_Static_assert(sizeof(EffectCommandStreamRunSource) == 0x34, "the object keeps its retail NJS_OBJECT layout");
_Static_assert(sizeof(EffectCommandStreamRunInstance) == 0xB4, "instances keep their retail 0xB4 bytes");
_Static_assert(sizeof(EffectCommandStreamRunRecord) == 0xBB1C, "the record keeps its retail 0xBB1C bytes (effect_transition_buffers_allocate)");
_Static_assert(sizeof(EffectCommandStreamRunBatch) == 0x180, "batches keep their retail 0x180 bytes (effect_instances_attach)");
_Static_assert(__builtin_offsetof(EffectCommandStreamRunRecord, model_38) == 0x38, "model at retail +0x38");
_Static_assert(__builtin_offsetof(EffectCommandStreamRunRecord, shape_54) == 0x54, "polygon list at retail +0x54");
_Static_assert(__builtin_offsetof(EffectCommandStreamRunRecord, instances_BB0C) == 0xBB0C, "instances at retail +0xBB0C");
_Static_assert(sizeof(EffectVertexRecordsBuildContext) == 0xBB1C, "the effect record keeps its retail 0xBB1C bytes");
_Static_assert(sizeof(EffectModelDrawPiecesPiece) == 0xB4, "pieces keep their retail 0xB4 bytes");
_Static_assert(__builtin_offsetof(EffectModelDrawPiecesPiece, object_04) == 0x04, "object at retail +0x04");
_Static_assert(__builtin_offsetof(EffectModelDrawPiecesPiece, alpha_A8) == 0xA8, "alpha at retail +0xA8");
_Static_assert(sizeof(EffectStripsSplitContext) == 0x180, "batches keep their retail 0x180 bytes");
_Static_assert(__builtin_offsetof(EffectStripsSplitContext, vertex_cursor_158) == 0x158, "cursors at retail +0x158");
_Static_assert(sizeof(EffectBatchRecentreContext) == 0x180, "batches keep their retail 0x180 bytes");
_Static_assert(__builtin_offsetof(FldCloud2LayerObject, x_38) == 0x38, "actor position is retail +0x38");
_Static_assert(__builtin_offsetof(FldCloud2LayerObject, handle_E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(FldCloud2LayerObject, textures_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FldCloud2LayerObject, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(FldCloud2LayerObject, record_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FldCloud2LayerObject, scroll_x_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(FldCloud2LayerObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FldColorsky2DomeObject, rotation_48) == 0x48, "actor +0x48 keeps its retail offset");
_Static_assert(__builtin_offsetof(FldColorsky2DomeObject, handle_E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(FldColorsky2DomeObject, textures_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FldColorsky2DomeObject, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(FldColorsky2DomeObject, record_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(FldColorsky2DomeObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FldColorskyDomeObject, scale_50) == 0x50, "actor scale is retail +0x50");
_Static_assert(__builtin_offsetof(FldColorskyDomeObject, handle_E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(FldColorskyDomeObject, textures_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FldColorskyDomeObject, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(FldColorskyDomeObject, record_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(FldColorskyDomeObject) <= 0x270, "the actor payload is 0x270 bytes");

extern EffectTransitionDriverTableEntry effect_transition_patterns[];
extern EffectTransitionDriverTableEntry random_battle_transition_patterns[];
extern float colorsky_sample_offsets[5][2];
extern float colorsky_open_sky_offsets[][2];
extern EffectCommandStreamRunSource effect_template_object;
extern EffectTransitionDrawContext effect_transition_draw_context;
extern unsigned char effect_transition_camera[];
extern float skies_widescreen_factor(void); /* src/features/graphics/widescreen.c */
extern u8 field_script_state[];
extern u8 event_flag_bits[];
extern u8 live_camera[];
extern float fog_near;
extern float fog_far;
extern u32 upper_mist_colour;
extern s16 effect_piece_rotation_yxz;
extern s16 effect_model_rotate_yxz;
extern void *effect_transition_scatter_params;
extern s32 effect_transition_pattern;
extern s32 effect_transition_command_delay;
extern void *effect_transition_command_cursor;
extern void *effect_transition_root_instance;
extern s32 effect_transition_instance_count;
extern EffectCommandStreamRunInstance *effect_transition_next_instance;
extern EffectTransitionBuffersAllocateRecord *effect_transition_instances;
extern void *effect_transition_instance_buffer;
extern s16 strip_chunk_length;
extern f32 effect_transition_progress;
extern EffectCommandStreamRunBatch *effect_transition_next_batch;
extern void *effect_transition_batch_buffer;
extern EffectTransitionNextVertexRecord *effect_transition_next_vertex_record;
extern void *effect_transition_vertex_records;
extern EffectTransitionBuffers *effect_transition_buffers;
extern float colorsky_vertical_scale;
extern u32 *colorsky_high_colour;
extern u32 (*colorsky_sample_colours)[3];
extern int (*colorsky_sample_points)[2];
extern int player_ship_placed;
extern s32 effect_transition_stage;
extern u8 *player_actor;
extern float view_near;
extern u32 default_texture_list[2];
extern const f32 effect_piece_flat_scale[2];

extern f64 __fabs(f64 value);
extern void bytes_clear(void *, u32);
extern float world_wrapped_distance_falloff(int, int, float, float);
extern int stage_is_open_sky(void);
extern void fade_layer_set_colour(u32);
/* How many times as far one sees over the world map with --weather; 1 without (src/features/worldmap/weather.cpp). */
extern f32 skies_weather_sight(void);
extern void route_object_fade_set_floats(float, float);
extern void route_task_release(void *);
extern int script_actor_step(void *);
extern void actor_script_state_free(void *);
extern void actor_script_state_create(void *);
extern int actor_poll_sync_record(void *);
extern void clip_planes_pop(void);
extern void clip_planes_push(void);
extern void draw_context_pop(s32 mode);
extern void draw_context_push(void *resource);
extern void draw_context_fill_defaults(s32 mode, void *resource);
extern void arena_free_list0_clone(void *block);
extern void *arena_allocate_tracked(u32 size);
extern void route_object_draw_with_textures(void *);
extern void route_object_draw_plain_wrapped(void *);
extern void texcoord_clear_tree_flags(void *value);
extern void texcoord_translate_tree(void *, int, int, int);
extern void texture_cache_release_list(void *, int);
extern void texture_cache_register_list(void *);
extern void camera_reset_view_from_eye(void *camera);
extern void fn_80232E94(void *address, u32 size);
extern s32 game_rand(void);
extern double fn_802629B0(double y, double x);
extern void light_bank1_to_view_space(void);
extern void chunk_cpu_draw_tree_effect(void *object);
extern void chunk_cpu_set_four_values(f32 *color);
extern void chunk_cpu_set_forced_strip_flags(s32 a, s32 b);
extern void chunk_cpu_set_control_flags(s32 mask);
extern void light_bank2_to_view_space(void);
extern void render_camera_set_defaults(void *data);
extern f32 angle_cosine_16bit(s32 angle);
extern float math_round_toward_zero(float);
extern f32 angle_sine_16bit(s32 angle);
extern void render_matrix_transform_point(s32 matrix, Vec3f *source, Vec3f *destination);
extern void render_matrix_rotate_zyx(s32 matrix, s32 x, s32 y, s32 z);
extern void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(s32 matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern s32 render_texture_select_list(void *resource);
extern void view_set_near_far(float, float);
extern void skies_stars_before_clouds(void); /* port */
extern void material_set_draw_parameters(int, int, int, int, int, int);
extern void *memcpy(void *destination, const void *source, unsigned int size);
extern void *memset(void *destination, int value, unsigned int size);

s32 effect_transition_driver(s32 selection);
void effect_command_stream_run(void);
void effect_instances_attach(u8 *context, EffectInstancesAttachSourceRecord *source, s32 count);
s32 effect_vertex_records_build(EffectVertexRecordsBuildContext *context, s32 argument);
void effect_records_apply_impulse(EffectRecordsApplyImpulseRecord *record, s32 count, EffectRecordsApplyImpulseVec2 *input);
void effect_records_advance_angle(MotionRecord *records, s32 count, f32 *config);
void effect_springs_randomise(EffectSpringsRandomiseRecord *records, s32 count, EffectSpringsRandomiseConfig *configs);
void effect_model_draw_pieces(void *self);
void effect_springs_step(EffectSpringsStepRecord *record, s32 count);
void magnitude_with_sign(MagnitudeWithSignRecord *record, s32 count);
int effect_strips_split(EffectStripsSplitContext *out, EffectStripsSplitOwner *owner);
void effect_batch_recentre(EffectBatchRecentreContext *context);
void effect_transition_buffers_allocate(void);
void fld_cloud2_layer(SkiesTask *task);
void fld_colorsky2_dome(SkiesTask *task);
void fld_colorsky_dome(SkiesTask *task);
int effect_value_track_step(u8 *object);
int effect_value_track_step_twin(u8 *object);
int light_effect_attach_first_keys(void *unused, u8 *object, EffectValueTrackStepTable *record, int index_wide);
int light_effect_attach_second_keys(void *unused, u8 *object, EffectValueTrackStepTable *record, int index_wide);
int light_effect_set_anim_range(void *unused, u8 *object, LightEffectSetAnimRangeRecord *record, s32 length);

/* --- 0x80097CEC: staged effect transition driver --- */

/*
 * Departure from the decomp: the
 * effect record `effect_transition_buffers` and its 0xB4-byte records keep their retail layout
 * (effect_command_stream_run, effect_vertex_records_build, effect_model_draw_pieces), so the record's instance word (+0xBB0C),
 * its record-run word (+0xBB18) and each record's vertex word (+0x08) hold guest
 * addresses (guest.h); the decomp's pointer at +0xBB0C moved the mode, count and run
 * to host +0xBB14..+0xBB20. The table entries of `effect_transition_patterns`/`random_battle_transition_patterns` are
 * {command list, strip length} words; the list is a retail address, read through
 * HOST() into the host pointer `effect_transition_command_cursor`.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * `s32 effect_transition_driver(s32 selection)`, keyed on `effect_transition_stage`. Stage 0 sets up the
 * graphics mode (chunk_cpu_set_control_flags(0x810), chunk_cpu_set_forced_strip_flags(-1, 0x800), render_camera_set_defaults, draw_context_fill_defaults)
 * and flag 0x100, picks an entry (selection -1: a random index into `random_battle_transition_patterns`;
 * another negative selection: a random index into `effect_transition_patterns`; else
 * `effect_transition_patterns[selection]`), stores its strip length and command list, resets the
 * progress, allocates the buffers (effect_transition_buffers_allocate) and falls through. Stage 1 runs the
 * command stream (effect_command_stream_run) and the spring step for `effect_transition_root_instance`; for an active
 * record in mode 0 it sets each record's value to `p * ((x/30)^2 + (y/30)^2)` and
 * copies it to its vertex's z (+0x08), then steps the instances (magnitude_with_sign when
 * `effect_transition_scatter_params` is set, effect_springs_step) and draws (effect_model_draw_pieces). The progress advances
 * by 2; stage 2 is reached at 90. Stage 2 frees the four buffers. Returns 1 in stages
 * 2 and 3, otherwise 0.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

static inline s32 effect_transition_driver_body(s32 selection)
{
    EffectTransitionDriverTableEntry *entry;

    switch (effect_transition_stage) {
    case 0:
        chunk_cpu_set_control_flags(0x810);
        chunk_cpu_set_forced_strip_flags(-1, 0x800);
        render_camera_set_defaults(effect_transition_camera);
        draw_context_fill_defaults(1, &effect_transition_draw_context);
        effect_transition_draw_context.flags_08 |= 0x100;
        if (selection < 0) {
            effect_transition_pattern = (s32)(10.0f * (3.0517578e-5f * (f32)game_rand()));
            if (selection == -1) {
                entry = &random_battle_transition_patterns[effect_transition_pattern];
            } else {
                entry = &effect_transition_patterns[effect_transition_pattern];
            }
        } else {
            effect_transition_pattern = selection;
            entry = &effect_transition_patterns[selection];
        }
        strip_chunk_length = entry->value_04;
        effect_transition_progress = 0.0f;
        effect_transition_command_cursor = HOST(entry->value_00);
        effect_transition_command_delay = 1;
        effect_transition_stage = 1;
        effect_transition_buffers_allocate();
        /* fall through */
    case 1: {
        EffectTransitionBuffers *owner;

        draw_context_push(&effect_transition_draw_context);
        effect_command_stream_run();
        effect_springs_step(effect_transition_root_instance, 1);
        owner = effect_transition_buffers;
        if (owner->count != 0) {
            s32 count = owner->count_BB14;

            if (count != 0) {
                EffectTransitionDriverRecord *record = (EffectTransitionDriverRecord *)HOST(owner->records);

                switch (owner->field_BB10) {
                case 0: {
                    f32 divisor = 30.0f;

                    while (count > 0) {
                        EffectTransitionDriverOutput *output = (EffectTransitionDriverOutput *)HOST(record->output_08);
                        f32 x = record->x_8C / divisor;
                        f32 y = record->y_90 / divisor;
                        f32 scale = effect_transition_progress;

                        record->value_94 = scale * (x * x) + scale * (y * y);
                        output->value_08 = record->value_94;
                        record++;
                        count--;
                    }
                    break;
                }
                }
            }
            if (effect_transition_scatter_params != 0) {
                magnitude_with_sign(HOST(owner->pieces), owner->count);
            }
            effect_springs_step(HOST(owner->pieces), owner->count);
        }
        effect_model_draw_pieces(effect_transition_root_instance);
        draw_context_pop(0);
        effect_transition_progress += 2.0f;
        if (effect_transition_progress >= 90.0f) {
            effect_transition_stage = 2;
        }
        break;
    }
    case 2:
        arena_free_list0_clone(effect_transition_buffers);
        effect_transition_buffers = 0;
        arena_free_list0_clone(effect_transition_vertex_records);
        effect_transition_vertex_records = 0;
        arena_free_list0_clone(effect_transition_batch_buffer);
        effect_transition_batch_buffer = 0;
        arena_free_list0_clone(effect_transition_instance_buffer);
        effect_transition_instance_buffer = 0;
        effect_transition_stage = 3;
        return 1;
    case 3:
        return 1;
    default:
        break;
    }
    return 0;
}

s32 effect_transition_driver(s32 selection)
{
    return effect_transition_driver_body(selection);
}

/* --- 0x80098084: run the effect command stream --- */

/*
 * Departure from the decomp: the
 * effect record (`effect_transition_buffers`, one 0xBB1C-byte block, effect_transition_buffers_allocate), the 0x180-byte
 * batches, the 0xB4-byte instances and the 0xC-byte commands keep their retail
 * layout. The record and each batch embed a copy of the template object
 * `effect_template_object` (NJS_OBJECT, +0x04) and its chunk model (NJS_CNK_MODEL, +0x38) that
 * the Ninja walkers draw (chunk_cpu_walk_tree_without_motion, chunk_cpu_draw_model_effect), so every pointer word in them
 * holds a guest address (guest.h), as do the record's and batch's vertex and polygon
 * list words (+0x50/+0x54), the record's instance word (+0xBB0C), each instance's
 * object word (+0x04, effect_model_draw_pieces draws it) and each command's data word (+0x08,
 * the retail address in the command lists of `effect_transition_patterns`, config/data_layouts.json).
 * The decomp's pointers there moved every later field. Vertex lists are 32-bit words
 * in host order (src/formats/model_data.c), so a vertex list's size in words is the
 * high half of its header word (retail's halfword at +0); polygon lists are 16-bit
 * units, so a material colour is stored as two units, high one first, as material_apply_material_chunk
 * reads it. effect_vertex_records_build takes the kind-4 value as an s32 (it is the mode effect_transition_driver
 * reads at +0xBB10).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Per frame: returns when there is no list (`effect_transition_command_cursor`) or the countdown
 * `effect_transition_command_delay` is still positive after decrementing. Each command is {delay, kind,
 * slot, value, data} and targets record `effect_transition_buffers[slot]`; the loop runs while the
 * command's delay is 0 and the last delay reloads the countdown. Kind 0 ends the list;
 * 2 clones the source object (the template for a negative value, else a record's)
 * with its model, polygon and vertex lists into the record and attaches one instance
 * from `effect_transition_next_instance`; 3 attaches an instance sharing the source's lists; 5 clones
 * 0x600 batches from the source, splits its strips into them (effect_strips_split) and
 * attaches them (effect_instances_attach); 4, 6, 10, 11 and 13 forward to effect_vertex_records_build,
 * effect_springs_randomise, effect_records_apply_impulse and effect_records_advance_angle; 12 numbers the instances; 16 scatters
 * their speeds; 17 sets the material colours, flag 0x800 and every instance's scale
 * to `value / lbl_80348C08`; 7, 8 and 9 set globals.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline EffectCommandStreamRunModel *effect_command_stream_run_model(EffectCommandStreamRunSource *source)
{
    return (EffectCommandStreamRunModel *)HOST(source->model_04);
}

static inline EffectCommandStreamRunMesh *effect_command_stream_run_mesh(GuestPtr mesh)
{
    return (EffectCommandStreamRunMesh *)HOST(mesh);
}

static inline EffectCommandStreamRunShape *effect_command_stream_run_shape(GuestPtr shape)
{
    return (EffectCommandStreamRunShape *)HOST(shape);
}

static inline EffectCommandStreamRunInstance *effect_command_stream_run_instances(EffectCommandStreamRunRecord *record)
{
    return (EffectCommandStreamRunInstance *)HOST(record->instances_BB0C);
}

/* A material colour in a polygon list: two 16-bit units in host order, the high
 * one first (material_apply_material_chunk reads them as a pair). */
static inline void effect_command_stream_run_colour(u32 *slot, u32 value)
{
    u16 *units = (u16 *)slot;

    units[0] = (u16)(value >> 16);
    units[1] = (u16)value;
}

static inline EffectCommandStreamRunSource *effect_command_stream_run_source(s32 index)
{
    if (index < 0) {
        return &effect_template_object;
    }
    return &(*(EffectCommandStreamRunRecord * *)&effect_transition_buffers)[index].source_04;
}

static inline void effect_command_stream_run_attach_instance(EffectCommandStreamRunRecord *record, EffectCommandStreamRunSource *source)
{
    EffectCommandStreamRunInstance *instance;

    instance = effect_transition_next_instance;
    record->active_00 = 1;
    record->count_BB08 = 1;
    record->instances_BB0C = GUEST(instance);
    effect_transition_next_instance++;
    effect_transition_instance_count++;
    memset(instance, 0, sizeof(EffectCommandStreamRunInstance));
    instance->source_04 = GUEST(source);
    instance->state_00 = 1;
    fn_80232E94(instance, sizeof(EffectCommandStreamRunInstance));
}

static inline void effect_command_stream_run_bind_shared(EffectCommandStreamRunRecord *record, s32 index)
{
    EffectCommandStreamRunSource *source;
    EffectCommandStreamRunModel *model;

    if (index < 0) {
        source = &effect_template_object;
    } else {
        source = &(*(EffectCommandStreamRunRecord * *)&effect_transition_buffers)[index].source_04;
    }
    model = effect_command_stream_run_model(source);
    effect_command_stream_run_attach_instance(record, source);
    record->mesh_50 = model->mesh_00;
    record->shape_54 = model->shape_04;
}

static inline void effect_command_stream_run_clone_batches(EffectCommandStreamRunSource *source)
{
    EffectCommandStreamRunModel *model;
    EffectCommandStreamRunBatch *batch;
    s32 i;

    batch = effect_transition_next_batch;
    for (i = 0; i < 0x600; i++) {
        batch->mesh_50 = GUEST(batch->mesh_data_58);
        batch->shape_54 = GUEST(batch->shape_data_F8);
        batch->source_04.model_04 = GUEST(&batch->model_38);
        model = effect_command_stream_run_model(source);
        memcpy(&batch->source_04, source, sizeof(EffectCommandStreamRunSource));
        memcpy(&batch->model_38, model, 0x18);
        memcpy(effect_command_stream_run_shape(batch->shape_54), effect_command_stream_run_shape(model->shape_04), 0x18);
        memcpy(effect_command_stream_run_mesh(batch->mesh_50), effect_command_stream_run_mesh(model->mesh_00), 0x20);
        batch->source_04.model_04 = GUEST(&batch->model_38);
        batch->model_38.mesh_00 = batch->mesh_50;
        batch->model_38.shape_04 = batch->shape_54;
        batch++;
    }
}

static inline void effect_command_stream_run_spawn_batches(EffectCommandStreamRunRecord *record, s32 index)
{
    EffectCommandStreamRunSource *source;
    s32 count;

    if (index < 0) {
        source = &effect_template_object;
    } else {
        source = &(*(EffectCommandStreamRunRecord * *)&effect_transition_buffers)[index].source_04;
    }
    effect_command_stream_run_clone_batches(source);
    count = effect_strips_split(effect_transition_next_batch, source);
    effect_instances_attach(record, effect_transition_next_batch, count);
    effect_transition_next_batch += count;
}

static inline void effect_command_stream_run_scatter_speed(EffectCommandStreamRunRecord *record, EffectCommandStreamRunVec2 *input, int index_wide)
{
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 count;
    EffectCommandStreamRunInstance *instance;
    s32 i;

    count = record->count_BB08;
    instance = effect_command_stream_run_instances(record);
    effect_transition_scatter_params = input;
    for (i = 0; i < count; i++) {
        instance->index_AC = index;
        instance->speed_B0 = input->scale_18 * (3.0517578e-5f * (f32)game_rand() - 0.5);
        instance++;
    }
}

void effect_command_stream_run(void)
{
    s16 delay;
    void *data;
    EffectCommandStreamRunRecord *record;
    EffectCommandStreamRunSource *source;
    EffectCommandStreamRunModel *model;
    EffectCommandStreamRunMesh *mesh;
    EffectCommandStreamRunShape *shape;
    s32 i;
    EffectCommandStreamRunInstance *entry;
    EffectCommandStreamRunInstance *instance;
    EffectTransitionCommandCursor *command;
    s16 kind;
    s16 slot;
    s16 value;
    u32 size;
    s32 count;
    f32 speed;

    if ((*(EffectTransitionCommandCursor * *)&effect_transition_command_cursor) == 0) {
        return;
    }
    if (effect_transition_command_delay != 0) {
        effect_transition_command_delay = effect_transition_command_delay - 1;
    }
    if (effect_transition_command_delay > 0) {
        return;
    }
    do {
        command = (*(EffectTransitionCommandCursor * *)&effect_transition_command_cursor);
        slot = command->slot;
        kind = command->kind;
        value = command->value_06;
        delay = command->delay;
        data = HOST(command->data_08);
        (*(EffectTransitionCommandCursor * *)&effect_transition_command_cursor) = command + 1;
        record = &(*(EffectCommandStreamRunRecord * *)&effect_transition_buffers)[slot];
        switch (kind) {
        case 0:
            (*(EffectTransitionCommandCursor * *)&effect_transition_command_cursor) = 0;
            return;
        case 7:
            *(*(u16 * *)&effect_transition_root_instance) = 0;
            break;
        case 2:
            source = effect_command_stream_run_source(value);
            record->mesh_50 = GUEST(record->mesh_data_58);
            record->shape_54 = GUEST(record->shape_data_9518);
            record->source_04.model_04 = GUEST(&record->model_38);
            model = effect_command_stream_run_model(source);
            memcpy(&record->source_04, source, sizeof(EffectCommandStreamRunSource));
            memcpy(&record->model_38, model, 0x18);
            memcpy(effect_command_stream_run_shape(record->shape_54), effect_command_stream_run_shape(model->shape_04), 0x18);
            memcpy(effect_command_stream_run_mesh(record->mesh_50), effect_command_stream_run_mesh(model->mesh_00), 0x20);
            record->source_04.model_04 = GUEST(&record->model_38);
            record->model_38.mesh_00 = record->mesh_50;
            record->model_38.shape_04 = record->shape_54;
            mesh = effect_command_stream_run_mesh(effect_command_stream_run_model(source)->mesh_00);
            size = (u16)(mesh->header_00 >> 16) * 4;
            memcpy(effect_command_stream_run_mesh(record->mesh_50)->vertices_08, mesh->vertices_08, size);
            fn_80232E94(effect_command_stream_run_mesh(record->mesh_50)->vertices_08, size);
            shape = effect_command_stream_run_shape(effect_command_stream_run_model(source)->shape_04);
            size = (shape->count_12 + 1) * 2;
            memcpy(effect_command_stream_run_shape(record->shape_54)->points_16, shape->points_16, size);
            fn_80232E94(effect_command_stream_run_shape(record->shape_54)->points_16, size);
            instance = effect_transition_next_instance;
            record->active_00 = 1;
            record->count_BB08 = 1;
            record->instances_BB0C = GUEST(instance);
            effect_transition_next_instance++;
            effect_transition_instance_count++;
            memset(instance, 0, sizeof(EffectCommandStreamRunInstance));
            instance->source_04 = GUEST(&record->source_04);
            instance->state_00 = 1;
            fn_80232E94(instance, sizeof(EffectCommandStreamRunInstance));
            shape = effect_command_stream_run_shape(record->shape_54);
            shape->flags_10 |= 0x400;
            effect_command_stream_run_colour(&shape->first_04, -1);
            effect_command_stream_run_colour(&shape->second_08, -1);
            break;
        case 3:
            effect_command_stream_run_bind_shared(record, value);
            break;
        case 4:
            effect_vertex_records_build(record, value);
            break;
        case 17:
            speed = (f32)value / 100.0f;
            shape = effect_command_stream_run_shape(record->shape_54);
            effect_command_stream_run_colour(&shape->first_04, 0x1FFFFFF);
            effect_command_stream_run_colour(&shape->second_08, 0);
            shape->flags_10 |= 0x800;
            count = record->count_BB08;
            instance = effect_command_stream_run_instances(record);
            while (count-- > 0) {
                instance->scale_A8 = speed;
                instance++;
            }
            break;
        case 5:
            effect_command_stream_run_spawn_batches(record, value);
            break;
        case 6:
            effect_springs_randomise((*(u16 * *)&effect_transition_root_instance), 1, data);
            break;
        case 10:
            effect_records_apply_impulse(effect_command_stream_run_instances(record), record->count_BB08, data);
            break;
        case 16:
            effect_command_stream_run_scatter_speed(record, data, 0);
            break;
        case 11:
            effect_records_advance_angle(effect_command_stream_run_instances(record), record->count_BB08, data);
            break;
        case 12:
            count = record->count_BB08;
            entry = effect_command_stream_run_instances(record);
            switch (value) {
            case 0:
                i = 0;
                while (count-- > 0) {
                    entry->index_02 = i;
                    i++;
                    entry++;
                }
                break;
            }
            break;
        case 13:
            effect_springs_randomise(effect_command_stream_run_instances(record), record->count_BB08, data);
            break;
        case 9:
            effect_piece_rotation_yxz = value;
            break;
        case 8:
            effect_model_rotate_yxz = value;
            break;
        }
    } while (delay == 0);
    effect_transition_command_delay = delay;
}

/* --- 0x800986C8: attach a run of 0xB4-byte instances to an effect record from its batches --- */

/*
 * Departure from the decomp: the record and the instances keep their retail
 * layout (effect_command_stream_run, effect_model_draw_pieces), so the record's instance word (+0xBB0C) and
 * each instance's object word (+0x04, the batch's NJS_OBJECT at +0x04, which
 * effect_model_draw_pieces draws through the Ninja walkers) hold guest addresses (guest.h)
 * instead of host pointers, which would overrun the 4-byte slots.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Marks the record active, stores the count at +0xBB08 and the next free instance of
 * `effect_transition_next_instance` at +0xBB0C, and advances `effect_transition_next_instance` and the counter
 * `effect_transition_instance_count` by the count. For each 0x180-byte batch with a non-zero first word,
 * the instance is cleared, pointed at the batch's object, activated, and given the
 * batch's centre (+0x178/+0x17C) as its x/y (+0x8C/+0x90).
 */

void effect_instances_attach(u8 *context,
                 EffectInstancesAttachSourceRecord *source,
                 s32 count) {
    EffectInstancesAttachDestinationRecord *destination = (*(EffectInstancesAttachDestinationRecord * *)&effect_transition_next_instance);
    s32 index = 0;
    s32 one = 1;

    *(u32 *)context = one;
    *(s32 *)(context + 0xBB08) = count;
    *(GuestPtr *)(context + 0xBB0C) = GUEST(destination);
    (*(EffectInstancesAttachDestinationRecord * *)&effect_transition_next_instance) += count;
    effect_transition_instance_count += count;

    while (index < count) {
        if (*(s32 *)source != 0) {
            memset(destination, 0, sizeof(*destination));
            *(GuestPtr *)((u8 *)destination + 0x4) = GUEST((u8 *)source + 0x4);
            *(u16 *)destination = one;
            *(f32 *)((u8 *)destination + 0x8C) =
                *(f32 *)((u8 *)source + 0x178);
            *(f32 *)((u8 *)destination + 0x90) =
                *(f32 *)((u8 *)source + 0x17C);
        }
        index++;
        destination++;
        source++;
    }
}

/* --- 0x8009877C: build one 0xB4-byte record per vertex of an effect record's model --- */

/*
 * Departure from the decomp: the effect record and the records keep their retail
 * layout (effect_command_stream_run, effect_transition_driver), so the record's object model word (+0x08, the
 * NJS_OBJECT at +0x04), the model's vertex list word, the record's record-run word
 * (+0xBB18) and each record's vertex word (+0x08) hold guest addresses (guest.h);
 * the decomp's pointers moved +0xBB14 and the records' floats. The vertex list is
 * 32-bit words in host order (src/formats/model_data.c), so its vertex count is
 * the high half of word 1 (retail's halfword at +4). The second argument is the
 * s32 mode word effect_transition_driver switches on at +0xBB10 (effect_command_stream_run passes the command's
 * s16 value), not a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Stores the mode at +0xBB10, then for each vertex (six floats, 0x18 bytes) of the
 * record's vertex list clears a record from `effect_transition_next_vertex_record`, activates it, points it
 * at the vertex, copies the six floats to +0x8C..+0xA0 and flushes it. Publishes
 * the count at +0xBB14 and the run at +0xBB18, advances `effect_transition_next_vertex_record` past it and
 * returns the count.
 */

s32 effect_vertex_records_build(EffectVertexRecordsBuildContext *context, s32 argument) {
    EffectTransitionNextVertexRecord *record = effect_transition_next_vertex_record;
    EffectVertexRecordsBuildSourceHeader *source;
    s32 count;
    EffectVertexRecordsBuildSourceRecord *source_record;
    s32 index = 0;

    context->argument_BB10 = argument;
    source = (EffectVertexRecordsBuildSourceHeader *)HOST(((EffectVertexRecordsBuildSourceContainer *)HOST(context->source_08))->header);
    count = (s16)(source->count_04 >> 16);
    source_record = source->records;

    while (index < count) {
        memset(record, 0, sizeof(*record));
        record->state_00 = 1;
        record->source = GUEST(source_record);
        record->value_8C = source_record->values[0];
        record->value_90 = source_record->values[1];
        record->value_94 = source_record->values[2];
        record->value_98 = source_record->values[3];
        record->value_9C = source_record->values[4];
        record->value_A0 = source_record->values[5];
        fn_80232E94(record, sizeof(*record));
        index++;
        record++;
        source_record++;
    }

    context->count_BB14 = count;
    context->records_BB18 = GUEST(effect_transition_next_vertex_record);
    effect_transition_next_vertex_record = record;
    return count;
}

/* --- 0x8009884C: push a set of effect records along a direction --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * effect_records_apply_impulse: push a set of effect records along a direction.
 *
 * Game: for each 0xB4-byte record rotates the impulse into the record's own direction and adds it
 *   to its position and velocity channels.
 * In: records, count, a two-float impulse.
 * Out: none.
 * Side effects: writes the records.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_records_apply_impulse(EffectRecordsApplyImpulseRecord *record, s32 count, EffectRecordsApplyImpulseVec2 *input)
{
    Vec3f vector;
    Vec3f result;
    f32 factor;
    f32 scale;
    f32 product;
    f32 x;
    f32 sign;
    f32 length;
    f32 y;
    f32 scaled;
    s32 i;
    s32 angle_b;
    s32 angle_a;

    y = input->y;
    x = input->x;
    sign = 1.0f;
    if (y < 0.0f) {
        sign = -1.0f;
        y = -y;
    }
    if (x) {
        vector.x = 0.0f;
        vector.y = 0.0f;
        vector.z = y;
    }
    product = y * x;
    scale = 10430.381f;
    factor = 100.0f;
    for (i = 0; i < count; i++, record++) {
        record->state_00 = 1;
        angle_a = (s32)(scale * (f32)fn_802629B0(record->direction_y_90, record->direction_x_8C));
        angle_b = (s32)(scale * (f32)fn_802629B0(record->direction_x_8C / angle_cosine_16bit(angle_a), x));
        length = x / angle_cosine_16bit(angle_b);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_set_identity(0);
        vector.z = product / length;
        render_matrix_rotate_zyx(0, 0, angle_b, angle_a);
        render_matrix_transform_point(0, &vector, &result);
        render_matrix_pop();
        record->x_14 = record->x_14 + result.x;
        record->y_24 = record->y_24 + result.y;
        record->z_34 = result.z * sign + record->z_34;
        record->flag_0C = 1;
        record->flag_1C = 1;
        record->flag_2C = 1;
        scaled = factor * result.x;
        record->speed_x_54 = scaled * sign + record->speed_x_54;
        record->velocity_x_50 = result.x * sign + record->velocity_x_50;
        record->flag_4C = 1;
        scaled = factor * result.y;
        record->speed_y_44 = record->speed_y_44 - scaled * sign;
        record->velocity_y_40 = record->velocity_y_40 - result.y * sign;
        record->flag_3C = 1;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80098A68: advance the angle of a set of effect records --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * effect_records_advance_angle: advance the angle of a set of effect records.
 *
 * Game: adds to each record's angle accumulator (+2) amounts from its two direction components
 *   over the two rates, plus two random amounts.
 * In: records, count, four floats: rate, random, rate, random.
 * Out: none.
 * Side effects: writes the records; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_records_advance_angle(MotionRecord *records, s32 count, f32 *config)
{
    f32 rateZ;
    f32 rateX;
    f32 randomZ;
    f32 randomX;
    f32 sign;
    s32 i;

    rateX = config[0];
    rateZ = config[2];
    randomZ = config[3];
    randomX = config[1];
    sign = 1.0f;
    if (rateX < 0.0f) {
        sign = -1.0f;
        rateX = -rateX;
    }
    if (rateZ < 0.0f) {
        sign = -1.0f;
        rateZ = -rateZ;
    }
    for (i = 0; i < count; i++, records++) {
        if (rateZ != 0.0f) {
            records->accumulator += (s32)((1.0f * records->value90 + 256.0f) / rateZ);
        }
        if (randomZ != 0.0f) {
            records->accumulator += (short)(randomZ * (3.0517578e-5f * (f32)game_rand()));
        }
        if (rateX != 0.0f) {
            records->accumulator += (s32)((sign * records->value8C + 256.0f) / rateX);
        }
        if (randomX != 0.0f) {
            records->accumulator += (short)(randomX * (3.0517578e-5f * (f32)game_rand()));
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80098C58: give a set of effect records random spring speeds --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * effect_springs_randomise: give a set of effect records random spring speeds.
 *
 * Game: for each record and each of its eight springs with an enabled config entry adds a random
 *   acceleration and speed from the entry and sets the limit.
 * In: records, count, eight config entries.
 * Out: none.
 * Side effects: writes the records; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_springs_randomise(EffectSpringsRandomiseRecord *records, s32 count, EffectSpringsRandomiseConfig *configs)
{
    s32 i;
    s32 j;
    EffectSpringsRandomiseSpring *spring;
    EffectSpringsRandomiseConfig *table;
    EffectSpringsRandomiseConfig *config;

    table = configs;
    for (i = 0; i < count; i++, records++) {
        records->active_00 = 1;
        spring = records->springs_0C;
        config = table;
        j = 0;
        do {
            if (config->enabled_00 != 0) {
                spring->enabled_00 = 1;
                spring->velocity_04 += config->velocity_scale_04 * (3.0517578e-5f * (f32)game_rand()) + config->velocity_base_08;
                if (config->bias_0C) {
                    if (spring->velocity_04 > 0.0f) {
                        spring->velocity_04 += config->bias_0C;
                    }
                    if (spring->velocity_04 < 0.0f) {
                        spring->velocity_04 -= config->bias_0C;
                    }
                }
                spring->speed_08 += config->speed_scale_14 * (3.0517578e-5f * (f32)game_rand()) + config->speed_base_18;
                spring->limit_0C = config->limit_10;
            }
            j++;
            spring++;
            config++;
        } while (j < 8);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80098DA4: draw a model and its child pieces through the matrix stack --- */

/*
 * Whole-function asm in the decomp, written from its C reference in
 * the decompiled source and the arithmetic of the asm. The scene root behind
 * `effect_transition_buffers` (a host pointer, config/retail_data.json) and its 0xB4-byte pieces
 * are taken at their retail layout, the sizes their builders step by (effect_instances_attach,
 * effect_command_stream_run: pieces 0xB4 apart from `effect_transition_next_instance`), with the root's shape word
 * (+0x54), its piece-array word (+0xBB0C) and each piece's object word (+0x04) as
 * guest addresses, read through HOST(), as the builders' overrides store them
 * (effect_command_stream_run, effect_instances_attach; effect_transition_driver reads the same record). Each piece's
 * object is an NJS_OBJECT at retail layout inside the record or a batch, which the
 * Ninja walkers draw (chunk_cpu_draw_tree_effect, chunk_cpu_walk_tree_without_motion). The viewport `projection_state` keeps
 * its retail layout.
 * porting rules: "Assembly-owned replacement boundaries" (effect_model_draw_pieces); "ABI and data
 * assumptions to preserve now"; Decision 0008.
 *
 * Sets up the camera (camera_reset_view_from_eye(effect_transition_camera)), pushes an identity matrix,
 * (port, --widescreen: scales x by the width factor, so the pieces cover the wide frame), translates by (x, y, z - viewport[6]) of `self` (+0x8C..+0x94) and rotates by its
 * s16sat angles (+0x98..+0xA0) in the order effect_model_rotate_yxz selects (render_matrix_rotate_yxz, else
 * render_matrix_rotate_zyx); binds the texture list default_texture_list; when the root's shape has flag
 * 0x800 at +0x10, sets the material colour {self alpha (+0xA8), 1, 1, 1}. Then for
 * each of the root's +0xBB08 pieces whose active halfword is set: one with x, y or z
 * outside -1200..1200 is deactivated (active = 0) and skipped; otherwise a matrix is
 * pushed, translated by its position and either (mode <= 0) rotated by its s16sat
 * angles (order by effect_piece_rotation_yxz) and scaled uniformly by 1 + scale (+0xA4), or (mode
 * > 0) scaled by (0.9090909, 1, 1); its object is drawn (chunk_cpu_draw_tree_effect) and the matrix
 * popped. A final pop closes the pass. Retail converts each angle through the GQR5
 * s16 fast cast (psq_st), which truncates toward zero and saturates to
 * -32768..32767, as below.
 */

static s32 s16sat(f32 value)
{
    if (value >= 32767.0f) {
        return 32767;
    }
    if (value <= -32768.0f) {
        return -32768;
    }
    if (value != value) {
        return 0;
    }
    return (s16)value;
}

void effect_model_draw_pieces(void *self)
{
    EffectModelDrawPiecesPiece *object = self;
    EffectTransitionBuffers *root = (*(EffectTransitionBuffers * *)&effect_transition_buffers);
    EffectModelDrawPiecesShape *shape;
    EffectModelDrawPiecesPiece *piece;
    f32 color[4];
    f32 scale;
    s32 i;

    camera_reset_view_from_eye(effect_transition_camera);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)(void *))render_matrix_set_identity)(0);
    /* Port: --widescreen (docs/widescreen.md, "The battle transition"). The pieces start as
     * the 4:3 screen (the template is 640 x 480 at the projection's distance) and carry the
     * capture of the whole wide frame, so they are stretched across it in view space:
     * x times the width factor, which is 1 with the option off. */
    render_matrix_scale(0, skies_widescreen_factor(), 1.0f, 1.0f);
    render_matrix_translate(0, object->x_8C, object->y_90, object->z_94 - projection_state.distance);
    if (effect_model_rotate_yxz != 0) {
        render_matrix_rotate_yxz(0, s16sat(object->rotation_98[0]), s16sat(object->rotation_98[1]),
                    s16sat(object->rotation_98[2]));
    } else {
        ((void (*)(void *, s32, s32, s32))render_matrix_rotate_zyx)(0, s16sat(object->rotation_98[0]), s16sat(object->rotation_98[1]),
                    s16sat(object->rotation_98[2]));
    }
    render_texture_select_list(default_texture_list);

    if (root->shape != 0) {
        shape = (EffectModelDrawPiecesShape *)HOST(root->shape);
        if ((shape->flags_10 & 0x800) != 0) {
            color[0] = object->alpha_A8;
            color[1] = 1.0f;
            color[2] = 1.0f;
            color[3] = 1.0f;
            chunk_cpu_set_four_values(color);
        }
    }

    if (root->count != 0) {
        piece = (EffectModelDrawPiecesPiece *)HOST(root->pieces);
        for (i = 0; i < root->count; i++, piece++) {
            if (piece->active_00 == 0) {
                continue;
            }
            if (piece->x_8C < -1200.0f || piece->x_8C > 1200.0f ||
                piece->y_90 < -1200.0f || piece->y_90 > 1200.0f ||
                piece->z_94 < -1200.0f || piece->z_94 > 1200.0f) {
                piece->active_00 = 0;
                continue;
            }

            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_translate(0, piece->x_8C, piece->y_90, piece->z_94);
            if (piece->mode_02 <= 0) {
                if (effect_piece_rotation_yxz != 0) {
                    render_matrix_rotate_yxz(0, s16sat(piece->rotation_98[0]), s16sat(piece->rotation_98[1]),
                                s16sat(piece->rotation_98[2]));
                } else {
                    ((void (*)(void *, s32, s32, s32))render_matrix_rotate_zyx)(0, s16sat(piece->rotation_98[0]), s16sat(piece->rotation_98[1]),
                                s16sat(piece->rotation_98[2]));
                }
                scale = 1.0f + piece->scale_A4;
                render_matrix_scale(0, scale, scale, scale);
            } else {
                render_matrix_scale(0, effect_piece_flat_scale[0], 1.0f, 1.0f);
            }
            if (skies_scene_live == 0 ||
                skies_scene_take_chunks(HOST(piece->object_04), SKIES_SCENE_CHUNKS_EFFECT, __builtin_return_address(0)) == 0) {
                chunk_cpu_draw_tree_effect(HOST(piece->object_04)); /* port: else the scene draws it (decision 0054) */
            }
            render_matrix_pop();
        }
    }
    render_matrix_pop();
}

/* --- 0x80099078: step the springs of a set of effect records --- */

static inline f64 fabs(f64 value)
{
    return __fabs(value);
}

/*
 * effect_springs_step: step the springs of a set of effect records.
 *
 * Game: after a record's delay, each enabled spring adds its acceleration to its speed and its
 *   speed to its position; past the limit the acceleration is scaled by lbl_80348C10.
 * In: records, count.
 * Out: none.
 * Side effects: writes the records.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_springs_step(EffectSpringsStepRecord *record, s32 count)
{
    s32 i;
    s32 j;
    EffectSpringsRandomiseSpring *spring;
    f32 *position;

    for (i = 0; i < count; i++, record++) {
        if (record->delay_02 > 0) {
            record->delay_02--;
        } else if (record->active_00 != 0) {
            position = record->positions_8C;
            spring = record->springs_0C;
            for (j = 0; j < 8; j++, spring++, position++) {
                if (spring->enabled_00 != 0) {
                    spring->speed_08 += spring->velocity_04;
                    *position += spring->speed_08;
                    if (spring->limit_0C != 0.0f && (f32)fabs(spring->speed_08) >= spring->limit_0C) {
                        spring->velocity_04 = spring->velocity_04 * 0.5;
                    }
                }
            }
        }
    }
}

/* --- 0x800991AC: |magnitude| carrying the sign of direction --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* |magnitude| carrying the sign of direction; zero when direction is zero.
 * The single-precision copy keeps a literal magnitude in the f32 constant pool. */
static inline f32 magnitude_with_sign_signed(f32 magnitude, f32 direction)
{
    f32 value = magnitude;
    double absolute = __fabs(value);
    f32 result = (f32)absolute;

    if (direction < 0.0f) {
        result = -result;
    }
    if (direction == 0.0f) {
        result = 0.0f;
    }
    return result;
}

void magnitude_with_sign(MagnitudeWithSignRecord *record, s32 count)
{
    f32 target_speed = (*(EffectTransitionScatterParams * *)&effect_transition_scatter_params)->target_speed;
    f32 angular_rate = (*(EffectTransitionScatterParams * *)&effect_transition_scatter_params)->angular_rate;
    f32 deceleration = (*(EffectTransitionScatterParams * *)&effect_transition_scatter_params)->deceleration;
    f32 lift_rate = (*(EffectTransitionScatterParams * *)&effect_transition_scatter_params)->lift_rate;
    f32 range = (*(EffectTransitionScatterParams * *)&effect_transition_scatter_params)->range;
    s32 angle_index;
    s32 i;
    s32 ramp_duration = (*(EffectTransitionScatterParams * *)&effect_transition_scatter_params)->ramp_duration;

    for (i = 0; i < count; i++, record++) {
        if (record->delay > 0) {
            record->delay--;
        } else if (record->active != 0) {
            s32 quantized_angle = (s32)(10430.381f * (f32)fn_802629B0(record->velocity_y_90, record->velocity_x_8C));
            f32 angle = (f32)quantized_angle;
            f32 speed = record->velocity_x_8C / angle_cosine_16bit((s32)(f32)quantized_angle);
            f32 difference;
            f32 weight;
            f32 weight2;
            f32 weight4;
            f32 weight8;
            f32 adjusted;
            f32 lift_sign;

            speed *= 1.0f + record->growth_B0;
            difference = speed - target_speed;
            weight = (range - (f32)__fabs(difference)) / range;
            weight2 = weight * weight;
            weight4 = weight2 * weight2;
            weight8 = weight4 * weight4;
            if (record->age_AC < ramp_duration) {
                weight2 = weight2 * (f32)record->age_AC / (f32)ramp_duration;
                weight8 = weight8 * (f32)record->age_AC / (f32)ramp_duration;
                record->age_AC++;
            }
            if (difference >= 0.0f) {
                adjusted = speed - deceleration * weight2;
                if (adjusted < target_speed) {
                    adjusted = target_speed;
                }
            } else {
                adjusted = speed;
            }
            angle += angular_rate * weight2;
            angle_index = (s32)angle;
            record->velocity_x_8C = adjusted * angle_cosine_16bit(angle_index);
            record->velocity_y_90 = adjusted * angle_sine_16bit(angle_index);
            lift_sign = magnitude_with_sign_signed(0.0f, lift_rate);
            record->height_94 += lift_rate * weight8 + lift_sign;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8009944C: split a model's triangle strips into fixed-length strips, one per 0x180-byte batch --- */

/*
 * Departure from the decomp: the object (NJS_OBJECT), its chunk
 * model (NJS_CNK_MODEL) and the batches keep their retail layout (effect_command_stream_run), so
 * the object's model word, the model's vertex and polygon list words, each batch's
 * list words (+0x50/+0x54) and its four cursors (+0x158..+0x164) hold guest
 * addresses (guest.h). The cursors step by bytes, as retail's pointers did: a block's
 * guest addresses are contiguous. The vertex list is 32-bit words in host order
 * (src/formats/model_data.c), so the strip's vertex count and size in words go to the
 * high halves of words 1 and 0 (retail's halfwords at +4 and +0); the polygon list's
 * units are in host order apart from the two texture coordinate units of each strip
 * vertex, which are copied as they are. The padding test reads the cursor's guest
 * address, which has retail's alignment.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * The model's polygon list holds a strip count at +0x14 and strips from +0x16: a count
 * unit (bit 15 marks a reversed strip; retail negates the zero-extended unit) and
 * `count` triples {vertex, u, v}. Each strip is cut into chunks of `strip_chunk_length`
 * vertices overlapping by two; each chunk resets the batch's cursors, writes a running
 * index and the u/v units to the index list, copies the 24-byte vertex, flips the
 * winding, recentres (effect_batch_recentre) and finalises the batch's lists (strip count
 * negated for a negative winding, vertex count, 0xFF vertex sentinel, size, 4-byte
 * index padding, length and strip counters, 0xFF end), then marks the batch active.
 * Returns the number of batches filled, at most 0x600.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* One 0x180-byte strip output record; the caller passes an array of them. */

/* Stores one polygon list unit at a cursor and advances it. */
static inline void put_unit(GuestPtr *cursor, int value_wide) {
    u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    *(u16 *)HOST(*cursor) = value;
    *cursor += sizeof(u16);
}

static inline void begin_strip(EffectStripsSplitContext *out, int winding) {
    out->vertex_cursor_158 = out->vertex_buffer_50 + 8;
    out->vertex_base_15C = out->vertex_cursor_158;
    out->index_cursor_164 = out->index_buffer_54 + 0x16;
    out->strip_header_160 = out->index_cursor_164;
    out->index_cursor_164 += sizeof(u16);
    out->vertex_count_168 = 0;
    out->strip_count_16C = 0;
    out->index_count_170 = 0;
    out->winding_174 = winding;
}

static inline void end_strip(EffectStripsSplitContext *out) {
    char *vertex_buffer = HOST(out->vertex_buffer_50);
    char *index_buffer = HOST(out->index_buffer_54);
    s16 count;

    out->strip_count_16C++;
    count = out->index_count_170;
    if (out->winding_174 < 0) {
        count = -count;
    }
    *(u16 *)HOST(out->strip_header_160) = count;
    *(u16 *)(vertex_buffer + 6) = out->vertex_count_168;
    *(u32 *)HOST(out->vertex_cursor_158) = 0xFF;
    *(u16 *)(vertex_buffer + 2) = out->vertex_count_168 * 6 + 1;
    if (out->index_cursor_164 & 2) {
        put_unit(&out->index_cursor_164, 0);
    }
    *(u16 *)(index_buffer + 0x12) =
        ((out->index_cursor_164 - (out->index_buffer_54 + 0x16)) >> 1) + 1;
    *(u16 *)(index_buffer + 0x14) = out->strip_count_16C;
    put_unit(&out->index_cursor_164, 0xFF);
}

/*
 * Splits the owner's model triangle strips into fixed-length output strips of strip_chunk_length
 * vertices each, filling consecutive output contexts. Returns the number of contexts written,
 * stopping at 0x600.
 */
int effect_strips_split(EffectStripsSplitContext *out, EffectStripsSplitOwner *owner) {
    EffectStripsSplitVertex *vertices;
    u16 *cursor;
    u16 *start;
    u16 *input;
    int emitted;
    int strips;
    int strip;
    int chunk;
    int i;
    int chunks;
    int winding;
    s16 index;
    EffectStripsSplitModel *model;
    char *indices;
    int raw;
    int length;
    int reversed;
    int count;

    emitted = 0;
    model = HOST(owner->model_04);
    indices = HOST(model->indices_04);
    vertices = (EffectStripsSplitVertex *)((char *)HOST(model->vertices_00) + 8);
    strips = *(u16 *)(indices + 0x14);
    cursor = (u16 *)(indices + 0x16);
    for (strip = 0; strip < strips; strip++) {
        raw = *cursor++;
        reversed = raw & 0x8000;
        count = raw;
        if (reversed) {
            count = -raw;
        }
        length = strip_chunk_length;
        chunks = count - 2;
        chunks /= length - 2;
        start = cursor;
        cursor += count * 3;
        if (reversed) {
            length = -length;
        }
        winding = length;
        for (chunk = 0; chunk < chunks; chunk++) {
            input = start;
            index = 0;
            begin_strip(out, winding);
            for (i = 0; i < strip_chunk_length; i++) {
                u16 vertex, second, first;

                vertex = input[0];
                first = input[1];
                second = input[2];
                input += 3;
                put_unit(&out->index_cursor_164, index);
                put_unit(&out->index_cursor_164, first);
                put_unit(&out->index_cursor_164, second);
                out->index_count_170++;
                memcpy(HOST(out->vertex_cursor_158), &vertices[(s16)vertex], sizeof(EffectStripsSplitVertex));
                out->vertex_cursor_158 += sizeof(EffectStripsSplitVertex);
                out->vertex_count_168++;
                winding = -winding;
                index++;
            }
            effect_batch_recentre(out);
            end_strip(out);
            out->active_00 = 1;
            out++;
            emitted++;
            if (emitted >= 0x600) {
                return emitted;
            }
            start += (strip_chunk_length - 2) * 3;
        }
    }
    return emitted;
}

/* --- 0x800996D8: recentre one batch's strip vertices on their mean --- */

/*
 * Departure from the decomp: the 0x180-byte batch keeps its retail layout (effect_command_stream_run,
 * effect_strips_split), so the strip's first vertex at +0x15C is a guest address (guest.h),
 * read through HOST(); the decomp's pointer moved the means at +0x178/+0x17C.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sums the x and y of the strip's `strip_chunk_length` 24-byte vertices, divides by the
 * count (retail's unguarded division, the count reloaded before recentring),
 * subtracts the means from every vertex and stores them at +0x178/+0x17C.
 */

void effect_batch_recentre(EffectBatchRecentreContext *context) {
    f32 sum_x;
    f32 sum_y;
    f32 average_x;
    f32 average_y;
    s32 count;
    EffectVertexRecordsBuildSourceRecord *base;
    EffectVertexRecordsBuildSourceRecord *record;
    s32 remaining;
    s32 index;

    sum_y = (sum_x = 0.0f);
    count = strip_chunk_length;
    base = (EffectVertexRecordsBuildSourceRecord *)HOST(context->records_15C);
    record = base;
    remaining = count;
    while (remaining > 0) {
        sum_x += record->values[0];
        sum_y += record->values[1];
        record++;
        remaining--;
    }

    average_x = sum_x / count;
    average_y = sum_y / count;

    record = base;
    for (index = 0; index < strip_chunk_length; index++) {
        record->values[0] -= average_x;
        record->values[1] -= average_y;
        record++;
    }

    context->average_178 = average_x;
    context->average_17C = average_y;
}

/* --- 0x80099830: allocate the transition effect's buffers --- */

/*
 * effect_transition_buffers_allocate: allocate the transition effect's buffers.
 *
 * Game: allocates and clears four buffers (0xBB1C, 0x459C1, 0x90000 and 0x43969 bytes) and resets
 *   their cursors.
 * In: none.
 * Out: none.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_transition_buffers_allocate(void) {
    void *allocation;

    allocation = arena_allocate_tracked(0xBB1C);
    (*(void * *)&effect_transition_buffers) = allocation;
    ((void * (*)(void *, int, u32))memset)(allocation, 0, 0xBB1C);

    allocation = arena_allocate_tracked(0x459C1);
    effect_transition_vertex_records = allocation;
    ((void * (*)(void *, int, u32))memset)(allocation, 0, 0x459C1);

    (*(void * *)&effect_transition_next_vertex_record) = effect_transition_vertex_records;
    allocation = arena_allocate_tracked(0x90000);
    effect_transition_batch_buffer = allocation;
    ((void * (*)(void *, int, u32))memset)(allocation, 0, 0x90000);

    (*(void * *)&effect_transition_next_batch) = effect_transition_batch_buffer;
    allocation = arena_allocate_tracked(0x43969);
    (*(EffectTransitionBuffersAllocateRecord * *)&effect_transition_instance_buffer) = allocation;
    ((void * (*)(void *, int, u32))memset)(allocation, 0, 0x43969);

    (*(u32 *)&effect_transition_instance_count) = 0;
    effect_transition_instances =
        ((*(EffectTransitionBuffersAllocateRecord * *)&effect_transition_root_instance) = (*(EffectTransitionBuffersAllocateRecord * *)&effect_transition_instance_buffer), &(*(EffectTransitionBuffersAllocateRecord * *)&effect_transition_instance_buffer)[1]);
    (*(EffectTransitionBuffersAllocateRecord * *)&effect_transition_next_instance) = effect_transition_instances;
    effect_transition_scatter_params = 0;
}

/* --- 0x800998F4: fldCloud2: a cloud layer that follows the ship, tinted by region and scrolled --- */

#define FIELD(t, p, o) (*(t *)((u8 *)(p) + (o)))

#define FLOAT_FIELD(p, o) FIELD(float, p, o)

#define INT_FIELD(p, o) FIELD(int, p, o)

#define FLD_CLOUD2_LAYER_LIST(object) ((u8 *)HOST(((FldCloud2LayerRecord *)HOST((object)->record_1C8))->list_10))

#define FLD_CLOUD2_LAYER_VERTICES(object) \
    ((u8 *)HOST(((FldCloud2LayerModel *)HOST(((FldCloud2LayerHandle *)HOST((object)->handle_E4))->model_0C))->vertices_00))

/*
 * Departure from the decomp: the task has the host
 * header (task.h), so its object is slot 0 at host +0x28, where the decomp read eight
 * bytes at retail +0x24; its priority stays at +0x20. The object (a 0x270-byte actor
 * payload) keeps its retail layout, so its model handle (+0xE4), texture list (+0x100)
 * and field record (+0x1C8) slots hold guest addresses (guest.h), read through HOST();
 * the decomp's raw-offset POINTER_FIELD read eight bytes at each. So do the record's
 * parameter list (+0x10, model_data.h), the handle's Ninja object model word (+0x0C,
 * past the handle's 8-byte chunk header) and the chunk model's vertex list (+0x00).
 * The parameter list and vertex list are in host order by words, so the blend
 * resource's floats and limits and the vertex colour word are read and written
 * natively. texcoord_translate_tree takes the handle as a host pointer (as light_effect_task passes it).
 * The blend resource is taken where state 1 uses it rather than on entry, so a
 * missing record is not followed in the other states (retail read low memory there).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Without the player returns; outside state 255 also when player_ship_placed is 0. Brackets
 * its work with clip_planes_push/clip_planes_pop and installs the projection range. State 0
 * binds the texture list, places the object on the player and sets its depth. State 1
 * (outside the resource's camera-height band, and while the object is not culled)
 * draws the object, blends the seven samples at the player's position into the vertex
 * colours (alpha only within 2000 of the centre), scrolls the model's texture by the
 * player's movement (texcoord_translate_tree) and updates the depth. State 255 releases the
 * texture list, destroys the object and retires the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* The field record and its parameter list (model_data.h: host order by words). */

/* The model handle: an 8-byte chunk header, then the Ninja object (model word +0x04). */

/* A Ninja chunk model: the vertex list first. */

static inline void update_render_depth(SkiesTask *task, FldCloud2LayerObject *object) {
    if (object->y_3C > -250.0f) {
        int crossed = 0;
        if ((object->y_3C > 0.0f &&
             FLOAT_FIELD(live_camera, 0x14) > object->y_3C - 10.0f) ||
            (object->y_3C < 0.0f &&
             FLOAT_FIELD(live_camera, 0x14) < 10.0f + object->y_3C))
            crossed = 1;
        task->priority = crossed ? -245.0f : -10000.0f;
    }
}
static inline void draw_blended_object(FldCloud2LayerObject *object) {
    material_set_draw_parameters(7, 0, 0, 7, 0, 1);
    route_object_draw_plain_wrapped(object);
    material_set_draw_parameters(4, 0, 0, 7, 0, 1);
}
/*
 * fld_cloud2_layer: field-lighting task: weighted colour and player-relative texture scroll.
 *
 * Game: a field object lit from sampled colours around the player, whose texture scrolls as the
 *   player moves (inferred from the code; the scene that uses it is not recorded).
 * In: task (slot 0, host +0x28, is the actor); player_ship_placed; the player; the actor's model
 *   (+0xE4), texture list (+0x100) and field record (+0x1C8), whose parameter list holds the
 *   blend resource.
 * Out: nothing.
 * Side effects: state 0 binds the texture list and places the object on the player; state 1
 *   draws it, writes blended vertex colours into the model (after the draw, so they show a
 *   tick later; port: under the 2.0 scene path the scene is told first, and photo mode's stars
 *   keep the depth drawn before an upper layer) and scrolls its texture
 *   (texcoord_translate_tree); state 255 releases the list, destroys the object and retires the task.
 * Confirmed: read from code. It read slot 0 at retail +0x24 like fld_colorsky2_dome, which crashed at
 *   ~31000; fixed with the family in PR #46.
 */
void fld_cloud2_layer(SkiesTask *task) {
    FldCloud2LayerObject *object = (FldCloud2LayerObject *)task->slots[0];
    BlendResource *resource;
    float total, x, z, weight, dx, dz;
    ColorSample accumulated;
    /* Matching-only layout: retain the retail eight-byte reservation before
       four converted channels (stack+0x10). The first two words are unused. */
    u32 color[6];
    int i, j, axis;
    u32 rgb;
    u8 *vertex;

    if (!player_actor)
        return;
    if (task->state != 255 && player_ship_placed == 0)
        return;
    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);
    switch (task->state) {
    /* Initialize the scrolling object and its depth ordering. */
    case 0:
        if (object->textures_100)
            texture_cache_register_list(HOST(object->textures_100));
        object->field_2C = 1;
        object->flags_176 = 1;
        actor_script_state_create(task);
        upper_mist_colour = 0xC4C8CD;
        object->x_38 = FLOAT_FIELD(player_actor, 0x38);
        object->z_40 = FLOAT_FIELD(player_actor, 0x40);
        object->flags_176 |= 0x2000;
        update_render_depth(task, object);
        task->state++;
        break;
    /* Blend controller colors and apply player-relative texture scrolling. */
    case 1:
        resource = (BlendResource *)(FLD_CLOUD2_LAYER_LIST(object) + 4);
        total = 0.0f;
        x = FLOAT_FIELD(player_actor, 0x38);
        z = FLOAT_FIELD(player_actor, 0x40);
        if (FLOAT_FIELD(live_camera, 0x14) < resource->lower &&
            FLOAT_FIELD(live_camera, 0x14) > resource->upper)
            break;
        if (script_actor_step(object))
            break;
        if (object->y_3C > -250.0f) {
            skies_stars_before_clouds(); /* port: photo mode's stars (src/features/worldmap/stars.cpp) */
            draw_blended_object(object);
        }
        object->x_38 = x + object->offset_x_254;
        object->z_40 = z;
        bytes_clear(&accumulated, sizeof(accumulated));

        for (i = 0; i < 7; i++) {
            weight =
                world_wrapped_distance_falloff((int)resource->samples[i].x, (int)resource->samples[i].z, x, z);
            total += weight;
            accumulated.color[0] += resource->samples[i].color[0] * weight;
            accumulated.color[1] += resource->samples[i].color[1] * weight;
            accumulated.color[2] += resource->samples[i].color[2] * weight;
            accumulated.color[3] += resource->samples[i].color[3] * weight;
        }
        for (j = 0; j < 4; j++) {
            accumulated.color[j] /= total;
            color[j + 2] = ppc_fp2unsigned(accumulated.color[j]);
        }
        rgb = (color[3] << 24) | (color[4] << 16) | (color[5] << 8);
        if (resource->lower > 100)
            upper_mist_colour = (color[3] << 16) | (color[4] << 8) | color[5];
        vertex = FLD_CLOUD2_LAYER_VERTICES(object) + 8;
        if (skies_scene_live != 0) {
            skies_scene_edit_vertices(FLD_CLOUD2_LAYER_VERTICES(object)); /* port: drawn above, perhaps not yet (decision 0054) */
        }
        while (INT_FIELD(vertex, 0) != 255) {
            float ax = FLOAT_FIELD(vertex, 0), az;
            if (ax < 0.0f)
                ax = -ax;
            az = FLOAT_FIELD(vertex, 8);
            if (az < 0.0f)
                az = -az;
            if (ax + az > 2000.0f)
                FIELD(u32, vertex, 0x18) = rgb;
            else
                FIELD(u32, vertex, 0x18) = color[2] | rgb;
            vertex += 0x1C;
        }
        dx = object->rate_x_258 + (x - FLOAT_FIELD(player_actor, 0x104));
        if (dx > 8400.0f)
            dx -= 16800.0f;
        else if (dx < -8400.0f)
            dx += 16800.0f;
        object->scroll_x_24C += dx;
        dz = z - FLOAT_FIELD(player_actor, 0x10C);
        if (dz > 7200.0f)
            dz -= 14400.0f;
        else if (dz < -7200.0f)
            dz += 14400.0f;
        object->scroll_z_250 -= dz;
        dx = math_round_toward_zero(object->scroll_x_24C);
        object->scroll_x_24C -= dx;
        dz = math_round_toward_zero(object->scroll_z_250);
        object->scroll_z_250 -= dz;
        if (0.0f != dx && 0.0f != dz)
            axis = 2;
        else if (0.0f != dx)
            axis = 0;
        else if (0.0f != dz)
            axis = 1;
        else
            axis = -1;
        if (axis != -1)
            texcoord_translate_tree(HOST(object->handle_E4), (int)dx, (int)dz, axis);
        if (object->y_3C <= -250.0f)
            draw_blended_object(object);
        update_render_depth(task, object);
        break;
    /* Suspended task: preserve the render-context begin/end pair. */
    case 254:
        break;
    /* Release the object and retire this task. */
    case 255:
        if (object->textures_100)
            texture_cache_release_list(HOST(object->textures_100), 0);
        actor_script_state_free(object);
        route_task_release(task);
        break;
    }
    clip_planes_pop();
}

/* --- 0x80099F28: fldColorsky2: a sky dome coloured from seven sample points, with the ambient colour --- */

#define FLD_COLORSKY2_DOME_LIST(object) ((u8 *)HOST(((FldCloud2LayerRecord *)HOST((object)->record_1C8))->list_10))

#define FLD_COLORSKY2_DOME_VERTICES(object) \
    ((u8 *)HOST(((FldCloud2LayerModel *)HOST(((FldCloud2LayerHandle *)HOST((object)->handle_E4))->model_0C))->vertices_00))

/*
 * Departure from the decomp: the task has the host header (task.h), so its
 * object is slot 0 at host +0x28, where the decomp read eight bytes at retail +0x24.
 * The object (a 0x270-byte actor payload) keeps its retail layout, so its model
 * handle (+0xE4), texture list (+0x100) and field record (+0x1C8) slots hold guest
 * addresses (guest.h), read through HOST(); the decomp's raw-offset POINTER_FIELD
 * read eight bytes at each. So do the record's parameter list (+0x10, model_data.h),
 * the handle's Ninja object model word (+0x0C: the object follows the handle's 8-byte
 * chunk header, as texcoord_translate_tree takes it) and the chunk model's vertex list (+0x00);
 * the POF0 relocation stores them as guest addresses. The parameter list and the
 * vertex list are in host order by words, so their words, floats and the vertex
 * colour word are read and written natively, as retail did.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 binds the record's colour tables (+0x2C samples, +0x80 ambient base,
 * 0.5 / count(+0x8C), +0x90 sample points), registers the task and enters state 2.
 * State 1 installs the projection range, blends the seven samples into five colours
 * mixed by the camera height, sets the ambient colour from the point 1000 units behind
 * the object (unless event_flag_bits +0x160 has 0x8000), colours each 0x1C-byte vertex up
 * to the 255 sentinel from its quadrant and height, updates the object and suspends on
 * actor_poll_sync_record == 2. State 2 resumes on 1. State 255 releases the texture list,
 * destroys the object and retires the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* The field record and its parameter list (model_data.h: host order by words). */

/* The model handle: an 8-byte chunk header, then the Ninja object (model word +0x04). */

/* A Ninja chunk model: the vertex list first. */

/* The record's parameter list, and the vertex list of the object's chunk model. */

/*
 * fld_colorsky2_dome: field-lighting task: sampled ambient and vertex colours.
 *
 * Game: lights a field model from seven sampled colours mixed by camera height (the cabin after
 *   the crystal vision runs it, ~frame 31000 of opening-pirate-isle.txt).
 * In: task (slot 0, host +0x28, is the actor); the actor's model (+0xE4), texture list (+0x100)
 *   and field record (+0x1C8, parameter list with the colour tables at +0x2C/+0x80/+0x8C/+0x90);
 *   event_flag_bits +0x160 bit 0x8000 skips the ambient colour.
 * Out: nothing.
 * Side effects: writes the ambient colour and each 0x1C-byte vertex's colour; registers the task
 *   (state 0); suspends while actor_poll_sync_record is 2; state 255 releases the texture list and retires.
 * Confirmed: crashed in the cabin at ~31000 reading slot 0 at retail +0x24 (eight bytes: the
 *   unused word plus half the slot); fixed in PR #46; the route reaches 35000 in release and
 *   ASan clean.
 */
void fld_colorsky2_dome(SkiesTask *task) {
    FldColorsky2DomeObject *object = (FldColorsky2DomeObject *)task->slots[0];
    float colors[5][3];
    float weights[7];
    u8 rgb[3];
    u8 *vertex;
    u8 *list;
    float first;
    float second;
    float total;
    float v;
    float ax;
    float az;
    float inverse;
    float vertical;
    float denom;
    int i;
    int j;
    int c;
    int xside;
    int zside;

    switch (task->state) {
    /* Bind the controller's color tables and register the task. */
    case 0:
        texture_cache_register_list(HOST(object->textures_100));
        list = FLD_COLORSKY2_DOME_LIST(object);
        colorsky_sample_colours = (u32(*)[3])(list + 0x2C);
        colorsky_high_colour = (u32 *)(list + 0x80);
        colorsky_vertical_scale = 0.5 / (float)FIELD(u32, list, 0x8C);
        colorsky_sample_points = (int(*)[2])(list + 0x90);
        actor_script_state_create(task);
        task->state = 2;
        break;
    /* Blend the sample colors, the optional ambient color and the vertex colors. */
    case 1:
        vertex = FLD_COLORSKY2_DOME_VERTICES(object);
        fog_near = view_near;
        fog_far = -60000.0f;
        view_set_near_far(view_near, -60000.0f);
        object->flags_176 |= 0x2000;
        object->rotation_48 =
            (int)((65536.0f / 360.0f) * (float)(int)FLOAT_FIELD(field_script_state, 0x1780));
        v = FLOAT_FIELD(field_script_state, 0x1778);
        if (v < -150.0f) {
            first = 0.008 * v + 2.0;
            second = 0.0f;
        } else if (v > 150.0f) {
            second = 0.003f * (v - 150.0f);
            first = 1.0f - second;
        } else {
            first = 1.0f;
            second = 0.0f;
        }
        for (i = 0; i < 5; i++) {
            total = 0.0f;
            for (j = 0; j < 7; j++) {
                float w = world_wrapped_distance_falloff(colorsky_sample_points[j][0], colorsky_sample_points[j][1],
                                      FLOAT_FIELD(field_script_state, 0x1774) + colorsky_sample_offsets[i][0],
                                      FLOAT_FIELD(field_script_state, 0x177C) + colorsky_sample_offsets[i][1]);
                weights[j] = w;
                total += w;
            }
            for (c = 0; c < 3; c++) {
                colors[i][c] = 0.0f;
                for (j = 0; j < 7; j++)
                    colors[i][c] += weights[j] * (float)colorsky_sample_colours[j][c];
                colors[i][c] = first * colors[i][c] / total + second * (float)colorsky_high_colour[c];
            }
        }
        if (!(FIELD(u32, event_flag_bits, 0x160) & 0x8000)) {
            total = 0.0f;
            for (j = 0; j < 7; j++) {
                float w = world_wrapped_distance_falloff(
                    colorsky_sample_points[j][0], colorsky_sample_points[j][1],
                    object->x_38 - 1000.0f * angle_sine_16bit(INT_FIELD(live_camera, 0x20)),
                    object->z_40 - 1000.0f * angle_cosine_16bit(INT_FIELD(live_camera, 0x20)));
                weights[j] = w;
                total += w;
            }
            for (c = 0; c < 3; c++) {
                v = 0.0f;
                for (j = 0; j < 7; j++)
                    v += weights[j] * (float)colorsky_sample_colours[j][c];
                v = first * v / total + second * (float)colorsky_high_colour[c];
                rgb[c] = v > 255.0f ? 255 : v < 0.0f ? 0 : (u8)v;
            }
            fade_layer_set_colour(0xFF000000 | (rgb[0] << 16) | (rgb[1] << 8) | rgb[2]);
        }
        for (vertex += 8; INT_FIELD(vertex, 0) != 255; vertex += 0x1C) {
            float x = FLOAT_FIELD(vertex, 0), y = FLOAT_FIELD(vertex, 4),
                  z = FLOAT_FIELD(vertex, 8);
            xside = x > 0.0f ? 0 : 2;
            zside = z > 0.0f ? 1 : 3;
            if (x < 0.0f)
                ax = -x;
            else
                ax = x;
            if (z < 0.0f)
                az = -z;
            else
                az = z;
            denom = 0.1f + (ax + az);
            vertical = 0.5 + y * colorsky_vertical_scale;
            if (vertical > 1.0f)
                vertical = 1.0f;
            else if (vertical < 0.0f)
                vertical = 0.0f;
            inverse = 1.0f - vertical;
            for (c = 0; c < 3; c++) {
                v = colors[4][c] * vertical +
                    inverse * ((ax * colors[xside][c] + az * colors[zside][c]) / denom);
                if (v > 255.0f)
                    v = 255.0f;
                else if (v < 30.0f)
                    v = 30.0f;
                rgb[c] = (u8)v;
            }
            FIELD(u32, vertex, 0x18) =
                ((u32)rgb[0] << 24) | (rgb[1] << 16) | (rgb[2] << 8) | 255;
        }
        if (script_actor_step(object) == 0)
            route_object_draw_with_textures(object);
        if (actor_poll_sync_record(object) == 2)
            task->state = 2;
        break;
    /* Suspended: keep the object updated until it resumes. */
    case 2:
        script_actor_step(object);
        if (actor_poll_sync_record(object) == 1)
            task->state = 1;
        break;
    /* Release the attachment, destroy the object and retire the task. */
    case 255:
        if (object->textures_100) {
            texture_cache_release_list(HOST(object->textures_100), 0);
            object->textures_100 = 0;
            actor_script_state_free(object);
            route_task_release(task);
        }
        break;
    }
}

/* --- 0x8009A700: fldColorsky: the world map's sky dome and fog colour, from seven regional colours --- */

#define FLD_COLORSKY_DOME_LIST(object) ((u8 *)HOST(((FldCloud2LayerRecord *)HOST((object)->record_1C8))->list_10))

#define FLD_COLORSKY_DOME_VERTICES(object) \
    ((u8 *)HOST(((FldCloud2LayerModel *)HOST(((FldCloud2LayerHandle *)HOST((object)->handle_E4))->model_0C))->vertices_00))

/*
 * Departure from the decomp: the task has the host header (task.h),
 * so its object is slot 0 at host +0x28, where the decomp read eight bytes at retail
 * +0x24. The object (a 0x270-byte actor payload) keeps its retail layout, so its model
 * handle (+0xE4), texture list (+0x100) and field record (+0x1C8) slots hold guest
 * addresses (guest.h), read through HOST(); the decomp's raw-offset POINTER_FIELD
 * read eight bytes at each. So do the record's parameter list (+0x10, model_data.h),
 * the handle's Ninja object model word (+0x0C, past the handle's 8-byte chunk header)
 * and the chunk model's vertex list (+0x00). The parameter list and vertex list are
 * in host order by words, so their words, floats and the vertex colour word are read
 * and written natively, as retail did.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Without the player returns; outside state 255 also when player_ship_placed is 0. State 0
 * binds the record's colour tables like fld_colorsky2_dome, sets the object's scale to 6.0
 * and falls into state 1, which installs the projection range, sets the record's flag
 * 1, follows the player, blends the five sample colours (with the ambient colour 500
 * units along the view when stage_is_open_sky is 0, else sharper weights and one
 * directional colour for all five), colours the vertices from their quadrant and
 * height, updates the object and suspends on actor_poll_sync_record == 2. State 2 resumes on 1.
 * State 255 releases the texture list, destroys the object and retires the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* The field record and its parameter list (model_data.h: host order by words). */

/* The model handle: an 8-byte chunk header, then the Ninja object (model word +0x04). */

/* A Ninja chunk model: the vertex list first. */

/*
 * fld_colorsky_dome: field-lighting task with a view-offset blend.
 *
 * Game: lights a field object that follows the player from sampled colours, blended along the
 *   view (inferred from the code; the scene that uses it is not recorded).
 * In: task (slot 0, host +0x28, is the actor); player_ship_placed; the player; the actor's model,
 *   texture list and field record (colour tables as fld_colorsky2_dome); stage_is_open_sky picks the blend.
 * Out: nothing.
 * Side effects: sets the object's scale to 6.0 and the record's flag 1, follows the player,
 *   writes vertex colours, suspends while actor_poll_sync_record is 2; state 255 releases and retires.
 * Confirmed: read from code. Same slot-0 read at retail +0x24 as fld_colorsky2_dome; fixed with the
 *   family in PR #46.
 */
void fld_colorsky_dome(SkiesTask *task) {
    FldColorskyDomeObject *object = (FldColorskyDomeObject *)task->slots[0];
    u8 *list;
    float colors[5][3];
    float weights[7];
    u8 rgb[3];
    u8 *vertex;
    float first;
    float second;
    float total;
    float v;
    float w;
    float x;
    float y;
    float z;
    float ax;
    float az;
    float inverse;
    float vertical;
    float denom;
    int i;
    int j;
    int c;
    int xside;
    int zside;

    if (!player_actor)
        return;
    if (task->state != 255 && player_ship_placed == 0)
        return;
    switch (task->state) {
    /* Bind the controller's colour tables, register the task and fall into state 1. */
    case 0:
        texture_cache_register_list(HOST(object->textures_100));
        list = FLD_COLORSKY_DOME_LIST(object);
        colorsky_sample_colours = (u32(*)[3])(list + 0x2C);
        colorsky_high_colour = (u32 *)(list + 0x80);
        colorsky_vertical_scale = 0.5 / (float)FIELD(u32, list, 0x8C);
        colorsky_sample_points = (int(*)[2])(list + 0x90);
        actor_script_state_create(task);
        task->state++;
        object->scale_50[0] = 6.0f;
        object->scale_50[1] = 6.0f;
        object->scale_50[2] = 6.0f;
    /* Blend the five sample colours for the current height band, then the vertex colours. */
    case 1:
        vertex = FLD_COLORSKY_DOME_VERTICES(object);
        fog_near = view_near;
        fog_far = -25000.0f;
        view_set_near_far(view_near, -25000.0f);
        object->flags_176 |= 0x2000;
        FIELD(u32, FLD_COLORSKY_DOME_LIST(object), 0x14) |= 1;
        object->x_38 = FLOAT_FIELD(player_actor, 0x38);
        object->y_3C = FLOAT_FIELD(player_actor, 0x3C);
        object->z_40 = FLOAT_FIELD(player_actor, 0x40);
        v = object->y_3C;
        if (v < -150.0f) {
            first = 0.008 * v + 2.0;
            second = 0.0f;
        } else if (v > 150.0f) {
            second = 0.003f * (v - 150.0f);
            first = 1.0f - second;
        } else {
            first = 1.0f;
            second = 0.0f;
        }
        if (stage_is_open_sky() == 0) {
            /* Sampled colours plus a view-offset ambient colour. */
            for (i = 0; i < 5; i++) {
                total = 0.0f;
                for (j = 0; j < 7; j++) {
                    w = world_wrapped_distance_falloff(colorsky_sample_points[j][0], colorsky_sample_points[j][1],
                                    object->x_38 + colorsky_sample_offsets[i][0],
                                    object->z_40 + colorsky_sample_offsets[i][1]);
                    weights[j] = w;
                    total += w;
                }
                for (c = 0; c < 3; c++) {
                    colors[i][c] = 0.0f;
                    for (j = 0; j < 7; j++)
                        colors[i][c] += weights[j] * (float)colorsky_sample_colours[j][c];
                    colors[i][c] = first * colors[i][c] / total + second * (float)colorsky_high_colour[c];
                }
            }
            total = 0.0f;
            for (j = 0; j < 7; j++) {
                w = world_wrapped_distance_falloff(
                    colorsky_sample_points[j][0], colorsky_sample_points[j][1],
                    object->x_38 -
                        500.0f * angle_sine_16bit(INT_FIELD(live_camera, 0x20)),
                    object->z_40 -
                        500.0f * angle_cosine_16bit(INT_FIELD(live_camera, 0x20)));
                weights[j] = w;
                total += w;
            }
            for (c = 0; c < 3; c++) {
                v = 0.0f;
                for (j = 0; j < 7; j++)
                    v += weights[j] * (float)colorsky_sample_colours[j][c];
                v = first * v / total + second * (float)colorsky_high_colour[c];
                rgb[c] = v > 255.0f ? 255 : v < 0.0f ? 0 : (u8)v;
            }
            fade_layer_set_colour(0xFF000000 | (rgb[0] << 16) | (rgb[1] << 8) | rgb[2]);
        } else {
            /* Sharper (fourth-power) weights, then one directional colour for all samples. */
            for (i = 0; i < 5; i++) {
                total = 0.0f;
                for (j = 0; j < 7; j++) {
                    w = world_wrapped_distance_falloff(colorsky_sample_points[j][0], colorsky_sample_points[j][1],
                                    object->x_38 + colorsky_open_sky_offsets[i][0],
                                    object->z_40 + colorsky_open_sky_offsets[i][1]);
                    w *= 10.0f;
                    v = w * (w * (w * w));
                    total += v;
                    weights[j] = v;
                }
                for (c = 0; c < 3; c++) {
                    colors[i][c] = 0.0f;
                    for (j = 0; j < 7; j++)
                        colors[i][c] += weights[j] * (float)colorsky_sample_colours[j][c];
                    colors[i][c] = first * colors[i][c] / total + second * (float)colorsky_high_colour[c];
                }
            }
            {
                float sum;
                float factor;
                int red;
                int green;
                int blue;

                sum = 0.0f;
                factor = 0.0f;
                red = green = blue = 0;
                for (i = 0; i < 5; i++) {
                    switch (i) {
                    case 0:
                        factor = -angle_sine_16bit(INT_FIELD(live_camera, 0x20));
                        break;
                    case 1:
                        factor = -angle_cosine_16bit(INT_FIELD(live_camera, 0x20));
                        break;
                    case 2:
                        factor = angle_sine_16bit(INT_FIELD(live_camera, 0x20));
                        break;
                    case 3:
                        factor = angle_cosine_16bit(INT_FIELD(live_camera, 0x20));
                        break;
                    } /* index 4 keeps the previous factor */
                    factor = 0.17f * factor + 1.0f;
                    sum += factor;
                    red = factor * colors[i][0] + red;
                    green = factor * colors[i][1] + green;
                    blue = factor * colors[i][2] + blue;
                }
                red /= sum;
                green /= sum;
                blue /= sum;
                fade_layer_set_colour(0xFF000000 | (red << 16) | (green << 8) | blue);
                route_object_fade_set_floats(-420.0f * skies_weather_sight(), -1280.0f * skies_weather_sight());
                for (i = 0; i < 5; i++) {
                    colors[i][0] = red;
                    colors[i][1] = green;
                    colors[i][2] = blue;
                }
            }
        }
        for (vertex += 8; INT_FIELD(vertex, 0) != 255; vertex += 0x1C) {
            x = FLOAT_FIELD(vertex, 0);
            y = FLOAT_FIELD(vertex, 4);
            z = FLOAT_FIELD(vertex, 8);
            xside = x > 0.0f ? 0 : 2;
            zside = z > 0.0f ? 1 : 3;
            if (x < 0.0f)
                ax = -x;
            else
                ax = x;
            if (z < 0.0f)
                az = -z;
            else
                az = z;
            denom = 0.1f + (ax + az);
            vertical = 0.5 + y * colorsky_vertical_scale;
            if (vertical > 1.0f)
                vertical = 1.0f;
            else if (vertical < 0.0f)
                vertical = 0.0f;
            inverse = 1.0f - vertical;
            for (c = 0; c < 3; c++) {
                v = colors[4][c] * vertical +
                    inverse * ((ax * colors[xside][c] + az * colors[zside][c]) / denom);
                if (v > 255.0f)
                    v = 255.0f;
                else if (v < 30.0f)
                    v = 30.0f;
                rgb[c] = (u8)v;
            }
            FIELD(u32, vertex, 0x18) =
                ((u32)rgb[0] << 24) | (rgb[1] << 16) | (rgb[2] << 8) | 255;
        }
        if (script_actor_step(object) == 0) {
            object->field_2C = 1;
            route_object_draw_with_textures(object);
            object->field_2C = 0;
        }
        if (actor_poll_sync_record(object) == 2)
            task->state = 2;
        break;
    /* Suspended: keep the object updated until it resumes. */
    case 2:
        script_actor_step(object);
        if (actor_poll_sync_record(object) == 1)
            task->state = 1;
        break;
    /* Release the attachment, destroy the object and retire the task. */
    case 255:
        if (object->textures_100) {
            texture_cache_release_list(HOST(object->textures_100), 0);
            object->textures_100 = 0;
            actor_script_state_free(object);
            route_task_release(task);
        }
        break;
    }
}

/* --- 0x8009B3F4: step a keyed value track of an effect object --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload, read by raw offsets) keeps its
 * retail layout, so its per-kind work (+0x25C) and key table (+0x260) slots hold guest
 * addresses (guest.h), read through HOST(); the work and the table keep the decomp's
 * view, apart from the table's header halfwords: the table is a command payload in
 * the record's parameter list (light_effect_attach_first_keys/light_effect_attach_second_keys), in host order by words
 * (model_data.c), so they are declared where the word's conversion puts them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Eases the work's value at +0x24 toward the target (+0x24C) over the remaining frames
 * (+0x20C); when they run out advances the key index (+0x202), wrapping on the table's
 * loop flag or stopping at the last key (then returns 0), and loads the next key's
 * duration and target. Returns 1 while active.
 */

/* skies: the table is a command payload in host order by words (model_data.c), so
 * its header halfwords sit at offset ^ 2: retail +0x00 (flags) at host +0x02, retail
 * +0x02 (count) at host +0x00. */

int effect_value_track_step(u8 *object)
{
    u8 *value = (u8 *)HOST(*(GuestPtr *)(object + 0x25C));
    EffectValueTrackStepTable *table;
    EffectValueTrackStepEntry *entry;
    s16 index;
    int active = 1;

    *(f32 *)(value + 0x24) = *(f32 *)(value + 0x24) +
                   (*(f32 *)(object + 0x24C) - *(f32 *)(value + 0x24)) /
                       *(s32 *)(object + 0x20C);
    *(s32 *)(object + 0x20C) -= 1;

    if (*(s32 *)(object + 0x20C) <= 0) {
        index = *(s16 *)(object + 0x202);
        table = (EffectValueTrackStepTable *)HOST(*(GuestPtr *)(object + 0x260));
        index += 1;
        *(s16 *)(object + 0x202) = index;
        entry = (EffectValueTrackStepEntry *)((u8 *)table + 8);

        if (table->count <= *(s16 *)(object + 0x202)) {
            if ((table->flags & 1) == 0) {
                active = 0;
                *(s16 *)(object + 0x202) = table->count - 1;
            } else {
                *(s16 *)(object + 0x202) = 0;
            }
        }

        entry += *(s16 *)(object + 0x202);
        *(s32 *)(object + 0x20C) = entry->duration;
        *(f32 *)(object + 0x24C) = entry->value;
    }

    return active;
}

/* --- 0x8009B4C0: step a keyed value track of an effect object --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload, read by raw offsets) keeps its
 * retail layout, so its per-kind work (+0x25C) and key table (+0x264) slots hold guest
 * addresses (guest.h), read through HOST(); the work and the table keep the decomp's
 * view, apart from the table's header halfwords: the table is a command payload in
 * the record's parameter list (light_effect_attach_first_keys/light_effect_attach_second_keys), in host order by words
 * (model_data.c), so they are declared where the word's conversion puts them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Eases the work's value at +0x28 toward the target (+0x250) over the remaining frames
 * (+0x210); when they run out advances the key index (+0x204), wrapping on the table's
 * loop flag or stopping at the last key (then returns 0), and loads the next key's
 * duration and target. Returns 1 while active.
 */

/* skies: the table is a command payload in host order by words (model_data.c), so
 * its header halfwords sit at offset ^ 2: retail +0x00 (flags) at host +0x02, retail
 * +0x02 (count) at host +0x00. */

int effect_value_track_step_twin(u8 *object)
{
    u8 *value = (u8 *)HOST(*(GuestPtr *)(object + 0x25C));
    EffectValueTrackStepTable *table;
    EffectValueTrackStepEntry *entry;
    s16 index;
    int active = 1;

    *(f32 *)(value + 0x28) = *(f32 *)(value + 0x28) +
                   (*(f32 *)(object + 0x250) - *(f32 *)(value + 0x28)) /
                       *(s32 *)(object + 0x210);
    *(s32 *)(object + 0x210) -= 1;

    if (*(s32 *)(object + 0x210) <= 0) {
        index = *(s16 *)(object + 0x204);
        table = (EffectValueTrackStepTable *)HOST(*(GuestPtr *)(object + 0x264));
        index += 1;
        *(s16 *)(object + 0x204) = index;
        entry = (EffectValueTrackStepEntry *)((u8 *)table + 8);

        if (table->count <= *(s16 *)(object + 0x204)) {
            if ((table->flags & 1) == 0) {
                active = 0;
                *(s16 *)(object + 0x204) = table->count - 1;
            } else {
                *(s16 *)(object + 0x204) = 0;
            }
        }

        entry += *(s16 *)(object + 0x204);
        *(s32 *)(object + 0x210) = entry->duration;
        *(f32 *)(object + 0x250) = entry->value;
    }

    return active;
}

/* --- 0x8009B58C: light/projection effect command 5 of light_effect_commands: attach the first key table --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload,
 * read by raw offsets) keeps its retail layout, so its key table slot (+0x260) holds a
 * guest address (guest.h): the command payload, which lies in the field record's
 * parameter list (MEM1 file data), is stored with GUEST(), as light_effect_task and
 * effect_value_track_step read it. The decomp's 8-byte pointer store would overwrite +0x264. The
 * payload is in host order by words (model_data.c), so its header halfwords are
 * declared where the word's conversion puts them (each retail halfword at offset ^ 2).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * When the command length matches a two-word header plus `count` two-word keys, ORs
 * bit 0x10000 of the sign-extended flags halfword into +0x188 (set for a negative
 * flags halfword), stores the table at +0x260 and returns 1; otherwise returns 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* skies: the header word in host order; retail +0x00 (flags) is at host +0x02 and
 * retail +0x02 (count) at host +0x00. */

int light_effect_attach_first_keys(void *unused, u8 *object, EffectValueTrackStepTable *record,
                 int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    int result = 0;
    int expected = ((record->count - 1) * 8 + 0x10) / 4;

    if (expected == index) {
        *(u32 *)(object + 0x188) |= record->flags & 0x10000;
        *(GuestPtr *)(object + 0x260) = GUEST(record);
        result = 1;
    }

    return result;
}

/* --- 0x8009B5D4: light/projection effect command 6 of light_effect_commands: attach the second key table --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload,
 * read by raw offsets) keeps its retail layout, so its key table slot (+0x264) holds a
 * guest address (guest.h): the command payload, which lies in the field record's
 * parameter list (MEM1 file data), is stored with GUEST(), as light_effect_task and
 * effect_value_track_step_twin read it. The decomp's 8-byte pointer store would overwrite +0x268. The
 * payload is in host order by words (model_data.c), so its header halfwords are
 * declared where the word's conversion puts them (each retail halfword at offset ^ 2).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * When the command length matches a two-word header plus `count` two-word keys, ORs
 * bit 0x10000 of the sign-extended flags halfword into +0x188 (set for a negative
 * flags halfword), stores the table at +0x264 and returns 1; otherwise returns 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* skies: the header word in host order; retail +0x00 (flags) is at host +0x02 and
 * retail +0x02 (count) at host +0x00. */

int light_effect_attach_second_keys(void *unused, u8 *object, EffectValueTrackStepTable *record,
                 int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    int result = 0;
    int expected = ((record->count - 1) * 8 + 0x10) / 4;

    if (expected == index) {
        *(u32 *)(object + 0x188) |= record->flags & 0x10000;
        *(GuestPtr *)(object + 0x264) = GUEST(record);
        result = 1;
    }

    return result;
}

/* --- 0x8009B61C: light/projection effect command 4 of light_effect_commands: model animation range --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload, read by
 * raw offsets) keeps its retail layout, so its model root (+0xE4) holds a guest
 * address (guest.h), read through HOST() as light_effect_task passes it to texcoord_translate_tree. The
 * command payload (one word in the record's parameter list) is in host order by words
 * (model_data.c), so its halfwords are declared where the word's conversion puts them
 * (each retail halfword at offset ^ 2). The handler takes object_commands_dispatch's four arguments
 * (owner, object, payload, length).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Resets the model's animation (texcoord_clear_tree_flags), copies the payload's second and first
 * halfwords to +0x1FE and +0x200, sets flag 1 at +0x188 and picks the +0x1FC mode: 2
 * when both are non-zero, 0 when only the second is, 1 otherwise. Returns 0, which
 * ends object_commands_dispatch's walk.
 */

/* skies: one payload word in host order; retail +0x00 (first) is at host +0x02 and
 * retail +0x02 (second) at host +0x00. */

int light_effect_set_anim_range(void *unused, u8 *object, LightEffectSetAnimRangeRecord *record, s32 length)
{
    texcoord_clear_tree_flags(HOST(*(GuestPtr *)(object + 0xE4)));

    *(s16 *)(object + 0x1FE) = record->second;
    *(s16 *)(object + 0x200) = record->first;
    *(u32 *)(object + 0x188) |= 1;

    if (record->second != 0 && record->first != 0) {
        *(s16 *)(object + 0x1FC) = 2;
    } else if (record->second != 0) {
        *(s16 *)(object + 0x1FC) = 0;
    } else {
        *(s16 *)(object + 0x1FC) = 1;
    }

    return 0;
}
