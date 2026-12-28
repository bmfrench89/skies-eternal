/*
 * crew_special: "CREW WAZA", the crew special attack..
 */

#include "battle_object.h"
#include "guest.h"
#include "battle_resource.h"
#include "task.h"
#include "scene_hooks.h" /* port: the 2.0 scene path (off by default) */
#include "battle_globals.h"

typedef int s32;
typedef float f32;
typedef signed char s8;
typedef double f64;
typedef signed short s16;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;

typedef struct Angles {
    s32 x;
    s32 y;
    s32 z;
} Angles;

typedef struct Entry16 {
    u32 field_00;
    GuestPtr resource;
    u32 fields_08[2];
} Entry16;

typedef struct Entry24 {
    u32 field_00;
    GuestPtr resource;
    u32 fields_08[4];
} Entry24;

typedef struct State {
    u8 fields_00[0x94];
    u32 selection[15];
    GuestPtr entries;
    u8 fields_D4[6];
    u16 format;
} State;

typedef struct Payload {
    u8 fields_00[0x14];
    s16 count;
    u8 fields_16[0x36];
    State *state;
} Payload;

typedef struct BattleAnimationTrackCopyRecord16 {
    u32 words_00[4];
} BattleAnimationTrackCopyRecord16;

typedef struct BattleAnimationTrackCopyRecord24 {
    u32 words_00[6];
} BattleAnimationTrackCopyRecord24;

typedef struct BattleAnimationTrackCopySet {
    GuestPtr entries_00;
    u32 word_04;
    u16 half_08;
    u16 format_0A;
} BattleAnimationTrackCopySet;

typedef struct BattleStateUnwrapRotationKeysPayload BattleStateUnwrapRotationKeysPayload;
typedef struct BattleStateUnwrapRotationKeysTableEntry {
    u8 pad_00[4];
    s32 data_04;
    u8 pad_08[4];
    s32 active_0C;
} BattleStateUnwrapRotationKeysTableEntry;

typedef struct BattleStateUnwrapRotationKeysTableEntry3 {
    u8 pad_00[4];
    s32 data_04;
    u8 pad_08[8];
    s32 active_10;
    u8 pad_14[4];
} BattleStateUnwrapRotationKeysTableEntry3;

typedef struct BattleStateUnwrapRotationKeysResult {
    GuestPtr table;
    s32 value_04;
    u16 value_08;
    u16 mode_0A;
} BattleStateUnwrapRotationKeysResult;

typedef struct BattleStateUnwrapRotationKeysState {
    u8 pad_00[0x74];
    s32 source_74;
    s32 source_78;
    f32 frame_7C;
    f32 frame_80;
    u8 pad_84[0x10];
    u8 records_94[0x3C];
    BattleStateUnwrapRotationKeysResult result_D0;
    u8 pad_DC[0x78];
    GuestPtr table_154;
} BattleStateUnwrapRotationKeysState;

typedef struct BattleStateUnwrapRotationKeysPayload {
    u8 pad_00[0x14];
    s16 count_14;
    u8 pad_16[0x36];
    BattleStateUnwrapRotationKeysState *state_4C;
} BattleStateUnwrapRotationKeysPayload;

typedef struct BattleAnimationTrackApplyRecordAnim {
    u32 tracks_00;
    u32 frame_count_04;
    u16 channel_mask_08;
    u16 flags_0A;
} BattleAnimationTrackApplyRecordAnim;

typedef struct BattleReloadSampleBanksObject {
    u8 pad_00[0x07];
    s8 flag_07;
    u8 pad_08[0x20];
    int resource_28;
    int resource_2c;
} BattleReloadSampleBanksObject;

typedef struct ActorPayload {
    u8 pad_00[0x10];
    GuestPtr field_10;
    u8 pad_14[0x38];
    BattleState *render_4C;
} ActorPayload;

typedef struct BattleCommandCrewWazaTaskActor {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    ActorPayload *payload_24;
} BattleCommandCrewWazaTaskActor;

typedef struct LimitRecord {
    u8 pad_00[0x14];
    s16 limit_14;
} LimitRecord;

typedef struct BattleCommandCrewWazaTaskPayload {
    u8 pad_00[4];
    s16 counter_04;
    u8 flags_06;
    s8 selection_07;
    s8 entries_08[0x20];
    s32 resource_28;
    s32 resource_2C;
    BattleCommandCrewWazaTaskActor *actor_30;
    LimitRecord *limit_34;
} BattleCommandCrewWazaTaskPayload;

typedef struct Task {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandCrewWazaTaskPayload *payload_24;
} Task;

typedef struct BattleObjectsApplySideModeState {
    u8 index_00;
    char pad_01[0x163];
    f32 value_164;
} BattleObjectsApplySideModeState;

typedef struct BattleObjectsApplySideModeInner {
    char pad_00[0x4C];
    BattleObjectsApplySideModeState *state_4C;
} BattleObjectsApplySideModeInner;

typedef struct BattleNinjaTreesSwapModelsModel {
    u32 word0;
    u32 word4;
} BattleNinjaTreesSwapModelsModel;

typedef struct BattleNinjaTreesSwapModelsNode {
    u32 word0;
    GuestPtr word4;
    u8 pad8[0x24];
    GuestPtr child2c;
    GuestPtr child30;
} BattleNinjaTreesSwapModelsNode;

typedef struct BattleNinjaTreeCountObjectsNode {
    char pad_00[0x2C];
    GuestPtr child_2c;
    GuestPtr child_30;
} BattleNinjaTreeCountObjectsNode;

typedef struct BattleNinjaTreeCopyToArrayNode {
    char pad_00[0x2C];
    GuestPtr child_2c;
    GuestPtr sibling_30;
} BattleNinjaTreeCopyToArrayNode;

typedef struct BattleChainSumFirstChildrenNode {
    u8 pad_00[0x0C];
    f32 value_0C;
    u8 pad_10[0x1C];
    GuestPtr child_2C;
    u8 pad_30[4];
} BattleChainSumFirstChildrenNode;

typedef struct BattleNinjaTreeFirstModelNode {
    unsigned int field_00;
    GuestPtr field_04;
    char pad_08[0x24];
    GuestPtr child_2c;
    GuestPtr child_30;
} BattleNinjaTreeFirstModelNode;

typedef struct BattleNinjaTreeFirstModelNodeView BattleNinjaTreeFirstModelNodeView;

typedef struct {
    GuestPtr data;
    u32 present;
} Resource;

typedef struct {
    char p[0x20];
    GuestPtr resource;
} Asset;

typedef struct {
    u32 other;
    GuestPtr asset;
} Container;

typedef BattleResourceNode Handle;

typedef struct {
    GuestPtr model;
    int other;
    Resource resource;
} Entry;

typedef BattleModelRef Output;

typedef struct Node {
    u32 flags;
    u8 unknown[0x28];
    GuestPtr left;
    GuestPtr right;
} Node;

typedef struct BattleNinjaTreeShowOrHideNode {
    unsigned int flags_00;
    GuestPtr field_04;
    char pad_08[0x24];
    GuestPtr child_2c;
    GuestPtr child_30;
} BattleNinjaTreeShowOrHideNode;

typedef struct IndexedStateRecord {
    s16 field_00;
    s16 type_02;
    s16 field_04;
    s16 value_06;
    u32 flags_08;
    u32 field_0C;
    u32 field_10;
    u32 field_14;
} IndexedStateRecord;

_Static_assert(sizeof(Entry16) == 0x10, "format-2 keys are 0x10 retail bytes");
_Static_assert(sizeof(Entry24) == 0x18, "format-3 keys are 0x18 retail bytes");
_Static_assert(__builtin_offsetof(State, format) == 0xDA, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(Payload, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleAnimationTrackCopyRecord16) == 0x10, "format-2 keys are 0x10 retail bytes");
_Static_assert(sizeof(BattleAnimationTrackCopyRecord24) == 0x18, "format-3 keys are 0x18 retail bytes");
_Static_assert(sizeof(BattleAnimationTrackCopySet) == 0xC, "the animation record is 0xC retail bytes");
_Static_assert(sizeof(BattleStateUnwrapRotationKeysResult) == 0xC, "the animation record is 0xC retail bytes");
_Static_assert(__builtin_offsetof(BattleStateUnwrapRotationKeysState, table_154) == 0x154, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleStateUnwrapRotationKeysPayload, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleAnimationTrackApplyRecordAnim) == 0xC, "the animation record is 0xC retail bytes");
_Static_assert(__builtin_offsetof(ActorPayload, render_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(BattleCommandCrewWazaTaskActor, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the battle object is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(Task, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(sizeof(BattleCommandCrewWazaTaskPayload) == 0x40, "battle_command_crew_waza_start allocates this host view");
_Static_assert(sizeof(BattleNinjaTreesSwapModelsNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(BattleNinjaTreesSwapModelsNode, child2c) == 0x2C, "Ninja object child is retail +0x2C");
_Static_assert(__builtin_offsetof(BattleNinjaTreesSwapModelsNode, child30) == 0x30, "Ninja object sibling is retail +0x30");
_Static_assert(__builtin_offsetof(BattleNinjaTreeCountObjectsNode, child_2c) == 0x2C, "Ninja object child is retail +0x2C");
_Static_assert(__builtin_offsetof(BattleNinjaTreeCountObjectsNode, child_30) == 0x30, "Ninja object sibling is retail +0x30");
_Static_assert(sizeof(BattleNinjaTreeCopyToArrayNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(BattleNinjaTreeCopyToArrayNode, child_2c) == 0x2C, "Ninja object child is retail +0x2C");
_Static_assert(__builtin_offsetof(BattleNinjaTreeCopyToArrayNode, sibling_30) == 0x30, "Ninja object sibling is retail +0x30");
_Static_assert(sizeof(BattleChainSumFirstChildrenNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(BattleChainSumFirstChildrenNode, child_2C) == 0x2C, "Ninja object child is retail +0x2C");
_Static_assert(sizeof(BattleNinjaTreeFirstModelNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(Node, left) == 0x2C, "Ninja object child is retail +0x2C");
_Static_assert(__builtin_offsetof(Node, right) == 0x30, "Ninja object sibling is retail +0x30");
_Static_assert(sizeof(BattleNinjaTreeShowOrHideNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(BattleNinjaTreeShowOrHideNode, child_2c) == 0x2C, "Ninja object child is retail +0x2C");
_Static_assert(__builtin_offsetof(BattleNinjaTreeShowOrHideNode, child_30) == 0x30, "Ninja object sibling is retail +0x30");

extern char battle_sample_bank_strings[];
extern char battle_enemy_model_format[];
extern SkiesTask *battle_character_tasks[];
extern BattleGlobals battle_state;
extern s32 *battle_resource_registry;
extern const u8 animation_record_magic;
extern const char battle_command_crew_waza_format[];

extern void motion_sampler_scale_channel(void *out, u32 flag);
extern void motion_sampler_rotation_channel(void *out, u32 flag);
extern void motion_sampler_position_channel(void *out, u32 flag);
extern void motion_sampler_select(BattleAnimationTrackApplyRecordAnim *anim, f32 frame);
extern void battle_match_dispatch_list_nodes(BattleCommandCrewWazaTaskActor *, s32, s32, void *, void *);
extern void battle_actor_mask_clear_low(void);
extern void battle_actor_mask_set_low(void);
extern int battle_object_is_ma_model(SkiesTask *object);
extern void battle_character_finish_history_entry(void *);
extern int battle_characters_on_opposite_sides(int index, SkiesTask *object);
extern int battle_actor_find_record(BattleObject *middle, s16 mode, s16 variant);
extern void battle_character_remove_from_registry(BattleCommandCrewWazaTaskActor *);
extern BattleCommandCrewWazaTaskActor *battle_character_find_by_id_or_first(s32);
extern void battle_character_attach_records(const char *, const char *);
extern void battle_status_window_reset_forward(void);
extern void battle_stv_release_cached_bank(void);
extern void battle_stv_load_task_create_default(void);
extern void battle_stv_load_task_create_indexed(s32, s32);
extern void battle_effect_broadcast_to_related(s32, s32, BattleCommandCrewWazaTaskActor *, s32, void *);
extern s16 bit_array_set_clear_test(s16 index, u32 *selection, int mode);
extern s32 arena_allocate_filled(void **entries, s32 size, u8 mode);
extern void battle_resource_directory_prefix(void *prefix_out, void *name);
extern void battle_model_record_first_chunk_item(Container *, Entry **, int);
extern void battle_resource_node_drop_reference(void *, s32);
extern s16 battle_resources_pending_total(s32);
extern void battle_resources_sweep_pending(void);
extern void *battle_record_table_find_named_payload(const char *);
extern void battle_start_character_file_loader(void);
extern void battle_archive_load_all_models(void *);
extern void battle_registry_register_name(int *entries, const char *name, void *owner);
extern s16 battle_resource_node_find_or_load_empty(void *, void *, Handle **);
extern void arena_free_list0_clone(void *allocation);
extern void *arena_allocate_counted_flagged_list0(int count, int stride);
extern void sound_request_stop_by_id(int resource);
extern int sound_effect_play(int first, int enabled, int second);
extern void sound_track_load_and_wait(void *name, void *resource, int size);
extern void ship_stats_active_selectors(s8 *output);
extern int texture_cache_register_list(Resource *);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern int fn_8025EF48(const u8 *left, const u8 *right, u32 count);
extern double fn_802629B0(double, double);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double);
extern void render_matrix_transform_point(s32 matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_translate(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(s32 matrix);
extern void vector_normalise(Vec3f *vec);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void *memset(void *destination, s32 value, unsigned int size);

s32 heading_between_xz_points(f32 from_x, f32 from_z, f32 to_x, f32 to_z);
s32 battle_heading_to_point(f32 *owner, f32 to_x, f32 to_z);
void battle_vector_add(float *left, float *right);
void battle_vector_copy(float *src, float *dst);
void position_offset_along_angles(Vec3f *out, Vec3f *pos, f32 scale, s32 *angles);
f32 battle_distance_xz(f32 *origin, f32 *point);
f32 battle_distance_3d(f32 *from, f32 *to);
void direction_angles_from_b_to_a(void *angles_out, Vec3f *point_a, Vec3f *point_b);
void direction_angles_from_a_to_b(void *angles_out, Vec3f *point_a, Vec3f *point_b);
void direction_to_angles(Angles *angles, Vec3f *vector);
void battle_vector_normalise(Vec3f *vector);
void battle_state_free_rotation_track(SkiesTask *actor);
void battle_animation_track_copy(BattleAnimationTrackCopySet *source, BattleAnimationTrackCopySet *destination, int count_wide);
void battle_state_unwrap_rotation_keys(SkiesTask *task);
u32 battle_animation_track_apply_record(void *unused, f32 frame, BattleAnimationTrackApplyRecordAnim *anim, void *position_out, void *rotation_out, void *scale_out, s32 index);
int battle_enemy_model_resolve(int kind_wide, int alternate_wide, int normal_wide, void *destination);
void battle_enemy_model_name_format(int kind_wide, int alternate_wide, int normal_wide, char *destination);
void battle_reload_sample_banks(BattleReloadSampleBanksObject *object);
void battle_crew_resources_register(int *entries, s8 *values, int mode_wide);
void battle_command_crew_waza_task(Task *task);
void battle_crew_active_selectors_ordered(s8 *output);
void battle_objects_apply_side_mode(SkiesTask *object, int mode_wide);
void battle_object_callback_6_empty(void);
void battle_object_callback_0_empty(void);
void battle_object_callback_20_empty(void);
void ninja_node_arrays_hide_node(u8* left, u8* right, int index_wide);
void battle_ninja_trees_swap_models_with_scratch(void *left, void *right, int mode_wide, void * *scratch_out);
void battle_ninja_trees_swap_models(BattleNinjaTreesSwapModelsNode *left, BattleNinjaTreesSwapModelsNode *right, int mode_wide, u32 *scratch, s16 *count);
void ninja_records_apply_selection_bitset(u8 *src, u8 *dst, int count_wide, u32 *selection, int requested_count_wide);
void ninja_records_copy_first_word(u8 *src, u8 *dst, s32 count, int selector_wide);
void battle_ninja_tree_count_objects(BattleNinjaTreeCountObjectsNode *node, s16 *count);
void battle_tree_count_nodes(void* object, short* value);
void battle_ninja_tree_copy_to_array(BattleNinjaTreeCopyToArrayNode *output, BattleNinjaTreeCopyToArrayNode *node, s16 *count);
void ninja_records_allocate_from_object(void *source, void **records_out);
void battle_chain_sum_first_children(int index_wide, BattleChainSumFirstChildrenNode *nodes, f32 *total);
void battle_ninja_tree_first_model(BattleNinjaTreeFirstModelNode *node, BattleNinjaTreeFirstModelNode **out);
int battle_object_operation_return_one(BattleNinjaTreeFirstModelNodeView *object, BattleNinjaTreeFirstModelNodeView **result);
void battle_name_flag_ma0_or_cr(signed char *name, void *owner);
Handle *battle_model_reference_fill(void *path, void *name, Output *out, int id_wide, int mode_wide);
void ninja_tree_apply_mask_forward(u8 *node, u32 mask, int operation_wide);
void battle_ninja_tree_apply_mask(Node *node, u32 mask, int operation_wide);
void ninja_tree_show_or_hide_forward(void* object, int enabled);
void battle_ninja_tree_show_or_hide(BattleNinjaTreeShowOrHideNode *node, int enabled);
int battle_character_motion_matches_action(SkiesTask *root, int mode_wide, int variant_wide);

/* --- 0x80071C34: heading between two XZ points --- */

/* 10430.381 = 65536 / (2 * pi) */

/* Heading from (from_x, from_z) to (to_x, to_z) in the XZ plane, in
   65536-per-turn angle units. */
/*
 * heading_between_xz_points: heading between two XZ points.
 *
 * Game: returns atan2(x1 - x0, z1 - z0) in 65536-per-turn units.
 * In: x0, z0, x1, z1.
 * Out: the heading.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 heading_between_xz_points(f32 from_x, f32 from_z, f32 to_x, f32 to_z) {
    f32 angle = fn_802629B0(to_x - from_x, to_z - from_z);

    return (s32)(10430.381f * angle);
}

/* --- 0x80071C74: heading from the position at owner + 0x1C/+0x24 to (to_x, to_z), in 65536-per-turn angle units --- */

/* Heading from the position at owner + 0x1C/+0x24 to (to_x, to_z), in
   65536-per-turn angle units. */
s32 battle_heading_to_point(f32 *owner, f32 to_x, f32 to_z) {
    f32 angle = fn_802629B0(to_x - owner[7], to_z - owner[9]);

    return (s32)(10430.381f * angle);
}

/* --- 0x80071CBC: dst += src for three floats --- */

/* dst += src for three floats. */
void battle_vector_add(float *left, float *right) {
    right[0] += left[0];
    right[1] += left[1];
    right[2] += left[2];
}

/* --- 0x80071CF0: copies three floats from src to dst --- */

/* Copies three floats from src to dst. */
void battle_vector_copy(float *src, float *dst) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
}

/* --- 0x80071D0C: offset a position along a pitch and yaw --- */

/* Returns pos plus a scale-long offset along the direction given by pitch
   angles[0] and yaw angles[1], computed on the matrix stack. */
/*
 * position_offset_along_angles: offset a position along a pitch and yaw.
 *
 * Game: adds scale times (sin yaw cos pitch, -sin pitch, cos yaw cos pitch) to the position.
 * In: output, position, scale, angles.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void position_offset_along_angles(Vec3f *out, Vec3f *pos, f32 scale, s32 *angles) {
    Vec3f input;
    Vec3f output;
    f32 x;
    f32 y;
    f32 z;
    f32 neg_scale;

    x = -angle_sine_16bit(angles[1]) * angle_cosine_16bit(angles[0]);
    y = angle_sine_16bit(angles[0]);
    z = -angle_cosine_16bit(angles[1]) * angle_cosine_16bit(angles[0]);

    neg_scale = -scale;
    x *= neg_scale;
    y *= neg_scale;
    z *= neg_scale;

    /* Push the matrix stack. */
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();

    /* Transform the origin (0.0f). */
    input.x = 0.0f;
    input.y = 0.0f;
    input.z = 0.0f;

    /* Identity, then translate by pos and by the offset. */
    render_matrix_set_identity(0);
    render_matrix_translate(0, pos->x, pos->y, pos->z);
    render_matrix_translate(0, x, y, z);
    render_matrix_transform_point(0, &input, &output);

    out->x = output.x;
    out->y = output.y;
    out->z = output.z;

    /* Pop the matrix stack. */
    render_matrix_pop();
}

/* --- 0x80071E5C: distance between two points in the XZ plane --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Distance between two points in the XZ plane. */
f32 battle_distance_xz(f32 *origin, f32 *point) {
    f32 x = point[0] - origin[0];
    f32 z = point[2] - origin[2];

    return math_signed_sqrt((x * x) + (z * z));
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80071E9C: distance between two 3D points --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Distance between two 3D points. */
f32 battle_distance_3d(f32 *from, f32 *to) {
    f32 x = to[0] - from[0];
    f32 y = to[1] - from[1];
    f32 z = to[2] - from[2];

    return math_signed_sqrt((x * x) + (y * y) + (z * z));
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80071EEC: angles of the direction from b to a --- */

/* 1e-5 */
/* -1e-5 */

/* Converts the direction point_a - point_b into angles (direction_to_angles), first
   snapping components within +-1e-5 to zero. */
/*
 * direction_angles_from_b_to_a: angles of the direction from b to a.
 *
 * Game: takes a - b, snaps components within 1e-5 of zero and converts with direction_to_angles.
 * In: output angles, a, b.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void direction_angles_from_b_to_a(void *angles_out, Vec3f *point_a, Vec3f *point_b) {
    Vec3f sp8;
    s8 i;
    f32 *ptr;

    i = 0;
    ptr = &sp8.x;
    sp8.x = point_a->x - point_b->x;
    sp8.y = point_a->y - point_b->y;
    sp8.z = point_a->z - point_b->z;

    while (i < 3) {
        if ((*ptr < 1e-5f) && (*ptr > -1e-5f)) {
            *ptr = 0.0f;
        }
        ptr++;
        i++;
    }

    direction_to_angles(angles_out, &sp8.x);
}

/* --- 0x80071F84: angles of the direction from a to b --- */

/* 1e-5 */
/* -1e-5 */

/* Converts the direction point_b - point_a into angles (direction_to_angles), first
   snapping components within +-1e-5 to zero. */
/*
 * direction_angles_from_a_to_b: angles of the direction from a to b.
 *
 * Game: takes b - a, snaps components within 1e-5 of zero and converts with direction_to_angles; about 35
 *   callers.
 * In: output angles, a, b.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void direction_angles_from_a_to_b(void *angles_out, Vec3f *point_a, Vec3f *point_b) {
    Vec3f sp8;
    f32 *ptr;
    s8 i;

    ptr = &sp8.x;
    i = 0;
    sp8.x = point_b->x - point_a->x;
    sp8.y = point_b->y - point_a->y;
    sp8.z = point_b->z - point_a->z;

    while (i < 3) {
        if ((*ptr < 1e-5f) && (*ptr > -1e-5f)) {
            *ptr = 0.0f;
        }
        ptr++;
        i++;
    }

    direction_to_angles(angles_out, &sp8.x);
}

/* --- 0x8007201C: convert a direction vector to pitch and yaw --- */

/*
 * direction_to_angles: convert a direction vector to pitch and yaw.
 *
 * Game: computes the pitch from the height and horizontal length and the yaw from X and Z, both
 *   wrapped to 16 bits; clears the third angle.
 * In: output angles, direction.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void direction_to_angles(Angles *angles, Vec3f *vector)
{
    f32 angle;
    f32 scaled;
    s32 result;

    angle = (f32)fn_802629B0(
        vector->y,
        math_signed_sqrt((vector->x * vector->x) + (vector->z * vector->z)));
    scaled = 10430.381f * angle;
    result = (s32)scaled;
    if (result > 0x7FFF) {
        result -= 0x10000;
    } else if (result < -0x8000) {
        result += 0x10000;
    }
    angles->x = result;

    if (0.0f == vector->x) {
        angles->y = 0;
        if (vector->z > 0.0f) {
            angles->y = 0x8000;
        }
    } else {
        angle = (f32)fn_802629B0(vector->x, -vector->z);
        scaled = 10430.381f * angle;
        result = (s32)scaled;
        result = -result;
        if (result > 0x7FFF) {
            result -= 0x10000;
        } else if (result < -0x8000) {
            result += 0x10000;
        }
        angles->y = result;
    }

    angles->z = 0;
}

/* --- 0x80072130: normalises a vector in place (zero vectors are left unchanged) --- */

/* Normalises a vector in place (zero vectors are left unchanged). */
void battle_vector_normalise(Vec3f *vector) {
    Vec3f sp8;

    sp8.x = vector->x;
    sp8.y = vector->y;
    sp8.z = vector->z;
    vector_normalise(&sp8);
    vector->x = sp8.x;
    vector->y = sp8.y;
    vector->z = sp8.z;
}

/* --- 0x80072190: free a battle state's rebuilt rotation track and its per-key blocks --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout
 * (battle_object.h): the rebuilt track at +0xD0 is a retail animation record
 * {tracks, frame count, mask, flags}, whose tracks word is a guest address
 * (battle_state_unwrap_rotation_keys, battle_animation_track_copy build it), and its 0x10- or 0x18-byte keys keep their
 * retail strides with a guest-address block word at +0x04.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When any key is selected in the state's selection mask (+0x94), frees the block
 * of every selected key (up to 480, the model's node count) of the rebuilt track at
 * +0xD0 (formats 2 and 3), frees the track's keys and clears the mask.
 */

void battle_state_free_rotation_track(SkiesTask *actor) {
    Payload *payload;
    int count;
    int format;
    s16 index;
    State *state;
    Entry16 *short_entry;
    Entry24 *long_entry;
    s16 scan;
    int selected = 0;

    payload = ((Payload *)TASK_SLOT0(actor));
    state = payload->state;
    for (scan = 0; scan < 15; scan++) {
        if (state->selection[scan] != 0) {
            selected = 1;
            break;
        }
    }
    if (selected != 0) {
        count = payload->count > 480 ? 480 : payload->count;
        format = state->format & 15;
        switch (format) {
        case 2:
            short_entry = (Entry16 *)HOST(state->entries);
            break;
        case 3:
            long_entry = (Entry24 *)HOST(state->entries);
            break;
        default:
            return;
        }
        for (index = 0; index < (s16)count; index++) {
            if (bit_array_set_clear_test(index, state->selection, 2) != 0) {
                switch (format) {
                case 2:
                    arena_free_list0_clone(HOST(short_entry->resource));
                    break;
                case 3:
                    arena_free_list0_clone(HOST(long_entry->resource));
                    break;
                }
            }
            switch (format) {
            case 2:
                short_entry++;
                break;
            case 3:
                long_entry++;
                break;
            }
        }
        arena_free_list0_clone(HOST(state->entries));
        for (index = 0; index < 15; index++)
            state->selection[index] = 0;
    }
}

/* --- 0x80072318: copy an animation track and its keys --- */

/*
 * Departure from the decomp: both animation records keep their retail 0xC-byte layout (the source in
 * relocated model data, the destination the battle state's rebuilt track at +0xD0,
 * battle_state_unwrap_rotation_keys, followed by the state's +0xDC word), so the keys word (+0x00) is a
 * guest address: the source keys are read through HOST(), and the new keys are
 * allocated through a host local and stored with GUEST(). The decomp's pointer
 * member made the record 0x10 host bytes, so the record copy overwrote +0xDC.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Copies the record, then for formats 2 and 3 (flags & 0xF) allocates `count` keys
 * of 0x10 or 0x18 bytes (arena_allocate_filled) into the destination and copies the source's
 * keys into them; their words (a guest-address block at +0x04) are copied as they
 * are.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_animation_track_copy(BattleAnimationTrackCopySet *source, BattleAnimationTrackCopySet *destination, int count_wide)
{
    s16 count = (s16)count_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 i;
    u32 format;
    BattleAnimationTrackCopyRecord16 *dst16;
    BattleAnimationTrackCopyRecord16 *src16;
    BattleAnimationTrackCopyRecord24 *dst24;
    BattleAnimationTrackCopyRecord24 *src24;
    void *entries;

    format = source->format_0A & 0xF;
    *destination = *source;
    switch (format) {
    case 2:
        arena_allocate_filled(&entries, count * 16, 0);
        destination->entries_00 = GUEST(entries);
        dst16 = HOST(destination->entries_00);
        src16 = HOST(source->entries_00);
        for (i = 0; i < count; i++) {
            dst16[i] = src16[i];
        }
        break;
    case 3:
        arena_allocate_filled(&entries, count * 24, 0);
        destination->entries_00 = GUEST(entries);
        dst24 = HOST(destination->entries_00);
        src24 = HOST(source->entries_00);
        for (i = 0; i < count; i++) {
            dst24[i] = src24[i];
        }
        break;
    }
}

/* --- 0x80072770: unwrap the rotation keys between a battle state's two animation tracks --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout
 * (battle_object.h): its two animation words (+0x74, +0x78) hold guest addresses,
 * the rebuilt track at +0xD0 is a retail animation record whose tracks word is a
 * guest address, and its node table (+0x154) is a guest address. battle_animation_track_apply_record takes
 * the animation as a pointer (its definition's parameter), so the words are passed
 * with HOST() and the prototype here declares a pointer where the decomp passes the
 * s32, in the definition's parameter order (frame second); each key's new block and
 * the rebuilt track are stored as guest addresses where the decomp truncates host
 * pointers.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); "Caller-side parameter interleaving"; Decision 0008;
 * Decision 0010.
 *
 * Frees any earlier rebuilt track (battle_state_free_rotation_track), then marks every node (up to 480)
 * whose rotation differs by 180 degrees or more on any axis between the two tracks
 * at their frames. If any does, copies the second track into +0xD0 (battle_animation_track_copy)
 * and gives each marked key a fresh 0x10-byte block with the second track's angles,
 * shifted by 360 degrees where the pair wraps, then makes the rebuilt track the
 * second animation.
 */

/* Declared in its definition's order: the decomp's
 * (void *, void *anim, s32 *, f32 frame, ...) is the same PowerPC registers, not the same host ABI. */

/* Unwraps the rotation keys of an animation track pair: when any axis of key i differs by 180 degrees or more
 * between source_74 and source_78 (angles in 65536 units), source_78 is rebuilt into result_D0 and each flagged
 * key gets a fresh 0x10-byte block whose angles are the second track's, shifted by +-360 degrees where the
 * pair wraps. result_D0 then becomes source_78. */
void battle_state_unwrap_rotation_keys(SkiesTask *task) {
    BattleStateUnwrapRotationKeysPayload *payload;
    BattleStateUnwrapRotationKeysState *state;
    s32 *allocated;
    Angles position;
    s32 first[3];
    s32 second[3];
    Angles scale;
    int mode;
    s16 limit;
    s16 i;
    s16 matches;
    s16 j;
    BattleStateUnwrapRotationKeysTableEntry *table2;
    BattleStateUnwrapRotationKeysTableEntry3 *table3;
    f32 first_value;
    f32 second_value;
    f32 delta;
    f32 difference;

    matches = 0;
    battle_state_free_rotation_track(task);
    payload = ((BattleStateUnwrapRotationKeysPayload *)TASK_SLOT0(task));
    state = payload->state_4C;
    limit = 0x1E0;
    if (payload->count_14 <= 0x1E0) {
        limit = payload->count_14;
    }

    for (i = 0; i < limit; i++) {
        memset(&first, 0, 0xC);
        memset(&second, 0, 0xC);
        if ((u16)battle_animation_track_apply_record(HOST(state->table_154), state->frame_7C, HOST(state->source_74), &position.x, first,
                             &scale.x, i) != 0 &&
            (u16)battle_animation_track_apply_record(HOST(state->table_154), state->frame_80, HOST(state->source_78), &position.x, second,
                             &scale.x, i) != 0) {
            for (j = 0; j < 3; j++) {
                first_value = (360.0f / 65536.0f) * (f32)first[j];
                second_value = (360.0f / 65536.0f) * (f32)second[j];
                difference = first_value - second_value;
                if (difference <= -180.0f || difference >= 180.0f) {
                    matches++;
                    ((s16 (*)(s16, void *, s16))bit_array_set_clear_test)(i, state->records_94, 0);
                    break;
                }
            }
        }
    }

    if (matches == 0) {
        return;
    }

    ((void (*)(void *, void *, s16))battle_animation_track_copy)(HOST(state->source_78), &state->result_D0, i);
    mode = state->result_D0.mode_0A & 0xF;
    switch (mode) {
    case 2: table2 = (BattleStateUnwrapRotationKeysTableEntry *)HOST(state->result_D0.table); break;
    case 3: table3 = (BattleStateUnwrapRotationKeysTableEntry3 *)HOST(state->result_D0.table); break;
    default: return;
    }

    for (i = 0; i < limit; i++) {
        memset(&first, 0, 0xC);
        memset(&second, 0, 0xC);
        if (((s16 (*)(s16, void *, s16))bit_array_set_clear_test)(i, state->records_94, 2) != 0) {
            arena_allocate_filled((void **)&allocated, 0x10, 0);
            if ((u16)battle_animation_track_apply_record(HOST(state->table_154), state->frame_7C, HOST(state->source_74), &position.x, first,
                                 &scale.x, i) != 0 &&
                (u16)battle_animation_track_apply_record(HOST(state->table_154), state->frame_80, HOST(state->source_78), &position.x, second,
                                 &scale.x, i) != 0) {
                for (j = 0; j < 3; j++) {
                    first_value = (360.0f / 65536.0f) * (f32)first[j];
                    second_value = (360.0f / 65536.0f) * (f32)second[j];
                    delta = first_value - second_value;
                    if (delta <= -180.0f ||
                        delta >= 180.0f) {
                        if (first_value < second_value) {
                            second_value -= 360.0f;
                        } else {
                            second_value += 360.0f;
                        }
                        allocated[j + 1] = (s32)((65536.0f / 360.0f) * second_value);
                    } else {
                        allocated[j + 1] = second[j];
                    }
                }
            }
            switch (mode) {
            case 2:
                table2->data_04 = GUEST(allocated);
                table2->active_0C = 1;
                break;
            case 3:
                table3->data_04 = GUEST(allocated);
                table3->active_10 = 1;
                break;
            }
        }
        switch (mode) {
        case 2: table2++; break;
        case 3: table3++; break;
        }
    }
    state->source_78 = GUEST(&state->result_D0);
}

/* --- 0x80072B3C: apply one indexed record of an animation track --- */

/*
 * Departure from the decomp: the 0xC-byte animation record keeps its retail layout (relocated model
 * data, or the battle state's rebuilt copy at +0xD0, battle_state_unwrap_rotation_keys), so its track
 * word (+0x00) holds a guest address: the records are read through HOST(), and the
 * selected record's address is swapped in with GUEST() for motion_sampler_select and the
 * original word restored afterwards, where the decomp casts host pointers to u32.
 * The record words are only compared with 0, and the "POF0" key compare reads the
 * record's bytes, which model_data.c leaves as they are in a chunk tag.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Kind 1 and unsupported kinds return 0. Kind 2 selects a 0x10-byte record and kind
 * 3 a 0x18-byte record; a record that starts with "POF0" returns 0. Otherwise
 * swaps the record in as the track, applies the frame (motion_sampler_select), dispatches the
 * requested channels in record order with flag bit 6 (motion_sampler_position_channel, motion_sampler_rotation_channel,
 * motion_sampler_scale_channel), clearing the mask bit of a missing output or record entry,
 * restores the track and returns the surviving mask.
 */

u32 battle_animation_track_apply_record(void *unused, f32 frame, BattleAnimationTrackApplyRecordAnim *anim,
                void *position_out, void *rotation_out, void *scale_out, s32 index) {
    u32 *records;
    u32 *record;
    u32 mask;
    u32 active_flag;
    s32 is_set;
    u16 flags = anim->flags_0A;
    u16 channel_mask = anim->channel_mask_08 & 7;
    s32 kind = flags & 0xF;

    mask = channel_mask;

    if (kind == 1) {
        return 0;
    }

    if (kind == 2) {
        records = (u32 *)HOST(anim->tracks_00);
        record = (u32 *)((u8 *)records + ((s32)(s16)index << 4));
        if (record == 0) {
            return 0;
        }
        is_set = fn_8025EF48((const u8 *)record, &animation_record_magic, 4);
        is_set = (u32)(-is_set | is_set) >> 31;
        if (!is_set) {
            return 0;
        }
        anim->tracks_00 = GUEST(record);
        {
            u32 processed = 0;
            active_flag = (anim->flags_0A >> 6) & 1;
            motion_sampler_select(anim, frame);
            if (anim->channel_mask_08 & 1) {
                if (position_out != 0 && record[0] != 0) {
                    motion_sampler_position_channel(position_out, active_flag);
                } else {
                    mask &= 0xFFFEU;
                }
                processed = 1;
            }
            if (mask & 2) {
                if (rotation_out != 0 && record[processed] != 0) {
                    motion_sampler_rotation_channel(rotation_out, active_flag);
                } else {
                    mask &= 0xFFFDU;
                }
                processed++;
            }
            if (mask & 4) {
                if (scale_out != 0 && record[processed] != 0) {
                    motion_sampler_scale_channel(scale_out, active_flag);
                } else {
                    mask &= 0xFFFBU;
                }
            }
        }
        anim->tracks_00 = GUEST(records);
    } else if (kind == 3) {
        records = (u32 *)HOST(anim->tracks_00);
        record = (u32 *)((u8 *)records + (s32)(s16)index * 0x18);
        if (record == 0) {
            return 0;
        }
        is_set = fn_8025EF48((const u8 *)record, &animation_record_magic, 4);
        is_set = (u32)(-is_set | is_set) >> 31;
        if (!is_set) {
            return 0;
        }
        anim->tracks_00 = GUEST(record);
        {
            u32 processed = 0;
            active_flag = (anim->flags_0A >> 6) & 1;
            motion_sampler_select(anim, frame);
            if (anim->channel_mask_08 & 1) {
                if (position_out != 0 && record[0] != 0) {
                    motion_sampler_position_channel(position_out, active_flag);
                } else {
                    mask &= 0xFFFEU;
                }
                processed = 1;
            }
            if (mask & 2) {
                if (rotation_out != 0 && record[processed] != 0) {
                    motion_sampler_rotation_channel(rotation_out, active_flag);
                } else {
                    mask &= 0xFFFDU;
                }
                processed++;
            }
            if (mask & 4) {
                if (scale_out != 0 && record[processed] != 0) {
                    motion_sampler_scale_channel(scale_out, active_flag);
                } else {
                    mask &= 0xFFFBU;
                }
            }
        }
        anim->tracks_00 = GUEST(records);
    } else {
        return 0;
    }

    return mask;
}

/* --- 0x80072DD4: build an enemy model name and resolve it --- */

/*
 * battle_enemy_model_resolve: build an enemy model name and resolve it.
 *
 * Game: formats the name (alternate id for kinds 24, 25, 29, 30), prefixes its directory and
 *   resolves the resource into the output.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_enemy_model_resolve(int kind_wide, int alternate_wide, int normal_wide, void *destination)
{ s16 kind = (s16)kind_wide; s16 alternate = (s16)alternate_wide; s16 normal = (s16)normal_wide; /* skies: narrowed on entry, as on PowerPC */
    char stack_28[0x20];
    char stack_08[0x20];

    switch (kind) {
    case 24:
    case 25:
    case 29:
    case 30:
        fn_8025CB24(stack_28, battle_enemy_model_format, alternate, kind);
        break;
    default:
        fn_8025CB24(stack_28, battle_enemy_model_format, normal, kind);
        break;
    }

    battle_resource_directory_prefix(stack_08, stack_28);
    battle_model_reference_fill(stack_08, stack_28, destination, 0, 1);
    return 1;
}

/* --- 0x80072E8C: format an enemy model file name --- */

/*
 * battle_enemy_model_name_format: format an enemy model file name.
 *
 * Game: formats E67%03d%02d.MLD from one of two ids (the alternate for kinds 24, 25, 29, 30) and
 *   the kind.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_enemy_model_name_format(int kind_wide, int alternate_wide, int normal_wide, char *destination) { s16 kind = (s16)kind_wide; s16 alternate = (s16)alternate_wide; s16 normal = (s16)normal_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (kind) {
    case 24:
    case 25:
    case 29:
    case 30:
        fn_8025CB24(destination, battle_enemy_model_format, alternate, kind);
        break;
    default:
        fn_8025CB24(destination, battle_enemy_model_format, normal, kind);
        break;
    }
}

/* --- 0x80072F10: reload the cached sample banks and restart their effects --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the two sample-bank buffers at +0x7C hold guest
 * addresses (guest.h); declared as pointers they moved the names at +0x84. The decomp
 * declares sixteen names, but only two exist before the callback lists at +0xC4; the
 * view declares those two. The buffers go back to the sound manager as host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * For bank 0, when its buffer is set: stops the object's first effect, reloads the bank
 * (sound_track_load_and_wait, size rounded up to 32), starts effect (3, 3) and clears buffer and size.
 * Bank 1 the same with effect (3, 7), reloading only when the object's flag +0x07 is
 * set.
 */

void battle_reload_sample_banks(BattleReloadSampleBanksObject *object) {
    if (battle_state.sample_banks[0] != 0) {
        if (object->resource_28 != 0) {
            sound_request_stop_by_id(object->resource_28);
        }

        sound_track_load_and_wait(battle_state.sample_bank_names[0],
                    HOST(battle_state.sample_banks[0]),
                    (battle_state.sample_bank_sizes[0] + 0x1F) & ~0x1F);
        object->resource_28 = sound_effect_play(3, 3, 0);
        battle_state.sample_banks[0] = 0;
        battle_state.sample_bank_sizes[0] = 0;
    }

    if (battle_state.sample_banks[1] != 0) {
        if (object->resource_2c != 0) {
            sound_request_stop_by_id(object->resource_2c);
        }

        if (object->flag_07 != 0) {
            sound_track_load_and_wait(battle_state.sample_bank_names[1],
                        HOST(battle_state.sample_banks[1]),
                        (battle_state.sample_bank_sizes[1] + 0x1F) & ~0x1F);
        }

        object->resource_2c = sound_effect_play(3, 7, 0);
        battle_state.sample_banks[1] = 0;
        battle_state.sample_bank_sizes[1] = 0;
    }
}

/* --- 0x80073024: register the crew special's resource names --- */

/*
 * battle_crew_resources_register: register the crew special's resource names.
 *
 * Game: fills the list with -1; mode 0 with a non-negative value registers the four CR%03d names,
 *   otherwise CREN%2d.MLK from mode + 29; then finalises the resource state.
 * In: list, value, mode.
 * Out: none.
 * Side effects: writes the list and resource state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_crew_resources_register(int *entries, s8 *values, int mode_wide) { s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    char *formats = battle_sample_bank_strings;
    char name[0x0C];

    *entries = -1;
    switch (mode) {
    case 0:
        while (values[0] >= 0) {
            fn_8025CB24(name, formats + 0x28, values[0] + 1);
            battle_registry_register_name(entries, name, 0);
            fn_8025CB24(name, formats + 0x34, values[0] + 1);
            battle_registry_register_name(entries, name, 0);
            fn_8025CB24(name, formats + 0x40, values[0] + 1);
            battle_registry_register_name(entries, name, 0);
            fn_8025CB24(name, formats + 0x4C, values[0] + 1);
            battle_registry_register_name(entries, name, 0);
            break;
        }
        break;
    default:
        fn_8025CB24(name, formats + 0x58, mode + 29);
        battle_registry_register_name(entries, name, 0);
    }
    battle_start_character_file_loader();
}

/* --- 0x80073164: "CREW WAZA" command task: the crew special attack's selection, media and release stages --- */

#define MODEL_TABLE(actor) (((BattleResourceNode *)HOST((actor)->payload_24->field_10))->table_38)

/*
 * Departure from the decomp: the battle globals battle_state keep
 * their retail layout (src/game/include/battle_globals.h), so the first sample-bank buffer at
 * +0x7C is a guest address (guest.h), converted for sound_track_load_and_wait; declared as a pointer
 * it moved the name at +0x84 and the pending count at +0x1C4. The battle object's first
 * 0x4C bytes keep the retail model reference and the battle state keeps retail layout
 * (decision 0010): the model node at object +0x10 and the state's +0x154, +0x158 and
 * +0x298 are guest addresses too, converted where they are freed, released or passed to
 * battle_match_dispatch_list_nodes; the state pointer is at host +0x50. The model node keeps the view the
 * decomp declares; battle_reload_sample_banks, which the decomp calls undeclared, is declared. The
 * payload's host view (actor +0x30, limit record +0x38) is what its creator battle_command_crew_waza_start
 * allocates. The model node is the host BattleResourceNode (battle_resource.h): its
 * name (retail +0x0C) is at host +0x10 and its resource table (retail +0x30) at host
 * +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Starts the crew effects, waits for the limit, builds the selection lists
 * (battle_crew_resources_register), runs the chosen attack's media branches (match 30/30..32 on the
 * crew's model table and match list, the sample banks reloaded through sound_track_load_and_wait),
 * releases the crew actor 13 (its model node, the state's three allocations and the
 * state) and finally ends the task and drops the pending count.
 */

/* The match table of the model node behind the battle object's guest address at +0x10. */

void battle_command_crew_waza_task(Task *task) {
    char *strings = battle_sample_bank_strings;
    BattleCommandCrewWazaTaskPayload *payload = task->payload_24;
    BattleState *render = payload->actor_30->payload_24->render_4C;

    switch (task->state_19) {
    case 0:
        payload->resource_28 = sound_effect_play(3, 3, 0);
        battle_actor_mask_set_low();
        battle_state.flags &= ~0x01000000u;
        battle_state.flags |= 0x00020000u;
        render->flags_EC |= 0x00080000u;
        if (payload->counter_04 > payload->limit_34->limit_14) {
            task->state_19 = 1;
        }
        break;
    case 1:
        battle_crew_active_selectors_ordered(payload->entries_08);
        if (payload->entries_08[payload->selection_07] >= 0) {
            ((void (*)(s32 *, s8 *, s8))battle_crew_resources_register)(battle_resource_registry, payload->entries_08, 0);
            task->state_19 = 3;
        }
        break;
    case 3:
        if ((battle_state.flags & 0x80000000u) == 0) {
            battle_stv_load_task_create_indexed((s8)(payload->entries_08[0] + 1), -1);
            task->state_19 = 4;
        }
        break;
    case 4:
        if ((battle_state.flags & 0x80000000u) == 0) {
            s32 ready = 0;
            if (payload->selection_07 == 0) {
                if (battle_resources_pending_total(1) == 0) {
                    ready = 1;
                    battle_resources_sweep_pending();
                }
            } else {
                ready = 1;
            }
            if (ready != 0) {
                char name[0x0C];
                void *resource;
                fn_8025CB24(name, battle_command_crew_waza_format,
                            payload->entries_08[payload->selection_07] + 1);
                battle_character_attach_records(strings + 0x64, name);
                fn_8025CB24(name, strings + 0x4C,
                            payload->entries_08[payload->selection_07] + 1);
                resource = battle_record_table_find_named_payload(name);
                if (resource != 0) {
                    battle_archive_load_all_models(resource);
                    arena_free_list0_clone(resource);
                }
                task->state_19 = 5;
                if (payload->resource_28 != 0) {
                    sound_request_stop_by_id(payload->resource_28);
                }
            }
        }
        break;
    case 5:
        if ((battle_state.flags & 0x80000000u) == 0) {
            BattleCommandCrewWazaTaskActor *actor;
            BattleState *state;
            battle_reload_sample_banks(payload);
            battle_state.flags &= ~0x0E000000u;
            if (payload->selection_07 == 0 &&
                payload->entries_08[payload->selection_07 + 1] >= 0) {
                battle_state.flags |= 0x08000000u;
            } else if (payload->selection_07 != 0) {
                battle_state.flags |= 0x04000000u;
            }
            actor = battle_character_find_by_id_or_first(13);
            state = actor->payload_24->render_4C;
            state->scripted_event = 24;
            state->scripted_event_alternate = 60;
            state->flags_EC |= 0x40000000u;
            task->state_19 = 6;
        }
        break;
    case 6:
        if (battle_resources_pending_total(1) != 0) {
            battle_state.flags |= 0x01000000u;
            payload->selection_07++;
            if (payload->entries_08[payload->selection_07] >= 0) {
                ((void (*)(s32 *, s8 *, s8))battle_crew_resources_register)(battle_resource_registry,
                            payload->entries_08 + payload->selection_07, 0);
            } else {
                ((void (*)(s32 *, s8 *, s8))battle_crew_resources_register)(battle_resource_registry, payload->entries_08, 1);
            }
            task->state_19 = 7;
        }
        break;
    case 7:
        if ((battle_state.flags & 0x80000000u) == 0) {
            s8 value = payload->entries_08[payload->selection_07];
            if (value < 0) {
                battle_stv_load_task_create_indexed(26, -1);
            } else if (payload->entries_08[payload->selection_07 - 1] < 11 &&
                       value >= 11) {
                battle_stv_load_task_create_indexed((s8)(value + 1), 101);
            } else {
                battle_stv_load_task_create_indexed((s8)(value + 1), -1);
            }
            task->state_19 = 8;
        }
        break;
    case 8:
        {
            BattleCommandCrewWazaTaskActor *actor = battle_character_find_by_id_or_first(13);
            BattleState *state = actor->payload_24->render_4C;
            state->flags_EC &= ~0x40000000u;
            battle_state.flags &= ~0x01000000u;
            if (battle_resources_pending_total(1) == 0) {
                actor = battle_character_find_by_id_or_first(13);
                state = actor->payload_24->render_4C;
                battle_character_remove_from_registry(actor);
                battle_resource_node_drop_reference(HOST(actor->payload_24->field_10), 1);
                if (state->model != 0) arena_free_list0_clone(HOST(state->model));
                if (state->resource_158 != 0) arena_free_list0_clone(HOST(state->resource_158));
                if (state->list_298 != 0) arena_free_list0_clone(HOST(state->list_298));
                arena_free_list0_clone(state);
                actor->flags_18 |= 0x40;
                battle_resources_sweep_pending();
                if (payload->entries_08[payload->selection_07] >= 0) {
                    task->state_19 = 4;
                } else {
                    task->state_19 = 10;
                    if (payload->resource_2C != 0) {
                        sound_request_stop_by_id(payload->resource_2C);
                    }
                }
            }
        }
        break;
    case 10:
        if ((battle_state.flags & 0x80000000u) == 0) {
            void *resource = battle_record_table_find_named_payload(strings + 0x70);
            if (resource != 0) {
                battle_archive_load_all_models(resource);
                arena_free_list0_clone(resource);
            }
            if (payload->actor_30 != 0) {
                s16 i;
                battle_match_dispatch_list_nodes(payload->actor_30, 30, 30,
                            MODEL_TABLE(payload->actor_30),
                            HOST(render->list_298));
                for (i = 0; i < 22; i++) {
                    if (payload->entries_08[i] < 0) break;
                    if (payload->entries_08[i] < 11) payload->flags_06 |= 1;
                    if (payload->entries_08[i] >= 11) payload->flags_06 |= 2;
                }
                if (payload->flags_06 & 1) {
                    task->state_19 = 15;
                } else {
                    task->state_19 = 19;
                }
            } else {
                task->state_19 = 24;
            }
        }
        break;
    case 15:
        if (battle_resources_pending_total(1) != 0) {
            if (payload->flags_06 & 2) {
                if (battle_state.sample_banks[0] != 0) {
                    if (payload->resource_28 != 0) sound_request_stop_by_id(payload->resource_28);
                    sound_track_load_and_wait(battle_state.sample_bank_names[0],
                                HOST(battle_state.sample_banks[0]),
                                (battle_state.sample_bank_sizes[0] + 31) & ~31);
                    payload->resource_28 = sound_effect_play(3, 3, 1);
                    battle_state.sample_banks[0] = 0;
                    battle_state.sample_bank_sizes[0] = 0;
                }
            } else if (battle_state.sample_banks[0] != 0) {
                if (payload->resource_28 != 0) sound_request_stop_by_id(payload->resource_28);
                sound_track_load_and_wait(battle_state.sample_bank_names[0],
                            HOST(battle_state.sample_banks[0]),
                            (battle_state.sample_bank_sizes[0] + 31) & ~31);
                payload->resource_28 = sound_effect_play(3, 3, 0);
                battle_state.sample_banks[0] = 0;
                battle_state.sample_bank_sizes[0] = 0;
            }
            battle_state.flags |= 0x01000000u;
            ((void (*)(s32 *, s8 *, s8))battle_crew_resources_register)(battle_resource_registry, payload->entries_08, 2);
            task->state_19 = 17;
        }
        break;
    case 17:
        battle_state.flags &= ~0x01000000u;
        if ((battle_state.flags & 0x80000000u) == 0 &&
            battle_resources_pending_total(1) == 0) {
            void *resource;
            battle_state.flags &= ~0x0E000000u;
            battle_objects_apply_side_mode(payload->actor_30, 1);
            battle_resources_sweep_pending();
            resource = battle_record_table_find_named_payload(strings + 0x7C);
            if (resource != 0) {
                battle_archive_load_all_models(resource);
                arena_free_list0_clone(resource);
            }
            battle_match_dispatch_list_nodes(payload->actor_30, 30, 31,
                        MODEL_TABLE(payload->actor_30),
                        HOST(render->list_298));
            battle_effect_broadcast_to_related(24, 60, payload->actor_30, 0, 0);
            if (payload->flags_06 & 2) {
                task->state_19 = 19;
            } else {
                task->state_19 = 18;
            }
        }
        break;
    case 18:
        if (battle_resources_pending_total(1) != 0) {
            battle_state.flags |= 0x01000000u;
            task->state_19 = 23;
        }
        break;
    case 19:
        if (battle_resources_pending_total(1) != 0) {
            if ((payload->flags_06 & 1) == 0 && battle_state.sample_banks[0] != 0) {
                if (payload->resource_28 != 0) sound_request_stop_by_id(payload->resource_28);
                sound_track_load_and_wait(battle_state.sample_bank_names[0],
                            HOST(battle_state.sample_banks[0]),
                            (battle_state.sample_bank_sizes[0] + 31) & ~31);
                payload->resource_28 = sound_effect_play(3, 3, 2);
                battle_state.sample_banks[0] = 0;
                battle_state.sample_bank_sizes[0] = 0;
            }
            battle_state.flags |= 0x01000000u;
            ((void (*)(s32 *, s8 *, s8))battle_crew_resources_register)(battle_resource_registry, payload->entries_08, 3);
            task->state_19 = 21;
        }
        break;
    case 21:
        battle_state.flags &= ~0x01000000u;
        if ((battle_state.flags & 0x80000000u) == 0 &&
            battle_resources_pending_total(1) == 0) {
            void *resource;
            battle_status_window_reset_forward();
            battle_state.flags &= ~0x0E000000u;
            battle_resources_sweep_pending();
            battle_objects_apply_side_mode(payload->actor_30, 0);
            resource = battle_record_table_find_named_payload(strings + 0x88);
            if (resource != 0) {
                battle_archive_load_all_models(resource);
                arena_free_list0_clone(resource);
            }
            battle_match_dispatch_list_nodes(payload->actor_30, 30, 32,
                        MODEL_TABLE(payload->actor_30),
                        HOST(render->list_298));
            battle_effect_broadcast_to_related(24, 60, payload->actor_30, 1, 0);
            task->state_19 = 22;
        }
        break;
    case 22:
        if (battle_resources_pending_total(1) != 0) {
            battle_state.flags |= 0x01000000u;
            task->state_19 = 23;
        }
        break;
    case 23:
        if (battle_resources_pending_total(1) == 0) {
            battle_resources_sweep_pending();
            task->state_19 = 24;
            battle_stv_load_task_create_default();
            task->state_19 = 11;
        }
        break;
    case 11:
        if ((battle_state.flags & 0x80000000u) == 0) {
            if (payload->resource_28 != 0) sound_request_stop_by_id(payload->resource_28);
            if (payload->resource_2C != 0) sound_request_stop_by_id(payload->resource_2C);
            battle_stv_release_cached_bank();
            task->state_19 = 24;
        }
        break;
    case 24:
        battle_actor_mask_clear_low();
        battle_state.flags &= ~0x00020000u;
        battle_character_finish_history_entry(render);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->counter_04++;
}

/* --- 0x80073B48: list the active crew selectors in table order --- */

/*
 * battle_crew_active_selectors_ordered: list the active crew selectors in table order.
 *
 * Game: takes the active selector list (ship_stats_active_selectors) and emits, in the fixed 22-entry order, the
 *   index of each that is active, then -1.
 * In: output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_crew_active_selectors_ordered(s8 *output) {
    s8 *destination = output;
    s8 table[0x17] = {
        0, 4, 5, 6, 10, 11, 14, 16,
        18, 17, 21, 1, 2, 3, 7, 8,
        9, 12, 13, 15, 19, 20, -1,
    };
    s8 active[0x20];
    s32 table_index;
    s8 active_index;
    s8 output_index;

    table_index = 0;
    output_index = 0;
    ship_stats_active_selectors(active);

    while (table[table_index] >= 0) {
        active_index = 0;
        while (active_index < 0x16) {
            if (active[active_index] < 0) {
                break;
            }
            if (active[active_index] == table[table_index]) {
                destination[output_index] = (s8)table_index;
                output_index += 1;
            }
            active_index += 1;
        }
        table_index += 1;
    }

    destination[output_index] = -1;
}

/* --- 0x80073C44: apply a mode to the battle objects by side --- */

/*
 * battle_objects_apply_side_mode: apply a mode to the battle objects by side.
 *
 * Game: for modes 0 and 1 stores a constant at state +0x164 of each object on the matching side of
 *   the caller (battle_characters_on_opposite_sides); other modes as the decompiled source.
 * In: object, mode.
 * Out: none.
 * Side effects: writes the objects.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_objects_apply_side_mode(SkiesTask *object, int mode_wide) { s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    index = 0;
    while (index < 12) {
        if (battle_character_tasks[index] != 0 &&
            battle_object_is_ma_model(battle_character_tasks[index]) == 0) {
            BattleObjectsApplySideModeState *state = ((BattleObjectsApplySideModeInner *)TASK_SLOT0(battle_character_tasks[index]))->state_4C;

            switch (mode) {
            case 0:
                if (battle_characters_on_opposite_sides(state->index_00, object) == 0) {
                    state->value_164 = 0.0f;
                }
                break;
            case 1:
                if (battle_characters_on_opposite_sides(state->index_00, object) != 0) {
                    state->value_164 = 0.0f;
                }
                break;
            }
        }
        index++;
    }
}

/* --- 0x80073D0C: empty object callback (index 6) --- */

/* No-op callback, entry 6 of battle_kind_task_callbacks and effect_character_kind_callbacks (object/task
   callback tables). */
/*
 * battle_object_callback_6_empty: empty object callback (index 6).
 *
 * Game: entry 6 of battle_kind_task_callbacks and effect_character_kind_callbacks; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_object_callback_6_empty(void) {
}

/* --- 0x80073D10: empty object callback (kind 0) --- */

/* Empty task callback: entry 0 of the object-kind tables battle_kind_task_callbacks
   and effect_character_kind_callbacks (a kind with no per-frame behaviour). */
/*
 * battle_object_callback_0_empty: empty object callback (kind 0).
 *
 * Game: entry 0 of battle_kind_task_callbacks and effect_character_kind_callbacks; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_object_callback_0_empty(void) {
}

/* --- 0x80073D14: empty object callback (kind 20 and 16) --- */

/* Empty task callback: entry 20 of battle_kind_task_callbacks and entry 16 of
   effect_character_kind_callbacks. */
/*
 * battle_object_callback_20_empty: empty object callback (kind 20 and 16).
 *
 * Game: entry 20 of battle_kind_task_callbacks and 16 of effect_character_kind_callbacks; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_object_callback_20_empty(void) {
}

/* Port: the scene is told before the first words (the flags) of `count` 0x34-byte nodes are
 * written: they were drawn before, perhaps not yet (decision 0054). */
static void node_flags_edit(u8 *nodes, s32 count) {
    s32 i;

    if (skies_scene_live != 0) {
        for (i = 0; i < count; i++) {
            skies_scene_edit(nodes + i * 0x34, 4);
        }
    }
}

/* --- 0x80073D18: set the hide bit on one node of two node arrays --- */

/* Sets bit 8 (the hide flag that battle_ninja_tree_show_or_hide toggles) in word 0 of
   node `index` of two flat 0x34-byte node arrays (the battle_ninja_tree_copy_to_array copy
   layout). Caller: battle_member_apply_model_records (index 0x50). */
/*
 * ninja_node_arrays_hide_node: set the hide bit on one node of two node arrays.
 *
 * Game: ORs 8 into word 0 of the indexed 0x34-byte node in both arrays.
 * In: left, right, index (16-bit).
 * Out: none.
 * Side effects: writes the nodes.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ninja_node_arrays_hide_node(u8* left, u8* right, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 offset = index * 0x34;

    node_flags_edit(left + offset, 1);
    node_flags_edit(right + offset, 1);
    *(s32*)(left + offset) |= 8;
    *(s32*)(right + offset) |= 8;
}

/* --- 0x80073D3C: swap two trees' models, allocating the scratch list first --- */

/*
 * battle_ninja_trees_swap_models_with_scratch: swap two trees' models, allocating the scratch list first.
 *
 * Game: for modes 0 and 1 counts the left tree's nodes and allocates four bytes each; then calls
 *   battle_ninja_trees_swap_models.
 * In: left, right, mode (8-bit), scratch pointer.
 * Out: none.
 * Side effects: allocates; writes the trees.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_ninja_trees_swap_models_with_scratch(void *left, void *right, int mode_wide, void * *scratch_out) { s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 copied_count;
    s16 allocation_count;

    copied_count = 0;
    if (mode < 2) {
        battle_tree_count_nodes(left, &allocation_count);
        ((int (*)(void **, int, int))arena_allocate_filled)(scratch_out, allocation_count * 4, 0);
    }

    battle_ninja_trees_swap_models(left, right, mode, *scratch_out, &copied_count);
}

/* --- 0x80073DD0: swap model words between two Ninja object trees --- */

#define MODEL(node) ((BattleNinjaTreesSwapModelsModel *)HOST((node)->word4))

#define NODE(link) ((BattleNinjaTreesSwapModelsNode *)HOST(link))

/*
 * Departure from the decomp: the objects and their chunk models are the model files', which keep their
 * retail layout (src/formats/model_data.c), so the object's model (+0x04) and its
 * child (+0x2C) and sibling (+0x30) links are guest addresses (guest.h), followed
 * through HOST(), and the model's words +0x00 (vertex list) and +0x04 (polygon list)
 * are 32-bit words that are copied and saved as they are (retail saves the pointer in
 * a u32 scratch slot, which is exact for a guest address).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * battle_ninja_trees_swap_models: lend one tree's polygon or vertex lists to another tree's models.
 *
 * Game: a character turned to stone keeps her own tree and motion and is drawn with the stone
 *   model's polygon lists (mode 0) and its texture list; the cure gives hers back (mode 2,
 *   battle_command_copy_pose_and_texture_task, state 250). Walks the two trees in parallel
 *   (children +0x2C, then +0x30); for each pair where both nodes have a model (+0x04) it saves
 *   the right model's word in scratch[*count] and copies the left one's (modes 0 and 1), or
 *   restores it (2 and 3). Even modes: the polygon list; odd ones: the vertex list.
 * In: left (the lender), right (the character's tree), mode (8-bit), scratch (a word a model), count.
 * Out: none; *count is one more for each pair with models.
 * Side effects: writes the right tree's models and, in modes 0 and 1, scratch. Port: tells the
 *   scene first, since the right tree may be waiting to be drawn.
 * Confirmed: the cure in a battle (moves card40 7 83): her 34 texture binds use the stone list's one
 *   texture in frame 31707 and her own list of 14 from 31708 (2026-12-24).
 * Caller: battle_ninja_trees_swap_models_with_scratch.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_ninja_trees_swap_models(BattleNinjaTreesSwapModelsNode *left, BattleNinjaTreesSwapModelsNode *right, int mode_wide, u32 *scratch, s16 *count) {
    s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleNinjaTreesSwapModelsNode *left_child;
    BattleNinjaTreesSwapModelsNode *right_child;
    s16 index;

    if (right->word4 != 0 && left->word4 != 0) {
        if (skies_scene_live != 0) {
            /* port: a character drawn before the swap, perhaps not yet (decision 0054): the polygon
             * list goes with the texture list it was recorded with. */
            if (mode == 0 || mode == 2) {
                skies_scene_edit(&MODEL(right)->word4, sizeof(MODEL(right)->word4));
            } else if (mode == 1 || mode == 3) {
                skies_scene_edit(&MODEL(right)->word0, sizeof(MODEL(right)->word0));
            }
        }
        switch (mode) {
            /* Modes 0/1 save the right word and copy the left one; 2/3 restore. */
            case 0:
                scratch[*count] = MODEL(right)->word4;
                MODEL(right)->word4 = MODEL(left)->word4;
                break;
            case 1:
                scratch[*count] = MODEL(right)->word0;
                MODEL(right)->word0 = MODEL(left)->word0;
                break;
            case 2:
                MODEL(right)->word4 = scratch[*count];
                break;
            case 3:
                MODEL(right)->word0 = scratch[*count];
                break;
        }

        index = *count;
        *count = index + 1;
    }

    if (left->child2c != 0) {
        left_child = NODE(left->child2c);
        if (right->child2c != 0) {
            right_child = NODE(right->child2c);
            battle_ninja_trees_swap_models(left_child, right_child, mode, scratch, count);
        }
    }

    if (left->child30 != 0) {
        left_child = NODE(left->child30);
        if (right->child30 != 0) {
            right_child = NODE(right->child30);
            battle_ninja_trees_swap_models(left_child, right_child, mode, scratch, count);
        }
    }
}

/* --- 0x80073F14: copy the records chosen by a bitset --- */

/*
 * ninja_records_apply_selection_bitset: copy the records chosen by a bitset.
 *
 * Game: for each index up to the count tests its bit and copies the first word of the source
 *   record when set, as the decompiled source.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ninja_records_apply_selection_bitset(u8 *src, u8 *dst, int count_wide, u32 *selection, int requested_count_wide) { s16 count = (s16)count_wide; s16 requested_count = (s16)requested_count_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 *saved_selection;
    u8 *src_iter;
    u8 *dst_iter;
    s16 limit;
    s16 i;

    saved_selection = selection;

    if (requested_count > 0 && requested_count < count) {
        limit = requested_count;
    } else {
        limit = count;
    }

    src_iter = src;
    dst_iter = dst;

    node_flags_edit(dst, limit);
    for (i = 0; i < limit; i++) {
        if (((s16 (*)(int, u32 *, int))bit_array_set_clear_test)(i, saved_selection, 2) != 0) {
            *(u32 *)dst_iter = *(u32 *)src_iter;
        } else {
            *(u32 *)dst_iter |= 8;
        }

        src_iter += 0x34;
        dst_iter += 0x34;
    }
}

/* --- 0x80073FB8: copy the first word of 0x34-byte records, all or one --- */

/*
 * ninja_records_copy_first_word: copy the first word of 0x34-byte records, all or one.
 *
 * Game: a negative selector copies every record; otherwise only the selected one, ORing 8 into the
 *   others.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ninja_records_copy_first_word(u8 *src, u8 *dst, s32 count, int selector_wide) { s16 selector = (s16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *bulk_src;
    u8 *bulk_dst;
    s16 copied;
    s16 i;
    s32 limit;

    node_flags_edit(dst, (s16)count);
    if (selector < 0) {
        copied = 0;
        if ((s16)count <= 0) {
            return;
        }

        limit = count - 8;
        if ((s16)count > 8) {
            bulk_src = src;
            bulk_dst = dst;
            while (copied < (s16)limit) {
                *(u32 *)(bulk_dst + 0x000) = *(u32 *)(bulk_src + 0x000);
                *(u32 *)(bulk_dst + 0x034) = *(u32 *)(bulk_src + 0x034);
                *(u32 *)(bulk_dst + 0x068) = *(u32 *)(bulk_src + 0x068);
                *(u32 *)(bulk_dst + 0x09C) = *(u32 *)(bulk_src + 0x09C);
                *(u32 *)(bulk_dst + 0x0D0) = *(u32 *)(bulk_src + 0x0D0);
                *(u32 *)(bulk_dst + 0x104) = *(u32 *)(bulk_src + 0x104);
                *(u32 *)(bulk_dst + 0x138) = *(u32 *)(bulk_src + 0x138);
                *(u32 *)(bulk_dst + 0x16C) = *(u32 *)(bulk_src + 0x16C);
                bulk_src += 0x1A0;
                bulk_dst += 0x1A0;
                copied += 8;
            }
        }

        {
            u8 *tail_src;
            u8 *tail_dst;
            s32 offset;

            tail_src = src;
            tail_dst = dst;
            offset = copied * 0x34;
            tail_src += offset;
            tail_dst += offset;
            while (copied < (s16)count) {
                *(u32 *)tail_dst = *(u32 *)tail_src;
                tail_src += 0x34;
                tail_dst += 0x34;
                copied++;
            }
        }
        return;
    }

    i = 0;
    while (i < (s16)count) {
        if (selector == i) {
            *(u32 *)dst = *(u32 *)src;
        } else {
            *(u32 *)dst |= 8;
        }
        src += 0x34;
        dst += 0x34;
        i++;
    }
}

/* --- 0x800740D0: count the objects of a Ninja object tree --- */

/*
 * Departure from the decomp: the objects are the model file's, which keep their retail layout
 * (src/formats/model_data.c), so the child (+0x2C) and sibling (+0x30) links are
 * guest addresses (guest.h), followed through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Adds one to *count for the object, then recurses into the child and the sibling.
 */

void battle_ninja_tree_count_objects(BattleNinjaTreeCountObjectsNode *node, s16 *count) {
    *count += 1;
    if (node->child_2c != 0) {
        battle_ninja_tree_count_objects((BattleNinjaTreeCountObjectsNode *)HOST(node->child_2c), count);
    }
    if (node->child_30 != 0) {
        battle_ninja_tree_count_objects((BattleNinjaTreeCountObjectsNode *)HOST(node->child_30), count);
    }
}

/* --- 0x80074394: counts the nodes of a tree --- */

/* Counts the nodes of a tree: zeroes *value, then battle_ninja_tree_count_objects adds one
   per node reachable through the +0x2C/+0x30 links. */
void battle_tree_count_nodes(void* object, short* value) {
    *value = 0;
    battle_ninja_tree_count_objects(object, value);
}

/* --- 0x800743BC: copy a Ninja object tree into an array --- */

/*
 * Departure from the decomp: the objects are the model file's, which keep their retail layout and size, 0x34
 * bytes (src/formats/model_data.c), so the child (+0x2C) and sibling (+0x30) links
 * are guest addresses (guest.h): the source links are followed through HOST(), and
 * each copy's links are set to the guest address of the slot its subtree lands in
 * (the output array is a heap block, battle_tree_count_nodes).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Copies the tree rooted at node into output in preorder, advancing *count per node and
 * redirecting each copied non-null child/sibling link to the slot its subtree lands in.
 */

void battle_ninja_tree_copy_to_array(BattleNinjaTreeCopyToArrayNode *output, BattleNinjaTreeCopyToArrayNode *node, s16 *count) {
    s16 index = *count;
    s16 next = index + 1;
    BattleNinjaTreeCopyToArrayNode *copy = &output[index];

    *copy = *node;
    *count = next;
    if (node->child_2c != 0) {
        copy->child_2c = GUEST(&output[*count]);
        battle_ninja_tree_copy_to_array(output, (BattleNinjaTreeCopyToArrayNode *)HOST(node->child_2c), count);
    }
    if (node->sibling_30 != 0) {
        copy->sibling_30 = GUEST(&output[*count]);
        battle_ninja_tree_copy_to_array(output, (BattleNinjaTreeCopyToArrayNode *)HOST(node->sibling_30), count);
    }
}

/* --- 0x80074968: allocate and fill a record array from an object --- */

/*
 * ninja_records_allocate_from_object: allocate and fill a record array from an object.
 *
 * Game: queries the record count, allocates count records of 0x34 bytes and fills them.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: allocates; writes the output pointer.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ninja_records_allocate_from_object(void *source, void **records_out)
{
    s16 completed;
    s16 count;

    completed = 0;
    battle_tree_count_nodes(source, &count);
    *records_out = arena_allocate_counted_flagged_list0(count, 0x34);
    battle_ninja_tree_copy_to_array(*records_out, source, &completed);

    while (count != completed) {
    }
}

/* --- 0x800749DC: sum the +0x0C values up a chain of first children --- */

/*
 * Departure from the decomp: the objects are a copied Ninja object array (battle_ninja_tree_copy_to_array), retail layout
 * and 0x34-byte stride, whose child link (+0x2C) is a guest address (guest.h), so the
 * link is compared with the guest address of the current object.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Starts at nodes[index] and walks back while the previous object's child is the
 * current one, adding each value.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_chain_sum_first_children(int index_wide, BattleChainSumFirstChildrenNode *nodes, f32 *total)
{
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleChainSumFirstChildrenNode *current;
    BattleChainSumFirstChildrenNode *previous;

    current = &nodes[index];
    *total = nodes[index].value_0C;
    while (index != 0) {
        previous = &nodes[index - 1];
        if (previous->child_2C != GUEST(current)) {
            return;
        }
        *total += previous->value_0C;
        index--;
        current = &nodes[index];
    }
}

/* --- 0x80074A3C: find the first Ninja object in a tree that has a model --- */

/*
 * Departure from the decomp: the tree is relocated model data (model_data.c) in retail
 * layout: each Ninja object is 0x34 bytes with its model and its child and sibling
 * links (+0x04, +0x2C, +0x30) as guest addresses (the same node as battle_model_tree_fade_vertex_alpha's),
 * so the links are followed with HOST(); the decomp's host pointers would read the
 * model at +0x08 and the links at +0x30 and +0x38. The node and the result stay
 * host pointers, as battle_object_operation_return_one's callers pass and read them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Walks the tree in preorder (children before siblings) and stores each node with a
 * model (+0x04) it meets in *out, stopping the descent below such a node; the last
 * one stored wins, as retail does.
 */

void battle_ninja_tree_first_model(BattleNinjaTreeFirstModelNode *node, BattleNinjaTreeFirstModelNode **out)
{
    if (node->field_04 != 0) {
        *out = node;
        return;
    }

    if (node->child_2c != 0) {
        battle_ninja_tree_first_model((BattleNinjaTreeFirstModelNode *)HOST(node->child_2c), out);
    }
    if (node->child_30 != 0) {
        battle_ninja_tree_first_model((BattleNinjaTreeFirstModelNode *)HOST(node->child_30), out);
    }
}

/* --- 0x80074D78: run one object operation and return 1 --- */

/*
 * battle_object_operation_return_one: run one object operation and return 1.
 *
 * Game: calls the helper once.
 * In: as the decompiled source.
 * Out: 1.
 * Side effects: as the helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_object_operation_return_one(BattleNinjaTreeFirstModelNodeView *object, BattleNinjaTreeFirstModelNodeView **result)
{
    battle_ninja_tree_first_model(object, result);
    return 1;
}

/* --- 0x80074D9C: flag an owner whose name is an MA..0 or CR name --- */

/*
 * battle_name_flag_ma0_or_cr: flag an owner whose name is an MA..0 or CR name.
 *
 * Game: matches names starting MA (any case) with '0' at byte 3, or CR; sets bit 0x8 in the owner.
 * In: owner, name.
 * Out: none.
 * Side effects: writes the owner.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_name_flag_ma0_or_cr(signed char *name, void *owner)
{
    signed char first = name[0];
    s32 matches = 0;

    if ((first == 'M' || first == 'm') &&
        (name[1] == 'A' || name[1] == 'a')) {
        if (name[3] == '0') {
            matches = 1;
        }
    } else if ((first == 'C' || first == 'c') &&
               (name[1] == 'R' || name[1] == 'r')) {
        matches = 1;
    }

    if (matches != 0) {
        *(u32 *)((u8 *)owner + 0x34) |= 8;
    }
}

/* --- 0x80074E2C: fill a battle model reference from a registry entry --- */

/*
 * Departure from the decomp: the 0x4C-byte output keeps its retail layout (BattleModelRef,
 * battle_object.h), so its model, resource, handle and secondary resource words hold
 * guest addresses, and +0x40 keeps texture_cache_register_list's s32 status (a count, not an address).
 * The output is copied whole into battle objects (battle_character_create_object, battle_effect_character_create) and command
 * payloads, whose views read it at retail offsets; host pointers would move the count,
 * id and scale. The registry node is the host BattleResourceNode (battle_resource.h);
 * the model file, its records and the chunk item battle_model_record_first_chunk_item returns keep their retail
 * layout (model_data.h), so their model and texture-list words are guest addresses
 * copied as they are.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Clears the output, sets its id and a unit scale, and looks the path/name up in the
 * resource registry (battle_resource_node_find_or_load_empty); a miss returns 0. Otherwise it records the node,
 * takes the model entry `id` from the node's container, counts the model's nodes and
 * picks the texture resource: in mode 3 the container's resource becomes the
 * secondary one, otherwise it replaces or supplies the entry's (a missing entry with
 * no container resource returns 0). For a freshly loaded node (result 1) it loads the
 * resource's textures unless the node has flag 0x20000000, registers the model's name
 * and records, and loads the secondary textures; an already loaded node only fills in
 * missing records. Returns the node.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The model file (node +0x08) and its chunk items keep their retail layout
 * (model_data.h): a texture list is {entries, count}, a model record has its texture
 * list at +0x20, the file is {count, records}; their address words are guest
 * addresses. */
/* The registry node (battle_resource.h): the MLD file at +0x08 (retail +0x08), the
 * records at +0x30 (retail +0x2C), the flags at +0x50 (retail +0x3C). */
Handle *battle_model_reference_fill(void *path, void *name, Output *out, int id_wide, int mode_wide) {
    s16 id = (s16)id_wide; u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    Handle *handle;
    Entry *entry;
    s16 result;
    memset(out, 0, 0x4c);
    out->id_16 = id;
    out->scale[0] = 1.0f;
    out->scale[1] = 1.0f;
    out->scale[2] = 1.0f;
    result = battle_resource_node_find_or_load_empty(path, name, &handle);
    if (result != 0) {
        out->resource_node = GUEST(handle);
        out->id_16 = id;
    } else
        return 0;
    battle_model_record_first_chunk_item((Container *)handle->model_08, &entry, id);
    if (entry) {
        out->model = entry->model;
        out->textures = GUEST(&entry->resource);
        battle_tree_count_nodes(HOST(out->model), &out->model_node_count);
    }
    if (out->textures) {
        Asset *asset = (Asset *)HOST(((Container *)handle->model_08)->asset);
        if (mode == 3) {
            if (((Resource *)HOST(asset->resource))->present)
                out->secondary_48 = asset->resource;
        } else if (entry && ((Resource *)HOST(asset->resource))->present)
            out->textures = asset->resource;
        else if (!entry && ((Resource *)HOST(asset->resource))->present)
            out->textures = asset->resource;
        else if (!entry)
            return 0;
    }
    if (result == 1) {
        if (out->textures) {
            if (((Resource *)HOST(out->textures))->data) {
                if (!(handle->flags_50 & 0x20000000))
                    out->textures_loaded = (u32)texture_cache_register_list((Resource *)HOST(out->textures));
            } else
                out->textures = 0;
        }
        if (out->model) {
            battle_name_flag_ma0_or_cr(name, HOST(out->model));
            ninja_records_allocate_from_object(HOST(out->model), &handle->records_30);
            if (out->secondary_48 && !(handle->flags_50 & 0x20000000))
                texture_cache_register_list((Resource *)HOST(out->secondary_48));
        }
    } else if (out->model && handle->records_30 == 0)
        ninja_records_allocate_from_object(HOST(out->model), &handle->records_30);
    return handle;
}

/* --- 0x80075040: forward to the recursive node mask operation --- */

/*
 * ninja_tree_apply_mask_forward: forward to the recursive node mask operation.
 *
 * Game: calls battle_ninja_tree_apply_mask(node, mask, operation), which ORs, ANDs or XORs through the tree.
 * In: node, mask, operation.
 * Out: none.
 * Side effects: writes the tree.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ninja_tree_apply_mask_forward(u8 *node, u32 mask, int operation_wide) { u8 operation = (u8)operation_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_ninja_tree_apply_mask(node, mask, operation);
}

/* --- 0x80075060: apply a mask operation to a Ninja object tree --- */

/*
 * Departure from the decomp: the objects are the model file's, which keep their retail layout
 * (src/formats/model_data.c, collision_list_build_attach), so the child (+0x2C) and sibling (+0x30)
 * links are guest addresses (guest.h), followed through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Operation 0 ORs the mask into each object's flags word, 1 ANDs it and 2 XORs it,
 * depth first over the child, then the sibling.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_ninja_tree_apply_mask(Node *node, u32 mask, int operation_wide) {
    u8 operation = (u8)operation_wide; /* skies: narrowed on entry, as on PowerPC */
    if (skies_scene_live != 0) {
        skies_scene_edit(&node->flags, sizeof(node->flags)); /* port: drawn before, perhaps not yet (decision 0054) */
    }
    switch (operation) {
    case 0:
        node->flags |= mask;
        break;
    case 1:
        node->flags &= mask;
        break;
    case 2:
        node->flags ^= mask;
        break;
    }

    if (node->left != 0) {
        battle_ninja_tree_apply_mask((Node *)HOST(node->left), mask, operation);
    }
    if (node->right != 0) {
        battle_ninja_tree_apply_mask((Node *)HOST(node->right), mask, operation);
    }
}

/* --- 0x8007576C: forward to the show-or-hide of a node tree --- */

/* Forwarding wrapper: shows or hides a node tree through battle_ninja_tree_show_or_hide.
   Callers: battle_piece_knock_off_task, battle_afterimage_command_task. */
/*
 * ninja_tree_show_or_hide_forward: forward to the show-or-hide of a node tree.
 *
 * Game: calls battle_ninja_tree_show_or_hide(object, enabled).
 * In: object, enabled.
 * Out: none.
 * Side effects: writes the tree.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ninja_tree_show_or_hide_forward(void* object, int enabled) {
    battle_ninja_tree_show_or_hide(object, enabled);
}

/* --- 0x8007578C: show or hide the objects of a Ninja object tree --- */

/*
 * Departure from the decomp: the objects are the model file's, which keep their retail layout
 * (src/formats/model_data.c), so the model word (+0x04) and the child (+0x2C) and
 * sibling (+0x30) links are guest addresses (guest.h); the links are followed
 * through HOST() and the model word is only tested against 0.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Recursively shows (enabled != 0) or hides (enabled == 0) a node tree: clears or sets
 * bit 8 of word 0 on every node with a model (+0x04), then visits the +0x2C and +0x30
 * links. Only the low byte of `enabled` is tested.
 */

void battle_ninja_tree_show_or_hide(BattleNinjaTreeShowOrHideNode *node, int enabled) {
    if (node->field_04 != 0) {
        if (skies_scene_live != 0) {
            skies_scene_edit(&node->flags_00, sizeof(node->flags_00)); /* port: as battle_ninja_tree_apply_mask */
        }
        if ((enabled & 0xFF) == 0) {
            node->flags_00 |= 8;
        } else {
            node->flags_00 = node->flags_00 & 0xFFFFFFF7;
        }
    }

    if (node->child_2c != 0) {
        battle_ninja_tree_show_or_hide((BattleNinjaTreeShowOrHideNode *)HOST(node->child_2c), enabled);
    }
    if (node->child_30 != 0) {
        battle_ninja_tree_show_or_hide((BattleNinjaTreeShowOrHideNode *)HOST(node->child_30), enabled);
    }
}

/* --- 0x80075C70: tell whether a battle character's current motion is the one its record for an action selects --- */

/*
 * Departure from the decomp: the 0x29C battle
 * state keeps retail layout (battle_object.h): its records (+0xDC) are a guest
 * address, which the host view would move to +0xE0 along with the flags (+0xF0) and
 * the alternate record (+0x204).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * With state flag 2, finds the record for (mode, variant) (battle_actor_find_record), or the
 * alternate record for modes 2 and 7, and returns 1 when its motion (+0x06) is the
 * state's current one (+0x64); otherwise 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_character_motion_matches_action(SkiesTask *root, int mode_wide, int variant_wide) {
    s16 mode = (s16)mode_wide; s16 variant = (s16)variant_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleObject *middle = ((BattleObject *)TASK_SLOT0(root));
    BattleState *state = middle->state;
    int index;
    s16 value;

    if (state->flags_F0 & 2) {
        index = battle_actor_find_record(middle, mode, variant);

        if ((mode == 2 || mode == 7) && state->value_204 != 0) {
            value = ((IndexedStateRecord *)HOST(state->records))[state->value_204].value_06;
        } else {
            value = ((IndexedStateRecord *)HOST(state->records))[(s16)index].value_06;
        }

        if (state->value_64 == value) {
            return 1;
        } else {
            return 0;
        }
    }
    return 0;
}
