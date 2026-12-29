/*
 * command_lights: the "DRAQMA HAND" and "POINT LIGHT" command tasks..
 */

#include "guest.h"
#include "battle_stage.h"
#include "battle_object.h"
#include "battle_resource.h"
#include "task.h"
#include "battle_globals.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef double f64;

typedef struct Color4 {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} Color4;

typedef struct Owner {
    u8 pad_00[0x10];
    s32 resource_10;
    s16 start_14;
    s16 value_16;
    u8 pad_18[0x04];
    Vec3f position_1C;
    f32 value_28;
    f32 value_2C;
    f32 value_30;
    f32 delta_34;
    f32 delta_38;
    f32 delta_3C;
    f32 step_40;
    f32 step_44;
    f32 step_48;
    s16 range_start_4C;
    s16 range_end_4E;
    s16 flag_frame_50;
    s16 mode_52;
    s16 callback_period_54;
} Owner;

typedef struct Task {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    void *payload_24;
} Task;

typedef struct BattleExpandingRingTaskOwner {
    u8 pad_00[0x06];
    s16 flags_06;
    u8 pad_08[0x08];
    s16 start_10;
    u8 pad_12[0x02];
    s32 value_14;
    f32 rate_18;
} BattleExpandingRingTaskOwner;

typedef struct BattleExpandingRingTaskPayload {
    u16 frame_00;
    u8 pad_02[0x02];
    GuestPtr object_04;
    s8 kinds_08[14];
    s16 x_16;
    s16 y_18;
    u8 pad_1A[0x02];
    Vec3f probe_1C;
    f32 radius_28;
    GuestPtr owner_2C;
    u8 pad_30[0x1C];
    BattleState *record_4C;
} BattleExpandingRingTaskPayload;

typedef struct BattleExpandingRingTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleExpandingRingTaskPayload *payload_24;
} BattleExpandingRingTaskNode;

typedef struct BattleCameraPathEffectTaskOwner {
    u8 pad00[8];
    void *resource;
} BattleCameraPathEffectTaskOwner;

typedef struct Payload {
    u8 pad00[0x10];
    GuestPtr owner;
    u8 pad14[8];
    Vec3f position;
    u8 pad28[0x14];
    u32 flags;
    u8 pad40[0xC];
    void *extension;
    s32 resourceId;
    s32 field54;
} Payload;

typedef struct Node {
    u8 pad00[0x18];
    u8 flags;
    u8 state;
    u8 pad1a[0xA];
    Payload *payload;
} Node;

typedef struct Config {
    u8 pad00[6];
    s16 flags06;
    s32 resourceId;
    u8 pad0c[4];
    u32 flags;
    s16 start;
    s16 end;
    s16 mode;
    s16 randomCount;
} Config;

typedef struct Animation {
    GuestPtr first;             /* key streams (battle_key_animation_step_two_stream) */
    GuestPtr second;
    u32 duration;
    u32 firstIndex;
    u32 secondIndex;
    f32 step;
    f32 time;
    Vec3f firstValue;
    Vec3f secondValue;
} Animation;

typedef struct Work {
    u8 pad00[0x20];
    Vec3f first;
    Vec3f delta;
    Vec3f second;
    u8 pad44[0x28];
    s16 frame;
    u8 pad6e[2];
    GuestPtr origin;
    GuestPtr attached;
    s16 id;
    u8 pad7a[2];
    Vec3f offset;
    Animation animation;
    u8 padbc[4];
    GuestPtr config;
} Work;

typedef struct {
    u8 pad_00[0x14];
    s16 start_14;
    s16 finish_16;
    s16 first_duration_18;
    s16 second_duration_1A;
    s16 resource_index_1C;
    u8 pad_1E[2];
    Vec3f first_source_20;
    Vec3f second_source_2C;
    s16 jitter_start_38;
    s16 jitter_end_3A;
    float jitter_scale_3C;
    s16 jitter_step_40;
    s16 jitter_base_42;
    s16 period_44;
} EffectConfig;

typedef struct {
    u8 pad_00[0x0C];
    Vec3f first_0C;
    u8 pad_18[0x18];
    Vec3f second_30;
    Vec3f third_3C;
} EffectObject;

typedef struct {
    s16 frame_00;
    s16 jitter_frame_02;
    u8 pad_04[4];
    Vec3f first_step_08;
    Vec3f second_step_14;
    Vec3f third_step_20;
    Vec3f first_value_2C;
    Vec3f second_value_38;
    Vec3f third_value_44;
    Vec3f second_target_50;
    Vec3f first_target_5C;
    Vec3f third_target_68;
    Vec3f third_default_74;
    u8 control_80;
    u8 pad_81[3];
    u32 control_flags_84;
    s16 resource_index_88;
    u8 pad_8A[2];
    Vec3f control_third_8C;
    u8 pad_98[0x18];
    Vec3f control_first_B0;
    Vec3f control_second_BC;
    u8 pad_C8[0x1C];
    int owns_resource_E4;
    u32 resource_state_E8;
    GuestPtr config_EC;
} EffectWork;

typedef struct {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    EffectWork *work_24;
} BattleCommandStageLightTaskTask;

typedef struct {
    float values[3];
} BattleCommandPointLightTaskVec3;

typedef struct {
    u8 pad_00[0x10];
    u32 type_10;
    s16 start_14;
    s16 finish_16;
    s16 first_duration_18;
    s16 second_duration_1A;
    s16 argument_1C;
    u8 pad_1E[2];
    BattleCommandPointLightTaskVec3 source_20;
    s16 resource_index_2C;
    u8 pad_2E[2];
    BattleCommandPointLightTaskVec3 target_30;
    float base_first_3C;
    float base_second_40;
    s16 vector_jitter_start_44;
    s16 vector_jitter_end_46;
    float vector_jitter_scale_48;
    s16 vector_jitter_step_4C;
    s16 vector_jitter_base_4E;
    s16 scalar_jitter_start_50;
    s16 scalar_jitter_end_52;
    float scalar_jitter_scale_54;
    s16 scalar_jitter_step_58;
    s16 scalar_jitter_base_5A;
    s16 period_5C;
    u8 pad_5E[2];
    float first_ramp_60;
    s16 first_ramp_start_64;
    s16 first_ramp_end_66;
    float second_ramp_68;
    s16 second_ramp_start_6C;
    s16 second_ramp_end_6E;
} BattleCommandPointLightTaskEffectConfig;

typedef struct {
    u8 mode_00;
    u8 pad_01[3];
    u32 flags_04;
    s16 resource_index_08;
    u8 pad_0A[2];
    BattleCommandPointLightTaskVec3 first_0C;
    u8 pad_18[0x18];
    BattleCommandPointLightTaskVec3 second_30;
    u8 pad_3C[0x0C];
    float first_scalar_48;
    float second_scalar_4C;
    u8 pad_50[0x14];
} EffectControl;

typedef struct {
    s16 frame_00;
    s16 modulation_frame_02;
    GuestPtr context_04;
    GuestPtr transform_08;
    u8 pad_0C[4];
    BattleCommandPointLightTaskVec3 step_10;
    BattleCommandPointLightTaskVec3 source_1C;
    BattleCommandPointLightTaskVec3 current_28;
    float base_first_34;
    float base_second_38;
    EffectControl control_3C;
    u8 pad_A0[8];
    GuestPtr config_A8;
} BattleCommandPointLightTaskEffectWork;

typedef struct {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandPointLightTaskEffectWork *work_24;
} BattleCommandPointLightTaskTask;

typedef struct BattleCommandCharaFadeTaskResource {
    u8 pad_00[6];
    s16 flags_06;
    u8 pad_08[8];
    s16 fade_out_start_10;
    s16 fade_out_duration_12;
    s16 fade_in_start_14;
    s16 fade_in_duration_16;
    u16 selector_18;
    s16 width_1A;
    s16 height_1C;
    u16 flags_1E;
} BattleCommandCharaFadeTaskResource;

typedef struct BattleCommandCharaFadeTaskPayload {
    u16 timer_00;
    u8 pad_02[2];
    GuestPtr owner_04;
    f32 fade_in_step_08;
    f32 fade_out_step_0C;
    union {
        s8 storage_10[14];
        struct {
            s8 ids_10[13];
            u8 count_1D;
        } list;
    } selection;
    u8 pad_1E[2];
    GuestPtr resource_20;
} BattleCommandCharaFadeTaskPayload;

typedef struct BattleCommandCharaFadeTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandCharaFadeTaskPayload *payload_24;
} BattleCommandCharaFadeTaskTask;

typedef struct BattleCommandRanbuHaichiTaskState {
    s8 index_00;
    char pad_01[3];
    s8 index_04;
    char pad_05[1];
    s16 flags_06;
    char pad_08[0xE4];
    u32 flags_EC;
    u32 flags_F0;
} BattleCommandRanbuHaichiTaskState;

typedef struct BattleCommandRanbuHaichiTaskInner {
    char pad_00[0x1C];
    Vec3f position_1C;
    char pad_28[4];
    u32 value_2C;
    char pad_30[0x1C];
    BattleCommandRanbuHaichiTaskState *state_4C;
} BattleCommandRanbuHaichiTaskInner;

typedef struct BattleCommandRanbuHaichiTaskObject {
    char pad_00[0x24];
    BattleCommandRanbuHaichiTaskInner *inner_24;
} BattleCommandRanbuHaichiTaskObject;

typedef struct BattleCommandRanbuHaichiTaskTarget {
    char pad_00[6];
    s16 flags_06;
    char pad_08[8];
    s16 start_10;
    s16 finish_12;
    Vec3f position_14;
    f32 scale_20;
    Vec3f position_24;
    f32 scale_30;
} BattleCommandRanbuHaichiTaskTarget;

typedef struct BattleCommandRanbuHaichiTaskPayload {
    u16 count_00;
    char pad_02[2];
    GuestPtr object_04;
    GuestPtr object_08;
    Vec3f saved_0C;
    Vec3f saved_18;
    int value_24;
    int value_28;
    GuestPtr target_2C;
    s8 mode_30;
} BattleCommandRanbuHaichiTaskPayload;

typedef struct BattleCommandRanbuHaichiTaskNode {
    char pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0xA];
    BattleCommandRanbuHaichiTaskPayload *payload_24;
} BattleCommandRanbuHaichiTaskNode;

typedef struct BattleCommandStageColorTaskConfig {
    u8 pad_00[0x10];
    s16 first_start_10;
    s16 first_duration_12;
    s16 second_start_14;
    s16 second_duration_16;
    f32 initial_18;
} BattleCommandStageColorTaskConfig;

typedef struct BattleCommandStageColorTaskPayload {
    u16 frame_00;
    u8 pad_02[6];
    f32 step_08;
    GuestPtr config_0C;
} BattleCommandStageColorTaskPayload;

typedef struct BattleCommandStageColorTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleCommandStageColorTaskPayload *payload_24;
} BattleCommandStageColorTaskTask;

typedef struct BattleCommandTimedActorSelectionTaskData {
    u8 pad_00[0x6];
    s16 flags_06;
    u8 pad_08[0x8];
    s16 first_10;
    s16 second_12;
    s16 first_14;
    u8 selector_16;
    u8 value_17;
    u8 mode_18;
    u8 pad_19[0x3];
    u32 flags_1C;
} BattleCommandTimedActorSelectionTaskData;

typedef struct BattleCommandTimedActorSelectionTaskPayload {
    s16 timer_00;
    u8 pad_02[0x2];
    void *owner_04;
    BattleCommandTimedActorSelectionTaskData *data_08;
} BattleCommandTimedActorSelectionTaskPayload;

typedef struct BattleCommandTimedActorSelectionTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleCommandTimedActorSelectionTaskPayload *payload_24;
} BattleCommandTimedActorSelectionTaskNode;

typedef struct BattleCommandTimedActorSelectionTaskOwnerArg {
    u8 pad_00[0x38];
    void *value_30;
} BattleCommandTimedActorSelectionTaskOwnerArg;

typedef struct BattleCommandTimedActorSelectionTaskInner {
    u8 pad_00[0x10];
    GuestPtr arg_10;
    u8 pad_14[0x38];
    void *context_4C;
} BattleCommandTimedActorSelectionTaskInner;

typedef struct BattleCommandTimedActorSelectionTaskOwner {
    u8 pad_00[0x24];
    BattleCommandTimedActorSelectionTaskInner *inner_24;
} BattleCommandTimedActorSelectionTaskOwner;

typedef struct BattleCommandTimedActorSelectionTaskScratchContext {
    u8 pad_00[0xEC];
    u32 flags_EC;
} BattleCommandTimedActorSelectionTaskScratchContext;

typedef struct BattleCommandTimedActorSelectionTaskSequence {
    u8 pad_00[0x8];
    u32 flags_08;
    u8 pad_0C[0xC];
    s32 status_18;
    float progress_1C;
} BattleCommandTimedActorSelectionTaskSequence;

_Static_assert(__builtin_offsetof(BattleExpandingRingTaskPayload, probe_1C) == 0x1C, "the object shape keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleExpandingRingTaskPayload, owner_2C) == 0x2C, "retail +0x2C");
_Static_assert(__builtin_offsetof(BattleExpandingRingTaskPayload, record_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleExpandingRingTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(Payload, position) == 0x1C, "the position is retail +0x1C of the model reference");
_Static_assert(__builtin_offsetof(Payload, flags) == 0x3C, "retail +0x3C");
_Static_assert(__builtin_offsetof(Payload, extension) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Payload, resourceId) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(Node, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(Animation) == 0x34, "the animation keeps retail layout");
_Static_assert(__builtin_offsetof(Work, origin) == 0x70, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(Work, animation) == 0x88, "retail +0x88");
_Static_assert(sizeof(Work) == 0xC4, "the work record is 0xC4 retail bytes (battle_command_start_camera_path_effect)");
_Static_assert(sizeof(EffectWork) == 0xF0, "battle_command_stage_light_start allocates the payload at 0xF0 retail bytes");
_Static_assert(__builtin_offsetof(EffectWork, control_80) == 0x80, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandStageLightTaskTask, work_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(EffectControl) == 0x64, "the light control block is 0x64 retail bytes");
_Static_assert(sizeof(BattleCommandPointLightTaskEffectWork) == 0xAC, "battle_command_point_light_start allocates the payload at 0xAC retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandPointLightTaskTask, work_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandCharaFadeTaskPayload) == 0x24, "battle_command_chara_fade_start allocates the payload at 0x24 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandCharaFadeTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCommandRanbuHaichiTaskPayload, mode_30) == 0x30, "the payload keeps retail offsets (battle_command_ranbu_haichi_start allocates 0x34)");
_Static_assert(__builtin_offsetof(BattleCommandRanbuHaichiTaskInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandRanbuHaichiTaskObject, inner_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCommandRanbuHaichiTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandStageColorTaskPayload) == 0x10, "battle_command_stage_color_start allocates the payload at 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandStageColorTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCommandTimedActorSelectionTaskOwnerArg, value_30) == __builtin_offsetof(BattleResourceNode, table_38), "BattleResourceNode");
_Static_assert(__builtin_offsetof(BattleCommandTimedActorSelectionTaskInner, context_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(BattleCommandTimedActorSelectionTaskOwner, inner_24) == __builtin_offsetof(SkiesTask, slots),
               "the battle object is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(BattleCommandTimedActorSelectionTaskNode, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");

extern Vec3f battle_ring_origin;
extern u8 battle_charashadow_counts[12];
extern SkiesTask *battle_character_tasks[];
extern BattleStageState battle_stage_state;
extern BattleGlobals battle_state;
extern u32 battle_debug_flags;
extern s16 battle_slot_wait_bits;
extern Node *battle_debug_root;

extern void battle_match_dispatch_list_nodes(void *object, s32 first, s32 second, void *third, void *list);
extern void battle_match_dispatch_temporary_selectors(void *object, s32 kind, s32 sub_kind, void *entries);
extern void battle_actors_clear_hidden_flag(s8 *indices, s8 mode, s32 count);
extern void battle_characters_unfade_not_listed(s8 *indices);
extern void battle_characters_set_fade_near_eye(int id, s32 value);
extern void battle_character_unfade(s16 id, s32 value);
extern s32 battle_key_animation_step_two_stream(Animation *animation);
extern void battle_camera_release_body(u8 kind, void *work);
extern void battle_camera_install_body(u8 kind, void *work);
extern s32 battle_object_is_ma_model(SkiesTask *object);
extern s32 battle_grid_scan_for_tile_with_fallback(SkiesTask *owner, s8 state_offset, s8 mode, s16 index, s16 width, s16 height);
extern s8 battle_grid_character_at(void *, s32);
extern s32 battle_point_xz_within_67_5(Vec3f *probe);
extern void battle_character_finish_history_entry(BattleState *record);
extern void battle_character_last_node_position(Node *node, Vec3f *out);
extern s32 battle_characters_on_opposite_sides(s8 index, SkiesTask *owner);
extern s32 battle_object_copy_registry_position(void *, void *);
extern Node *battle_character_resolve_partner(Node *node);
extern void battle_character_aim_at_last_node(const void *source, void *destination, void *context);
extern void battle_object_local_to_world(Vec3f *in, Vec3f *out, Node *node);
extern void battle_actor_effective_mode(BattleExpandingRingTaskNode *node, s16 *x, s16 *y);
extern void battle_object_prepare_update(BattleExpandingRingTaskNode *node, s32 x, s32 y, s32 flag);
extern SkiesTask *battle_character_find_by_id_or_first(s8 index);
extern void battle_actor_resolve_queued_actions_second(void *object);
extern void battle_actor_apply_action_event(void *object, s32 index);
extern void battle_availability_bit_clear_if_inactive(s32 id);
extern s32 battle_draw_coloured_line(void *, void *, void *, void *);
extern s32 battle_model_reference_draw_with_motion(void *, s32, void *, void *, f32);
extern int battle_command_task_abort_check(BattleCommandPointLightTaskEffectConfig *config, u8 *state);
extern s32 battle_effect_render_context_init(void *, f32, s32, void *);
extern s32 battle_effect_attachment_matrix_free(s32, void *, s16, void *);
extern s32 battle_effect_attachment_matrix_create(s32, void *, int, void *);
extern s32 battle_trail_task_spawn_from_payload(void *);
extern s32 battle_point_transform_optional(void *, void *, void *);
extern int battle_descriptor_registry_release(void *task);
extern int battle_light_registry_slot_is_free(s16 index);
extern void battle_light_registry_set_value(s16 index, int value);
extern int battle_light_registry_get_value(s16 index);
extern EffectObject *battle_descriptor_registry_entry(s16 index);
extern void battle_effect_channels_apply(void *control);
extern void battle_descriptor_registry_slot_init(s16 index, void *control, BattleCommandStageLightTaskTask *task);
extern s32 battle_model_record_read_chunk_value(void *, s32 *, u32, s32);
extern void battle_mld_file_id_release(s32 resourceId);
extern s32 battle_mld_add_reference(s32 count);
extern void battle_vector_from_angle(f32 *out, f32 scale, int angle);
extern void battle_vector_copy(void *, void *);
extern f32 battle_distance_3d(void *, void *);
extern void direction_angles_from_a_to_b(Vec3f *out, const Vec3f *a, const Vec3f *b);
extern s32 draw_context_pop(s32);
extern s32 draw_context_push(void *);
extern void draw_context_init_default(void *);
extern s32 arena_free_list0_clone(void *);
extern void *arena_allocate_tracked(s32);
extern s32 game_rand(void);
extern float angle_sine_16bit(int value);
extern s32 render_texture_select_list(void *);
extern void *memset(void *destination, int value, unsigned int size);

void battle_command_draqma_hand_task(Task *task);
void battle_expanding_ring_task(BattleExpandingRingTaskNode *node);
void battle_camera_path_effect_task(Node *task);
void battle_command_stage_light_task(BattleCommandStageLightTaskTask *task);
void vec3_interpolation_deltas( void *context, f32 *result, f32 *value, f32 *source, int count_wide, int mode_wide );
void battle_command_light_default_vector(Vec3f* vector);
void battle_command_point_light_task(BattleCommandPointLightTaskTask *task);
void battle_command_chara_fade_task(BattleCommandCharaFadeTaskTask *task);
void battle_command_ranbu_haichi_task(void *task);
void battle_command_stage_color_task(BattleCommandStageColorTaskTask *task);
void battle_command_timed_actor_selection_task(BattleCommandTimedActorSelectionTaskNode *node);
void battle_field_bootstrap_state_reset(void);

/* --- 0x8004DE48: per-frame handler of the "DRAQMA HAND" command task --- */

#define FIELD_AT(base, type, offset) (*(type)((u8 *)(base) + (offset)))

#define NULL ((void *)0)

#define GUEST_AT(base, offset) HOST(FIELD_AT(base, u32 *, offset))

/*
 * Departure from the decomp: the task's payload is object-shaped (decision 0010; battle_command_draqma_hand_start
 * allocates it at sizeof(BattleObject)): its first 0x4C bytes are a model reference
 * in retail layout, whose texture resource (+0x08), motion (+0x0C, an MLD value
 * battle_model_record_read_chunk_value stores as a guest address) and registry node (+0x10) are guest
 * addresses, and its 0x20-byte control record is the host pointer at +0x50, where
 * the decomp reads raw +0x4C. The control record keeps retail layout: the actor
 * task (+0x04), the copied matrix (+0x08), the attachment matrix (+0x0C) and the
 * params (+0x1C, the resource entry's payload) are guest addresses; battle_effect_attachment_matrix_create and
 * battle_effect_attachment_matrix_free take a host `void **` for the matrix, so it passes through a host
 * local. The actor is a task whose slot 0 is at host +0x28 (task.h) and whose
 * battle object state is its host pointer at +0x50; the registry node keeps its
 * host layout, its MLD file the host pointer at +0x08 (battle_resource.h). The
 * helpers that take these words as pointers (render_texture_select_list, battle_point_transform_optional, battle_model_reference_draw_with_motion,
 * arena_allocate_tracked's result) get host pointers, and the unprototyped calls get
 * prototypes (battle_distance_3d takes two points; the decomp passes a third, ignored
 * argument once).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Attaches a matrix to the actor (battle_effect_attachment_matrix_create). From the params' start frame copies
 * it, sets the hand's rotation, scale and position from the params and fetches its
 * motion (battle_model_record_read_chunk_value). Each frame it flags the actor (+0xEC 0x20000000 at the
 * params' frame, +0x1EC by mode), loops the motion, moves the hand out (state 3)
 * until it reaches the actor or another member (battle_grid_character_at), holds it with the
 * params' spin (state 5), pulls it back (state 4), then clears the flags; it draws
 * the hand (battle_model_reference_draw_with_motion) and a line from it to the matrix (battle_draw_coloured_line), and calls
 * battle_trail_task_spawn_from_payload every params period. State 7 frees the copied matrix, detaches the
 * matrix (battle_effect_attachment_matrix_free), frees the control record and decrements the pending count.
 */

// Byte-offset views of the shared effect, actor, and animation records.
/* A guest-address word of a retail record, as a host pointer. */

void *memcpy(void *, const void *, u32);

void battle_command_draqma_hand_task(Task *task) {
    u32 render_context[10];
    Vec3f owner_position;
    Vec3f attachment_position;
    Color4 start_color;
    Color4 end_color;
    f32 other_distance;
    f32 component;
    s16 motion_mode;
    s16 cleanup_mode;
    s16 callback_period;
    s32 state;
    s8 other_index;
    u8 initial_state;
    u8 motion_state;
    u8 visibility;
    void *payload;
    void *control;
    void *actor_state;
    void *other_object;

    initial_state = task->state_19;
    payload = task->payload_24;
    control = FIELD_AT(payload, void **, 0x50); /* the battle object's host pointer (retail +0x4C) */
    actor_state = FIELD_AT(FIELD_AT(GUEST_AT(control, 4), void **, 0x28), void **, 0x50);
    state = initial_state;
    if (state == 2) {
        goto state_2;
    }
    if (state < 2) {
        if (state == 0) {
            goto state_0;
        }
        if (state >= 0) {
            goto state_1;
        }
        goto finish;
    } else {
        if (state == 7) {
            goto state_7;
        }
        if (state >= 7) {
            goto finish;
        }
        goto update;
    }

state_0:
    FIELD_AT(task, u8 *, 0x19) = 1U;
state_1:
    {
        void *matrix = GUEST_AT(control, 0xC);

        battle_effect_attachment_matrix_create(2, GUEST_AT(control, 4),
                    FIELD_AT(GUEST_AT(control, 0x1C), s16 *, 0x16), &matrix);
        FIELD_AT(control, u32 *, 0xC) = GUEST(matrix);
    }
    FIELD_AT(task, u8 *, 0x19) = 2U;
    goto finish;

state_2: {
    f32 initial_value;
    f32 scale;

    if ((s16)FIELD_AT(control, s16 *, 0) <
        (s16)FIELD_AT(GUEST_AT(control, 0x1C), s16 *, 0x14)) {
        goto finish;
    }
    FIELD_AT(task, u8 *, 0x19) = 3U;
    if ((u32)FIELD_AT(control, u32 *, 0xC) != 0U) {
        FIELD_AT(control, u32 *, 8) = GUEST(arena_allocate_tracked(0x40));
        if ((u32)FIELD_AT(control, u32 *, 8) != 0U) {
            memcpy(GUEST_AT(control, 8), GUEST_AT(control, 0xC), 0x40);
        }
    }
    scale = 182.04445f;
    initial_value = FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x28);
    FIELD_AT(payload, s32 *, 0x28) = (s32)(scale * initial_value);
    initial_value = FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x2C);
    FIELD_AT(payload, s32 *, 0x2C) = (s32)(scale * initial_value);
    initial_value = FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x30);
    FIELD_AT(payload, s32 *, 0x30) = (s32)(scale * initial_value);
    FIELD_AT(payload, f32 *, 0x34) = 1.0f;
    FIELD_AT(payload, f32 *, 0x38) = 1.0f;
    FIELD_AT(payload, f32 *, 0x3C) = 1.0f;
    battle_vector_copy((u8 *)GUEST_AT(control, 0x1C) + 0x1C, (u8 *)payload + 0x1C);
    battle_model_record_read_chunk_value(FIELD_AT(GUEST_AT(payload, 0x10), void **, 8),
                (s32 *)((u8 *)payload + 0xC), 0, FIELD_AT(payload, s16 *, 0x16));
}
update:
    if ((s16)FIELD_AT(control, s16 *, 0) ==
        (s16)FIELD_AT(GUEST_AT(control, 0x1C), s16 *, 0x50)) {
        FIELD_AT(actor_state, s32 *, 0xEC) = (s32)(FIELD_AT(actor_state, s32 *, 0xEC) | 0x20000000);
    }
    motion_mode = FIELD_AT(GUEST_AT(control, 0x1C), s16 *, 0x52);
    switch (motion_mode) {
    case 1:
        FIELD_AT(actor_state, s32 *, 0x1EC) =
            (s32)(FIELD_AT(actor_state, s32 *, 0x1EC) | 0x80000000);
        break;
    case 2:
        FIELD_AT(actor_state, s32 *, 0x1EC) =
            (s32)(FIELD_AT(actor_state, s32 *, 0x1EC) | 0x40000000);
        break;
    }
    if (FIELD_AT(payload, u32 *, 0xC) != 0U) {
        f32 current = FIELD_AT(control, f32 *, 0x10);
        f32 one = 1.0f;

        current += one;
        FIELD_AT(control, f32 *, 0x10) = current;
        if (FIELD_AT(control, f32 *, 0x10) >=
            ((f32)FIELD_AT(GUEST_AT(payload, 0xC), u32 *, 4) - one)) {
            FIELD_AT(control, f32 *, 0x10) = (f32)0.0f;
        }
    }
    motion_state = FIELD_AT(task, u8 *, 0x19);
    switch ((s32)motion_state) {
    case 3:
        FIELD_AT(payload, f32 *, 0x1C) =
            (f32)(FIELD_AT(payload, f32 *, 0x1C) +
                  FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x34));
        FIELD_AT(payload, f32 *, 0x20) =
            (f32)(FIELD_AT(payload, f32 *, 0x20) +
                  FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x38));
        component = FIELD_AT(payload, f32 *, 0x24);
        FIELD_AT(payload, f32 *, 0x24) =
            (f32)(component + FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x3C));
        break;
    case 4:
        FIELD_AT(payload, f32 *, 0x1C) =
            (f32)(FIELD_AT(payload, f32 *, 0x1C) -
                  FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x34));
        FIELD_AT(payload, f32 *, 0x20) =
            (f32)(FIELD_AT(payload, f32 *, 0x20) -
                  FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x38));
        component = FIELD_AT(payload, f32 *, 0x24);
        FIELD_AT(payload, f32 *, 0x24) =
            (f32)(component - FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x3C));
        FIELD_AT(control, s16 *, 0x14) = (s16)(FIELD_AT(control, s16 *, 0x14) - 1);
        if ((s16)FIELD_AT(control, s16 *, 0x14) <= 1) {
            FIELD_AT(actor_state, s32 *, 0xEC) =
                (s32)(FIELD_AT(actor_state, s32 *, 0xEC) & 0xDFFFFFFF);
            FIELD_AT(task, u8 *, 0x19) = 6U;
        }
        break;
    case 5: {
        Owner *owner = (Owner *)GUEST_AT(control, 0x1C);
        s16 range_end;
        s16 frame;
        s16 range_start;

        range_start = owner->range_start_4C;
        range_end = owner->range_end_4E;

        if ((range_start == range_end) ||
            ((frame = FIELD_AT(control, s16 *, 0), ((range_end > frame) != 0)) &&
             (range_start <= frame))) {
            component = 182.04445f;
            FIELD_AT(payload, s32 *, 0x28) =
                (s32)(FIELD_AT(payload, s32 *, 0x28) + (s32)(component * owner->step_40));
            FIELD_AT(payload, s32 *, 0x2C) =
                (s32)(FIELD_AT(payload, s32 *, 0x2C) +
                      (s32)(component * FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x44)));
            FIELD_AT(payload, s32 *, 0x30) =
                (s32)(FIELD_AT(payload, s32 *, 0x30) +
                      (s32)(component * FIELD_AT(GUEST_AT(control, 0x1C), f32 *, 0x48)));
        }
        FIELD_AT(control, s16 *, 0x16) = (s16)(FIELD_AT(control, s16 *, 0x16) - 1);
        if (FIELD_AT(control, s16 *, 0x16) <= 0) {
            if ((s16)FIELD_AT(control, s16 *, 0) >=
                (s16)FIELD_AT(GUEST_AT(control, 0x1C), s16 *, 0x50)) {
                FIELD_AT(task, u8 *, 0x19) = 4U;
            } else {
                FIELD_AT(control, s16 *, 0x16) = 0;
            }
        }
        break;
    }
    case 6:
        FIELD_AT(task, u8 *, 0x19) = 7U;
        cleanup_mode = FIELD_AT(GUEST_AT(control, 0x1C), s16 *, 0x52);
        switch (cleanup_mode) {
        case 1:
            FIELD_AT(actor_state, s32 *, 0x1EC) =
                (s32)(FIELD_AT(actor_state, s32 *, 0x1EC) & 0x7FFFFFFF);
            break;
        case 2:
            FIELD_AT(actor_state, s32 *, 0x1EC) =
                (s32)(FIELD_AT(actor_state, s32 *, 0x1EC) & 0xBFFFFFFF);
            break;
        }
        break;
    }
    draw_context_init_default(&render_context);
    visibility = FIELD_AT(payload, u8 *, 0x44);
    {
        f32 render_zero = 1.0f;
        s32 resource = FIELD_AT(GUEST_AT(control, 0x1C), s32 *, 0x10);
        battle_effect_render_context_init(&render_context, render_zero, resource, (u8 *)payload + 0x44);
    }
    if (draw_context_push(&render_context) != 0) {
        render_texture_select_list(GUEST_AT(payload, 8));
        battle_model_reference_draw_with_motion(payload, -1, GUEST_AT(control, 8), GUEST_AT(payload, 0xC),
                    FIELD_AT(control, f32 *, 0x10));
        draw_context_pop(0);
    }
    FIELD_AT(payload, u8 *, 0x44) = visibility;
    if ((u8)FIELD_AT(task, u8 *, 0x19) == 3) {
        battle_object_copy_registry_position(GUEST_AT(control, 4), &attachment_position);
        battle_point_transform_optional((u8 *)payload + 0x1C, &owner_position, GUEST_AT(control, 8));
        other_index = battle_grid_character_at(&owner_position, 0);
        other_object = GUEST_AT(control, 4);
        other_distance = battle_distance_3d((u8 *)FIELD_AT(other_object, void **, 0x28) + 0x1C,
                                     &attachment_position);
        owner_position.y = 0.0f;
        if ((other_distance <
             battle_distance_3d((u8 *)FIELD_AT(GUEST_AT(control, 4), void **, 0x28) + 0x1C,
                         &owner_position)) ||
            (other_index == (s8)FIELD_AT(actor_state, u8 *, 4))) {
            FIELD_AT(control, s16 *, 0x16) = 0x1E;
            FIELD_AT(task, u8 *, 0x19) = 5U;
        }
        FIELD_AT(control, s16 *, 0x14) = (s16)(FIELD_AT(control, s16 *, 0x14) + 1);
    }
    battle_point_transform_optional((u8 *)payload + 0x1C, &owner_position, GUEST_AT(control, 8));
    battle_point_transform_optional((u8 *)GUEST_AT(control, 0x1C) + 0x1C, &attachment_position,
                GUEST_AT(control, 0xC));
    start_color.r = 0xFF;
    start_color.g = 0;
    start_color.b = 0;
    start_color.a = 0;
    end_color.r = 0;
    end_color.g = 0;
    end_color.b = 0;
    end_color.a = 0;
    battle_draw_coloured_line(&owner_position, &attachment_position, &start_color, &end_color);
    callback_period = FIELD_AT(GUEST_AT(control, 0x1C), s16 *, 0x54);
    if ((callback_period != 0) && ((FIELD_AT(control, s16 *, 0x18) % callback_period) == 0)) {
        battle_trail_task_spawn_from_payload(task);
    }
    FIELD_AT(control, s16 *, 0x18) = (s16)(FIELD_AT(control, s16 *, 0x18) + 1);
    goto finish;

state_7:
    if ((u32)FIELD_AT(control, u32 *, 8) != 0U) {
        arena_free_list0_clone(GUEST_AT(control, 8));
    }
    {
        void *matrix = GUEST_AT(control, 0xC);

        battle_effect_attachment_matrix_free(2, GUEST_AT(control, 4),
                    FIELD_AT(GUEST_AT(control, 0x1C), s16 *, 0x16), &matrix);
    }
    arena_free_list0_clone(control);
    FIELD_AT(task, u8 *, 0x18) = (u8)(FIELD_AT(task, u8 *, 0x18) | 0x40);
    battle_state.pending_command_tasks--;
    return;

finish:
    FIELD_AT(control, s16 *, 0) = (s16)(FIELD_AT(control, s16 *, 0) + 1);
}

/* --- 0x8004E474: per-frame handler of an expanding ring that selects the targets it reaches --- */

#define OBJECT(payload) ((struct BattleExpandingRingTaskNode *)HOST((payload)->object_04))

#define PARAMS(payload) ((BattleExpandingRingTaskOwner *)HOST((payload)->owner_2C))

/*
 * Departure from the decomp: the payload keeps the retail object shape
 * (battle_object.h), so its owner task (+0x04) and params (+0x2C) words are guest
 * addresses, and the same view of the actors' battle objects keeps their position
 * (+0x1C) and their state as the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 marks the owner busy (flags 0x80000, 0x40000), fetches its action pair
 * (battle_actor_effective_mode) and clears the list of reached kinds. From the params' start frame
 * the ring's radius grows by the params rate (from 202.5 when the rate is the
 * default) until it leaves the screen (battle_point_xz_within_67_5); every live actor the owner may
 * target (battle_characters_on_opposite_sides) within the radius of the origin is selected once, triggering
 * the owner's action (battle_object_prepare_update). State 3 waits for battle flag 0x20 to restart;
 * state 250 releases the owner (battle_character_finish_history_entry), kills the task and lowers the pending
 * count. With params flag 0x2000 it raises and follows the battle's sync flags
 * (battle_state + 0x1CC).
 */

void battle_expanding_ring_task(BattleExpandingRingTaskNode *node)
{
    BattleExpandingRingTaskPayload *payload;
    BattleState *record;
    Vec3f origin;
    s16 i;
    s8 kind;
    s16 j;

    payload = node->payload_24;
    record = OBJECT(payload)->payload_24->record_4C;

    switch (node->state_19) {
    case 0:
        record->flags_EC |= 0x80000;
        record->flags_EC |= 0x40000;
        battle_actor_effective_mode(OBJECT(payload), &payload->x_16, &payload->y_18);
        for (i = 0; i < 14; i++) {
            payload->kinds_08[i] = -1;
        }
        node->state_19 = 1;
        /* fall through */
    case 1:
        if (payload->frame_00 < PARAMS(payload)->start_10) {
            break;
        }
        if (PARAMS(payload)->rate_18 == 0.0f) {
            payload->radius_28 = 202.5f;
        }
        node->state_19 = 2;
        /* fall through */
    case 2:
        payload->radius_28 += PARAMS(payload)->rate_18;
        payload->probe_1C.x = payload->radius_28;
        if (battle_point_xz_within_67_5(&payload->probe_1C) == 0) {
            payload->radius_28 *= 1.5f;
            node->state_19 = 250;
        }
        for (i = 0; i < 12; i++) {
            BattleExpandingRingTaskNode *other = (BattleExpandingRingTaskNode *)battle_character_tasks[i];
            if (other != 0) {
                BattleState *target;
                origin = battle_ring_origin;
                target = other->payload_24->record_4C;
                if (((s32 (*)(u8, BattleExpandingRingTaskNode *))battle_characters_on_opposite_sides)(target->slot_unsigned, OBJECT(payload)) != 0) {
                    if (battle_distance_3d(&origin, &other->payload_24->probe_1C) < payload->radius_28) {
                        for (j = 0; j < 12; j++) {
                            kind = payload->kinds_08[j];
                            if (kind < 0) {
                                payload->kinds_08[j] = target->slot_unsigned;
                                record->byte_5A = target->slot_unsigned;
                                record->flags_EC |= 0x80;
                                battle_object_prepare_update(OBJECT(payload), payload->x_16, payload->y_18, PARAMS(payload)->value_14 >= 0);
                                record->flags_EC &= ~0x80;
                                break;
                            }
                            if (kind == (s8)target->slot_unsigned) {
                                break;
                            }
                        }
                    }
                }
            }
        }
        break;
    case 3:
        if (battle_state.command_flags & 0x20) {
            node->state_19 = 1;
            payload->frame_00 = PARAMS(payload)->start_10;
        }
        break;
    case 250:
        battle_character_finish_history_entry(record);
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->frame_00++;
    if (PARAMS(payload)->flags_06 & 0x2000) {
        switch (node->state_19) {
        case 1:
            break;
        default:
            battle_state.command_flags |= 0x10;
            break;
        }
        if ((battle_state.command_flags & 0x80) && !(battle_state.command_flags & 0x20)) {
            switch (node->state_19) {
            case 1:
                node->state_19 = 3;
                break;
            }
        }
    }
}

/* --- 0x8004E7F0: per-frame handler of a camera path effect task --- */

#define WORK_CONFIG(work) ((Config *)HOST((work)->config))

#define WORK_ORIGIN(work) ((Node *)HOST((work)->origin))

/*
 * Departure from the decomp: the payload is the host battle object (battle_object.h): its handle
 * (+0x10, a host registry node whose model is at +0x08) is a guest address, and the
 * work record is the host pointer at +0x50 with the retail tail (resource id,
 * marker) at +0x58. The 0xC4-byte work record (battle_command_start_camera_path_effect) keeps retail layout:
 * the actor task (+0x70), the attached task (+0x74), the two key streams
 * battle_model_record_read_chunk_value stores as 32-bit words (+0x88, +0x8C) and the params (+0xC0) are
 * guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Unless the stage's flag 0x80 or battle_debug_flags bit 30 is set (then it frees the
 * work), takes a reference on the params' resource (battle_mld_add_reference) and records it in
 * the payload tail. When the start frame is reached, loads the two key streams (a
 * random pair of the params' variants) from the model (battle_model_record_read_chunk_value), attaches to
 * the actor, its parent (battle_character_resolve_partner) or nothing by the params' mode, with an
 * offset from the actor's position, takes the actor's id and becomes the battle
 * camera's primary object (battle_camera_install_body). Each frame it advances the streams
 * (battle_key_animation_step_two_stream), looping them unless params flag 0x08000000 is set, places the
 * camera's two points relative to the attached actor (battle_object_local_to_world) or the origin,
 * and unless battle flag 0x20000 is set refreshes the actor's id slots and (params
 * flag 0x20) its value at state +0x164. At the end frame or when the streams end it
 * releases the resource and the camera (battle_camera_release_body), frees the work, kills the
 * task and lowers the pending count.
 */

static inline s32 RandomBelow(Work *work) {
    if (WORK_CONFIG(work)->randomCount == 0) {
        return 0;
    }
    return (s16)(game_rand() % WORK_CONFIG(work)->randomCount);
}

void battle_camera_path_effect_task(Node *task) {
    Payload *payload = task->payload;
    Work *work = payload->extension;
    Vec3f position;
    Vec3f other;
    s32 streamIndex;
    s32 variant;
    s16 result;

    switch (task->state) {
    case 0:
        if ((battle_debug_root != 0 && (battle_debug_root->payload->flags & 0x80)) ||
            (battle_debug_flags & 0x40000000)) {
            task->state = 4;
            return;
        }
        battle_mld_add_reference(WORK_CONFIG(work)->resourceId);
        task->payload->resourceId = WORK_CONFIG(work)->resourceId;
        task->payload->field54 = -1;
        task->state = 1;
        switch (WORK_CONFIG(work)->resourceId) {
        case 0x757E20:
            WORK_CONFIG(work)->flags06 |= 0x2000;
            break;
        }
    case 1:
        if (work->frame < WORK_CONFIG(work)->start) {
            break;
        }
        if (WORK_CONFIG(work)->randomCount != 0) {
            variant = RandomBelow(work);
        } else {
            variant = 0;
        }
        streamIndex = variant * 2;
        if (((s32 (*)(void *, void *, int, s32))battle_model_record_read_chunk_value)(((BattleCameraPathEffectTaskOwner *)HOST(payload->owner))->resource, &work->animation.first, (s16)streamIndex, 0) == 0) {
            task->state = 250;
            return;
        }
        {
            /* skies: unprototyped battle_model_record_read_chunk_value() dropped */

            if (((s32 (*)(void *, void *, int, s32))battle_model_record_read_chunk_value)(((BattleCameraPathEffectTaskOwner *)HOST(payload->owner))->resource, &work->animation.second,
                            (s16)((s16)streamIndex + 1), 0) == 0) {
                task->state = 250;
                return;
            }
        }
        work->animation.step = 1.0f;

        switch (WORK_CONFIG(work)->mode) {
        case 1:
            battle_object_copy_registry_position(WORK_ORIGIN(work), &position);
            work->offset.x = position.x - WORK_ORIGIN(work)->payload->position.x;
            work->offset.y = position.y - WORK_ORIGIN(work)->payload->position.y;
            work->offset.z = position.z - WORK_ORIGIN(work)->payload->position.z;
        case 0:
            work->attached = work->origin;
            break;
        case 3:
            work->attached = GUEST(battle_character_resolve_partner(WORK_ORIGIN(work)));
            break;
        case 2:
        case 6:
            work->attached = 0;
            break;
        case 4:
            work->attached = work->origin;
            battle_character_last_node_position(WORK_ORIGIN(work), &position);
            work->offset.x = position.x - WORK_ORIGIN(work)->payload->position.x;
            work->offset.y = position.y - WORK_ORIGIN(work)->payload->position.y;
            work->offset.z = position.z - WORK_ORIGIN(work)->payload->position.z;
            break;
        case 5:
            battle_object_copy_registry_position(WORK_ORIGIN(work), &position);
            work->offset.x = position.x - WORK_ORIGIN(work)->payload->position.x;
            work->offset.y = position.y - WORK_ORIGIN(work)->payload->position.y;
            work->offset.z = position.z - WORK_ORIGIN(work)->payload->position.z;
            work->attached = GUEST(battle_character_resolve_partner(WORK_ORIGIN(work)));
            battle_character_last_node_position((Node *)HOST(work->attached), &other);
            work->offset.y += other.y;
            work->attached = work->origin;
            break;
        }

        switch (WORK_CONFIG(work)->mode) {
        case 1:
        case 3:
        case 5:
            work->id = ((BattleState *)battle_character_resolve_partner(WORK_ORIGIN(work))->payload->extension)->slot;
            break;
        case 0:
        case 4:
        case 6:
            work->id = ((BattleState *)WORK_ORIGIN(work)->payload->extension)->slot;
            break;
        case 2:
            work->id = -1;
            break;
        }

        task->state = 3;
        battle_camera_install_body(1, work);
    case 3:
        result = battle_key_animation_step_two_stream(&work->animation);
        result = (u8)result;
        if (result == 1) {
            if (!(WORK_CONFIG(work)->flags & 0x08000000)) {
                work->animation.time = 0.0f;
                work->animation.firstIndex = 0;
                work->animation.secondIndex = 0;
                result = (u8)battle_key_animation_step_two_stream(&work->animation);
            } else if (WORK_CONFIG(work)->start >= WORK_CONFIG(work)->end) {
                task->state = 250;
                return;
            }
        }
        if (WORK_CONFIG(work)->start < WORK_CONFIG(work)->end && work->frame >= WORK_CONFIG(work)->end) {
            task->state = 250;
            return;
        }
        if (result != 1) {
            if (work->attached != 0) {
                battle_object_local_to_world(&work->animation.firstValue, &work->first, (Node *)HOST(work->attached));
                battle_object_local_to_world(&work->animation.secondValue, &work->second, (Node *)HOST(work->attached));
                work->first.x += work->offset.x;
                work->second.x += work->offset.x;
                work->first.y += work->offset.y;
                work->second.y += work->offset.y;
                work->first.z += work->offset.z;
                work->second.z += work->offset.z;
            } else {
                battle_vector_copy(&work->animation.firstValue, &work->first);
                battle_vector_copy(&work->animation.secondValue, &work->second);
                work->first.y += WORK_ORIGIN(work)->payload->position.y;
                work->second.y += WORK_ORIGIN(work)->payload->position.y;
            }
            direction_angles_from_a_to_b(&work->delta, &work->second, &work->first);
        }
        if (!(battle_state.flags & 0x20000)) {
            battle_characters_set_fade_near_eye((s8)work->id, -1);
            battle_character_unfade(work->id, 0);
            if (WORK_CONFIG(work)->flags & 0x20) {
                switch (WORK_CONFIG(work)->mode) {
                case 0:
                case 4:
                case 6:
                    ((BattleState *)WORK_ORIGIN(work)->payload->extension)->fade = 0.0f;
                    break;
                case 1:
                case 3:
                case 5: {
                    Node *parent = battle_character_resolve_partner(WORK_ORIGIN(work));

                    ((BattleState *)parent->payload->extension)->fade = 0.0f;
                    break;
                }
                case 2:
                    break;
                }
            }
        }
        break;
    case 249:
    case 250:
        task->state = 5;
    case 5:
        if (battle_debug_root == 0) {
            battle_availability_bit_clear_if_inactive(((BattleState *)WORK_ORIGIN(work)->payload->extension)->slot);
        }
        battle_mld_file_id_release(WORK_CONFIG(work)->resourceId);
        battle_camera_release_body(1, work);
        arena_free_list0_clone(work);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    case 4:
        arena_free_list0_clone(work);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }

    work->frame++;
    if (work->frame < WORK_CONFIG(work)->end && battle_debug_root == 0) {
        battle_slot_wait_bits |= 1U << ((BattleState *)WORK_ORIGIN(work)->payload->extension)->slot;
    }
    battle_command_task_abort_check(WORK_CONFIG(work), &task->state);
}

/* --- 0x8004EEF0: per-frame handler of the "STAGE LIGHT" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0xF0 retail bytes by battle_command_stage_light_start)
 * keeps retail layout, so its owner task word (+0x04, inside the pad) and params
 * (+0xEC, the resource entry's payload) are guest addresses, where the decomp's
 * view put a host pointer at +0xF0, past the allocation.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes MLD 1 and, from the params' start frame, drives stage light `index`
 * (+0x1C): light 0 is saved and claimed (flag 0x02000000 of battle_stage_state), a light
 * another task holds is taken over (battle_descriptor_registry_slot_init). It interpolates the light's three
 * vectors (vec3_interpolation_deltas) toward the params' values over the first duration and back
 * over the second, publishing them each frame with a period flag and a sine jitter
 * in the params' window (battle_effect_channels_apply). Teardown releases the MLD, the stage flag
 * and a claimed light and decrements the pending count. Advances the command script
 * each frame.
 */

void battle_command_stage_light_task(BattleCommandStageLightTaskTask *task)
{
    EffectWork *work = task->work_24;
    EffectConfig *config = (EffectConfig *)HOST(work->config_EC);
    s16 index = config->resource_index_1C;
    EffectObject *object;

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(1);
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (work->frame_00 < config->start_14) break;

        if (index == 0) {
            float default_x;

            work->resource_state_E8 = battle_light_registry_get_value(index);
            switch (work->resource_state_E8) {
            case 1:
                work->resource_state_E8 = 0;
                break;
            }
            object = battle_descriptor_registry_entry(index);
            battle_vector_copy(&object->third_3C, &work->first_target_5C);
            battle_vector_copy(&object->second_30, &work->second_target_50);
            battle_vector_copy(&object->first_0C, &work->third_target_68);
            default_x = -1.16f;
            work->third_default_74.x = default_x;
            work->third_default_74.y = -0.23f;
            work->third_default_74.z = -0.71f;
            battle_stage_state.flags |= 0x02000000U;
        }

        if (battle_light_registry_slot_is_free(index) == 0) {
            if (index == 0) {
                work->owns_resource_E4 = 1;
                battle_light_registry_set_value(index, 1);
                object = battle_descriptor_registry_entry(index);
                if (config->first_duration_18 != 0) {
                    ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(object, &work->second_step_14,
                                &work->second_value_38,
                                &config->second_source_2C,
                                config->first_duration_18, 0);
                    ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(object, &work->first_step_08,
                                &work->first_value_2C,
                                &config->first_source_20,
                                config->first_duration_18, 1);
                    ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(object, &work->third_step_20,
                                &work->third_value_44, &work->third_default_74,
                                config->first_duration_18, 2);
                } else {
                    work->first_value_2C.x = config->first_source_20.x;
                    work->second_value_38.x = config->second_source_2C.x;
                    work->third_value_44.x = work->third_default_74.x;
                    work->first_value_2C.y = config->first_source_20.y;
                    work->second_value_38.y = config->second_source_2C.y;
                    work->third_value_44.y = work->third_default_74.y;
                    work->first_value_2C.z = config->first_source_20.z;
                    work->second_value_38.z = config->second_source_2C.z;
                    work->third_value_44.z = work->third_default_74.z;
                }
            } else {
                task->state_19 = 250;
                return;
            }
        } else {
            work->owns_resource_E4 = 0;
            battle_descriptor_registry_slot_init(index, &work->control_80, task);
            if (config->first_duration_18 != 0) {
                ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(0, &work->second_step_14,
                            &work->second_value_38,
                            &config->second_source_2C,
                            config->first_duration_18, 0);
                ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(0, &work->first_step_08,
                            &work->first_value_2C,
                            &config->first_source_20,
                            config->first_duration_18, 1);
                ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(0, &work->third_step_20,
                            &work->third_value_44, &work->third_default_74,
                            config->first_duration_18, 2);
            } else {
                work->first_value_2C.x = config->first_source_20.x;
                work->second_value_38.x = config->second_source_2C.x;
                work->third_value_44.x = work->third_default_74.x;
                work->first_value_2C.y = config->first_source_20.y;
                work->second_value_38.y = config->second_source_2C.y;
                work->third_value_44.y = work->third_default_74.y;
                work->first_value_2C.z = config->first_source_20.z;
                work->second_value_38.z = config->second_source_2C.z;
                work->third_value_44.z = work->third_default_74.z;
            }
        }
        task->state_19 = 3;
        break;

    case 3:
        if (work->frame_00 < config->start_14 + config->first_duration_18) {
            work->first_value_2C.x += work->first_step_08.x;
            work->second_value_38.x += work->second_step_14.x;
            work->third_value_44.x += work->third_step_20.x;
            work->first_value_2C.y += work->first_step_08.y;
            work->second_value_38.y += work->second_step_14.y;
            work->third_value_44.y += work->third_step_20.y;
            work->first_value_2C.z += work->first_step_08.z;
            work->second_value_38.z += work->second_step_14.z;
            work->third_value_44.z += work->third_step_20.z;
        }

        if (work->frame_00 >= config->finish_16 + config->second_duration_1A) {
            task->state_19 = 250;
            goto prepare_control;
        }
        if (work->frame_00 == config->finish_16) {
            if (config->second_duration_1A != 0) {
                object = battle_descriptor_registry_entry(index);
                if (battle_light_registry_slot_is_free(index) == 0) {
                    ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(object, &work->second_step_14,
                                &work->second_value_38, &work->first_target_5C,
                                config->second_duration_1A, 4);
                    ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(object, &work->first_step_08,
                                &work->first_value_2C, &work->second_target_50,
                                config->second_duration_1A, 4);
                    ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(object, &work->third_step_20,
                                &work->third_value_44, &work->third_target_68,
                                config->second_duration_1A, 4);
                } else {
                    ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(0, &work->second_step_14,
                                &work->second_value_38, &config->second_source_2C,
                                config->second_duration_1A, 4);
                    ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(0, &work->first_step_08,
                                &work->first_value_2C, &config->first_source_20,
                                config->second_duration_1A, 4);
                    ((void (*)(EffectObject *, Vec3f *, Vec3f *, const Vec3f *, s16, signed char))vec3_interpolation_deltas)(0, &work->third_step_20,
                                &work->third_value_44, &work->third_default_74,
                                config->second_duration_1A, 4);
                }
            } else {
                task->state_19 = 250;
                goto prepare_control;
            }
        } else if (work->frame_00 > config->finish_16) {
            work->first_value_2C.x += work->first_step_08.x;
            work->second_value_38.x += work->second_step_14.x;
            work->third_value_44.x += work->third_step_20.x;
            work->first_value_2C.y += work->first_step_08.y;
            work->second_value_38.y += work->second_step_14.y;
            work->third_value_44.y += work->third_step_20.y;
            work->first_value_2C.z += work->first_step_08.z;
            work->second_value_38.z += work->second_step_14.z;
            work->third_value_44.z += work->third_step_20.z;
        }

prepare_control:
        work->control_flags_84 = 0;
        work->control_80 = 4;
        work->resource_index_88 = config->resource_index_1C;
        battle_vector_copy(&work->second_value_38, &work->control_second_BC);
        battle_vector_copy(&work->first_value_2C, &work->control_first_B0);
        battle_vector_copy(&work->third_value_44, &work->control_third_8C);
        if (config->period_44 != 0) {
            if (work->jitter_frame_02 % config->period_44 == 0) {
                work->control_flags_84 |= 0x40000000U;
            }
        } else {
            work->control_flags_84 |= 0x40000000U;
        }
        if (work->frame_00 < config->finish_16 &&
            work->frame_00 >= config->jitter_start_38 &&
            work->frame_00 < config->jitter_end_3A) {
            int phase = work->jitter_frame_02 *
                        config->jitter_step_40 +
                        config->jitter_base_42;
            float jitter = angle_sine_16bit(
                (int)(182.04445f * (float)phase)) *
                config->jitter_scale_3C;
            work->control_second_BC.x += jitter;
            work->control_second_BC.y += jitter;
            work->control_second_BC.z += jitter;
            work->control_first_B0.x += jitter;
            work->control_first_B0.y += jitter;
            work->control_first_B0.z += jitter;
        }
        battle_effect_channels_apply(&work->control_80);
        work->jitter_frame_02++;
        break;

    case 4:
    case 249:
    case 250:
        battle_mld_file_id_release(1);
        if (index == 0) battle_stage_state.flags &= ~0x02000000U;
        if (work->owns_resource_E4 != 0) {
            battle_light_registry_set_value(index, work->resource_state_E8);
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    battle_command_task_abort_check(config, &task->state_19);
    work->frame_00++;
}

/* --- 0x8004F664: compute interpolation deltas from a base triplet --- */

/*
 * vec3_interpolation_deltas: compute interpolation deltas from a base triplet.
 *
 * Game: a null context uses the source triplet directly; otherwise as the decompiled source.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void vec3_interpolation_deltas(
    void *context,
    f32 *result,
    f32 *value,
    f32 *source,
    int count_wide,
    int mode_wide
) { s16 count = (s16)count_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 *base;
    s8 i;

    if (context != 0) {
        switch (mode) {
        case 0:
        default:
            base = (f32 *)((char *)context + 0x3C);
            break;
        case 1:
            base = (f32 *)((char *)context + 0x30);
            break;
        case 2:
            base = (f32 *)((char *)context + 0x0C);
            break;
        case 4:
            base = value;
            break;
        }
    }

    if (context != 0) {
        for (i = 0; i < 3; i++) {
            result[i] = (source[i] - base[i]) / count;
            if (mode < 3) {
                value[i] = base[i];
            } else {
                value[i] += result[i];
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            result[i] = source[i] / count;
            if (mode < 3) {
                value[i] = result[i];
            } else {
                value[i] += result[i];
            }
        }
    }
}

/* --- 0x8004F84C: store the fixed default vector of the light commands --- */

/*
 * battle_command_light_default_vector: store the fixed default vector of the light commands.
 *
 * Game: writes the fixed triplet ending -0.23, -0.71 to the vector.
 * In: the vector.
 * Out: none.
 * Side effects: writes the vector.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_command_light_default_vector(Vec3f* vector) {
    vector->x = -1.16f;
    vector->y = -0.23f;
    vector->z = -0.71f;
}

/* --- 0x8004F868: per-frame handler of the "POINT LIGHT" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0xAC retail bytes by battle_command_point_light_start)
 * keeps retail layout, so its owner task (+0x04), attachment matrix (+0x08) and
 * params (+0xA8, the resource entry's payload) are guest addresses, where the
 * decomp's view put host pointers that moved every field after +0x04. battle_effect_attachment_matrix_create
 * and battle_effect_attachment_matrix_free take a host `void **` for the matrix, so it passes through a host
 * local.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * From the params' start frame attaches a matrix to the owner (battle_effect_attachment_matrix_create), takes
 * point light `index` (+0x2C) over from its holder (battle_descriptor_registry_slot_init; it ends at once
 * when the light is not active, battle_light_registry_slot_is_free) and fades its colour in over the first
 * duration and out after the finish frame; each frame it places the light at the
 * params' source relative to the owner or the matrix (battle_character_aim_at_last_node, battle_object_local_to_world,
 * battle_point_transform_optional) and publishes it with a period flag and jitter (battle_effect_channels_apply).
 * Teardown detaches the matrix (battle_effect_attachment_matrix_free) and decrements the pending count.
 * Advances the command script each frame.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void battle_command_point_light_task(BattleCommandPointLightTaskTask *task)
{
    BattleCommandPointLightTaskEffectWork *work = task->work_24;
    BattleCommandPointLightTaskEffectConfig *config = (BattleCommandPointLightTaskEffectConfig *)HOST(work->config_A8);
    void *handle;
    s16 index = config->resource_index_2C;

    switch (task->state_19) {
    case 0:
        if (work->frame_00 < config->start_14) break;
        if (battle_light_registry_slot_is_free(index) == 0) {
            task->state_19 = 3;
            break;
        }
        battle_descriptor_registry_slot_init(index, &work->control_3C, task);
        handle = HOST(work->transform_08);
        battle_effect_attachment_matrix_create(config->type_10, HOST(work->context_04),
                    config->argument_1C, &handle);
        work->transform_08 = GUEST(handle);
        {
            s16 i;

            for (i = 0; i < 3; i++) {
                if (config->first_duration_18 != 0) {
                    work->step_10.values[i] =
                        config->target_30.values[i] /
                        config->first_duration_18;
                    work->current_28.values[i] = work->step_10.values[i];
                } else {
                    work->current_28.values[i] =
                        config->target_30.values[i];
                }
            }
        }
        work->base_first_34 = config->base_first_3C;
        work->base_second_38 = config->base_second_40;
        task->state_19 = 2;
        break;

    case 2:
        if (work->frame_00 <
            config->start_14 + config->first_duration_18) {
            work->current_28.values[0] += work->step_10.values[0];
            work->current_28.values[1] += work->step_10.values[1];
            work->current_28.values[2] += work->step_10.values[2];
        }

        if (work->frame_00 >=
            config->finish_16 + config->second_duration_1A) {
            task->state_19 = 250;
            goto prepare_control;
        }
        if (work->frame_00 == config->finish_16) {
            if (config->second_duration_1A != 0) {
                work->step_10.values[0] = config->target_30.values[0] /
                                  config->second_duration_1A;
                work->current_28.values[0] -= work->step_10.values[0];
                work->step_10.values[1] = config->target_30.values[1] /
                                  config->second_duration_1A;
                work->current_28.values[1] -= work->step_10.values[1];
                work->step_10.values[2] = config->target_30.values[2] /
                                  config->second_duration_1A;
                work->current_28.values[2] -= work->step_10.values[2];
            } else {
                task->state_19 = 250;
                goto prepare_control;
            }
        } else if (work->frame_00 > config->finish_16) {
            work->current_28.values[0] -= work->step_10.values[0];
            work->current_28.values[1] -= work->step_10.values[1];
            work->current_28.values[2] -= work->step_10.values[2];
        }

prepare_control:
        if (work->transform_08 == 0) {
            switch (config->type_10 & 0xF) {
            case 3:
                battle_character_aim_at_last_node(&config->source_20,
                            &work->source_1C, HOST(work->context_04));
                break;
            case 0:
                battle_object_local_to_world(&config->source_20,
                            &work->source_1C, HOST(work->context_04));
                break;
            case 1:
                battle_vector_copy(&config->source_20, &work->source_1C);
                break;
            }
        } else {
            battle_point_transform_optional(&config->source_20,
                        &work->source_1C, HOST(work->transform_08));
        }
        memset(&work->control_3C, 0, 0x64);
        work->control_3C.mode_00 = 4;
        work->control_3C.resource_index_08 = config->resource_index_2C;
        battle_vector_copy(&work->source_1C, &work->control_3C.first_0C);
        battle_vector_copy(&work->current_28, &work->control_3C.second_30);
        work->control_3C.first_scalar_48 = config->base_first_3C;
        work->control_3C.second_scalar_4C = config->base_second_40;

        if (config->period_5C != 0) {
            if (work->modulation_frame_02 % config->period_5C == 0) {
                work->control_3C.flags_04 |= 0x40000000U;
            }
        } else {
            work->control_3C.flags_04 |= 0x40000000U;
        }

        if (work->frame_00 >= config->scalar_jitter_start_50 &&
            work->frame_00 < config->scalar_jitter_end_52) {
            int phase = work->modulation_frame_02 *
                        config->scalar_jitter_step_58 +
                        config->scalar_jitter_base_5A;
            float jitter = angle_sine_16bit(
                (int)(182.04445f * (float)phase)) *
                config->scalar_jitter_scale_54;
            work->control_3C.first_scalar_48 += jitter;
            work->control_3C.second_scalar_4C += jitter;
        }

        if (work->frame_00 >= config->first_ramp_start_64 &&
            work->frame_00 < config->first_ramp_end_66) {
            work->control_3C.first_scalar_48 +=
                config->first_ramp_60 *
                (work->frame_00 - config->first_ramp_start_64);
        } else if (work->frame_00 >= config->first_ramp_end_66) {
            work->control_3C.first_scalar_48 +=
                config->first_ramp_60 *
                (config->first_ramp_end_66 -
                 config->first_ramp_start_64);
        }

        if (work->frame_00 >= config->second_ramp_start_6C &&
            work->frame_00 < config->second_ramp_end_6E) {
            work->control_3C.second_scalar_4C +=
                config->second_ramp_68 *
                (work->frame_00 - config->second_ramp_start_6C);
        } else if (work->frame_00 >= config->second_ramp_end_6E) {
            work->control_3C.second_scalar_4C +=
                config->second_ramp_68 *
                (config->second_ramp_end_6E -
                 config->second_ramp_start_6C);
        }

        if (work->frame_00 >= config->vector_jitter_start_44 &&
            work->frame_00 < config->vector_jitter_end_46) {
            int phase = work->modulation_frame_02 *
                        config->vector_jitter_step_4C +
                        config->vector_jitter_base_4E;
            float jitter = angle_sine_16bit(
                (int)(182.04445f * (float)phase)) *
                config->vector_jitter_scale_48;
            work->control_3C.second_30.values[0] += jitter;
            work->control_3C.second_30.values[1] += jitter;
            work->control_3C.second_30.values[2] += jitter;
        }
        battle_effect_channels_apply(&work->control_3C);
        work->modulation_frame_02++;
        break;

    case 249:
    case 250:
        memset(&work->control_3C, 0, 0x64);
        work->control_3C.resource_index_08 = config->resource_index_2C;
        work->control_3C.mode_00 = 4;
        battle_effect_channels_apply(&work->control_3C);
        battle_descriptor_registry_release(task);
        task->state_19 = 3;
        break;

    case 3:
    case 248:
        handle = HOST(work->transform_08);
        ((void (*)(u32, void *, u32, void **))battle_effect_attachment_matrix_free)(config->type_10, HOST(work->context_04),
                    config->argument_1C, &handle);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    work->frame_00++;
    switch (task->state_19) {
    case 0:
        if (battle_command_task_abort_check(config, &task->state_19) != 0) {
            task->state_19 = 248;
        }
        /* fall through */
    case 3:
        return;
    default:
        battle_command_task_abort_check(config, &task->state_19);
        break;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8004FF8C: per-frame handler of the "CHARA FADE" command task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the command payload (allocated 0x24 retail bytes by battle_command_chara_fade_start)
 * keeps retail layout, so its owner task (+0x04) and params (+0x20, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * that moved every field after +0x04. The actors' battle object states are their
 * host pointers at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes MLD 1 and selects actors by the params' selector (the owner's partner, its
 * allies or enemies (battle_characters_on_opposite_sides), actors inside or outside the params' area
 * (battle_grid_scan_for_tile_with_fallback), or the owner). Over the params' fade-in and fade-out windows moves
 * the selected actors' intensity (+0x164, or +0x208 for selectors 6..11) by the
 * window's step with flag 0x80000000 of +0xF0 set, clamped to [-1.0f,
 * 0.0f]; then restores them (battle_actors_clear_hidden_flag), releases the MLD and decrements
 * the pending count. Ends early when the owner is removed (+0xEC flag 0x400000) or,
 * for params flag 0x8000, on the battle flags. Advances the command script each
 * frame.
 */

void battle_command_chara_fade_task(BattleCommandCharaFadeTaskTask *task)
{
    BattleCommandCharaFadeTaskTask *self;
    BattleCommandCharaFadeTaskPayload *payload;
    BattleState *owner_state;
    f32 amount;
    s16 i;
    s16 selected_count;
	BattleState *state;
	s8 suppress_fade;

    self = task;
    payload = self->payload_24;
    amount = 0.0f;
    selected_count = 0;
    suppress_fade = 0;
    owner_state = ((BattleObject *)TASK_SLOT0((SkiesTask *)HOST(payload->owner_04)))->state;

    if ((owner_state->flags_EC & 0x00400000) != 0) {
        if (self->state_19 == 0) {
            battle_mld_add_reference(1);
        }
        self->state_19 = 0xFA;
    }

    if ((((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->flags_1E & 0x8000) != 0) {
        if ((battle_state.flags & 0x08000000) != 0 &&
            payload->timer_00 >= ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_start_10 +
                                     ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_duration_12) {
            self->state_19 = 0xFA;
        }
        if ((battle_state.flags & 0x04000000) != 0) {
            self->state_19 = 0xFA;
        }
        if ((battle_state.flags & 0x02000000) != 0) {
            suppress_fade = 1;
        }
    }

    switch (self->state_19) {
    case 0:
        battle_mld_add_reference(1);
        for (i = 0; i < 14; i++) {
            payload->selection.storage_10[i] = -1;
        }

        for (i = 0; i < 14; i++) {
            if (((SkiesTask * *)&battle_character_tasks)[i] != 0 && battle_object_is_ma_model(((SkiesTask * *)&battle_character_tasks)[i]) == 0) {
                state = ((BattleObject *)TASK_SLOT0(((SkiesTask * *)&battle_character_tasks)[i]))->state;
                switch (((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->selector_18) {
                case 14:
                    if (owner_state->secondary_04 != owner_state->slot &&
                        state->slot == owner_state->secondary_04) {
                        payload->selection.list.ids_10[selected_count++] = state->slot;
                    }
                    break;
                case 0:
                case 6:
                    if (state->slot != owner_state->slot &&
                        battle_characters_on_opposite_sides(state->slot, ((SkiesTask *)HOST(payload->owner_04))) == 0) {
                        payload->selection.list.ids_10[selected_count++] = state->slot;
                    }
                    break;
                case 1:
                case 7:
                    if (battle_characters_on_opposite_sides(state->slot, ((SkiesTask *)HOST(payload->owner_04))) != 0) {
                        payload->selection.list.ids_10[selected_count++] = state->slot;
                    }
                    break;
                case 2:
                case 8:
                case 12:
                    if (state->slot != owner_state->slot &&
                        state->slot != owner_state->secondary_04 &&
                        battle_grid_scan_for_tile_with_fallback(((SkiesTask *)HOST(payload->owner_04)), 1, 2, state->slot,
                                    ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->width_1A,
                                    ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->height_1C) == 0) {
                        payload->selection.list.ids_10[selected_count++] = state->slot;
                    }
                    break;
                case 3:
                case 9:
                case 13:
                    if (state->slot != owner_state->slot &&
                        state->slot != owner_state->secondary_04 &&
                        battle_grid_scan_for_tile_with_fallback(((SkiesTask *)HOST(payload->owner_04)), 1, 1, state->slot,
                                    ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->width_1A,
                                    ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->height_1C) == 0) {
                        payload->selection.list.ids_10[selected_count++] = state->slot;
                    }
                    break;
                case 4:
                case 10:
                    if (battle_grid_scan_for_tile_with_fallback(((SkiesTask *)HOST(payload->owner_04)), 0, 0, state->slot,
                                    ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->width_1A,
                                    ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->height_1C) != 0) {
                        payload->selection.list.ids_10[selected_count++] = state->slot;
                    }
                    break;
				case 5:
				case 11:
					if (state->slot == owner_state->slot) {
						payload->selection.list.ids_10[selected_count++] = owner_state->slot;
					}
					break;
                default:
                    break;
                }
            }
        }
        payload->selection.list.count_1D = selected_count;
        self->state_19 = 1;
        /* fall through */

    case 1:
        if ((((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->flags_1E & 0x20) != 0 &&
            ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_start_10 <= ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_start_14 &&
            ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_start_10 == payload->timer_00) {
            owner_state->fade = 0.0f;
        }

        if (payload->timer_00 >= ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_start_14 &&
            ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_duration_16 != 0) {
            ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_duration_16 = 1;
            if (payload->timer_00 == ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_start_14) {
                payload->fade_in_step_08 =
                    1.0f / ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_duration_16;
            }
            if (payload->timer_00 < ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_start_14 +
                                      ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_duration_16) {
                amount = payload->fade_in_step_08;
            }
        } else if (payload->timer_00 >= ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_start_10 &&
                   ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_duration_12 != 0 &&
                   suppress_fade == 0) {
            if (payload->timer_00 == ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_start_10) {
                payload->fade_out_step_0C =
                    -1.0f / ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_duration_12;
                if ((((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->flags_06 & 0x4000) != 0) {
                    battle_characters_unfade_not_listed(payload->selection.list.ids_10);
                }
            }
            if (payload->timer_00 < ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_start_10 +
                                      ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_duration_12) {
                amount = payload->fade_out_step_0C;
            }
        }

        if (payload->timer_00 >= ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_start_10 +
                                     ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_out_duration_12 &&
            payload->timer_00 >= ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_start_14 +
                                     ((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->fade_in_duration_16) {
            self->state_19 = 0xFA;
            battle_actors_clear_hidden_flag(payload->selection.list.ids_10, 1,
                        payload->selection.list.count_1D);
        }

        switch (((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->selector_18) {
        case 12:
        case 13:
          if (owner_state->slot != owner_state->secondary_04) {
            SkiesTask *object = battle_character_find_by_id_or_first(owner_state->secondary_04);
            ((BattleObject *)TASK_SLOT0(object))->state->fade = 0.0f;
          }
          break;
        }

        if (amount != 0.0f) {
            for (i = 0; i < 14; i++) {
                if (((SkiesTask * *)&battle_character_tasks)[i] != 0 &&
                    battle_object_is_ma_model(((SkiesTask * *)&battle_character_tasks)[i]) == 0) {
                    s16 j;
                    f32 *intensity;

                    state = ((BattleObject *)TASK_SLOT0(((SkiesTask * *)&battle_character_tasks)[i]))->state;
                    switch (((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20))->selector_18) {
                    case 6:
                    case 7:
                    case 8:
                    case 9:
                    case 10:
                    case 11:
                        intensity = &state->value_208;
                        break;
                    default:
                        intensity = &state->fade;
                        break;
                    }
					if (*intensity > 0.0f) {
						*intensity = 0.0f;
                    }
                    for (j = 0; j < (s8)payload->selection.list.count_1D; j++) {
                        if (payload->selection.list.ids_10[j] == state->slot) {
                            *intensity += amount;
                            state->flags_F0 |= 0x80000000;
                        }
                    }
                    if (*intensity <= -1.0f) {
                        *intensity = -1.0f;
                    } else if (*intensity > 0.0f) {
                        *intensity = 0.0f;
                    }
                }
            }
        }
        break;

    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(1);
        self->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    payload->timer_00++;
    battle_command_task_abort_check(((BattleCommandCharaFadeTaskResource *)HOST(payload->resource_20)), &self->state_19);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800506B0: per-frame handler of the "RANBU HAICHI" command task --- */

#define OBJECT_04(p) ((BattleCommandRanbuHaichiTaskObject *)HOST((p)->object_04))

#define OBJECT_08(p) ((BattleCommandRanbuHaichiTaskObject *)HOST((p)->object_08))

#define TARGET_2C(p) ((BattleCommandRanbuHaichiTaskTarget *)HOST((p)->target_2C))

/*
 * Departure from the decomp: the command payload (allocated 0x34 retail bytes by battle_command_ranbu_haichi_start)
 * keeps retail layout, so its owner task (+0x04), partner task (+0x08) and params
 * (+0x2C, the resource entry's payload) are guest addresses, where the decomp's
 * view put host pointers that moved every field after +0x04. The actors' battle
 * objects keep retail offsets below +0x4C and their states at host +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * From the params' start frame places the owner (mode 1), its partner (battle_character_resolve_partner,
 * mode 2, params flag 0x4000) or both (mode 0) at the params' positions and
 * headings, saving their own, holding them with flags 0x40000000 and 0x80 of +0xF0,
 * and nudging them apart for state flag 0x200000 in mode 0; at the params' finish
 * frame restores them and ends. Advances the command script each frame.
 */

void battle_command_ranbu_haichi_task(void *task) {
    BattleCommandRanbuHaichiTaskNode *node = task;
    BattleCommandRanbuHaichiTaskPayload *payload = node->payload_24;
    BattleCommandRanbuHaichiTaskState *state;
    BattleCommandRanbuHaichiTaskState *stateB;
    int angles[3];
    Vec3f delta;

    switch (node->state_19) {
    case 0:
        if (payload->count_00 < TARGET_2C(payload)->start_10) {
            goto advance;
        }

        state = OBJECT_04(payload)->inner_24->state_4C;
        if ((0.0f == TARGET_2C(payload)->position_24.x &&
             0.0f == TARGET_2C(payload)->position_24.y &&
             0.0f == TARGET_2C(payload)->position_24.z &&
             0.0f == TARGET_2C(payload)->scale_30) ||
            state->index_00 == state->index_04) {
            payload->mode_30 = 1;
        }
        if (TARGET_2C(payload)->flags_06 & 0x4000) {
            payload->mode_30 = 2;
        }

        switch (payload->mode_30) {
        case 0:
        case 1:
            battle_vector_copy(&OBJECT_04(payload)->inner_24->position_1C,
                        &payload->saved_0C);
            battle_vector_copy(&TARGET_2C(payload)->position_14,
                         &OBJECT_04(payload)->inner_24->position_1C);
            payload->value_24 = OBJECT_04(payload)->inner_24->value_2C;
            OBJECT_04(payload)->inner_24->position_1C.y =
                payload->saved_0C.y;
            OBJECT_04(payload)->inner_24->value_2C =
                (int)(182.04445f * TARGET_2C(payload)->scale_20);
            break;
        }

        switch (payload->mode_30) {
        case 0:
        case 2: {
            payload->object_08 = GUEST(((BattleCommandRanbuHaichiTaskObject * (*)(BattleCommandRanbuHaichiTaskObject *))battle_character_resolve_partner)(OBJECT_04(payload)));
            stateB = OBJECT_08(payload)->inner_24->state_4C;
            battle_vector_copy(&OBJECT_08(payload)->inner_24->position_1C,
                        &payload->saved_18);
            battle_vector_copy(&TARGET_2C(payload)->position_24,
                        &OBJECT_08(payload)->inner_24->position_1C);
            payload->value_28 = OBJECT_08(payload)->inner_24->value_2C;
            OBJECT_08(payload)->inner_24->position_1C.y =
                payload->saved_18.y;
            OBJECT_08(payload)->inner_24->value_2C =
                (int)(182.04445f * TARGET_2C(payload)->scale_30);
            stateB->flags_F0 |= 0x40000000U;
            stateB->flags_F0 |= 0x80;
            break;
        }
        }

        switch (payload->mode_30) {
        case 0:
        case 1:
            state = OBJECT_04(payload)->inner_24->state_4C;
            state->flags_F0 |= 0x40000000U;
            state->flags_F0 |= 0x80;
            break;
        }

        switch (payload->mode_30) {
        case 0:
            if (state->flags_EC & 0x00200000U) {
                direction_angles_from_a_to_b(angles, &OBJECT_04(payload)->inner_24->position_1C,
                            &OBJECT_08(payload)->inner_24->position_1C);
                battle_vector_from_angle(&delta.x, 15.0f, angles[1]);
                OBJECT_04(payload)->inner_24->position_1C.x += delta.x;
                OBJECT_04(payload)->inner_24->position_1C.z += delta.z;
            }
            state = OBJECT_08(payload)->inner_24->state_4C;
            state->flags_F0 |= 0x40000000U;
            state->flags_F0 |= 0x80;
            if (state->flags_EC & 0x00200000U) {
                direction_angles_from_a_to_b(angles, &OBJECT_08(payload)->inner_24->position_1C,
                            &OBJECT_04(payload)->inner_24->position_1C);
                battle_vector_from_angle(&delta.x, 15.0f, angles[1]);
                OBJECT_08(payload)->inner_24->position_1C.x += delta.x;
                OBJECT_08(payload)->inner_24->position_1C.z += delta.z;
            }
            break;
        }
        node->state_19 = 1;
    case 1:
    finish:
        if (payload->count_00 == TARGET_2C(payload)->finish_12) {
            switch (payload->mode_30) {
            case 0:
            case 1:
                battle_vector_copy(&payload->saved_0C,
                            &OBJECT_04(payload)->inner_24->position_1C);
                OBJECT_04(payload)->inner_24->value_2C = payload->value_24;
                state = OBJECT_04(payload)->inner_24->state_4C;
                state->flags_F0 &= 0xBFFFFFFF;
                state->flags_F0 &= 0xFFFFFF7F;
                break;
            }
            switch (payload->mode_30) {
            case 0:
            case 2: {
                battle_vector_copy(&payload->saved_18,
                            &OBJECT_08(payload)->inner_24->position_1C);
                OBJECT_08(payload)->inner_24->value_2C = payload->value_28;
                state = OBJECT_08(payload)->inner_24->state_4C;
                state->flags_F0 &= 0xBFFFFFFF;
                state->flags_F0 &= 0xFFFFFF7F;
                break;
            }
            }
            node->state_19 = 0xFA;
            goto advance;
        }
        break;
    case 0xF9:
    case 0xFA:
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        goto advance;
    }

advance:
    payload->count_00++;
    battle_command_task_abort_check(TARGET_2C(payload), (u8 *)&node->state_19);
}

/* --- 0x80050B88: per-frame handler of the "STAGE COLOR" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x10 retail bytes by battle_command_stage_color_start)
 * keeps retail layout, so its owner task (+0x04, inside the pad) and params (+0x0C,
 * the resource entry's payload) are guest addresses, where the decomp's view put a
 * host pointer at +0x10, past the allocation.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * From the params' first start frame turns on the stage tint (flag 0x08000000 of
 * battle_stage_state +0x08, colour word 0xFF) and ramps its level (+0x1C) from the
 * params' initial value up over the first window and back down over the second;
 * then resets it and decrements the pending count. Advances the command script each
 * frame.
 */

void battle_command_stage_color_task(BattleCommandStageColorTaskTask *task)
{
    BattleCommandStageColorTaskPayload *payload = task->payload_24;
    BattleCommandStageColorTaskConfig *config = (BattleCommandStageColorTaskConfig *)HOST(payload->config_0C);

    switch (task->state_19) {
    case 0:
        if (payload->frame_00 < config->first_start_10) {
            break;
        }
        payload->step_08 =
            (1.0f - config->initial_18) /
            config->first_duration_12;
        {
            u32 shared_flags = battle_stage_state.flags | 0x08000000U;

            battle_stage_state.tint_color = 0xFF;
            battle_stage_state.flags = shared_flags;
            battle_stage_state.tint_level = 0.0f;
        }
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (payload->frame_00 >= config->first_start_10 &&
            config->first_duration_12 != 0 &&
            payload->frame_00 <
                config->first_start_10 +
                    config->first_duration_12) {
            battle_stage_state.tint_level += payload->step_08;
        }

        if (payload->frame_00 >= config->second_start_14 &&
            config->second_duration_16 != 0) {
            if (payload->frame_00 == config->second_start_14) {
                payload->step_08 =
                    battle_stage_state.tint_level /
                    config->second_duration_16;
            }
            if (payload->frame_00 <
                config->second_start_14 +
                    config->second_duration_16) {
                battle_stage_state.tint_level -= payload->step_08;
            }
        }

        if (payload->frame_00 >=
                config->first_start_10 +
                    config->first_duration_12 &&
            payload->frame_00 >=
                config->second_start_14 +
                    config->second_duration_16) {
            task->state_19 = 0xFA;
        }
        break;
    case 0xF9:
    case 0xFA:
        battle_stage_state.tint_level = 0.0f;
        battle_stage_state.flags &= ~0x08000000U;
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }

    payload->frame_00++;
    battle_command_task_abort_check(config, &task->state_19);
}

/* --- 0x80050DB0: timed actor-selection command task --- */

/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h), so
 * the two entry tables at +0x0C/+0x10 and their match trees at +0x180/+0x184 are guest
 * addresses (guest.h); declared as pointers they moved the pending count and the
 * command flags to host +0x1D4/+0x1DC. The battle object's first 0x4C bytes keep the
 * retail model reference (decision 0010), so the model node at object +0x10 is a guest
 * address too; the state pointer is at host +0x50. All are converted with HOST() where
 * they are followed or passed to the match calls, which take host pointers. The model
 * node is the host BattleResourceNode (battle_resource.h): its name (retail +0x0C) is
 * at host +0x10 and its resource table (retail +0x30) at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * State 0 claims the effect lock (battle_mld_add_reference) and flags the owner; state 1 waits for
 * the start frame; states 3/4 scan the twelve actor slots with one of five selectors
 * and apply the effect through the owner's model table (battle_match_dispatch_temporary_selectors), the common.std
 * table and tree (battle_match_dispatch_list_nodes, offset 0x64 for flag 0x10) or the damage.std table and
 * tree, then hand the actor over (battle_actor_apply_action_event, battle_actor_resolve_queued_actions_second); state 5 waits the repeat
 * delay; state 6 waits for command flag 0x20. 0xF9/0xFA release the lock, end the task
 * and drop the pending count. Command scripts (data +0x06 flags 0x1000/0x2000) step the
 * task through battle_command_task_abort_check or the shared command flags.
 */

void battle_command_timed_actor_selection_task(BattleCommandTimedActorSelectionTaskNode *node)
{
    BattleCommandTimedActorSelectionTaskOwner *entry;
    BattleCommandTimedActorSelectionTaskPayload *payload = node->payload_24;
    s8 i;
    BattleState *entry_context;
    BattleState *owner_context;
    s32 matched;

    owner_context = (BattleState *)
        ((BattleCommandTimedActorSelectionTaskOwner *)payload->owner_04)->inner_24->context_4C;

    switch (node->state_19) {
    case 0:
        battle_mld_add_reference(1);
        if ((payload->data_08->flags_1C & 0x00001000u) != 0) {
            owner_context->flags_EC |= 0x00080000U;
        }
        node->state_19 = 1;
    case 1:
        if (payload->timer_00 < payload->data_08->first_10) {
            goto tick;
        }
        node->state_19 = 3;
    case 3:
    case 4:
        for (i = 0; i < 12; i++) {
            entry = ((BattleCommandTimedActorSelectionTaskOwner * *)&battle_character_tasks)[i];

            if (entry == 0) {
                continue;
            }
            matched = 0;
            entry_context = (BattleState *)entry->inner_24->context_4C;
            switch (payload->data_08->selector_16) {
            case 0:
                if (battle_characters_on_opposite_sides(entry_context->slot,
                                node->payload_24->owner_04) == 0) {
                    matched = 1;
                }
                break;
            case 1:
                if (battle_characters_on_opposite_sides(entry_context->slot,
                                node->payload_24->owner_04) != 0) {
                    matched = 1;
                }
                break;
            case 2:
                if (entry_context->slot == owner_context->slot) {
                    matched = 1;
                }
                break;
            case 3:
                if (entry_context->slot == *((s8 *)owner_context + 4)) {
                    matched = 1;
                }
                break;
            case 4:
                if (entry_context->slot == payload->data_08->value_17 &&
                    owner_context->slot != payload->data_08->value_17) {
                    matched = 1;
                }
                break;
            default:
                break;
            }
            if (matched != 0) {
                if (node->state_19 == 3 || node->state_19 == 5) {
                    BattleCommandTimedActorSelectionTaskData *data = payload->data_08;

                    if ((data->flags_1C & 0x20000000u) != 0) {
                        battle_match_dispatch_temporary_selectors(entry, data->second_12,
                                    (s16)(data->first_14 + 0x12C),
                                    ((BattleCommandTimedActorSelectionTaskOwnerArg *)HOST(((BattleCommandTimedActorSelectionTaskOwner *)payload->owner_04)
                                        ->inner_24->arg_10))->value_30);
                    } else if ((data->flags_1C & 0x8000u) != 0) {
                        if ((data->flags_1C & 0x10u) != 0) {
                            battle_match_dispatch_list_nodes(entry, data->second_12,
                                        (s16)(data->first_14 + 0x64),
                                        HOST(battle_state.common_entries), HOST(battle_state.common_match_tree));
                        } else {
                            battle_match_dispatch_list_nodes(entry, data->second_12, data->first_14,
                                        HOST(battle_state.common_entries), HOST(battle_state.common_match_tree));
                        }
                    } else {
                        battle_match_dispatch_list_nodes(entry, data->second_12, data->first_14,
                                    HOST(*(GuestPtr *)((u8 *)&battle_state + 0x0C)), HOST(battle_state.damage_match_tree));
                    }
                }
                if ((payload->data_08->flags_1C & 0x800u) != 0) {
                    if (payload->data_08->mode_18 != 0 &&
                        (node->state_19 == 3 || node->state_19 == 5)) {
                        node->state_19 = 5;
                    } else {
                        battle_actor_apply_action_event(owner_context, (u8)entry_context->slot);
                        if ((payload->data_08->flags_1C & 0x100u) != 0) {
                            battle_actor_resolve_queued_actions_second(entry);
                        }
                    }
                }
            }
        }
        if (node->state_19 != 5) {
            node->state_19 = 0xFA;
            goto tick;
        }
        payload->timer_00 = 0;
        goto tick;
    case 5:
        if (payload->timer_00 < payload->data_08->mode_18) {
            goto tick;
        }
        node->state_19 = 4;
        goto tick;
    case 6:
        if ((battle_state.command_flags & 0x20u) == 0) {
            goto tick;
        }
        node->state_19 = 1;
        payload->timer_00 = payload->data_08->first_10;
        goto tick;
    case 0xF9:
        battle_mld_file_id_release(1);
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        goto done;
    case 0xFA:
        battle_mld_file_id_release(1);
        battle_character_finish_history_entry(owner_context);
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        goto done;
    default:
        goto tick;
    }

tick:
    payload->timer_00++;
    if ((payload->data_08->flags_06 & 0x1000) != 0) {
        battle_command_task_abort_check(payload->data_08, &node->state_19);
        goto done;
    }
    if ((payload->data_08->flags_06 & 0x2000) != 0) {
        switch (node->state_19) {
        default:
            battle_state.command_flags |= 0x10;
            break;
        case 1:
            break;
        }
        if ((battle_state.command_flags & 0x80u) != 0 &&
            (battle_state.command_flags & 0x20u) == 0) {
            switch (node->state_19) {
            case 1:
                node->state_19 = 6;
                break;
            }
        }
    }

done:
    ;
}

/* --- 0x8005121C: reset the twelve-byte bootstrap dispatch state --- */

/*
 * battle_field_bootstrap_state_reset: reset the twelve-byte bootstrap dispatch state.
 *
 * Game: zeroes the first twelve bytes of battle_charashadow_counts.
 * In: none.
 * Out: none.
 * Side effects: writes battle_charashadow_counts.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_field_bootstrap_state_reset(void) {
    s32 i;

    for (i = 0; i < 12; i++) {
        battle_charashadow_counts[i] = 0;
    }
}
